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

#include "ZoneServer/AttackableCreature.h"
#include "ZoneServer/Faction.h"
#include "Common/LineOfSight.h"
#include "ZoneServer/BuildingCollision.h"
#include "Common/CellRoute.h"
#include <algorithm>
#include <map>
#include <sstream>

#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "NetworkManager/Message.h"
#include "NetworkManager/MessageFactory.h"
#include "ZoneServer/ZoneOpcodes.h"

#include "Utils/rand.h"

#include "MessageLib/MessageLib.h"

#include "ZoneServer/CellObject.h"
#include "ZoneServer/ContainerManager.h"
#include "ZoneServer/Heightmap.h"
#include "ZoneServer/Inventory.h"
#include "ZoneServer/LairObject.h"
#include "ZoneServer/NpcManager.h"
#include "ZoneServer/PlayerObject.h"
#include "ZoneServer/NonPersistentNpcFactory.h"
#include "ZoneServer/ResourceContainer.h"
#include "ZoneServer/ScoutManager.h"
#include "ZoneServer/SpatialIndexManager.h"
#include "ZoneServer/Tutorial.h"
#include "ZoneServer/Weapon.h"
#include "ZoneServer/WorldConfig.h"
#include "ZoneServer/WorldManager.h"

// TODO: Implement by functionality.
static const int64 readyDefaultPeriodTime = 1000;
static const int64 activeDefaultPeriodTime = 500;

// For test.
static int64 gCreatureSpawnCounter = 0;
static int64 gCreatureDeathCounter = 0;


//=============================================================================

AttackableCreature::AttackableCreature(uint64 templateId)
    : NPCObject()
    , mLairId(0)
    , mCombatState(State_Unspawned)
    , mPrimaryWeapon(NULL)
    , mSecondaryWeapon(NULL)
    , mReadyDelay(0)
    , mCombatTimer(0)
    , mRoamingSteps(-1)
    , mAssistanceNeededWithId(0)
    , mAssistedTargetId(0)
    , mLairNeedAssistanceWithId(0)
    , mAttackTauntSent(false)
    , mAttackedTauntSent(false)
    , mHoming(false)
    , mIsAssistingLair(false)
    , mWarningTauntSent(false)
{
    mNpcFamily	= NpcFamily_AttackableCreatures;
    // mNpcTemplateId = templateId;
    this->setTemplateId(templateId);

    mRadialMenu = RadialMenuPtr(new RadialMenu());
    mRadialMenu->addItem(1,0,radId_combatAttack,radAction_Default);
    mRadialMenu->addItem(2,0,radId_examine,radAction_Default);
}

//=============================================================================

AttackableCreature::~AttackableCreature()
{
    mRadialMenu.reset();
}

//=============================================================================


void AttackableCreature::prepareCustomRadialMenu(CreatureObject* creatureObject, uint8 itemCount)
{
    mRadialMenu.reset();
    mRadialMenu = RadialMenuPtr(new RadialMenu());

    if (this->isDead())
    {
        if (!creatureObject->isDead() && !creatureObject->isIncapacitated())
        {
            // mRadialMenu = RadialMenuPtr(new RadialMenu());
            mRadialMenu->addItem(1,0,radId_lootAll,radAction_ObjCallback, "@ui_radial:loot_all");
            mRadialMenu->addItem(2,1,radId_loot,radAction_ObjCallback, "@ui_radial:loot");

            //Harvesting of Corpse :D
            // Only a body with something to harvest (an animal's meat, hide or
            // bone; not a trooper), and only once.
            const bool harvestable = (this->hasAttribute("res_meat") || this->hasAttribute("res_hide") || this->hasAttribute("res_bone"))
                && !this->isHarvested();
            if(harvestable && creatureObject->checkSkill(31) && this->allowedToLoot(creatureObject->getId(), creatureObject->getGroupId()))
            {
                mRadialMenu->addItem(4,0,radId_serverHarvestCorpse, radAction_ObjCallback, "@sui:harvest_corpse");

                if(this->hasAttribute("res_meat"))
                    mRadialMenu->addItem(5,4,radId_diceRoll, radAction_ObjCallback, "@sui:harvest_meat");

                if(this->hasAttribute("res_hide"))
                    mRadialMenu->addItem(6,4,radId_diceTwoFace, radAction_ObjCallback, "@sui:harvest_hide");

                if(this->hasAttribute("res_bone"))
                    mRadialMenu->addItem(7,4,radId_diceThreeFace, radAction_ObjCallback, "@sui:harvest_bone");
            }
        }
    }
    else
    {
        //if(creatureObject->checkSkill(31) /*&& this->hasAttribute("res_milk")*/ && !creatureObject->states.checkState(CreatureState_Combat))
        //mRadialMenu->addItem(5,0,radId_serverMenu5, radAction_ObjCallback, "Collect Milk");
    }
}

//=============================================================================

void AttackableCreature::handleObjectMenuSelect(uint8 messageType,Object* srcObject)
{
    if (PlayerObject* playerObject = dynamic_cast<PlayerObject*>(srcObject))
    {
        switch(messageType)
        {
        case radId_lootAll:
        {
            // First, we have to have a connected player..
            // if (playerObject->isConnected() && !playerObject->isDead() && !playerObject->isIncapacitated() && this->isDead())
            {
                playerObject->getController()->lootAll(this->getId(),playerObject);
            }
        }
        break;

        case radId_loot:
        {
            // First, we have to have a connected player..
            if (playerObject->isConnected() && !playerObject->isDead() && !playerObject->isIncapacitated() && this->isDead())
            {
                if (this->allowedToLoot(playerObject->getId(), playerObject->getGroupId()))
                {
                    Inventory* inventory = dynamic_cast<Inventory*>(this->getEquipManager()->getEquippedObject(CreatureEquipSlot_Inventory));
                    if (inventory)
                    {
                        // Open the Inventory.
                        ObjectIDList*			objList				= inventory->getObjects();
                        ObjectIDList::iterator	containerObjectIt	= objList->begin();

                        while (containerObjectIt != objList->end())
                        {
                            Object* object = gWorldManager->getObjectById((*containerObjectIt));

                            if (TangibleObject* tangibleObject = dynamic_cast<TangibleObject*>(object))
                            {
                                // reminder: objects are owned by the global map, containers only keeps references
                                // send the creates, if we are not owned by any player OR by exactly this player.
                                if (playerObject)
                                {
                                    //TODO SCH what does this mean ?? why should we know these items already ???
                                    if (!object->getPrivateOwner() || (object->isOwnedBy(playerObject)))
                                    {
                                        gMessageLib->sendCreateTano(tangibleObject,playerObject);
                                    }
                                }
                            }
                            ++containerObjectIt;
                        }
                        gMessageLib->sendOpenedContainer(this->getId()+1, playerObject);
                        // gMessageLib->sendOpenedContainer(this->getId(), playerObject);

                        int32 lootedCredits = inventory->getCredits();
                        inventory->setCredits(0);
                        if (lootedCredits > 0)
                        {
                            if (playerObject->getGroupId() != 0)
                            {
                                // We are grouped. Split the credits with the group members in range.
                                PlayerList inRangeMembers = playerObject->getInRangeGroupMembers(false);

                                // Number of additional members.
                                int32 noOfMembers = inRangeMembers.size();
                                int32 splittedCredits = lootedCredits/(noOfMembers + 1);

                                int8 str[64];
                                sprintf(str,"%u", lootedCredits);
                                BString lootCreditsString(str);
                                lootCreditsString.convert(BSTRType_Unicode16);

                                if (splittedCredits == 0)
                                {
                                    // To little to split.
                                    // "GROUP] You split %TU credits and receive %TT credits as your share."
                                    gMessageLib->SendSystemMessage(::common::OutOfBand("group", "prose_split_coins_self", lootCreditsString.getUnicode16(), lootCreditsString.getUnicode16(), L""), playerObject);
                                    // "There are insufficient group funds to split"
                                    gMessageLib->SendSystemMessage(::common::OutOfBand("error_message", "nsf_to_split"), playerObject);
                                }
                                else
                                {
                                    int32 totalProse = lootedCredits;
                                    PlayerList::iterator it	= inRangeMembers.begin();
                                    while (it != inRangeMembers.end())
                                    {
                                        // "[GROUP] You receive %DI credits as your share."
                                        gMessageLib->SendSystemMessage(::common::OutOfBand("group", "prose_split", 0, 0, 0, splittedCredits, 0.0f), *it);

                                        // Now we need to add the credits to player inventory.
                                        Inventory* playerInventory = dynamic_cast<Inventory*>((*it)->getEquipManager()->getEquippedObject(CreatureEquipSlot_Inventory));
                                        if (playerInventory)
                                        {
                                            playerInventory->updateCredits(splittedCredits);
                                        }
                                        totalProse -= splittedCredits;
                                        ++it;
                                    }

                                    int8 str[64];
                                    sprintf(str,"%u", totalProse);
                                    BString splitedLootCreditsString(str);
                                    splitedLootCreditsString.convert(BSTRType_Unicode16);

                                    // "GROUP] You split %TU credits and receive %TT credits as your share."
                                    gMessageLib->SendSystemMessage(::common::OutOfBand("group", "prose_split_coins_self", splitedLootCreditsString.getUnicode16(), lootCreditsString.getUnicode16(), L""), playerObject);

                                    // Now we need to add the credits to our own inventory.
                                    Inventory* playerInventory = dynamic_cast<Inventory*>(playerObject->getEquipManager()->getEquippedObject(CreatureEquipSlot_Inventory));
                                    if (playerInventory)
                                    {
                                        playerInventory->updateCredits(totalProse);
                                    }
                                }
                            }
                            else
                            {
                                // We looted some credits, always a start.
                                // int8 str[128];
                                // sprintf(str,"%u credits", lootedCredits);
                                // BString lootCreditsString(str);
                                // lootCreditsString.convert(BSTRType_Unicode16);
                                gMessageLib->SendSystemMessage(::common::OutOfBand("base_player", "prose_coin_loot", "", "", getSpeciesGroup().getAnsi(), getSpeciesString().getAnsi(), "", "", lootedCredits, 0.0f), playerObject);

                                // Now we need to add the credits to our own inventory.
                                Inventory* playerInventory = dynamic_cast<Inventory*>(playerObject->getEquipManager()->getEquippedObject(CreatureEquipSlot_Inventory));
                                if (playerInventory)
                                {
                                    playerInventory->updateCredits(lootedCredits);
                                }
                            }
                        }

                        // @error_message:corpse_empty "You find nothing else of value on the selected corpse."
                        if (objList->size() == 0)
                        {
                            if (lootedCredits == 0)
                            {
                                // There was no credits and no items in the inventory.
                                gMessageLib->SendSystemMessage(::common::OutOfBand("error_message", "corpse_empty"), playerObject);
                            }

                            // Put this creaure in the pool of delayed destruction and remove the corpse from scene.
                            gWorldManager->addCreatureObjectForTimedDeletion(this->getId(), LootedCorpseTimeout);
                        }
                    }
                }
                else
                {
                    // Player do not have permission to loot this corpse.
                    gMessageLib->SendSystemMessage(common::OutOfBand("error_message", "no_corpse_permission"), playerObject);
                }
            }
        }
        break;

        case radId_serverHarvestCorpse: //NORMAL HARVEST CORPSE!
            gScoutManager->handleHarvestCorpse(playerObject, this, HARVEST_ANY);
            break;
        case radId_diceRoll: //HARVESTING OF MEAT!
            gScoutManager->handleHarvestCorpse(playerObject, this, HARVEST_MEAT);
            break;
        case radId_diceTwoFace: //HARVESTING OF HIDE!
            gScoutManager->handleHarvestCorpse(playerObject, this, HARVEST_HIDE);
            break;
        case radId_diceThreeFace: //HARVESTING OF BONE!
            gScoutManager->handleHarvestCorpse(playerObject, this, HARVEST_BONE);
            break;
        case radId_serverMenu5: //MILKING!
            gMessageLib->SendSystemMessage(L"YOU TRIED TO MILK ME! WHY I OUTTA!", playerObject);
            break;

        default:
        {
        }
        break;

        }
    }
}

//=============================================================================
//
//	Routines related to NPC AI
//
//=============================================================================


//register target

void AttackableCreature::addKnownObject(Object* object)
{}


//=============================================================================
//
//	Set new active target, if any in range.
//  Object already in defender list is not set. hmmm
//
//	Taunt message or flytext "!" when attempting an attack, will only be shown once.
//  Peace will enable taunt/flytext again.
//
//
//	Return true if target set.
//

bool AttackableCreature::setTargetInAttackRange() {
    return true;
}

//=============================================================================
//
//	Show warning message when target gets near this npc.
//	For now a spatial chat used in the tutorial, but it can easily be customised to other visuals,
//	like the red "?" you see when you approach a creature.

bool AttackableCreature::showWarningInRange() {
    return false;
}



//=============================================================================
//
//	Target defender if within max weapon range.
//	Return true if target set.
//

bool AttackableCreature::setTargetDefenderWithinWeaponRange(void)
{
    bool foundTarget = false;

    ObjectIDList::iterator defenderIt = this->getDefenders()->begin();
    while (defenderIt != this->getDefenders()->end())
    {
        if (CreatureObject* defenderCreature = dynamic_cast<CreatureObject*>(gWorldManager->getObjectById((*defenderIt))))
        {
            if (!defenderCreature->isIncapacitated() && !defenderCreature->isDead())
            {
                if (gWorldManager->objectsInRange(this->getId(), *defenderIt, this->getWeaponMaxRange()))
                {
                    // Do only attack objects that have build up enough aggro.
                    if (this->attackerHaveAggro(defenderCreature->getId()))
                    {
                        if (this->getTargetId() != *defenderIt)
                        {
                            this->setTarget(*defenderIt);
                            // TEST ERU gMessageLib->sendTargetUpdateDeltasCreo6(this);
                        }
                        foundTarget = true;
                        break;
                    }
                }
            }
        }
        ++defenderIt;
    }

    if (foundTarget && !this->isAttackedTauntSent())
    {
        this->setAttackedTauntSent();

        if (getAttackedMessage().getLength())
        {
            // for now, let's just taunt him.
            BString msg(getAttackedMessage());
            msg.convert(BSTRType_Unicode16);

            gMessageLib->SendSpatialChat(this, msg.getUnicode16());
        }
    }
    return foundTarget;
}


//=============================================================================
//
//	Target defender if within max range.
//  Range is defined as what we can fight in worst case. (stalkerDistanceMax + weaponMaxRange)
//	Return true if target set.
//

bool AttackableCreature::setTargetDefenderWithinMaxRange(void)
{
    bool foundTarget = false;

    ObjectIDList::iterator defenderIt = this->getDefenders()->begin();
    while (defenderIt != this->getDefenders()->end())
    {
        if (CreatureObject* defenderCreature = dynamic_cast<CreatureObject*>(gWorldManager->getObjectById((*defenderIt))))
        {
            if (!defenderCreature->isIncapacitated() && !defenderCreature->isDead())
            {
                if (gWorldManager->objectsInRange(this->getHomePosition(), this->getCellIdForSpawn(), *defenderIt,
                                                  this->getStalkerDistanceMax() + this->getWeaponMaxRange()))
                {
                    // Do only attack objects that have build up enough aggro.
                    if (this->attackerHaveAggro(defenderCreature->getId()))
                    {
                        if (this->getTargetId() != (*defenderIt))
                        {
                            this->setTarget(*defenderIt);
                            // TEST ERU gMessageLib->sendTargetUpdateDeltasCreo6(this);
                        }
                        foundTarget = true;
                        break;
                    }
                }
            }
        }
        ++defenderIt;
    }
    return foundTarget;
}

//=============================================================================
//
//	Return true if object is within our max range.
//

bool AttackableCreature::isTargetWithinMaxRange(uint64 targetId)
{
    bool foundTarget = false;

    if (CreatureObject* creature = dynamic_cast<CreatureObject*>(gWorldManager->getObjectById(targetId)))
    {
        if (!creature->isIncapacitated() && !creature->isDead())
        {
            if (gWorldManager->objectsInRange(this->getHomePosition(), this->getCellIdForSpawn(), targetId,
                                              this->getStalkerDistanceMax() + this->getWeaponMaxRange()))
            {
                foundTarget = true;
            }
        }
    }
    return foundTarget;
}

bool AttackableCreature::isTargetValid() {
    return true;
}


//=============================================================================
//
//	Get defender out of range.
//	Return untargeted defender Id, or 0.
//

uint64 AttackableCreature::getDefenderOutOfAggroRange(void)
{
    uint64 targetOutOfRange = 0;

    ObjectIDList::iterator defenderIt = this->getDefenders()->begin();
    while (defenderIt != this->getDefenders()->end())
    {
        if (CreatureObject* defenderCreature = dynamic_cast<CreatureObject*>(gWorldManager->getObjectById((*defenderIt))))
        {
            // if (!defenderCreature->isIncapacitated() && !defenderCreature->isDead())
            //if (!defenderCreature->isDead())
            //{
            if (defenderCreature->isIncapacitated() || defenderCreature->isDead() ||
                    (!gWorldManager->objectsInRange(this->getId(), defenderCreature->getId(), this->getMaxAggroRange())))
            {
                targetOutOfRange = defenderCreature->getId();
                break;
            }
            // }
        }
        ++defenderIt;
    }
    return targetOutOfRange;
}


bool AttackableCreature::isTargetWithinWeaponRange(void) const
{
    bool inRange = false;
    if (CreatureObject* targetCreature = dynamic_cast<CreatureObject*>(this->getTarget()))
    {
        inRange = gWorldManager->objectsInRange(this->getId(), targetCreature->getId(), this->getWeaponMaxRange())
                  && _canSee(targetCreature);
    }
    /*
    if (inRange)
    {
    }
    else
    {
    }
    */
    return inRange;
}


void AttackableCreature::equipPrimaryWeapon(void)
{
    if (mPrimaryWeapon)
    {
        this->mEquipManager.removeEquippedObject(CreatureEquipSlot_Hold_Left);

        // if (!this->getEquipManager()->addEquippedObject(mPrimaryWeapon))
        if (this->mEquipManager.addEquippedObject(CreatureEquipSlot_Hold_Left, mPrimaryWeapon))
        {
            mPrimaryWeapon->setParentId(this->getId());
            gMessageLib->sendEquippedListUpdate_InRange(this);
            gMessageLib->sendWeaponIdUpdate(this);

            /*
            	gMessageLib->sendEquippedListUpdate_InRange(this);

            	PlayerObjectSet* inRangePlayers = this->getKnownPlayers();
            	PlayerObjectSet::iterator it = inRangePlayers->begin();

            	while(it != inRangePlayers->end())
            	{
            		PlayerObject* targetObject = (*it);
            		gMessageLib->sendBaselinesCREO_6(this,targetObject);
            		// gMessageLib->sendCreateTangible(mPrimaryWeapon,targetObject);
            		++it;
            	}

            	// weapon update
            	gMessageLib->sendWeaponIdUpdate(this);
            	gMessageLib->sendEquippedListUpdate_InRange(this);
            	*/
        }
        else
        {
            //gLogger->log(LogManager::DEBUG,"AttackableCreature::equipPrimaryWeapon() Can't equip primary weapon");
        }
    }
}


void AttackableCreature::equipSecondaryWeapon(void)
{
    if (mSecondaryWeapon)
    {
        if (this->mEquipManager.addEquippedObject(CreatureEquipSlot_Hold_Left, mSecondaryWeapon))
        {
            gMessageLib->sendEquippedListUpdate_InRange(this);
            gMessageLib->sendWeaponIdUpdate(this);
        }
        else
        {
            //gLogger->log(LogManager::DEBUG,"AttackableCreature::equipWeapon() Can't equip secondary weapon\n");
        }
    }
}

void AttackableCreature::unequipWeapon(void)
{
    Weapon* weapon = dynamic_cast<Weapon*>(this->getEquipManager()->getEquippedObject(CreatureEquipSlot_Hold_Left));
    if (weapon)
    {
        this->mEquipManager.removeEquippedObject(CreatureEquipSlot_Hold_Left);

        gMessageLib->sendContainmentMessage_InRange(weapon->getId(), this->getId(), 0xffffffff, this);
        gMessageLib->sendDestroyObject(weapon->getId(), this);
        gMessageLib->sendEquippedListUpdate_InRange(this);

        // The weapon is now owned by the npc inventory. But we have not put it there, yet.
        // In fact, we keep these npc-weapons outside inventory, until we need to loot the them,
        // they are setup as "default weopons" during npc creation.
        /*
        Inventory* inventory = dynamic_cast<Inventory*>(this->getEquipManager()->getEquippedObject(CreatureEquipSlot_Inventory));
        if (inventory)
        {
        	inventory->addObject(weapon);
        	weapon->setParentId(inventory->getId());
        }
        */
    }

    // if weapon slot is empty, equip the unarmed default weapon
    if (!this->mEquipManager.getEquippedObject(CreatureEquipSlot_Hold_Left))
    {
        this->mEquipManager.equipDefaultWeapon();
        gMessageLib->sendEquippedListUpdate_InRange(this);
        gMessageLib->sendWeaponIdUpdate(this);

        // TEST
        // gMessageLib->sendCreateCreature(this,defenderPlayer);
    }
}


void AttackableCreature::handleEvents()
{
    // Creatures are created unspawned and queued as dormant (respawn), and
    // nothing else puts them in the world: spawn on the first handling.
    if (mCombatState == State_Unspawned && !isSpawned() && !isDead())
    {
        spawn();
        mCombatState = State_Idle;
    }
    _think();
}

//=============================================================================
//
//	Creature AI: the decisions. The states' movement is in handleState.
//

namespace {
// Players this close wake a creature up (it roams, and an aggressive one
// watches for players in its attack range): the players' viewing range
// (Zone_Player_ViewingRange, 128 m), so a creature a player can see moves.
// At 64 m, those seen further off stood still.
float noticeRange()
{
    return static_cast<float>(gWorldConfig->getPlayerViewingRange());
}
// How far from home a creature follows a target when it has no stalking
// distance of its own, in metres.
const float kDefaultLeash = 64.0f;
// Running after a target and walking home, in metres a second.
const float kChaseSpeed = 6.0f;
const float kHomeSpeed = 4.0f;
// Pack creatures within this many metres join a fight (the lair code's
// assistance range).
const float kPackRange = 45.0f;
}

void AttackableCreature::_think(void)
{
    // The tutorial's bandit is scripted.
    if (gWorldConfig->isTutorial())
    {
        return;
    }
    if (mCombatState == State_Unspawned || mCombatState == State_Halted || !isSpawned())
    {
        return;
    }
    if (isDead())
    {
        // Killed outside State_Combat (one hit from idle): stop roaming.
        if (mCombatState != State_Dead)
        {
            mCombatState = State_Dead;
            setRoamingSteps(0);
        }
        return;
    }
    if (mCombatState == State_Dead || isIncapacitated())
    {
        return;
    }

    if (mCombatState == State_Combat)
    {
        CreatureObject* target = dynamic_cast<CreatureObject*>(getTarget());
        if (target && !target->isDead() && !target->isIncapacitated()
                && checkDefenderList(target->getId()) && _withinLeash(target))
        {
            // Out of reach with nowhere further to go (a rancor at its leash,
            // shot at from 60 m): turn on the nearest enemy it can reach.
            if (!_inReach(target) && glm::distance(mPosition, getHomePosition()) >= _leash() - 2.0f)
            {
                if (CreatureObject* closer = _nearestReachable())
                {
                    setTarget(closer->getId());
                }
            }
            return;
        }
        // A killer deathblows the player it incapacitated; others leave
        // them be (p. 73).
        if (mIsKiller && target && target->isIncapacitated() && !target->isDead()
                && dynamic_cast<PlayerObject*>(target) && _withinLeash(target))
        {
            LOG(INFO) << "Creature " << getId() << " deathblows " << target->getId();
            // Incapacitation locks the posture; death has to replace it.
            target->states.unblock();
            target->die(getId());
        }
        if (target)
        {
            makePeaceWithDefender(target->getId());
        }
        if (uint64 next = _liveDefender())
        {
            setTarget(next);
            return;
        }
        _endFight();
        return;
    }

    // Attacked: fight back.
    if (uint64 attacker = _liveDefender())
    {
        _startFight(attacker);
        return;
    }

    // Aggressive: attack a player who comes too close (not on the way home).
    if (mIsAgressive && mCombatState != State_CombatReady)
    {
        if (PlayerObject* player = _nearestPlayer(getAttackRange()))
        {
            _startFight(player->getId());
            return;
        }
    }

    // The civil war: a side's NPCs attack the other side's members, covert
    // or overt, who come as close (docs/FACTIONS.md).
    if (mCombatState != State_CombatReady && common::IsFactionMember(getFaction().getAnsi()))
    {
        if (PlayerObject* enemy = _nearestPlayer(getAttackRange(), false, true))
        {
            _startFight(enemy->getId());
            return;
        }
    }

    bool playersNear = _nearestPlayer(noticeRange(), true) != NULL;

    // A battle: attack the nearest enemy (lair_enemies) in sight, while
    // players are near to see it (those NPCs ignore count: they watch).
    // With none, the battlefield rests as other creatures do.
    if (playersNear && !mEnemySocialGroups.empty() && mCombatState != State_CombatReady)
    {
        if (AttackableCreature* enemy = _nearestEnemy(noticeRange()))
        {
            _startFight(enemy->getId());
            return;
        }
    }
    if (mCombatState == State_Idle && playersNear)
    {
        mCombatState = State_Alerted;
        setAiState(NpcIsReady);
        // First wander within a few seconds of waking (then every 30-45 s),
        // so a player who arrives sees the creatures move.
        if (isRoaming() && getRoamingSteps() <= 0)
        {
            SetReadyDelay(1 + gRandom->getRand() % 8);
        }
    }
    else if (mCombatState == State_Alerted && !playersNear && getRoamingSteps() == 0)
    {
        mCombatState = State_Idle;
        setAiState(NpcIsDormant);
    }
    else if (mCombatState == State_CombatReady && !isHoming())
    {
        // Home again.
        mCombatState = playersNear ? State_Alerted : State_Idle;
        setAiState(playersNear ? NpcIsReady : NpcIsDormant);
    }
}

PlayerObject* AttackableCreature::_nearestPlayer(float range, bool includeIgnored, bool factionEnemiesOnly)
{
    ObjectSet inRange;
    gSpatialIndexManager->getObjectsInRange(this, &inRange, ObjType_Player, range, true);

    PlayerObject* nearest = NULL;
    float nearestDistance = range;
    for (ObjectSet::iterator it = inRange.begin(); it != inRange.end(); ++it)
    {
        PlayerObject* player = dynamic_cast<PlayerObject*>(*it);
        if (!player || !player->isConnected() || player->isDead() || player->isIncapacitated()
                || ((player->isIgnoredByNpcs() || player->isGod()) && !includeIgnored) || !_sameBuilding(player)
                || (factionEnemiesOnly && !areFactionEnemies(this, player)))
        {
            continue;
        }
        // World positions: a creature or player may be in a cell.
        float distance = glm::distance(getWorldPosition(), player->getWorldPosition());
        if (distance <= nearestDistance)
        {
            nearest = player;
            nearestDistance = distance;
        }
    }
    return nearest;
}

AttackableCreature* AttackableCreature::_nearestEnemy(float range)
{
    ObjectSet inRange;
    gSpatialIndexManager->getObjectsInRange(this, &inRange, ObjType_Creature | ObjType_NPC, range, true);

    AttackableCreature* nearest = NULL;
    float nearestDistance = range;
    for (Object* object : inRange)
    {
        AttackableCreature* other = dynamic_cast<AttackableCreature*>(object);
        if (!other || other == this || !other->isSpawned() || other->isDead() || other->isIncapacitated()
                || !_sameBuilding(other)
                || std::find(mEnemySocialGroups.begin(), mEnemySocialGroups.end(), other->getSocialGroup()) == mEnemySocialGroups.end()
                // Only one it would keep fighting: an enemy past its leash was
                // picked, dropped at once and picked again every tick, each
                // time telling the players around (a flood that dropped one).
                || !_withinLeash(other))
        {
            continue;
        }
        float distance = glm::distance(getWorldPosition(), other->getWorldPosition());
        if (distance <= nearestDistance && _canSee(other))
        {
            nearest = other;
            nearestDistance = distance;
        }
    }
    return nearest;
}

uint64 AttackableCreature::_liveDefender(void)
{
    ObjectIDList* defenders = getDefenders();
    for (ObjectIDList::iterator it = defenders->begin(); it != defenders->end(); ++it)
    {
        CreatureObject* defender = dynamic_cast<CreatureObject*>(gWorldManager->getObjectById(*it));
        if (defender && !defender->isDead() && !defender->isIncapacitated() && _withinLeash(defender))
        {
            return defender->getId();
        }
    }
    return 0;
}

float AttackableCreature::_leash(void) const
{
    return getStalkerDistanceMax() > 0 ? getStalkerDistanceMax() : kDefaultLeash;
}

bool AttackableCreature::_withinLeash(CreatureObject* target) const
{
    if (mFixedInPlace)
    {
        // It does not move: the target within reach of where it stands, and
        // in the same building if it is in one.
        if (!_sameBuilding(target))
        {
            return false;
        }
        return glm::distance(getWorldPosition(), target->getWorldPosition()) <= _leash() + getWeaponMaxRange();
    }
    return glm::distance(getHomePosition(), target->getWorldPosition()) <= _leash() + getWeaponMaxRange();
}

void AttackableCreature::_startFight(uint64 targetId, bool callPack)
{
    // On each other's defender lists from the start: the fight is only kept
    // while the target is on the list, and a creature that joins one (pack
    // assist) or picks one (aggression) has not hit anyone yet.
    NpcManager::Instance()->engage(this, targetId);
    setTarget(targetId);
    disableHoming();
    setRoamingSteps(0);
    setCombatTimer(0);
    mCombatState = State_Combat;
    setAiState(NpcIsActive);
    LOG(INFO) << "Creature " << getId() << " fights " << targetId;
    if (callPack && mIsGroupAssist)
    {
        _callPack(targetId);
    }
}

void AttackableCreature::_callPack(uint64 targetId)
{
    if (mSocialGroup.empty())
    {
        return;
    }
    ObjectSet around;
    gSpatialIndexManager->getObjectsInRange(this, &around, ObjType_Creature | ObjType_NPC, kPackRange, true);
    for (ObjectSet::iterator it = around.begin(); it != around.end(); ++it)
    {
        AttackableCreature* other = dynamic_cast<AttackableCreature*>(*it);
        if (other && other != this && other->isGroupAssist() && other->getSocialGroup() == mSocialGroup)
        {
            other->assistPack(targetId);
        }
    }
}

void AttackableCreature::assistPack(uint64 targetId)
{
    if (isDead() || isIncapacitated() || !isSpawned() || mCombatState == State_Combat
            || mCombatState == State_Unspawned || mCombatState == State_Halted || mCombatState == State_Dead)
    {
        return;
    }
    CreatureObject* target = dynamic_cast<CreatureObject*>(gWorldManager->getObjectById(targetId));
    if (!target || target->isDead() || target->isIncapacitated() || !_withinLeash(target))
    {
        return;
    }
    // A CSR ignored by NPCs fights only what it attacks.
    if (PlayerObject* player = dynamic_cast<PlayerObject*>(target))
    {
        if (player->isIgnoredByNpcs() || player->isGod())
        {
            return;
        }
    }
    LOG(INFO) << "Creature " << getId() << " (" << mSocialGroup << ") assists its pack against " << targetId;
    // The pack's members answer the call; they don't call again.
    _startFight(targetId, false);
}

void AttackableCreature::taunt(uint64 taunterId)
{
    if (isDead() || isIncapacitated() || getTargetId() == taunterId)
    {
        return;
    }
    LOG(INFO) << "Creature " << getId() << " taunted by " << taunterId;
    _startFight(taunterId);
}

void AttackableCreature::_endFight(void)
{
    // Peace with everyone left (a copy: making peace edits the list).
    ObjectIDList defenders = *getDefenders();
    for (ObjectIDList::iterator it = defenders.begin(); it != defenders.end(); ++it)
    {
        makePeaceWithDefender(*it);
    }
    if (!getDefenders()->empty())
    {
        clearDefenders();
    }
    setTarget(0);

    // Walk home.
    mCombatState = State_CombatReady;
    setAiState(NpcIsReady);
    _walkTo(getHomePosition(), kHomeSpeed, readyDefaultPeriodTime);
    LOG(INFO) << "Creature " << getId() << " gives up and goes home";
}

void AttackableCreature::_walkTo(const glm::vec3& destination, float speed, uint64 periodMs)
{
    // Home is outdoors: one indoors steps out first, by its doorways.
    if (getParentId() != 0 && !mFixedInPlace)
    {
        _stepOutside(destination);
    }
    float distance = glm::distance(mPosition, destination);
    int32 steps = static_cast<int32>(distance / (speed * periodMs / 1000.0f));
    if (steps <= 0)
    {
        disableHoming();
        setRoamingSteps(0);
        return;
    }
    setDestination(destination);
    setDirection(destination.x - mPosition.x, destination.z - mPosition.z);
    setPositionOffset((destination - mPosition) / static_cast<float>(steps));
    setRoamingSteps(steps);
    mDetouring = false;
    mDetourSteps = 0;
    enableHoming();
}

bool AttackableCreature::_steerRound(const glm::vec3& destination)
{
    if (getParentId() != 0)
    {
        return false;
    }
    glm::vec3 offset = getPositionOffset();
    float stepLength = std::sqrt(offset.x * offset.x + offset.z * offset.z);
    if (stepLength < 0.01f)
    {
        return false;
    }
    glm::vec3 corner;
    glm::vec3 toward = destination;
    bool round = gBuildingCollision->nextStep(mPosition, destination, &corner);
    if (round)
    {
        toward = corner;
        ++mDetourSteps;
    }
    else if (!mDetouring)
    {
        return false;  // straight on, as set out
    }
    // Toward the next point round (or, past the walls, the destination
    // again), a step as long as before.
    glm::vec3 direction = toward - mPosition;
    direction.y = 0;
    float length = glm::length(direction);
    if (length > 0.01f)
    {
        setPositionOffset(direction * (std::min(stepLength, length) / length));
        setDirection(direction.x, direction.z);
    }
    mDetouring = round || glm::distance(glm::vec2(mPosition.x, mPosition.z), glm::vec2(destination.x, destination.z)) > stepLength;
    return round;
}

namespace {
glm::vec3 Vec(const common::LayoutPoint& p) { return glm::vec3(p.x, p.y, p.z); }
common::LayoutPoint Point(const glm::vec3& v) { return common::LayoutPoint{v.x, v.y, v.z}; }
}  // namespace

bool AttackableCreature::_stepOutside(const glm::vec3& destination)
{
    Object* building = const_cast<Object*>(getRootParent());
    const common::PortalLayout* layout = gBuildingCollision->layoutOf(building);
    int cell = BuildingCollision::cellIndex(building, getParentId());
    if (!layout || cell < 0)
    {
        return false;
    }
    // Door to door to the outside, along the shortest way toward the
    // destination: it is put just outside the last door.
    glm::vec3 at = mPosition;
    glm::vec3 outside = BuildingCollision::toBuilding(building, destination);
    for (int hops = 0; hops < 32 && cell != 0; ++hops)
    {
        int portal = -1, next = -1;
        if (!common::FirstDoor(*layout, cell, Point(at), 0, Point(outside), &portal, &next))
        {
            return false;
        }
        glm::vec3 door = Vec(common::DoorPoint(layout->portals[size_t(portal)]));
        glm::vec3 across = door - at;
        across.y = 0;
        float length = glm::length(across);
        at = length > 0.01f ? door + across * (0.75f / length) : door;
        at.y = door.y;
        cell = next;
    }
    if (cell != 0)
    {
        return false;
    }
    glm::vec3 world = BuildingCollision::fromBuilding(building, at);
    if (Heightmap::isHeightmapCacheAvaliable())
    {
        world.y = getHeightAt2DPosition(world.x, world.z, true);
    }
    updatePosition(0, world);
    return true;
}

void AttackableCreature::_chaseIndoors(CreatureObject* target)
{
    float reach = getWeaponMaxRange();
    glm::vec3 myWorld = getWorldPosition();
    glm::vec3 hisWorld = target->getWorldPosition();
    float distance = glm::length(glm::vec2(hisWorld.x - myWorld.x, hisWorld.z - myWorld.z));
    bool seen = _canSee(target);
    bool meIn = getParentId() != 0;
    bool heIn = target->getParentId() != 0;
    Object* mine = const_cast<Object*>(getRootParent());
    Object* his = const_cast<Object*>(target->getRootParent());
    // The building it goes through: the target's, or, if each is in a
    // different one, its own (out first).
    Object* building = heIn ? his : mine;
    if (meIn && heIn && mine != his)
    {
        building = mine;
    }
    bool inIt = meIn && mine == building;
    bool heInIt = heIn && his == building;
    glm::vec3 me = inIt ? mPosition : BuildingCollision::toBuilding(building, myWorld);
    glm::vec3 him = heInIt ? target->mPosition : BuildingCollision::toBuilding(building, hisWorld);

    // Face the target, in its own frame (the building's indoors, the
    // world's out).
    glm::vec3 face = inIt ? him - me : hisWorld - myWorld;
    if (std::abs(face.x) + std::abs(face.z) > 0.01f)
    {
        setDirection(face.x, face.z);
    }
    if (distance <= reach * 0.9f && seen)
    {
        return;
    }
    const common::PortalLayout* layout = gBuildingCollision->layoutOf(building);
    int a = inIt ? BuildingCollision::cellIndex(building, getParentId()) : 0;
    int b = heInIt ? BuildingCollision::cellIndex(building, target->getParentId()) : 0;
    if (!layout || a < 0 || b < 0)
    {
        return;  // no way known: it stays where it is
    }
    float speed = getStalkerSpeed() > 0 ? getStalkerSpeed() : kChaseSpeed;
    float step = speed * activeDefaultPeriodTime / 1000.0f;
    int portal = -1, next = -1;
    bool door = common::FirstDoor(*layout, a, Point(me), b, Point(him), &portal, &next);
    if (!door && a != b)
    {
        return;  // in another cell, with no way to it (a closed doorway): it stays where it is
    }
    glm::vec3 goal = door ? Vec(common::DoorPoint(layout->portals[size_t(portal)])) : him;
    glm::vec3 toGoal = goal - me;
    toGoal.y = 0;
    float length = glm::length(toGoal);
    if (!door)
    {
        // In the same cell: up to it, a little short of the weapon's reach.
        float stopAt = seen ? reach * 0.75f : 1.0f;
        step = std::min(step, length - stopAt);
        if (step <= 0.0f || length < 0.01f)
        {
            return;
        }
    }
    if (!inIt)
    {
        // Outdoors, to the door, round the walls in the way.
        glm::vec3 goalWorld = BuildingCollision::fromBuilding(building, goal);
        if (door && length <= step + 0.5f)
        {
            // Through the door, into the cell beyond.
            glm::vec3 beyond = length > 0.01f ? goal + toGoal * (0.75f / length) : goal;
            beyond.y = goal.y;
            if (length > 0.01f)
            {
                setDirection(toGoal.x, toGoal.z);
            }
            updatePosition(BuildingCollision::cellId(building, next), beyond);
            return;
        }
        glm::vec3 toward = goalWorld;
        glm::vec3 corner;
        if (gBuildingCollision->nextStep(myWorld, goalWorld, &corner))
        {
            toward = corner;
        }
        glm::vec3 d = toward - myWorld;
        d.y = 0;
        float l = glm::length(d);
        if (l < 0.01f)
        {
            return;
        }
        glm::vec3 position = myWorld + d * (std::min(step, l) / l);
        if (glm::distance(position, getHomePosition()) > _leash())
        {
            _heldAtLeash(seen);
            return;
        }
        mHeldAtLeashSince = 0;
        position.y = getHeightAt2DPosition(position.x, position.z, true);
        setDirection(d.x, d.z);
        updatePosition(0, position);
        return;
    }
    // Indoors: to the next door, or to the target in the same cell.
    if (door && length <= step + 0.3f)
    {
        glm::vec3 beyond = length > 0.01f ? goal + toGoal * (0.75f / length) : goal;
        beyond.y = goal.y;
        if (next == 0)
        {
            // Out of the building.
            glm::vec3 world = BuildingCollision::fromBuilding(building, beyond);
            glm::vec3 worldDirection = world - BuildingCollision::fromBuilding(building, goal);
            if (Heightmap::isHeightmapCacheAvaliable())
            {
                world.y = getHeightAt2DPosition(world.x, world.z, true);
            }
            if (std::abs(worldDirection.x) + std::abs(worldDirection.z) > 0.01f)
            {
                setDirection(worldDirection.x, worldDirection.z);
            }
            updatePosition(0, world);
        }
        else
        {
            updatePosition(BuildingCollision::cellId(building, next), beyond);
        }
        return;
    }
    if (length < 0.01f)
    {
        return;
    }
    // Over the room's floor, round its walls and fixtures (to the next
    // point in sight along the way); straight on without a floor.
    glm::vec3 toward = goal;
    glm::vec3 onFloor;
    if (gBuildingCollision->nextStepInCell(building, a, me, goal, &onFloor))
    {
        toward = onFloor;
    }
    glm::vec3 d = toward - me;
    float dy = d.y;
    d.y = 0;
    float l = glm::length(d);
    if (l < 0.01f)
    {
        return;
    }
    float t = std::min(1.0f, step / l);
    glm::vec3 position = me + d * t;
    position.y = me.y + dy * t;
    if (glm::distance(BuildingCollision::fromBuilding(building, position), getHomePosition()) > _leash())
    {
        _heldAtLeash(seen);
        return;
    }
    mHeldAtLeashSince = 0;
    setDirection(d.x, d.z);
    updatePosition(getParentId(), position);
}

// A creature in a cave or bunker sees only who is in the same building:
// the server has no walls, and distance alone let it shoot through rock at
// players outside. Outdoors, everyone counts.
bool AttackableCreature::_sameBuilding(const Object* other) const
{
    if (getParentId() == 0)
    {
        return true;
    }
    return other->getParentId() != 0 && other->getRootParent() == getRootParent();
}

bool AttackableCreature::_inReach(CreatureObject* other) const
{
    return glm::distance(getWorldPosition(), other->getWorldPosition()) <= getWeaponMaxRange()
           && _canSee(other);
}

// Line of sight outdoors (KNOWN_ISSUES #66): a hill or ridge between them
// (the heightmap), or a building's outer walls (BuildingCollision), hides
// the other. Both must be outdoors; inside buildings nothing is known yet,
// so it sees. Eyes and the aim point are a
// little above the ground at each end.
bool AttackableCreature::_canSee(const CreatureObject* other) const
{
    if (!other)
    {
        return true;
    }
    if (getParentId() != 0 || other->getParentId() != 0)
    {
        // Indoors (pathfinding, indoors): in the same cell, or through a
        // doorway between the two cells (outdoors being cell 0). Without the
        // building's layout, as before: it sees.
        bool meIn = getParentId() != 0;
        bool heIn = other->getParentId() != 0;
        Object* mine = const_cast<Object*>(getRootParent());
        Object* his = const_cast<Object*>(other->getRootParent());
        if (meIn && heIn && mine != his)
        {
            return false;
        }
        Object* building = meIn ? mine : his;
        if (!gBuildingCollision->layoutOf(building))
        {
            return true;
        }
        int a = meIn ? BuildingCollision::cellIndex(building, getParentId()) : 0;
        int b = heIn ? BuildingCollision::cellIndex(building, other->getParentId()) : 0;
        glm::vec3 pa = meIn ? mPosition : BuildingCollision::toBuilding(building, mPosition);
        glm::vec3 pb = heIn ? other->mPosition : BuildingCollision::toBuilding(building, other->mPosition);
        pa.y += 1.5f;
        pb.y += 1.0f;
        return a >= 0 && b >= 0 && gBuildingCollision->seesBetween(building, a, pa, b, pb);
    }
    const float kEyeHeight = 1.5f;
    const float kAimHeight = 1.0f;
    common::SightPoint eye {mPosition.x, mPosition.y + kEyeHeight, mPosition.z};
    common::SightPoint aim {other->mPosition.x, other->mPosition.y + kAimHeight, other->mPosition.z};
    // The terrain only with a heightmap (heightmaps are optional); the
    // buildings either way.
    if (Heightmap::isHeightmapCacheAvaliable()
            && common::TerrainHides(eye, aim, [](float x, float z) { return gHeightmap->getCachedHeight(x, z); }))
    {
        return false;
    }
    // A building's outer walls (KNOWN_ISSUES #66, stage 2).
    glm::vec3 from(eye.x, eye.y, eye.z);
    glm::vec3 to(aim.x, aim.y, aim.z);
    uint64 blocker = 0;
    bool blocked = gBuildingCollision->blocksSight(from, to, &blocker);
    // The sight log, while line of sight is tested: a sight line by a
    // building, at most every 10 s for each creature, so a shot through
    // a wall can be told from one past it.
    uint64 near = blocked ? blocker : gBuildingCollision->footprintBetween(from, to);
    if (near)
    {
        static std::map<uint64, uint64> lastLogged;
        uint64 now = gWorldManager->GetCurrentGlobalTick();
        uint64& last = lastLogged[getId()];
        if (now - last >= 10000)
        {
            last = now;
            LOG(WARNING) << "Sight: " << getId() << " at " << mPosition.x << ", " << mPosition.z
                         << (blocked ? " can't see " : " sees ") << other->getId() << " at " << other->mPosition.x
                         << ", " << other->mPosition.z << (blocked ? ": the walls of " : " across the footprint of ")
                         << near << " (" << gBuildingCollision->describe(near) << ")";
        }
    }
    return !blocked;
}

// The nearest creature or player it can reach now: one already fighting it
// (its defenders), or in a battle an enemy close by.
CreatureObject* AttackableCreature::_nearestReachable(void)
{
    CreatureObject* nearest = NULL;
    float nearestDistance = getWeaponMaxRange();
    for (uint64 id : *getDefenders())
    {
        CreatureObject* other = dynamic_cast<CreatureObject*>(gWorldManager->getObjectById(id));
        if (!other || other->isDead() || other->isIncapacitated())
        {
            continue;
        }
        float distance = glm::distance(getWorldPosition(), other->getWorldPosition());
        if (distance <= nearestDistance && _canSee(other))
        {
            nearest = other;
            nearestDistance = distance;
        }
    }
    if (!nearest && !mEnemySocialGroups.empty())
    {
        if (AttackableCreature* enemy = _nearestEnemy(getWeaponMaxRange()))
        {
            NpcManager::Instance()->engage(this, enemy->getId());
            nearest = enemy;
        }
    }
    return nearest;
}

// A world position in this creature's cell's coordinates.
glm::vec3 AttackableCreature::_worldToCell(const glm::vec3& world) const
{
    const Object* root = getRootParent();
    if (root == this)
    {
        return world;
    }
    return Object::toBuildingCoordinates(root, world);
}

void AttackableCreature::_chase(void)
{
    CreatureObject* target = dynamic_cast<CreatureObject*>(getTarget());
    if (!target)
    {
        return;
    }
    glm::vec3 toTarget = target->mPosition - mPosition;
    if (mFixedInPlace)
    {
        // It stands its ground: it turns to face the target and fights from
        // there. Its facing is in its own cell's coordinates: a target in the
        // same cell is there already; one elsewhere is brought into them.
        if (getParentId() != 0 && target->getParentId() != getParentId())
        {
            toTarget = _worldToCell(target->getWorldPosition()) - mPosition;
        }
        if (std::abs(toTarget.x) + std::abs(toTarget.z) < 0.01f)
        {
            return;
        }
        glm::quat before = mDirection;
        setDirection(toTarget.x, toTarget.z);
        // Tell the players around when it has turned (a moving creature's
        // position updates carry its facing; this one does not move).
        if (std::abs(before.y - mDirection.y) + std::abs(before.w - mDirection.w) > 0.05f
                && !getRegisteredWatchers()->empty())
        {
            if (getParentId())
            {
                gMessageLib->sendDataTransformWithParent053(this);
                gMessageLib->sendUpdateTransformMessageWithParent(this);
            }
            else
            {
                gMessageLib->sendDataTransform053(this);
                gMessageLib->sendUpdateTransformMessage(this);
            }
        }
        return;
    }
    // Either indoors: by the building's doorways.
    if (getParentId() != 0 || target->getParentId() != 0)
    {
        _chaseIndoors(target);
        return;
    }
    toTarget.y = 0;
    float distance = glm::length(toTarget);
    if (distance < 0.01f)
    {
        return;
    }
    setDirection(toTarget.x, toTarget.z);

    // Close enough to strike: stay, a little short of the weapon's reach.
    // Not while a hill hides the target: it comes on until it can see it
    // (KNOWN_ISSUES #66), up to close quarters.
    float reach = getWeaponMaxRange();
    bool seen = _canSee(target);
    if (distance <= reach * 0.9f && seen)
    {
        return;
    }
    float speed = getStalkerSpeed() > 0 ? getStalkerSpeed() : kChaseSpeed;
    float step = speed * activeDefaultPeriodTime / 1000.0f;
    float stopAt = seen ? reach * 0.75f : 1.5f;
    if (step > distance - stopAt)
    {
        step = distance - stopAt;
    }
    if (step <= 0.0f)
    {
        return;
    }
    glm::vec3 position = mPosition + toTarget * (step / distance);

    // Round the walls in the way, buildings' and the scenery's
    // (pathfinding): toward the next point of the way round instead of
    // straight on.
    glm::vec3 corner;
    bool round = false;
    if (getParentId() == 0 && target->getParentId() == 0)
    {
        // The last way round while it holds: for up to 2 s, the target
        // within 2 m of where it was, the point not yet reached.
        uint64 now = gWorldManager->GetCurrentGlobalTick();
        if (mChaseCornerAt && now - mChaseCornerAt < 2000
                && glm::distance(target->mPosition, mChaseCornerFor) < 2.0f
                && glm::distance(glm::vec2(mPosition.x, mPosition.z), glm::vec2(mChaseCorner.x, mChaseCorner.z)) > 0.5f)
        {
            corner = mChaseCorner;
            round = true;
        }
        else if (gBuildingCollision->nextStep(mPosition, target->mPosition, &corner))
        {
            mChaseCorner = corner;
            mChaseCornerFor = target->mPosition;
            mChaseCornerAt = now;
            round = true;
        }
        else
        {
            mChaseCornerAt = 0;
        }
    }
    if (round)
    {
        glm::vec3 toCorner = corner - mPosition;
        toCorner.y = 0;
        float toCornerLength = glm::length(toCorner);
        if (toCornerLength > 0.01f)
        {
            float cornerStep = std::min(speed * activeDefaultPeriodTime / 1000.0f, toCornerLength);
            setDirection(toCorner.x, toCorner.z);
            position = mPosition + toCorner * (cornerStep / toCornerLength);
        }
    }

    // Not past the leash.
    if (glm::distance(position, getHomePosition()) > _leash())
    {
        _heldAtLeash(seen);
        return;
    }
    mHeldAtLeashSince = 0;
    if (getParentId() == 0)
    {
        position.y = getHeightAt2DPosition(position.x, position.z, true);
    }
    updatePosition(getParentId(), position);
}

bool AttackableCreature::_heldAtLeash(bool seen)
{
    uint64 now = gWorldManager->GetCurrentGlobalTick();
    if (seen)
    {
        mHeldAtLeashSince = 0;
        return true;
    }
    if (!mHeldAtLeashSince)
    {
        mHeldAtLeashSince = now;
    }
    else if (now - mHeldAtLeashSince > 8000)
    {
        mHeldAtLeashSince = 0;
        _endFight();
    }
    return true;
}

uint64 AttackableCreature::handleState(uint64 timeOverdue)
{
    uint64 waitTime = 0;

    switch (mCombatState)
    {
    case State_Dead:
    {
        // Nothing to do until the corpse is removed; check back rarely.
        waitTime = 10000;
    }
    break;

    case State_Unspawned:
    {
        // This is not a valid state.
        // It's a serious isse that we need to investigate.
        //assert(false && "AttackableCreature should never be in an unspawned state");

        // Remove us from all timers etc...
        // NpcManager::Instance()->removeNpc(this->getId());
    }
    break;

    case State_Idle:
    {
        // Set me for a long wait...

        // Look for players every few seconds (handleEvents decides).
        waitTime = 2000 + (gRandom->getRand() % 1000);
    }
    break;

    case State_Alerted:
    {
        // Hm... check this state fairly often.
        waitTime = (uint64)readyDefaultPeriodTime;

        // Any player that we should give a last warning?
        this->showWarningInRange();

        // Are we supposed to do any roaming?
        if (this->isRoaming())
        {
            // Yes, continue roaming
            int32 movementCounter = this->getRoamingSteps();
            if (movementCounter > 0)
            {
                // Incremental moves
                movementCounter--;
                // Round walls in the way (pathfinding): the steps go on
                // until it gets there, not a jump through them at the end.
                this->_steerRound(this->getDestination());
                if (movementCounter == 0 && mDetouring && mDetourSteps < 400)
                {
                    movementCounter = 1;
                }
                if (movementCounter == 0)
                {
                    // Do the final move
                    // this->mPosition = this->getDestination();
                    this->updatePosition(this->getParentId(), this->getDestination());
                    mDetouring = false;
                    mDetourSteps = 0;
                }
                else
                {
                    this->moveAndUpdatePosition();
                    // waitTime = 1000;
                    if (readyDefaultPeriodTime > (int64)timeOverdue)
                    {
                        waitTime = (readyDefaultPeriodTime - (int64)timeOverdue);
                    }
                    else
                    {
                        waitTime = readyDefaultPeriodTime;
                    }
                }
                this->setRoamingSteps(movementCounter);
            }
            else
            {
                // We are set to roaming, but ends up here when the roaming sequence is done and we have players nearby.

                // use a delay before we roam next time. We can't sleep because we have players present.
                int64 roamingReadyTicksDelay = this->getReadyDelay();
                if (roamingReadyTicksDelay > 0)
                {
                    roamingReadyTicksDelay--;
                    if (roamingReadyTicksDelay == 0)
                    {
                        // Start roaming again.
                        setupRoaming(15, 15);
                    }
                }
                else
                {
                    // Set up a new roaming delay to be used here in this state.
                    // uint64 roamingPeriods = this->getRoamingDelay() / ((uint32)readyDefaultPeriodTime);
                    // roamingReadyTicksDelay = (int64)((int64)roamingPeriods + gRandom->getRand() % (int32) (roamingPeriods/2));

                    roamingReadyTicksDelay = (int64)this->getRoamingDelay();
                    roamingReadyTicksDelay += (int64)(((uint64)gRandom->getRand() * 1000) % ((this->getRoamingDelay()/2)+1));
                    roamingReadyTicksDelay /= (uint32)readyDefaultPeriodTime;
                }
                this->SetReadyDelay(roamingReadyTicksDelay);
            }
        }
    }
    break;

    case State_CombatReady:
    {
        // Hm... check this state fairly often.
        waitTime = (uint64)readyDefaultPeriodTime;

        // Any player that we should give a last warning?
        this->showWarningInRange();

        // Make peace with players out of range.
        uint64 untargetId;
        if ((untargetId = this->getDefenderOutOfAggroRange()) != 0)
        {
            // Make peace with him.
            this->makePeaceWithDefender(untargetId);
        }

        if (this->isHoming())
        {
            // We are moving home, may still have defenders, but current target was out of range when we hit our max stalking range.
            int32 movementCounter = this->getRoamingSteps();
            if (movementCounter > 0)
            {

                // Incremental moves
                movementCounter--;
                // Round walls in the way home (pathfinding).
                this->_steerRound(this->getDestination());
                if (movementCounter == 0 && mDetouring && mDetourSteps < 400)
                {
                    movementCounter = 1;
                }
                if (movementCounter == 0)
                {
                    this->disableHoming();

                    // Do the final move
                    // this->mPosition = this->getDestination();
                    this->updatePosition(this->getParentId(), this->getDestination());
                    mDetouring = false;
                    mDetourSteps = 0;
                }
                else
                {
                    this->moveAndUpdatePosition();
                    if (readyDefaultPeriodTime > (int64)timeOverdue)
                    {
                        waitTime = (readyDefaultPeriodTime - (int64)timeOverdue);
                    }
                    else
                    {
                        waitTime = readyDefaultPeriodTime;
                    }
                }
                this->setRoamingSteps(movementCounter);
            }
            else
            {
                this->disableHoming();
            }
        }
    }
    break;

    case State_Combat:
    {
        waitTime = (uint64)activeDefaultPeriodTime;

        // A dead creature stops fighting. Nothing took it out of combat, so
        // the corpse kept attacking and put its opponent back into combat
        // after every peace (KNOWN_ISSUES #5i).
        if (this->isDead() || this->isIncapacitated())
        {
            mCombatState = State_Dead;
            break;
        }

        int64 activation = this->getCombatTimer();
        if (activation < 0)
        {
            // We are ready to strike. If we are/has been outside range, we just arm the attack.
        }
        else
        {
            activation -= (int64)activeDefaultPeriodTime;		// The average period time.
        }
        if (activation < 0)
        {
            // ask for assistance, somebody my show up and help.
            if (LairObject* lair = dynamic_cast<LairObject*>(gWorldManager->getObjectById(this->getLairId())))
            {
                if (this->getTarget()->getId() != this->mAssistedTargetId)
                {
                    if (lair->requestAssistance(this->getTarget()->getId(), this->getId()))
                    {
                        this->mAssistedTargetId = this->getTarget()->getId();
                    }
                }
            }

            if (this->isTargetWithinWeaponRange())
            {
                activation += this->getAttackSpeed();
                NpcManager::Instance()->handleAttack(this, this->getTarget()->getId());
            }
        }
        this->setCombatTimer(activation);

        // Every creature runs after its target (within its leash).
        this->_chase();
    }
    break;

    case State_Halted:
    {
        // Do nothing. Mainly used by tutorial when getting the "bandit" to hold it's fighting animations.
    }
    break;

    default:
        // waitTime = 0;
        break;
    }

    return waitTime;

}

//=============================================================================
//
//	Spawn.
//

void AttackableCreature::spawn(void)
{
    gCreatureSpawnCounter++;

    // Update the world about my presence.

    this->setSpawned();

    //add to spatialIndex
	gSpatialIndexManager->createInWorld(this);

    // Sleeping NPC's should be put in lower prio queue.
    if (this->getRegisteredWatchers()->empty())
        return;

    // Add us to the world.
    gMessageLib->broadcastContainmentMessage(this,this->getParentId(),4);

    // send out position updates to known players
    this->setInMoveCount(this->getInMoveCount() + 1);

    if (gWorldConfig->isTutorial())
    {
        // We need to get the player object that is the owner of this npc.
        if (this->getPrivateOwner() != 0)
        {
            PlayerObject* playerObject = dynamic_cast<PlayerObject*>(gWorldManager->getObjectById(this->getPrivateOwner()));
            if (playerObject)
            {
                if (this->getParentId())
                {
                    // We are inside a cell.
                    gMessageLib->sendDataTransformWithParent(this, playerObject);
                    gMessageLib->sendUpdateTransformMessageWithParent(this, playerObject);
                }
                else
                {
                    gMessageLib->sendDataTransform(this, playerObject);
                    gMessageLib->sendUpdateTransformMessage(this, playerObject);
                }
            }
        }
    }
    else
    {
        if (this->getParentId())
        {
            // We are inside a cell.
            gMessageLib->sendDataTransformWithParent053(this);
            gMessageLib->sendUpdateTransformMessageWithParent(this);
        }
        else
        {
            gMessageLib->sendDataTransform053(this);
            gMessageLib->sendUpdateTransformMessage(this);
        }
    }
}

//=============================================================================
//
//	Setup stalking target sequence.
//

void AttackableCreature::setupStalking(uint64 updatePeriodTime)
{
    // Even if we do not stalk, we need to face the enemy.
    // Get target position.
    if (this->getTarget())
    {
        CreatureObject* attacker = dynamic_cast<CreatureObject*>(gWorldManager->getObjectById(this->getTarget()->getId()));
        if (attacker)
        {
            // Update the direction of the npc in the world.
            this->setDirection(attacker->mPosition.x - this->mPosition.x, attacker->mPosition.z - this->mPosition.z);
            if (this->isStalker())
            {
                this->disableHoming();

                float distanceToMove = glm::distance(this->mPosition, attacker->mPosition);
                glm::vec3 destination = attacker->mPosition;

                // Save attackers pos, since we may have to redefine the destination in case of out of allowed distance.
                this->mStalkingTargetDestination = attacker->mPosition;

                // float steps = (distanceToMove * 1000)/(this->getStalkerSpeed() * activeDefaultPeriodTime);
                float steps = (distanceToMove * 1000)/(this->getStalkerSpeed() * updatePeriodTime);

                float xOffset = (destination.x - this->mPosition.x) / steps;
                float yOffset = (destination.y - this->mPosition.y) / steps;
                float zOffset = (destination.z - this->mPosition.z) / steps;

                // Check if we will end up outside given area.
                // We have to be able to move towards a target outside our stalking range.
                if (glm::distance(attacker->mPosition, this->getHomePosition()) >= this->getStalkerDistanceMax())
                {
                    // Yes, we have to change the destination.
                    // The total distance we may move is from here to the stalker max distance.
                    distanceToMove = this->getStalkerDistanceMax() - (glm::distance(this->mPosition, this->getHomePosition()));
                    // steps = distanceToMove/npc->getStalkerSpeed();
                    steps = (distanceToMove * 1000)/(this->getStalkerSpeed() * updatePeriodTime);

                    destination = this->mPosition;
                    destination.x = steps * xOffset;
                    destination.y = steps * yOffset;
                    destination.z = steps * zOffset;
                }

                this->setDestination(destination);
                this->setStalkerSteps((int32)steps);

                // Save the offset for each movement request.
                this->setPositionOffset(glm::vec3(xOffset, yOffset, zOffset));
            }
        }
    }
}

//=============================================================================
//
//	Setup a new roaming sequence.
//

namespace {
// Whether the straight walk from one spot to another crosses water (the
// heightmap's water bit, sampled every 2 m): a creature walks in a line, so
// two spots on land can have a pond between them (KNOWN_ISSUES #59).
bool walkCrossesWater(const glm::vec3& from, const glm::vec3& to)
{
    if (!gHeightmap)
    {
        return false;
    }
    const float length = glm::distance(glm::vec2(from.x, from.z), glm::vec2(to.x, to.z));
    const uint32 samples = static_cast<uint32>(length / 2.0f) + 1;
    for (uint32 i = 1; i <= samples; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(samples);
        if (gHeightmap->isWater(from.x + (to.x - from.x) * t, from.z + (to.z - from.z) * t))
        {
            return true;
        }
    }
    return false;
}
}

void AttackableCreature::setupRoaming(int32 maxRangeX, int32 maxRangeZ)
{
    //We can't setup roaming on the tutorial! (NO HEIGHTMAP!)
    if(gWorldConfig->isTutorial())
        return;

    // Get a target position use vec2!!!!!! x=x z=y !!!!!!!!!!!!
    glm::vec3 destination;
    glm::vec2 destination2;
    glm::vec2 homePosition;
    glm::vec2 currentPosition;
    currentPosition.x = mPosition.x;
    currentPosition.y = mPosition.z;

    homePosition.x = getHomePosition().x;
    homePosition.y = getHomePosition().z;

    // If we already outside roaming area, get back home. We may get here when we stalk other objects.
    if (glm::distance(currentPosition, homePosition) >= getRoamingDistanceMax())
    {
        enableHoming();
        SetReadyDelay(1);	// Want to start the homing asap.
        destination = getRandomPosition(getHomePosition(), 2*maxRangeX, 2*maxRangeZ);

        // Not into water on the way home either (KNOWN_ISSUES #59); home
        // itself was checked when the creature spawned.
        // A creature already in water (it chased someone in) just heads home.
        const bool inWater = gHeightmap && gHeightmap->isWater(mPosition.x, mPosition.z);
        for (uint32 tries = 0; gHeightmap && (gHeightmap->isWater(destination.x, destination.z)
                || (!inWater && walkCrossesWater(mPosition, destination))); tries++)
        {
            if (tries >= 100)
            {
                destination = getHomePosition();
                break;
            }
            destination = getRandomPosition(getHomePosition(), 2*maxRangeX, 2*maxRangeZ);
        }
    }
    else
    {
        // Verify that we don't roam outside given area.
        destination = getRandomPosition(mPosition, 2*maxRangeX, 2*maxRangeZ);
        destination2.x = destination.x;
        destination2.y = destination.z;

        // Not into water (KNOWN_ISSUES #59): a lair on a shore sent its
        // creatures wandering into the lake.
        uint32 sentinel = 0;
        // Nor across it on the way, unless already in it (then out to land).
        const bool inWater = gHeightmap && gHeightmap->isWater(mPosition.x, mPosition.z);
        while (glm::distance(homePosition, destination2) > getRoamingDistanceMax()
                || (gHeightmap && gHeightmap->isWater(destination.x, destination.z))
                || (!inWater && walkCrossesWater(mPosition, destination)))
        {
            destination = getRandomPosition(mPosition, 2*maxRangeX, 2*maxRangeZ);
            destination2.x = destination.x;
            destination2.y = destination.z;

            sentinel++;
            if(sentinel > 1000)
            {
                setDestination(mPosition);
                return;
            }
        }
    }

    setDestination(destination);

    // Update the direction of the npc in the world.
    setDirection(destination.x - mPosition.x, destination.z - mPosition.z);

    // How many updates do we have to do before npc is at new target position?
    float distanceToMove = glm::distance(mPosition, destination);

    // Dirty hack
    float steps;
    if (isHoming())
    {
        steps = distanceToMove/(getRoamingSpeed() * 3);
    }
    else
    {
        steps = distanceToMove/getRoamingSpeed();
    }

    float xOffset = (destination.x - mPosition.x) / steps;
    float yOffset = (destination.y - mPosition.y) / steps;
    float zOffset = (destination.z - mPosition.z) / steps;

    setRoamingSteps((int32)steps);
    mDetouring = false;
    mDetourSteps = 0;

    // Calculate and save the offset for each movement request.
    setPositionOffset(glm::vec3(xOffset, yOffset, zOffset));
}


bool AttackableCreature::atStalkLimit() const
{
    bool atLimit = false;

    // Are we supposed to do any stalking?
    if (this->isStalker())
    {
        float distanceToStalkerLimit = this->getStalkerDistanceMax() - (glm::distance(this->mPosition, this->getHomePosition()));
        if (distanceToStalkerLimit <= 2.0)
        {
            atLimit = true;
        }
    }
    return atLimit;
}


bool AttackableCreature::insideRoamingLimit() const
{
    bool atLimit = false;

    float distance = this->getRoamingDistanceMax() - (glm::distance(this->mPosition, this->getHomePosition()));
    if (distance < 0.0)
    {
        atLimit = true;
    }
    return atLimit;
}

bool AttackableCreature::targetOutsideRoamingLimit(void) const
{
    bool atLimit = false;

    float distance = this->getRoamingDistanceMax() - (glm::distance(this->getTarget()->mPosition, this->getHomePosition()));
    if (distance < 0)
    {
        atLimit = true;
    }
    return atLimit;
}


//=============================================================================
//
//	Stalk (follow your target).
//

void AttackableCreature::stalk()
{
    // Are we supposed to do any stalking?
    if (this->isStalker())
    {
        // Yes.
        CreatureObject* attacker = dynamic_cast<CreatureObject*>(gWorldManager->getObjectById(this->getTarget()->getId()));
        if (attacker)
        {
            // TODO: Only if we have changed more than x meters.

            // This will never be true when we are reaching the stalk limit, since the npc->position is not the attackers position.

            // if ((attacker->mPosition == this->getDestination()) == false)
            if (glm::all(glm::equal(attacker->mPosition, this->mStalkingTargetDestination)) == false)
            {
                // Our target may have moved...
                setupStalking(activeDefaultPeriodTime);
            }

            int32 movementCounter = this->getStalkerSteps();
            if (movementCounter > 0)
            {

                // Incremental moves
                movementCounter--;

                if (movementCounter == 0)
                {
                    // This our final move.
                    // When we attack, we want to stay a little bit from our target. (true until we start using ranged)
                    glm::vec3 positionOffset = this->getPositionOffset();
                    positionOffset.x /= 1.50;
                    positionOffset.y /= 1.50;
                    positionOffset.z /= 1.50;

                    // Save the offset for each movement request.
                    this->setPositionOffset(positionOffset);
                }
                this->moveAndUpdatePosition();
                this->setStalkerSteps(movementCounter);
            }
        }
    }
}

//=============================================================================
//
//	We have no more defenders.
//	This method should be called as an "event" when we gets compleatly out of combat.
//

void AttackableCreature::inPeace(void)
{
    mWarningTauntSent = false;
    mAttackTauntSent = false;
    this->mAssistedTargetId = 0;
}


bool AttackableCreature::isAttackTauntSent(void) const
{
    return mAttackTauntSent;
}

void AttackableCreature::setAttackTauntSent(void)
{
    mAttackTauntSent = true;
}

bool AttackableCreature::isWarningTauntSent(void) const
{
    return mWarningTauntSent;
}

void AttackableCreature::setWarningTauntSent(void)
{
    mWarningTauntSent = true;
}

void AttackableCreature::clearWarningTauntSent(void)
{
    mWarningTauntSent = false;
}

bool AttackableCreature::isAttackedTauntSent(void) const
{
    return mAttackedTauntSent;
}

void AttackableCreature::setAttackedTauntSent(void)
{
    mAttackedTauntSent = true;
}

void AttackableCreature::killEvent(void)
{
    // One creature less in the system.
    gCreatureDeathCounter++;

    // Are we handled by a lair or someone?
    if (this->getLairId())
    {
        // Yes. Report in as dead!
        if (LairObject* lair = dynamic_cast<LairObject*>(gWorldManager->getObjectById(this->getLairId())))
        {
            lair->reportedDead(this->getId());
        }
    }
    else
    {
        if (this->getRespawnDelay() != 0)
        {
            uint64 npcNewId = gWorldManager->getRandomNpNpcIdSequence();
            if (npcNewId != 0)
            {
                // Let's put this sucker into play again.
                this->mTimeToFirstSpawn = ((uint64)gRandom->getRand() * 1000) % (this->getRespawnDelay() + 1);
                NonPersistentNpcFactory::Instance()->requestNpcObject(NpcManager::Instance(),
                        this->getTemplateId(),
                        npcNewId,
                        this->getCellIdForSpawn(),
                        this->getSpawnPosition(),
                        this->getSpawnDirection(),
                        this->getRespawnDelay());
            }
        }
    }
}

void AttackableCreature::respawn(void)
{
    // A new body: nothing harvested from it yet.
    mHarvested = false;
    // gCreatureCounter++;

    // The data used below ARE taken from DB, not hard coded as the script version above.

    // The cell we will spawn in.
    this->setParentId(getCellIdForSpawn());

    // Default spawn position.
    glm::vec3 position(getSpawnPosition());

    // Get parent object (lair), if any.
    NPCObject* parent = dynamic_cast<NPCObject*>(gWorldManager->getObjectById(this->getLairId()));
    if (!parent)
    {
        // I have to be my own parent then...
        parent = this;

        // Use the respawn delay set by script, i.e. do nothing, it's already set.
    }
    else
    {
        // Respawn delay. If the creature have an unique delay, use that. Else use the one provided by the parent object.
        if (this->hasInternalAttribute("creature_respawn_delay"))
        {
            uint64 respawnDelay = this->getInternalAttribute<uint64>("creature_respawn_delay");
            // mRespawnDelay = respawnDelay;
            this->setRespawnDelay(respawnDelay);
        }
        else if (parent->hasInternalAttribute("lair_creatures_respawn_delay"))	// Note: parent may be the creature if spawning without a lair.
        {
            uint64 respawnDelay = parent->getInternalAttribute<uint64>("lair_creatures_respawn_delay");
            // mRespawnDelay = respawnDelay;
            this->setRespawnDelay(respawnDelay);
        }
        else
        {
            //assert(false && "Missing lair/creature respawn delay value");
            this->setRespawnDelay(1000);
            // mRespawnDelay = 10000;
        }
    }

    // This will give a random spawn delay from 0 up to max delay.
    mTimeToFirstSpawn = (((uint64)gRandom->getRand() * 1000) % (uint32)(this->getRespawnDelay() + 1));

    // Let us get the spawn point. It's 0 - maxSpawnDistance (2D) meters from the lair.
    float maxSpawnDistance = parent->getMaxSpawnDistance();
    if (static_cast<int32>(maxSpawnDistance + maxSpawnDistance) > 0)
    {
        // A spot around the lair, on land if there is one (a lair on a shore
        // spawned its creatures in the lake, KNOWN_ISSUES #59).
        const glm::vec3 centre = position;
        for (int attempt = 0; attempt < 10; ++attempt)
        {
            position.x = (centre.x - maxSpawnDistance) + (float)(gRandom->getRand() % (int32)(maxSpawnDistance + maxSpawnDistance));
            position.z = (centre.z - maxSpawnDistance) + (float)(gRandom->getRand() % (int32)(maxSpawnDistance + maxSpawnDistance));
            if (this->getParentId() != 0 || !gHeightmap || !gHeightmap->isWater(position.x, position.z))
            {
                break;
            }
        }

        // Give them a random dir.
        this->setRandomDirection();
    }
    else
    {
        // Use the supplied direction?
        this->mDirection = getSpawnDirection();
    }
    // In a cave or bunker, or at a lair's own height (a catwalk): the lair's
    // height, and the creature stays where it is (no roaming or chasing:
    // the server has no walls or floors to keep it inside).
    LairObject* lair = dynamic_cast<LairObject*>(parent);
    mFixedInPlace = (this->getParentId() != 0) || (lair && lair->keepsHeight());
    if (!mFixedInPlace)
    {
        // Heightmap only works outside.
        position.y = this->getHeightAt2DPosition(position.x, position.z, true);
    }

    this->mHomePosition = position;
    this->mPosition = position;

    mSpawned = false;

    // Already set by factory. mSpawn.mBasic.lairId = this->getLairId();

    if (this->hasInternalAttribute("creature_damage_min"))
    {
        // Read as a decimal: An Empire Divided prints some damage with
        // decimals (1433.25), which failed as a whole number and left the
        // creature hitting for 1 (KNOWN_ISSUES #56).
        int32 minDamage = static_cast<int32>(this->getInternalAttribute<float>("creature_damage_min") + 0.5f);
        mMinDamage = minDamage;
    }
    else
    {
        //assert(false && "Missing creature damage min attribute");
        mMinDamage = 10;
    }

    if (this->hasInternalAttribute("creature_damage_max"))
    {
        // Read as a decimal: An Empire Divided prints some damage with
        // decimals (1433.25), which failed as a whole number and left the
        // creature hitting for 1 (KNOWN_ISSUES #56).
        int32 maxDamage = static_cast<int32>(this->getInternalAttribute<float>("creature_damage_max") + 0.5f);
        mMaxDamage = maxDamage;
    }
    else
    {
        //assert(false && "Missing creature damage max attribute");
        mMaxDamage = 20;
    }

    if (this->hasInternalAttribute("creature_damage_max_range"))
    {
        float maxDamageRange = this->getInternalAttribute<float>("creature_damage_max_range");
        mWeaponMaxRange = maxDamageRange;
    }
    else
    {
        //assert(false && "Missing creature damage max range attribute");
        mWeaponMaxRange = 4;
    }

    // An armed NPC (docs/SPAWNS.md, NPC camps): its template names the
    // client weapon it carries (creature_weapon); it holds it from the
    // start. The weapon decides the model in its hands and the attack
    // animation; the damage stays the NPC's own (the guide's table), and
    // its reach is creature_damage_max_range. The factory's spare weapon
    // object is reused, so a respawn makes nothing new.
    if (mPrimaryWeapon && this->hasInternalAttribute("creature_weapon"))
    {
        std::string model = this->getInternalAttribute<std::string>("creature_weapon");
        uint32 group = WeaponGroup_1h;
        if (model.find("/pistol/") != std::string::npos)         group = WeaponGroup_Pistol;
        else if (model.find("/carbine/") != std::string::npos)   group = WeaponGroup_Carbine;
        else if (model.find("/rifle/") != std::string::npos)     group = WeaponGroup_Rifle;
        else if (model.find("/2h_sword/") != std::string::npos)  group = WeaponGroup_2h;
        else if (model.find("/polearm/") != std::string::npos)   group = WeaponGroup_Polearm;
        mPrimaryWeapon->setModelString(BString(model.c_str()));
        mPrimaryWeapon->setGroup(group);
        mPrimaryWeapon->setInternalAttribute("weapon_group", std::to_string(group));
        equipPrimaryWeapon();
    }

    if (this->hasAttribute("creature_attack"))
    {
        float attackSpeed = this->getAttribute<float>("creature_attack");
        mAttackSpeed = (int64)(attackSpeed * 1000.0);
    }
    else
    {
        //assert(false && "Missing creature attack attribute");
        mAttackSpeed = 2000;
    }

    if (this->hasInternalAttribute("creature_xp"))
    {
        uint32 xp = this->getInternalAttribute<uint32>("creature_xp");
        this->setWeaponXp(xp);
    }
    else
    {
        //assert(false && "Missing creature xp attribute");
        this->setWeaponXp(0);
    }

    if (this->hasAttribute("aggro"))
    {
        float aggro = this->getAttribute<float>("aggro");
        this->setBaseAggro(aggro);
    }
    else
    {
        //assert(false && "Missing agro attribute");
        this->setBaseAggro(40.0);
    }

    if (this->hasInternalAttribute("creature_is_aggressive"))
    {
        bool isAggressive = this->getInternalAttribute<bool>("creature_is_aggressive");
        mIsAgressive = isAggressive;
    }
    else
    {
        //assert(false && "Missing creature is aggressive attribute");
        mIsAgressive = false;
    }

    if (this->hasAttribute("stalking"))
    {
        bool isStalker = this->getAttribute<bool>("stalking");
        mIsStalker = isStalker;
    }
    else
    {
        //assert(false && "Missing stalking attribute");
        mIsStalker = false;
    }

    if (this->hasInternalAttribute("creature_is_roaming"))
    {
        bool isRoaming = this->getInternalAttribute<bool>("creature_is_roaming");
        mIsRoaming = isRoaming && !mFixedInPlace;
    }
    else
    {
        //assert(false && "Missing creature is roaming attribute");
        mIsRoaming = false;
    }

    if (this->hasAttribute("killer"))
    {
        bool isKiller = this->getAttribute<bool>("killer");
        mIsKiller = isKiller;
    }
    else
    {
        //assert(false && "Missing killer attribute");
        mIsKiller = false;
    }

    if(this->hasAttribute("res_bone")) {
        if(this->hasAttribute("res_meat")) {
            if(this->hasAttribute("res_hide")) {


                if (this->hasInternalAttribute("creature_warning_range"))
                {
                    float attackWarningRange = this->getInternalAttribute<float>("creature_warning_range");
                    mAttackWarningRange = attackWarningRange;
                }
                else
                {
                    //assert(false && "Missing creature warning range attribute");
                    mAttackWarningRange = 20.0;
                }
            }
        }
    }


    if (mIsAgressive)
    {
        if (this->hasInternalAttribute("creature_attack_range"))
        {
            float attackRange = this->getInternalAttribute<float>("creature_attack_range");
            this->setAttackRange(attackRange);
        }
        else
        {
            // An aggressive creature attacks a player who comes this close.
            // Reconstructed (no source gives it; was 15 m, which let a
            // player stand beside a krayt dragon): half the 64 m at which a
            // creature notices players, and further for the great beasts
            // seen from afar: half a metre a level above 40, to 64 m (a
            // krayt dragon at level 100 or more; at 32 m it took a while to
            // notice a player). creature_attack_range overrides it.
            float attackRange = 32.0f;
            if (getCL() > 40)
            {
                attackRange = std::min(64.0f, 32.0f + 0.5f * static_cast<float>(getCL() - 40));
            }
            this->setAttackRange(attackRange);
        }
    }

    if (this->hasInternalAttribute("creature_aggro_range"))
    {
        float aggroRange = this->getInternalAttribute<float>("creature_aggro_range");
        mMaxAggroRange = aggroRange;
    }
    else
    {
        //assert(false && "Missing creature aggro range attribute");
        mMaxAggroRange = 64;
    }

    if (this->hasInternalAttribute("creature_warning_message"))
    {
        BString warningMessage = (int8*)(this->getInternalAttribute<std::string>("creature_warning_message").c_str());
        mAttackWarningMessage = warningMessage;
    }
    else
    {
        // assert(false);
        mAttackWarningMessage = "";
    }

    if (this->hasInternalAttribute("creature_attacking_message"))
    {
        BString attackingMessage = (int8*)(this->getInternalAttribute<std::string>("creature_attacking_message").c_str());
        mAttackStartMessage = attackingMessage;
    }
    else
    {
        // assert(false);
        mAttackStartMessage = "";
    }


    if (this->hasInternalAttribute("creature_attacked_message"))
    {
        BString attackedMessage = (int8*)(this->getInternalAttribute<std::string>("creature_attacked_message").c_str());
        mAttackedMessage = attackedMessage;
    }
    else
    {
        // assert(false);
        mAttackedMessage = "";
    }

    if (mIsRoaming)
    {
        if (this->hasInternalAttribute("creature_roaming_delay"))
        {
            uint64 roamingDelay = this->getInternalAttribute<uint64>("creature_roaming_delay");
            mRoamingDelay = roamingDelay;
        }
        else
        {
            //assert(false && "Missing creature roaming delay attribute");
            mRoamingDelay = 120000;
        }

        if (this->hasInternalAttribute("creature_roaming_speed"))
        {
            float roamingSpeed = this->getInternalAttribute<float>("creature_roaming_speed");
            mRoamingSpeed = roamingSpeed;
        }
        else
        {
            //assert(false && "Missing creature roaming speed attribute");
            mRoamingSpeed = 0.5;
        }

        if (this->hasInternalAttribute("creature_roaming_max_distance"))
        {
            float roamingMaxDistance = this->getInternalAttribute<float>("creature_roaming_max_distance");
            mRoamingDistanceMax = roamingMaxDistance;
        }
        else
        {
            //assert(false && "Missing creature roaming max distance attribute");
            mRoamingDistanceMax = 64.0;
        }
    }

    if (mIsStalker)
    {
        if (this->hasInternalAttribute("creature_stalking_speed"))
        {
            float stalkingSpeed = this->getInternalAttribute<float>("creature_stalking_speed");
            mStalkerSpeed = stalkingSpeed;
        }
        else
        {
            //assert(false && "Missing creature stalking speed attribute");
            mStalkerSpeed = 4.0;
        }

        if (this->hasInternalAttribute("creature_stalking_max_distance"))
        {
            float stalkingMaxDistance = this->getInternalAttribute<float>("creature_stalking_max_distance");
            mStalkerDistanceMax = stalkingMaxDistance;
        }
        else
        {
            // A stalker follows twice as far from home as other creatures
            // (64 m, kDefaultLeash). Reconstructed: no source gives it.
            mStalkerDistanceMax = 128.0;
        }
    }

    if (this->hasInternalAttribute("creature_group_assist"))
    {
        bool groupAssist = this->getInternalAttribute<bool>("creature_group_assist");
        mIsGroupAssist = groupAssist;
    }
    if (this->hasInternalAttribute("creature_social_group"))
    {
        mSocialGroup = this->getInternalAttribute<std::string>("creature_social_group");
    }

    // A battle: its lair's enemies (lair_enemies, social groups separated by
    // commas), whom it attacks on sight as an aggressive creature does players.
    mEnemySocialGroups.clear();
    if (LairObject* battleLair = dynamic_cast<LairObject*>(gWorldManager->getObjectById(this->getLairId())))
    {
        if (battleLair->hasInternalAttribute("lair_enemies"))
        {
            std::stringstream enemies(battleLair->getInternalAttribute<std::string>("lair_enemies"));
            std::string enemy;
            while (std::getline(enemies, enemy, ','))
            {
                if (!enemy.empty())
                {
                    mEnemySocialGroups.push_back(enemy);
                }
            }
        }
    }
    else
    {
        //assert(false && "Missing creature group assist attribute");
        mIsGroupAssist = false;
    }

    if (this->hasAttribute("creature_health"))
    {
        int32 health = this->getAttribute<int32>("creature_health");
        this->mHam.mHealth.setCurrentHitPoints(health);
        this->mHam.mHealth.setMaxHitPoints(health);
        this->mHam.mHealth.setBaseHitPoints(health);
    }
    else
    {
        //assert(false && "Missing creature health attribute");
        this->mHam.mHealth.setCurrentHitPoints(500);
        this->mHam.mHealth.setMaxHitPoints(500);
        this->mHam.mHealth.setBaseHitPoints(500);
    }

    if (this->hasAttribute("creature_strength"))
    {
        int32 strength = this->getAttribute<int32>("creature_strength");
        this->mHam.mStrength.setCurrentHitPoints(strength);
        this->mHam.mStrength.setMaxHitPoints(strength);
        this->mHam.mStrength.setBaseHitPoints(strength);
    }
    else
    {
        //assert(false && "Missing creature strength attribute");
        this->mHam.mStrength.setCurrentHitPoints(500);
        this->mHam.mStrength.setMaxHitPoints(500);
        this->mHam.mStrength.setBaseHitPoints(500);
    }

    if (this->hasAttribute("creature_constitution"))
    {
        int32 constitution = this->getAttribute<int32>("creature_constitution");
        this->mHam.mConstitution.setCurrentHitPoints(constitution);
        this->mHam.mConstitution.setMaxHitPoints(constitution);
        this->mHam.mConstitution.setBaseHitPoints(constitution);
    }
    else
    {
        //assert(false && "Missing creature constitution attribute");
        this->mHam.mConstitution.setCurrentHitPoints(500);
        this->mHam.mConstitution.setMaxHitPoints(500);
        this->mHam.mConstitution.setBaseHitPoints(500);
    }



    if (this->hasAttribute("creature_action"))
    {
        int32 action = this->getAttribute<int32>("creature_action");
        this->mHam.mAction.setCurrentHitPoints(action);
        this->mHam.mAction.setMaxHitPoints(action);
        this->mHam.mAction.setBaseHitPoints(action);
    }
    else
    {
        //assert(false && "Missing creature action attribute");
        this->mHam.mAction.setCurrentHitPoints(500);
        this->mHam.mAction.setMaxHitPoints(500);
        this->mHam.mAction.setBaseHitPoints(500);
    }

    if (this->hasAttribute("creature_quickness"))
    {
        int32 quickness = this->getAttribute<int32>("creature_quickness");
        this->mHam.mQuickness.setCurrentHitPoints(quickness);
        this->mHam.mQuickness.setMaxHitPoints(quickness);
        this->mHam.mQuickness.setBaseHitPoints(quickness);
    }
    else
    {
        //assert(false && "Missing creature quickness attribute");
        this->mHam.mQuickness.setCurrentHitPoints(500);
        this->mHam.mQuickness.setMaxHitPoints(500);
        this->mHam.mQuickness.setBaseHitPoints(500);
    }

    if (this->hasAttribute("creature_stamina"))
    {
        int32 stamina = this->getAttribute<int32>("creature_stamina");
        this->mHam.mStamina.setCurrentHitPoints(stamina);
        this->mHam.mStamina.setMaxHitPoints(stamina);
        this->mHam.mStamina.setBaseHitPoints(stamina);
    }
    else
    {
        //assert(false && "Missing creature stamina attribute");
        this->mHam.mStamina.setCurrentHitPoints(500);
        this->mHam.mStamina.setMaxHitPoints(500);
        this->mHam.mStamina.setBaseHitPoints(500);
    }


    if (this->hasAttribute("creature_mind"))
    {
        int32 mind = this->getAttribute<int32>("creature_mind");
        this->mHam.mMind.setCurrentHitPoints(mind);
        this->mHam.mMind.setMaxHitPoints(mind);
        this->mHam.mMind.setBaseHitPoints(mind);
    }
    else
    {
        //assert(false && "Missing creature mind attribute");
        this->mHam.mMind.setCurrentHitPoints(500);
        this->mHam.mMind.setMaxHitPoints(500);
        this->mHam.mMind.setBaseHitPoints(500);
    }

    if (this->hasAttribute("creature_focus"))
    {
        int32 focus = this->getAttribute<int32>("creature_focus");
        this->mHam.mFocus.setCurrentHitPoints(focus);
        this->mHam.mFocus.setMaxHitPoints(focus);
        this->mHam.mFocus.setBaseHitPoints(focus);
    }
    else
    {
        //assert(false && "Missing creature focus attribute");
        this->mHam.mFocus.setCurrentHitPoints(500);
        this->mHam.mFocus.setMaxHitPoints(500);
        this->mHam.mFocus.setBaseHitPoints(500);
    }

    if (this->hasAttribute("creature_willpower"))
    {
        int32 willpower = this->getAttribute<int32>("creature_willpower");
        this->mHam.mWillpower.setCurrentHitPoints(willpower);
        this->mHam.mWillpower.setMaxHitPoints(willpower);
        this->mHam.mWillpower.setBaseHitPoints(willpower);
    }
    else
    {
        //assert(false && "Missing creature willpower attribute");
        this->mHam.mWillpower.setCurrentHitPoints(500);
        this->mHam.mWillpower.setMaxHitPoints(500);
        this->mHam.mWillpower.setBaseHitPoints(500);
    }
    _rollHam();
    this->mHam.calcAllModifiedHitPoints();


    // Let WorldManager own the object.
    // gWorldManager->addObject(this, true);

    // All init is done, just the spawn in the world is left.
    // Put this sucker in the Dormant queue.
    this->clearSpawned();

    gWorldManager->addDormantNpc(this->getId(), mTimeToFirstSpawn);
}

// Each spawn rolls its health, action and mind within the guide's HAM range
// (creature_ham_min/max); without one they keep the fixed values.
void AttackableCreature::_rollHam(void)
{
    if (!hasInternalAttribute("creature_ham_min") || !hasInternalAttribute("creature_ham_max"))
    {
        return;
    }
    int32 lo = getInternalAttribute<int32>("creature_ham_min");
    int32 hi = getInternalAttribute<int32>("creature_ham_max");
    if (lo <= 0 || hi < lo)
    {
        return;
    }
    HamProperty* pools[] = { &mHam.mHealth, &mHam.mAction, &mHam.mMind };
    for (HamProperty* pool : pools)
    {
        int32 value = lo + static_cast<int32>(gRandom->getRand() % static_cast<uint32>(hi - lo + 1));
        pool->setCurrentHitPoints(value);
        pool->setMaxHitPoints(value);
        pool->setBaseHitPoints(value);
    }
}

//=============================================================================
//
//	Assist some from my "group"
//

void AttackableCreature::assistCreature(uint64 targetId)
{
    // if (this->isGroupAssist())
    {
        if (this->mAssistanceNeededWithId == 0)
        {
            this->mAssistanceNeededWithId = targetId;
        }
    }
}

//=============================================================================
//
//	Assist my lair.
//

void AttackableCreature::assistLair(uint64 targetId)
{
    // if (this->mLairNeedAssistanceWithId == 0)
    {
        this->mLairNeedAssistanceWithId = targetId;
        this->mIsAssistingLair = false;
    }
}

//=============================================================================
//
//	Anyone need assistance?
//

bool AttackableCreature::needAssist(void)
{
    bool assistNeeded = false;
    if (this->mAssistanceNeededWithId != 0)
    {
        // Will not assist if target is outside stalking limit.
        assistNeeded = isTargetWithinMaxRange(this->mAssistanceNeededWithId);

        if (!assistNeeded)
        {
            // Clear the current assist target.
            this->mAssistanceNeededWithId = 0;
        }
    }
    return assistNeeded;
}

//=============================================================================
//
//	Lair need assistance?
//

bool AttackableCreature::needToAssistLair(void)
{
    bool status = ((this->mLairNeedAssistanceWithId != 0) && !this->mIsAssistingLair);
    if (status)
    {
        this->mIsAssistingLair = true;
    }
    return status;
}

void AttackableCreature::executeAssist(void)
{
    // Are we interested to help?

    // Yes. Go and get that sucker.
    Object* object = gWorldManager->getObjectById(this->mAssistanceNeededWithId );
    if (object)
    {
        this->setTarget(object->getId());
        // TEST ERU gMessageLib->sendTargetUpdateDeltasCreo6(this);

        mCombatState = State_Combat;
        this->setAiState(NpcIsActive);

        // We may need to chase the target.
        this->setupStalking(activeDefaultPeriodTime);
    }
}

void AttackableCreature::executeLairAssist(void)
{
    // Are we interested to help?

    // Yes. Go and get that sucker.
    Object* object = gWorldManager->getObjectById(this->mLairNeedAssistanceWithId );
    if (object)
    {
        this->setTarget(object->getId());
        // TEST ERU gMessageLib->sendTargetUpdateDeltasCreo6(this);

        mCombatState = State_Combat;
        this->setAiState(NpcIsActive);

        // We may need to chase the target.
        this->setupStalking(activeDefaultPeriodTime);
    }
}

float AttackableCreature::getMaxSpawnDistance(void)
{
    float maxSpawnDistance = 0.0;	// Will default to fix spawn position.

    // Max spawn distance for creatures.
    if (this->hasInternalAttribute("creature_max_spawn_distance"))
    {
        maxSpawnDistance = this->getInternalAttribute<float>("creature_max_spawn_distance");
    }

    return maxSpawnDistance;
}

//=============================================================================
//
// Examine (KNOWN_ISSUES #49). Pre-CU, a creature's examine window showed its
// armour, Aggressive, Stalker, Tamable, hide and meat types, Deathblows,
// Ferocity, Difficulty Level and two special attacks (a live-game screenshot
// of an ancient reptilian flier), not its HAM, to-hit or the server's own
// values. The keys are the client's attribute names; a value the template
// lacks is left out, except the yes/no fields and the special attacks
// ("---" for none), which the window always showed.
//

void AttackableCreature::sendAttributes(PlayerObject* playerObject)
{
    if (!playerObject || !playerObject->isConnected())
    {
        return;
    }

    std::vector<std::pair<std::string, std::string> > rows;
    auto text = [this](const char* key) -> std::string {
        return hasAttribute(key) ? getAttribute<std::string>(key) : std::string();
    };
    auto yesNo = [](bool yes) { return std::string(yes ? "Yes" : "No"); };

    std::string armor = text("armor_rating");
    rows.push_back(std::make_pair(std::string("armorrating"), armor.empty() ? std::string("None") : armor));

    // Protections, effectiveness and vulnerabilities that are not zero.
    static const char* const categories[] = {
        "cat_armor_special_protection", "cat_armor_effectiveness", "cat_armor_vulnerability"
    };
    static const char* const kinds[] = {
        "armor_eff_kinetic", "armor_eff_energy", "armor_eff_blast", "armor_eff_stun",
        "armor_eff_elemental_heat", "armor_eff_elemental_cold", "armor_eff_elemental_acid",
        "armor_eff_elemental_electrical", "armor_eff_restraint"
    };
    for (const char* category : categories)
    {
        for (const char* kind : kinds)
        {
            std::string key = std::string(category) + "." + kind;
            std::string value = text(key.c_str());
            float percent = value.empty() ? 0.0f : static_cast<float>(std::atof(value.c_str()));
            if (percent != 0.0f)
            {
                char formatted[32];
                snprintf(formatted, sizeof(formatted), "%.1f%%", percent);
                rows.push_back(std::make_pair(key, std::string(formatted)));
            }
        }
    }

    std::string tamable = text("tamable");
    rows.push_back(std::make_pair(std::string("aggro"), yesNo(mIsAgressive)));
    rows.push_back(std::make_pair(std::string("stalking"), yesNo(mIsStalker)));
    rows.push_back(std::make_pair(std::string("tamable"), yesNo(!tamable.empty() && tamable != "0")));

    std::string hide = text("res_hide");
    if (!hide.empty())
    {
        rows.push_back(std::make_pair(std::string("res_hide"), hide));
    }
    std::string meat = text("res_meat");
    if (!meat.empty())
    {
        rows.push_back(std::make_pair(std::string("res_meat"), meat));
    }

    rows.push_back(std::make_pair(std::string("killer"), yesNo(mIsKiller)));

    std::string ferocity = text("ferocity");
    if (!ferocity.empty())
    {
        rows.push_back(std::make_pair(std::string("ferocity"), ferocity));
    }

    rows.push_back(std::make_pair(std::string("challenge_level"), std::to_string(getCL())));

    std::string attack1 = text("spec_atk_1");
    std::string attack2 = text("spec_atk_2");
    rows.push_back(std::make_pair(std::string("spec_atk_1"), attack1.empty() ? std::string("---") : attack1));
    rows.push_back(std::make_pair(std::string("spec_atk_2"), attack2.empty() ? std::string("---") : attack2));

    gMessageFactory->StartMessage();
    gMessageFactory->addUint32(opAttributeListMessage);
    gMessageFactory->addUint64(getId());
    gMessageFactory->addUint32(static_cast<uint32>(rows.size()));
    for (const auto& row : rows)
    {
        gMessageFactory->addString(BString(row.first.c_str()));
        BString value(row.second.c_str());
        value.convert(BSTRType_Unicode16);
        gMessageFactory->addString(value);
    }
    Message* message = gMessageFactory->EndMessage();
    (playerObject->getClient())->SendChannelAUnreliable(message, playerObject->getAccountId(), CR_Client, 9);
}
