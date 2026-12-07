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

#ifndef ANH_ZONESERVER_FACTIONMANAGER_H
#define ANH_ZONESERVER_FACTIONMANAGER_H

#include <string>
#include <map>
#include <vector>

#include "Utils/typedefs.h"
#include "ZoneServer/UICallback.h"

class CreatureObject;
class Database;
class PlayerObject;

#define gFactionManager FactionManager::Instance()

// The civil war for players (docs/FACTIONS.md): joining a side at its
// recruiters, resigning, covert and overt, promotions. Status changes are
// saved at once and shown to the player and those around them; the timed
// ones (resigning, going back to covert) wait in
// character_faction_status.pending_change until due.
class FactionManager : public UICallback
{
public:
    // What a timed change does when due (character_faction_status.pending_change).
    enum PendingChange { Pending_None = 0, Pending_Covert = 1, Pending_Resign = 2, Pending_Overt = 3 };

    struct Rank
    {
        uint8       rank;
        std::string name;   // key in string/en/faction_recruiter.stf
        uint32      cost;   // standing over the faction's minimum
        uint32      cap;    // the most standing with one's side at this rank (0: standingMax)
    };

    // The settings (the zone's config; docs/FACTIONS.md).
    struct Settings
    {
        int32  joinMinimum;     // standing to join a side, and to stay
        float  resignHours;     // resigning takes
        float  covertHours;     // back to covert takes (no boxes)
        float  pointsPerLevel;  // standing a kill gives, per level of the NPC
        float  lossRatio;       // what the NPC's side takes, times the gain
        int32  standingMax;     // the cap, and its negative the floor (0: none)
        bool   statusBoxes;     // Publish 13.1+: the client's confirm boxes and timers
        uint32 overtSeconds;    // with the boxes: to Special Forces
        uint32 covertSeconds;   // with the boxes: back to Combatant
        bool   cloneOnLeave;    // cloning puts a member on leave (25 February 2005)
        float  trainingCost;    // standing a point of experience costs at training
        int32  missionPoints;   // standing a faction mission pays, per difficulty step
        float  warFadePerHour;  // the share of the war score kept each hour
        float  warPriceRise;    // requisition's rise on a planet a side is losing, at worst
    };

    static FactionManager* Instance() { return mSingleton; }
    static void Init(Database* database, const Settings& settings);

    // The faction table's id for "rebel" or "imperial", else 0.
    static uint32 factionId(const std::string& faction);
    // A player's standing with a faction (character_faction; 0 if none).
    int32 standing(PlayerObject* player, uint32 factionId);

    int32 joinMinimum() const { return mSettings.joinMinimum; }
    bool statusBoxes() const { return mSettings.statusBoxes; }
    int32 missionPoints() const { return mSettings.missionPoints; }
    uint32 resignHours() const { return hoursShown(mSettings.resignHours); }
    uint32 covertHours() const { return hoursShown(mSettings.covertHours); }

    bool canJoin(PlayerObject* player, const std::string& faction);
    // Joins as a covert member, rank 0.
    void join(PlayerObject* player, const std::string& faction);
    // Overt at once.
    void goOvert(PlayerObject* player);
    // Covert after covertHours (at once when 0).
    void requestCovert(PlayerObject* player);
    // Publish 13.1+: the client's confirm box (gcw.stf); typing YES starts
    // the change (overtSeconds, covertSeconds), anything else cancels it.
    void askOvert(PlayerObject* player);
    void askCovert(PlayerObject* player);
    // Training (the 2004 guide, p. 167): the list of the member's experience
    // types, then the standing to spend; trainingCost standing a point.
    void openTraining(PlayerObject* player);
    // Requisition (faction_perk_items, migration 105): whether a side has
    // items in a category (furniture, uniforms, weapons_armor, ...), and the
    // client's Faction Item Requisition list of them; false if none.
    bool hasPerkItems(const std::string& faction, const std::string& category) const;
    bool openRequisition(PlayerObject* player, const std::string& category);

    // The war's state on this zone's planet (gcw_score, migration 109): a
    // side's deed adds to its score; the balance runs from -1 (the Empire
    // ahead) to 1 (the Rebellion ahead).
    void addWarScore(const std::string& side, double points);
    float warBalance() const;
    // The client's newsnet feed for this planet (naboo, corellia, general)
    // and its headline key for the state (gcw.stf headline_<feed>_...).
    std::string newsFeed() const;
    std::string warHeadline() const;
    // A requisition cost on this planet for a member of a side.
    int32 perkCost(const std::string& side, int32 cost) const;
    // A player cloned: a member goes on leave (cloneOnLeave).
    void cloned(PlayerObject* player);
    void handleUIEvent(uint32 action, int32 element, BString inputStr = "", UIWindow* window = nullptr) override;
    // Resigned after resignHours (at once when 0); rescind cancels it.
    void requestResign(PlayerObject* player);
    void rescindResignation(PlayerObject* player);
    uint8 pendingChange(PlayerObject* player) const;

    // The next rank, or NULL at the top.
    const Rank* nextRank(PlayerObject* player) const;
    const Rank* rank(uint8 rank) const;
    // Whether the player's standing covers the next rank's cost over the
    // minimum.
    bool canPromote(PlayerObject* player);
    // Promotes and spends the cost (titles are bought, the 2004 guide,
    // p. 166).
    bool promote(PlayerObject* player);

    // A player did share (0-1) of the damage to a side's NPC that died:
    // standing with the other side, and lossRatio times it less with the
    // NPC's own (the swganh wiki, NPC Factions).
    void awardKill(PlayerObject* player, CreatureObject* npc, float share);
    // Adds (or with negative points takes) standing with "rebel" or
    // "imperial", within the cap and floor, with the client's messages;
    // returns the points actually added (the kills, the frog).
    int32 adjustStanding(PlayerObject* player, const std::string& faction, int32 points);

    // Applies timed changes that are due, for the players in the zone
    // (from the world's 1 s update; every second).
    void process();
    // Applies a player's due change (also on login).
    void applyDue(PlayerObject* player);

private:
    FactionManager(Database* database, const Settings& settings);
    // Adds points (negative takes), kept within the cap and floor; returns
    // the points actually added.
    int32 _addStanding(PlayerObject* player, uint32 factionId, int32 points);

    static uint32 hoursShown(float hours) { return hours > 0.0f ? static_cast<uint32>(hours + 0.999f) : 0; }

    void _setStatus(PlayerObject* player, uint8 status, const char* message);
    void _resign(PlayerObject* player);
    // The most standing a player can have with a faction: their rank's cap
    // with their own side, else standingMax (0: no limit).
    int32 _cap(PlayerObject* player, uint32 factionId) const;
    void _setPending(PlayerObject* player, uint8 change, float hours);
    void _setPendingSeconds(PlayerObject* player, uint8 change, uint32 seconds);
    void _save(PlayerObject* player);
    // Tells the player and everyone around how they now stand.
    void _refresh(PlayerObject* player);

    static FactionManager* mSingleton;

    Database*           mDatabase;
    Settings            mSettings;
    std::vector<Rank>   mRanks;
    // Training: the experience types offered, then the one picked, by player.
    std::map<uint64, std::vector<uint32>> mTrainingChoices;
    std::map<uint64, uint32>             mTrainingType;
    struct PerkItem
    {
        std::string faction, category, name, stfFile, stfName;
        uint32      type, family;
        int32       cost;
    };
    std::vector<PerkItem>                   mPerkItems;
    double                                  mWarImperial = 0;
    double                                  mWarRebel = 0;
    bool                                    mWarDirty = false;
    uint64                                  mLastWarSave = 0;
    uint64                                  mLastWarFade = 0;
    void _processWar(uint64 now);
    std::map<uint64, std::vector<size_t>>   mRequisitionChoices;
    void _handleRequisition(PlayerObject* player, uint32 action, int32 element);
    void _handleTraining(PlayerObject* player, uint32 action, int32 element, BString inputStr, uint32 windowType);
    uint64              mLastProcess;
};

#endif
