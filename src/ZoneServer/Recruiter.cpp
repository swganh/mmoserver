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

#include "Recruiter.h"

#include <string>

#include "ActiveConversation.h"
#include "Conversation.h"
#include "FactionManager.h"
#include "NPC_Enums.h"
#include "PlayerObject.h"

#include "Common/FactionRules.h"

// The pages of the recruiter's conversation (migration 101), each a key in
// string/en/faction_recruiter.stf.
namespace {
enum RecruiterPage
{
    Page_Greeting = 1,               // greeting: a neutral may join
    Page_JoinConfirm = 2,            // join_faction_confirm
    Page_JoinNo = 3,                 // join_faction_player_no
    Page_Welcome = 4,                // welcome_to_faction (%TO the side)
    Page_JoinDenied = 5,             // join_faction_denied (%TO, %DI standing)
    Page_Options = 6,                // show_options: the member's menu
    Page_GoDeclaredConfirm = 7,      // go_declared_confirm
    Page_GoCovertConfirm = 8,        // go_covert_confirm
    Page_GoDeclaredYes = 9,          // go_declared_yes
    Page_GoCovertYes = 10,           // go_covert_yes (%DI hours)
    Page_PromotionConfirm = 11,      // promotion_confirm (%TO rank, %DI cost)
    Page_PromotionShort = 12,        // not_enough_for_promotion (%TO, %DI)
    Page_PromotionDone = 13,         // response_promotion_complete (%TO)
    Page_ResignConfirm = 14,         // resign_faction_confirm (%DI hours)
    Page_ResignNo = 15,              // resign_faction_no
    Page_ResignYes = 16,             // resign_faction_yes (%TO, %DI hours)
    Page_Rescinded = 17,             // resignation_recinded
    Page_MaxRank = 18,               // promotion_max_rank
    Page_Hate = 19,                  // greeting_hate: the other side
    Page_MemberGreeting = 20,        // greeting_member (%TO the rank)
    Page_ResignOnLeave = 21,         // resign_on_leave
    Page_Training = 22,              // skill_training_select (the list opens)
    Page_NotMember = 23,             // not_member: only for covert and overt
    Page_Categories = 24,            // show_item_categories
    Page_ShowItems = 25,             // show_items (the list opens)
    Page_NoItems = 26                // no_items_available
};

// The options' events (conversation_event_types, migration 101).
enum RecruiterEvent
{
    Event_JoinAsk = 10,
    Event_Join = 11,
    Event_GoOvert = 12,
    Event_GoCovert = 13,
    Event_PromotionAsk = 14,
    Event_Promote = 15,
    Event_ResignAsk = 16,
    Event_Resign = 17,
    Event_Rescind = 18,
    Event_Training = 19,
    Event_Requisition = 20,          // the categories
    Event_RequisitionList = 21       // a category's list (by its key)
};

const wchar_t* sideName(const std::string& faction)
{
    return faction == "imperial" ? L"Imperial" : faction == "rebel" ? L"Rebel" : L"";
}
}

Recruiter::Recruiter() : QuestGiver()
{
    mNpcFamily = NpcFamily_Recruiter;
}

Recruiter::~Recruiter()
{
}

bool Recruiter::preProcessfilterConversation(ActiveConversation* av, Conversation* conversation, PlayerObject* player)
{
    gFactionManager->applyDue(player);
    const std::string side = getFaction().getAnsi();
    const std::string theirs = player->getFaction().getAnsi();
    if (!common::IsFactionMember(theirs))
    {
        av->setCurrentPage(Page_Greeting);
    }
    else if (theirs == side)
    {
        if (const FactionManager::Rank* rank = gFactionManager->rank(player->getFactionRank()))
        {
            av->setTO("faction_recruiter", rank->name.c_str());
        }
        av->setCurrentPage(Page_MemberGreeting);
    }
    else
    {
        av->setCurrentPage(Page_Hate);
    }
    return true;
}

void Recruiter::filterConversationOptions(ConversationPage* page, std::vector<ConversationOption*>* filteredOptions, PlayerObject* player)
{
    const uint8 status = player->getFactionStatus();
    const uint8 pending = gFactionManager->pendingChange(player);
    for (ConversationOption* option : page->mOptions)
    {
        const std::string key = option->mStfVariable.getAnsi();
        if ((key == "option_go_declared" && (status != common::kFactionCovert || pending == FactionManager::Pending_Overt))
                // Back to covert (a combatant) from overt, or from on leave
                // ("Go talk to a faction recruiter", gcw.stf).
                || (key == "option_go_covert" && (status == common::kFactionCovert || pending == FactionManager::Pending_Covert))
                // Military titles are for Special Forces (the 2004 guide, p. 166).
                || (key == "option_promotion" && status != common::kFactionOvert)
                || (key == "option_resign_from_faction" && pending == FactionManager::Pending_Resign)
                // A requisition category with nothing for this side.
                || (key.compare(0, 16, "option_purchase_") == 0 && key != "option_purchase_items"
                    && !gFactionManager->hasPerkItems(player->getFaction().getAnsi(), key.substr(16)))
                || (key == "option_recind_resignation" && pending != FactionManager::Pending_Resign))
        {
            continue;
        }
        filteredOptions->push_back(option);
    }
}

uint32 Recruiter::handleConversationEvent(ActiveConversation* av, ConversationPage* page, ConversationOption* option, PlayerObject* player)
{
    const std::string side = getFaction().getAnsi();
    switch (option->mEvent)
    {
    case Event_JoinAsk:
        if (!gFactionManager->canJoin(player, side))
        {
            av->setTOCustom(sideName(side));
            av->setDI(gFactionManager->joinMinimum());
            return Page_JoinDenied;
        }
        return Page_JoinConfirm;

    case Event_Join:
        if (!gFactionManager->canJoin(player, side))
        {
            av->setTOCustom(sideName(side));
            av->setDI(gFactionManager->joinMinimum());
            return Page_JoinDenied;
        }
        gFactionManager->join(player, side);
        av->setTOCustom(sideName(side));
        return Page_Welcome;

    case Event_GoOvert:
        // Publish 13.1+: the client's confirm box and its 5 minutes.
        if (gFactionManager->statusBoxes())
        {
            gFactionManager->askOvert(player);
            return 0;
        }
        gFactionManager->goOvert(player);
        return Page_GoDeclaredYes;

    case Event_GoCovert:
        if (gFactionManager->statusBoxes())
        {
            gFactionManager->askCovert(player);
            return 0;
        }
        gFactionManager->requestCovert(player);
        av->setDI(gFactionManager->covertHours());
        return Page_GoCovertYes;

    case Event_PromotionAsk:
    {
        const FactionManager::Rank* next = gFactionManager->nextRank(player);
        if (!next)
        {
            return Page_MaxRank;
        }
        av->setTO("faction_recruiter", next->name.c_str());
        av->setDI(next->cost);
        return gFactionManager->canPromote(player) ? Page_PromotionConfirm : Page_PromotionShort;
    }

    case Event_Promote:
    {
        const FactionManager::Rank* next = gFactionManager->nextRank(player);
        if (!next)
        {
            return Page_MaxRank;
        }
        std::string name = next->name;
        if (!gFactionManager->promote(player))
        {
            av->setTO("faction_recruiter", name.c_str());
            av->setDI(next->cost);
            return Page_PromotionShort;
        }
        av->setTO("faction_recruiter", name.c_str());
        return Page_PromotionDone;
    }

    case Event_ResignAsk:
        if (player->getFactionStatus() == common::kFactionOnLeave)
        {
            return Page_ResignOnLeave;
        }
        av->setDI(gFactionManager->resignHours());
        return Page_ResignConfirm;

    case Event_Resign:
        av->setTOCustom(sideName(side));
        av->setDI(gFactionManager->resignHours());
        gFactionManager->requestResign(player);
        // Resigned at once (no hours): nothing more to talk about.
        return common::IsFactionMember(player->getFaction().getAnsi()) ? static_cast<uint32>(Page_ResignYes) : 0;

    case Event_Requisition:
        return player->getFactionStatus() == common::kFactionOnLeave ? Page_NotMember : Page_Categories;

    case Event_RequisitionList:
    {
        const std::string key = option->mStfVariable.getAnsi();
        const std::string category = key.substr(std::string("option_purchase_").size());
        return gFactionManager->openRequisition(player, category) ? Page_ShowItems : Page_NoItems;
    }

    case Event_Training:
        if (player->getFactionStatus() == common::kFactionOnLeave)
        {
            return Page_NotMember;
        }
        gFactionManager->openTraining(player);
        return Page_Training;

    case Event_Rescind:
        gFactionManager->rescindResignation(player);
        return Page_Rescinded;

    default:
        return option->mPageLinkId;
    }
}

void Recruiter::postProcessfilterConversation(ActiveConversation* av, ConversationPage* page, PlayerObject* player)
{
}
