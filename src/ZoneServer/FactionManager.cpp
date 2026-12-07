/*
---------------------------------------------------------------------------------------
This source file is part of SWG:ANH (Star Wars Galaxies - A New Hope - Server Emulator)

For more information, visit http://www.swganh.com

Copyright (c) 2006 - 2010 The SWG:ANH Team
---------------------------------------------------------------------------------------
Use of this source code is governed by the GPL v3 license that can be found
in the COPYING file or at http://www.gnu.org/licenses/gpl-3.0.html

This library is free software; you can redistribute it and/or
modify it under the terms of the GNU Lesser General Public
License as published by the Free Software Foundation; either
version 2.1 of the License, or (at your option) any later version.

This library is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public
License along with this library; if not, write to the Free Software
Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
---------------------------------------------------------------------------------------
*/

#include "ZoneServer/FactionManager.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <cwctype>
#include <cwchar>
#include <memory>

#include "Utils/logger.h"

#include "Common/FactionRules.h"
#include "Common/OutOfBand.h"
#include "DatabaseManager/Database.h"
#include "DatabaseManager/DatabaseResult.h"
#include "MessageLib/MessageLib.h"

#include "ZoneServer/CreatureObject.h"
#include "ZoneServer/PlayerObject.h"
#include "ZoneServer/SpatialIndexManager.h"
#include "ZoneServer/Inventory.h"
#include "ZoneServer/ObjectFactory.h"
#include "ZoneServer/SkillManager.h"
#include "ZoneServer/UIManager.h"
#include "ZoneServer/UIWindow.h"
#include "ZoneServer/WorldManager.h"

#include <cppconn/resultset.h>

FactionManager* FactionManager::mSingleton = NULL;

namespace {
// How far a status change is shown around a player: the players and
// faction NPCs they can see.
const float kRefreshRange = 256.0f;
// Due changes (back to covert in 30 s, overt in 5 min) are looked for every
// second, so they come when the client said they would.
const uint64 kProcessIntervalMs = 1000;

std::wstring factionName(const std::string& faction)
{
    return faction == "imperial" ? L"Imperial" : faction == "rebel" ? L"Rebel" : L"";
}
}

void FactionManager::Init(Database* database, const Settings& settings)
{
    if (!mSingleton)
    {
        mSingleton = new FactionManager(database, settings);
    }
}

FactionManager::FactionManager(Database* database, const Settings& settings)
    : mDatabase(database), mSettings(settings), mLastProcess(0)
{
    if (mSettings.standingMax < 0)
    {
        mSettings.standingMax = 0;
    }
    if (DatabaseResult* result = mDatabase->executeSynchSql(
            "SELECT `rank`, name, cost, standing_cap FROM %s.faction_ranks ORDER BY `rank`", mDatabase->galaxy()))
    {
        if (result->getResultSet())
        {
            std::unique_ptr<sql::ResultSet>& rows = result->getResultSet();
            while (rows->next())
            {
                Rank r;
                r.rank = static_cast<uint8>(rows->getUInt(1));
                r.name = rows->getString(2);
                r.cost = rows->getUInt(3);
                r.cap = rows->getUInt(4);
                mRanks.push_back(r);
            }
        }
        mDatabase->destroyResult(result);
    }
    if (DatabaseResult* result = mDatabase->executeSynchSql(
            "SELECT p.faction, p.category, p.item_type, p.item_family, p.cost, p.name, t.stf_file, t.stf_name"
            " FROM %s.faction_perk_items p JOIN %s.item_types t ON t.id = p.item_type ORDER BY p.category, p.id",
            mDatabase->galaxy(), mDatabase->galaxy()))
    {
        if (result->getResultSet())
        {
            std::unique_ptr<sql::ResultSet>& rows = result->getResultSet();
            while (rows->next())
            {
                PerkItem item;
                item.faction = rows->getString(1);
                item.category = rows->getString(2);
                item.type = rows->getUInt(3);
                item.family = rows->getUInt(4);
                item.cost = rows->getInt(5);
                item.name = rows->getString(6);
                item.stfFile = rows->getString(7);
                item.stfName = rows->getString(8);
                mPerkItems.push_back(item);
            }
        }
        mDatabase->destroyResult(result);
    }
    LOG(INFO) << "FactionManager: " << mPerkItems.size() << " requisition items";
    if (DatabaseResult* result = mDatabase->executeSynchSql(
            "SELECT imperial, rebel FROM %s.gcw_score WHERE planet_id = %u", mDatabase->galaxy(), gWorldManager->getZoneId()))
    {
        if (result->getResultSet() && result->getResultSet()->next())
        {
            mWarImperial = result->getResultSet()->getDouble(1);
            mWarRebel = result->getResultSet()->getDouble(2);
        }
        mDatabase->destroyResult(result);
    }
    LOG(INFO) << "FactionManager: the war here, Imperial " << mWarImperial << ", Rebel " << mWarRebel
              << " (" << warHeadline() << ")";
    LOG(INFO) << "FactionManager: " << mRanks.size() << " ranks; join at " << mSettings.joinMinimum << " standing, resigning "
              << mSettings.resignHours << " h; "
              << (mSettings.statusBoxes ? "status boxes, overt " + std::to_string(mSettings.overtSeconds) + " s, covert "
                                          + std::to_string(mSettings.covertSeconds) + " s; "
                                        : "back to covert " + std::to_string(mSettings.covertHours) + " h; ")
              << mSettings.pointsPerLevel << " standing a kill per level, " << mSettings.lossRatio << " times that lost; standing within "
              << (mSettings.standingMax ? "+/-" + std::to_string(mSettings.standingMax) : std::string("no limit"));
}

uint32 FactionManager::factionId(const std::string& faction)
{
    return faction == "rebel" ? 2 : faction == "imperial" ? 3 : 0;
}

int32 FactionManager::standing(PlayerObject* player, uint32 id)
{
    int32 points = player->getFactionPointsByFactionId(id);
    return points == -10000 ? 0 : points;  // -10000: no row
}

bool FactionManager::canJoin(PlayerObject* player, const std::string& faction)
{
    return standing(player, factionId(faction)) >= mSettings.joinMinimum;
}

void FactionManager::join(PlayerObject* player, const std::string& faction)
{
    player->setFaction(faction.c_str());
    player->setFactionRank(0);
    player->setFactionPending(Pending_None, 0);
    mDatabase->executeAsyncSql("UPDATE " + std::string(mDatabase->galaxy()) + ".character_attributes SET faction_id = "
                               + std::to_string(factionId(faction)) + " WHERE character_id = " + std::to_string(player->getId()));
    LOG(INFO) << "Player " << player->getId() << " joined the " << faction << " faction";
    _setStatus(player, common::kFactionCovert, "covert_complete");
}

void FactionManager::goOvert(PlayerObject* player)
{
    player->setFactionPending(Pending_None, 0);
    _setStatus(player, common::kFactionOvert, "overt_complete");
}

void FactionManager::requestCovert(PlayerObject* player)
{
    if (mSettings.covertHours <= 0.0f)
    {
        player->setFactionPending(Pending_None, 0);
        _setStatus(player, common::kFactionCovert, "covert_complete");
        return;
    }
    _setPending(player, Pending_Covert, mSettings.covertHours);
}

void FactionManager::cloned(PlayerObject* player)
{
    if (!mSettings.cloneOnLeave || !common::IsFactionMember(player->getFaction().getAnsi())
            || player->getFactionStatus() == common::kFactionOnLeave)
    {
        return;
    }
    player->setFactionPending(Pending_None, 0);
    _setStatus(player, common::kFactionOnLeave, "on_leave_complete");
}

namespace {
// Experience a recruiter won't train: the Jedi's and the Force's.
bool trainable(const std::string& xpType)
{
    return xpType != "none" && xpType.find("jedi") == std::string::npos && xpType.find("force") == std::string::npos
        && xpType.find("lightsaber") == std::string::npos && xpType.compare(0, 3, "fs_") != 0;
}
}

void FactionManager::openTraining(PlayerObject* player)
{
    std::vector<uint32> choices;
    BStringVector items;
    for (const auto& xp : *player->getXpList())
    {
        const std::string name = gSkillManager->getXPTypeById(xp.first).getAnsi();
        if (trainable(name))
        {
            choices.push_back(xp.first);
            items.push_back(("@exp_n:" + name).c_str());
        }
    }
    mTrainingChoices[player->getId()] = choices;
    gUIManager->createNewListBox(this, "handleFactionTraining", "@faction_recruiter:faction_training",
                                 "@faction_recruiter:select_skill_type", items, player,
                                 SUI_Window_Faction_Training_ListBox, SUI_LB_OKCANCEL);
}

void FactionManager::_handleTraining(PlayerObject* player, uint32 action, int32 element, BString inputStr, uint32 windowType)
{
    if (action != 0)
    {
        return;  // cancelled
    }
    const std::string side = player->getFaction().getAnsi();
    if (windowType == SUI_Window_Faction_Training_ListBox)
    {
        const std::vector<uint32>& choices = mTrainingChoices[player->getId()];
        if (element < 0 || element >= static_cast<int32>(choices.size()))
        {
            gMessageLib->SendSystemMessage(::common::OutOfBand("faction_recruiter", "invalid_training_type"), player);
            return;
        }
        mTrainingType[player->getId()] = choices[element];
        gUIManager->createNewInputBox(this, "handleFactionTrainingAmount", "@faction_recruiter:faction_training",
                                      "@faction_recruiter:enter_training_points", BStringVector(), player,
                                      SUI_IB_NODROPDOWN_OKCANCEL, SUI_Window_Faction_TrainingAmount_InputBox, 10);
        return;
    }
    // The amount.
    const uint32 xpType = mTrainingType[player->getId()];
    if (!xpType || !trainable(gSkillManager->getXPTypeById(xpType).getAnsi()))
    {
        gMessageLib->SendSystemMessage(::common::OutOfBand("faction_recruiter", "invalid_training_type"), player);
        return;
    }
    int32 amount = 0;
    if (swscanf(inputStr.getUnicode16().c_str(), L"%d", &amount) != 1 || amount <= 0)
    {
        gMessageLib->SendSystemMessage(::common::OutOfBand("faction_recruiter", "invalid_amount_entered"), player);
        return;
    }
    const uint32 id = factionId(side);
    if (standing(player, id) - amount < mSettings.joinMinimum)
    {
        gMessageLib->SendSystemMessage(::common::OutOfBand("faction_recruiter", "not_enough_standing_spend", L"", L"",
                                                           factionName(side), mSettings.joinMinimum), player);
        return;
    }
    const int32 experience = static_cast<int32>(amount / std::max(mSettings.trainingCost, 0.01f));
    if (experience < 1)
    {
        gMessageLib->SendSystemMessage(::common::OutOfBand("faction_recruiter", "amount_to_spend_too_small"), player);
        return;
    }
    const int32 spent = static_cast<int32>(experience * mSettings.trainingCost + 0.5f);
    _addStanding(player, id, -std::min(spent, amount));
    gSkillManager->addExperience(xpType, experience, player);
    const std::string name = gSkillManager->getXPTypeById(xpType).getAnsi();
    gMessageLib->SendSystemMessage(::common::OutOfBand("faction_recruiter", "training_experience_granted", "", "", "", "",
                                                       "exp_n", name, experience), player);
    LOG(INFO) << "Player " << player->getId() << " trained " << experience << " " << name << " for " << std::min(spent, amount) << " standing";
}

bool FactionManager::hasPerkItems(const std::string& faction, const std::string& category) const
{
    for (const PerkItem& item : mPerkItems)
    {
        if (item.faction == faction && item.category == category)
        {
            return true;
        }
    }
    return false;
}

bool FactionManager::openRequisition(PlayerObject* player, const std::string& category)
{
    const std::string side = player->getFaction().getAnsi();
    std::vector<size_t> choices;
    BStringVector items;
    for (size_t i = 0; i < mPerkItems.size(); ++i)
    {
        const PerkItem& item = mPerkItems[i];
        if (item.faction == side && item.category == category)
        {
            choices.push_back(i);
            items.push_back((item.name + " - " + std::to_string(perkCost(side, item.cost))).c_str());
        }
    }
    if (choices.empty())
    {
        return false;
    }
    mRequisitionChoices[player->getId()] = choices;
    gUIManager->createNewListBox(this, "handleFactionRequisition", "@faction_recruiter:faction_purchase",
                                 "@faction_recruiter:select_item_purchase", items, player,
                                 SUI_Window_Faction_Requisition_ListBox, SUI_LB_OKCANCEL);
    return true;
}

void FactionManager::_handleRequisition(PlayerObject* player, uint32 action, int32 element)
{
    const std::vector<size_t>& choices = mRequisitionChoices[player->getId()];
    if (action != 0 || element < 0 || element >= static_cast<int32>(choices.size()))
    {
        return;  // cancelled
    }
    const PerkItem& item = mPerkItems[choices[element]];
    const std::string side = player->getFaction().getAnsi();
    if (item.faction != side || player->getFactionStatus() == common::kFactionOnLeave)
    {
        gMessageLib->SendSystemMessage(::common::OutOfBand("faction_recruiter", "not_member"), player);
        return;
    }
    const uint32 id = factionId(side);
    const int32 cost = perkCost(side, item.cost);
    if (standing(player, id) - cost < mSettings.joinMinimum)
    {
        gMessageLib->SendSystemMessage(::common::OutOfBand("faction_recruiter", "not_enough_standing_spend", L"", L"",
                                                           factionName(side), mSettings.joinMinimum), player);
        return;
    }
    _addStanding(player, id, -cost);
    gObjectFactory->requestNewDefaultItem(player->getInventory(), item.family, item.type,
                                          player->getInventory()->getId(), 99, glm::vec3(), "");
    gMessageLib->SendSystemMessage(::common::OutOfBand("faction_recruiter", "item_purchase_complete", "", "",
                                                       item.stfFile, item.stfName, "", "", 0), player);
    LOG(INFO) << "Player " << player->getId() << " requisitioned " << item.name << " for " << cost << " standing";
}

void FactionManager::askOvert(PlayerObject* player)
{
    gUIManager->createNewInputBox(this, "gcwStatusOvert", "@gcw:gcw_status_change", "@gcw:gcw_status_change_overt",
                                  BStringVector(), player, SUI_IB_NODROPDOWN_OKCANCEL, SUI_Window_Faction_Overt_InputBox, 8);
}

void FactionManager::askCovert(PlayerObject* player)
{
    gUIManager->createNewInputBox(this, "gcwStatusCovert", "@gcw:gcw_status_change", "@gcw:gcw_status_change_covert",
                                  BStringVector(), player, SUI_IB_NODROPDOWN_OKCANCEL, SUI_Window_Faction_Covert_InputBox, 8);
}

void FactionManager::handleUIEvent(uint32 action, int32 element, BString inputStr, UIWindow* window)
{
    PlayerObject* player = window ? window->getOwner() : NULL;
    if (!player || !common::IsFactionMember(player->getFaction().getAnsi()))
    {
        return;
    }
    if (window->getWindowType() == SUI_Window_Faction_Requisition_ListBox)
    {
        _handleRequisition(player, action, element);
        return;
    }
    if (window->getWindowType() == SUI_Window_Faction_Training_ListBox
            || window->getWindowType() == SUI_Window_Faction_TrainingAmount_InputBox)
    {
        _handleTraining(player, action, element, inputStr, window->getWindowType());
        return;
    }
    // OK with YES typed (any case) confirms; anything else cancels.
    std::wstring typed = inputStr.getUnicode16();
    for (wchar_t& c : typed)
    {
        c = static_cast<wchar_t>(towupper(c));
    }
    const bool confirmed = action == 0 && typed.find(L"YES") != std::wstring::npos && typed.size() <= 5;
    const uint8 status = player->getFactionStatus();
    if (!confirmed)
    {
        gMessageLib->SendSystemMessage(::common::OutOfBand("gcw", "abort_field_change"), player);
        return;
    }
    if (window->getWindowType() == SUI_Window_Faction_Overt_InputBox && status == common::kFactionCovert)
    {
        if (mSettings.overtSeconds == 0)
        {
            goOvert(player);
            return;
        }
        _setPendingSeconds(player, Pending_Overt, mSettings.overtSeconds);
    }
    else if (window->getWindowType() == SUI_Window_Faction_Covert_InputBox
             && (status == common::kFactionOvert || status == common::kFactionOnLeave))
    {
        if (mSettings.covertSeconds == 0)
        {
            player->setFactionPending(Pending_None, 0);
            _setStatus(player, common::kFactionCovert, "covert_complete");
            return;
        }
        _setPendingSeconds(player, Pending_Covert, mSettings.covertSeconds);
        gMessageLib->SendSystemMessage(::common::OutOfBand("gcw", "handle_go_covert"), player);
    }
}

void FactionManager::requestResign(PlayerObject* player)
{
    if (mSettings.resignHours <= 0.0f)
    {
        _resign(player);
        return;
    }
    _setPending(player, Pending_Resign, mSettings.resignHours);
}

void FactionManager::rescindResignation(PlayerObject* player)
{
    if (player->getFactionPending() == Pending_Resign)
    {
        player->setFactionPending(Pending_None, 0);
        _save(player);
    }
}

uint8 FactionManager::pendingChange(PlayerObject* player) const
{
    return player->getFactionPending();
}

const FactionManager::Rank* FactionManager::rank(uint8 r) const
{
    for (const Rank& each : mRanks)
    {
        if (each.rank == r)
        {
            return &each;
        }
    }
    return NULL;
}

const FactionManager::Rank* FactionManager::nextRank(PlayerObject* player) const
{
    return rank(player->getFactionRank() + 1);
}

bool FactionManager::canPromote(PlayerObject* player)
{
    const Rank* next = nextRank(player);
    return next && standing(player, factionId(player->getFaction().getAnsi())) - mSettings.joinMinimum >= static_cast<int32>(next->cost);
}

bool FactionManager::promote(PlayerObject* player)
{
    if (!canPromote(player))
    {
        return false;
    }
    const Rank* next = nextRank(player);
    uint32 id = factionId(player->getFaction().getAnsi());
    _addStanding(player, id, -static_cast<int32>(next->cost));
    player->setFactionRank(next->rank);
    _save(player);
    gMessageLib->sendFactionRankUpdate(player);
    LOG(INFO) << "Player " << player->getId() << " promoted to " << next->name;
    return true;
}

void FactionManager::awardKill(PlayerObject* player, CreatureObject* npc, float share)
{
    const std::string side = npc->getFaction().getAnsi();
    if (!player || !common::IsFactionMember(side))
    {
        return;
    }
    const std::string other = side == "imperial" ? "rebel" : "imperial";
    // Its level times pointsPerLevel, or its own value (creature_faction_
    // points: the garrisons, whose printed level is 1).
    float worth = std::max<uint16>(npc->getCL(), 1) * mSettings.pointsPerLevel;
    if (npc->hasInternalAttribute("creature_faction_points"))
    {
        worth = static_cast<float>(npc->getInternalAttribute<uint32>("creature_faction_points"));
    }
    int32 points = static_cast<int32>(worth * share + 0.5f);
    if (points <= 0)
    {
        return;
    }
    const int32 penalty = static_cast<int32>(points * mSettings.lossRatio + 0.5f);
    adjustStanding(player, other, points);
    adjustStanding(player, side, -penalty);
    // A blow for the other side in the war here.
    addWarScore(other, points);
}

int32 FactionManager::adjustStanding(PlayerObject* player, const std::string& faction, int32 points)
{
    if (!player || points == 0)
    {
        return 0;
    }
    // The client's messages (string/en/base_player.stf); at the cap or
    // the floor, its "cannot gain/lose any more" instead.
    const int32 done = _addStanding(player, factionId(faction), points);
    if (points > 0)
    {
        gMessageLib->SendSystemMessage(done > 0
            ? ::common::OutOfBand("base_player", "prose_award_faction", L"", L"", factionName(faction), done)
            : ::common::OutOfBand("base_player", "prose_max_faction", L"", L"", factionName(faction)), player);
    }
    else
    {
        gMessageLib->SendSystemMessage(done < 0
            ? ::common::OutOfBand("base_player", "prose_lose_faction", L"", L"", factionName(faction), -done)
            : ::common::OutOfBand("base_player", "prose_min_faction", L"", L"", factionName(faction)), player);
    }
    return done;
}

int32 FactionManager::_cap(PlayerObject* player, uint32 id) const
{
    if (id && id == factionId(player->getFaction().getAnsi()))
    {
        const Rank* r = rank(player->getFactionRank());
        if (r && r->cap)
        {
            return static_cast<int32>(r->cap);
        }
    }
    return mSettings.standingMax;
}

int32 FactionManager::_addStanding(PlayerObject* player, uint32 id, int32 points)
{
    if (player->getFactionPointsByFactionId(id) == -10000)  // no row yet
    {
        player->getFactionList()->push_back(std::make_pair(id, 0));
    }
    const int32 before = standing(player, id);
    const int32 cap = _cap(player, id);
    if (cap)
    {
        const int32 floor = mSettings.standingMax ? mSettings.standingMax : cap;
        points = std::max(std::min(before + points, std::max(cap, before)), std::min(-floor, before)) - before;
    }
    if (points == 0)
    {
        return 0;
    }
    player->updateFactionPoints(id, points);
    mDatabase->executeAsyncSql("INSERT INTO " + std::string(mDatabase->galaxy()) + ".character_faction (character_id, faction_id, value) VALUES ("
                               + std::to_string(player->getId()) + ", " + std::to_string(id) + ", " + std::to_string(standing(player, id))
                               + ") ON DUPLICATE KEY UPDATE value = VALUES(value)");
    return points;
}

void FactionManager::process()
{
    uint64 now = gWorldManager->GetCurrentGlobalTick();
    if (now - mLastProcess < kProcessIntervalMs)
    {
        return;
    }
    mLastProcess = now;
    _processWar(now);
    const PlayerAccMap* players = gWorldManager->getPlayerAccMap();
    for (PlayerAccMap::const_iterator it = players->begin(); it != players->end(); ++it)
    {
        if (PlayerObject* player = const_cast<PlayerObject*>(it->second))
        {
            applyDue(player);
        }
    }
}

void FactionManager::addWarScore(const std::string& side, double points)
{
    if (points <= 0)
    {
        return;
    }
    if (side == "imperial")
    {
        mWarImperial += points;
    }
    else if (side == "rebel")
    {
        mWarRebel += points;
    }
    else
    {
        return;
    }
    mWarDirty = true;
}

float FactionManager::warBalance() const
{
    // RECONSTRUCTED: 1000 points of padding, so a few kills on a quiet
    // planet don't swing it.
    return static_cast<float>((mWarRebel - mWarImperial) / (mWarRebel + mWarImperial + 1000.0));
}

std::string FactionManager::newsFeed() const
{
    const uint32 zone = gWorldManager->getZoneId();
    return zone == 5 ? "naboo" : zone == 0 ? "corellia" : "general";
}

std::string FactionManager::warHeadline() const
{
    // The client's headlines: even, or the Rebellion winning or losing in
    // four steps (headline_<feed>_rebel_winning_1 ... _4).
    const float balance = warBalance();
    const float lead = std::fabs(balance);
    if (lead < 0.1f)
    {
        return "headline_" + newsFeed() + "_equal";
    }
    const int step = std::min(4, 1 + static_cast<int>((lead - 0.1f) / 0.225f));
    return "headline_" + newsFeed() + (balance > 0 ? "_rebel_winning_" : "_rebel_losing_") + std::to_string(step);
}

int32 FactionManager::perkCost(const std::string& side, int32 cost) const
{
    // Publish 14: "Items on a planet you are losing now cost more"; how
    // much is RECONSTRUCTED (warPriceRise at the worst).
    const float balance = side == "rebel" ? warBalance() : -warBalance();
    const float losing = std::max(0.0f, -balance);
    return static_cast<int32>(cost * (1.0f + mSettings.warPriceRise * losing) + 0.5f);
}

void FactionManager::_processWar(uint64 now)
{
    // The scores fade each hour, so the war can turn; saved every minute
    // when they changed.
    if (!mLastWarFade)
    {
        mLastWarFade = now;
    }
    if (now - mLastWarFade >= 3600000)
    {
        mLastWarFade = now;
        mWarImperial *= mSettings.warFadePerHour;
        mWarRebel *= mSettings.warFadePerHour;
        mWarDirty = true;
    }
    if (mWarDirty && now - mLastWarSave >= 60000)
    {
        mLastWarSave = now;
        mWarDirty = false;
        mDatabase->executeAsyncSql("INSERT INTO " + std::string(mDatabase->galaxy()) + ".gcw_score (planet_id, imperial, rebel) VALUES ("
                                   + std::to_string(gWorldManager->getZoneId()) + ", " + std::to_string(mWarImperial) + ", "
                                   + std::to_string(mWarRebel) + ") ON DUPLICATE KEY UPDATE imperial = VALUES(imperial), rebel = VALUES(rebel)");
    }
}

void FactionManager::applyDue(PlayerObject* player)
{
    uint8 change = player->getFactionPending();
    if (change == Pending_None || static_cast<uint64>(std::time(NULL)) < player->getFactionPendingAt())
    {
        return;
    }
    player->setFactionPending(Pending_None, 0);
    if (change == Pending_Resign)
    {
        _resign(player);
    }
    else if (change == Pending_Covert)
    {
        _setStatus(player, common::kFactionCovert, "covert_complete");
    }
    else if (change == Pending_Overt && player->getFactionStatus() == common::kFactionCovert)
    {
        _setStatus(player, common::kFactionOvert, "overt_complete");
    }
}

void FactionManager::_setStatus(PlayerObject* player, uint8 status, const char* message)
{
    player->setFactionStatus(status);
    _save(player);
    _refresh(player);
    if (message)
    {
        gMessageLib->SendSystemMessage(::common::OutOfBand("faction_recruiter", message), player);
    }
}

void FactionManager::_resign(PlayerObject* player)
{
    std::string faction = player->getFaction().getAnsi();
    player->setFaction("neutral");
    player->setFactionRank(0);
    player->setFactionStatus(common::kFactionOnLeave);
    player->setFactionPending(Pending_None, 0);
    mDatabase->executeAsyncSql("UPDATE " + std::string(mDatabase->galaxy()) + ".character_attributes SET faction_id = 1"
                               " WHERE character_id = " + std::to_string(player->getId()));
    _save(player);
    _refresh(player);
    gMessageLib->sendFactionRankUpdate(player);
    gMessageLib->SendSystemMessage(::common::OutOfBand("faction_recruiter", "resign_complete", L"", L"", factionName(faction)), player);
    LOG(INFO) << "Player " << player->getId() << " resigned from the " << faction << " faction";
}

void FactionManager::_setPending(PlayerObject* player, uint8 change, float hours)
{
    player->setFactionPending(change, static_cast<uint64>(std::time(NULL)) + static_cast<uint64>(hours * 3600.0f));
    _save(player);
}

void FactionManager::_setPendingSeconds(PlayerObject* player, uint8 change, uint32 seconds)
{
    player->setFactionPending(change, static_cast<uint64>(std::time(NULL)) + seconds);
    _save(player);
}

void FactionManager::_save(PlayerObject* player)
{
    mDatabase->executeAsyncSql("INSERT INTO " + std::string(mDatabase->galaxy())
                               + ".character_faction_status (character_id, faction_status, faction_rank, pending_change, pending_at) VALUES ("
                               + std::to_string(player->getId()) + ", " + std::to_string(player->getFactionStatus()) + ", "
                               + std::to_string(player->getFactionRank()) + ", " + std::to_string(player->getFactionPending()) + ", "
                               + std::to_string(player->getFactionPendingAt())
                               + ") ON DUPLICATE KEY UPDATE faction_status = VALUES(faction_status), faction_rank = VALUES(faction_rank),"
                               " pending_change = VALUES(pending_change), pending_at = VALUES(pending_at)");
}

void FactionManager::_refresh(PlayerObject* player)
{
    // The player's own flags: an overt member shows as one.
    if (player->getFactionStatus() == common::kFactionOvert && common::IsFactionMember(player->getFaction().getAnsi()))
    {
        player->togglePvPStateOn(CreaturePvPStatus_Overt);
    }
    else
    {
        player->togglePvPStateOff(CreaturePvPStatus_Overt);
    }
    gMessageLib->sendUpdatePvpStatus(player, player);

    // How the player and those around now see each other.
    ObjectSet around;
    gSpatialIndexManager->getObjectsInRange(player, &around, ObjType_Player | ObjType_NPC | ObjType_Creature, kRefreshRange, true);
    for (Object* object : around)
    {
        CreatureObject* creature = dynamic_cast<CreatureObject*>(object);
        if (!creature || creature == player)
        {
            continue;
        }
        if (PlayerObject* other = dynamic_cast<PlayerObject*>(creature))
        {
            gMessageLib->sendUpdatePvpStatus(player, other);
            gMessageLib->sendUpdatePvpStatus(other, player);
        }
        else if (common::IsFactionMember(creature->getFaction().getAnsi()))
        {
            gMessageLib->sendUpdatePvpStatus(creature, player);
        }
    }
}
