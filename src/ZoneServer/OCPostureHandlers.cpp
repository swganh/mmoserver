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
#include "ObjectController.h"
#include "ObjectControllerOpcodes.h"
#include "ObjectControllerCommandMap.h"
#include "PlayerObject.h"
#include "StateManager.h"
#include "CellObject.h"
#include "WorldManager.h"
#include "SpatialIndexManager.h"
#include "NetworkManager/Message.h"

//=============================================================================
//
// sit
//

void ObjectController::_handleSitServer(uint64 targetId,Message* message,ObjectControllerCmdProperties* cmdProperties)
{    
    PlayerObject*	playerObject	= dynamic_cast<PlayerObject*>(mObject);

    if(playerObject)
    {
        BString			data;
        glm::vec3       chair_position;
        uint64			chairCell		= 0;
        uint32			elementCount	= 0;

        if(playerObject->checkPlayerCustomFlag(PlayerCustomFlag_LogOut))
        {
            playerObject->togglePlayerFlagOff(PlayerCustomFlag_LogOut);	
            gMessageLib->SendSystemMessage(::common::OutOfBand("logout", "aborted"), playerObject);
        }

        // see if we need to get out of sampling mode
        if(playerObject->getSamplingState())
        {
            gMessageLib->SendSystemMessage(::common::OutOfBand("survey", "sample_cancel"), playerObject);
            playerObject->setSamplingState(false);
        }
        
        message->getStringUnicode16(data); //Should be okay even if data is null! (I hope)  

        // sitting on chair
        if(data.getLength())
        {
            elementCount = swscanf(data.getUnicode16().c_str(), L"%f,%f,%f,%" WidePRIu64, &chair_position.x, &chair_position.y, &chair_position.z, &chairCell);

            if(elementCount == 4)
            {
                // outside
                playerObject->updatePosition(chairCell,chair_position);

			// Face the way the chair faces: the client sends only the
			// chair's position, so find the chair there (the nearest
			// object within a few centimetres of it).
			ObjectSet nearby;
			gSpatialIndexManager->getObjectsInRange(playerObject, &nearby, ObjType_Tangible, 2.0f, true);
			Object* chair = NULL;
			float chairDistance = 0.1f;
			for (Object* candidate : nearby)
			{
				if (candidate->getParentId() != chairCell)
				{
					continue;
				}
				float distance = glm::distance(candidate->mPosition, chair_position);
				if (distance < chairDistance)
				{
					chair = candidate;
					chairDistance = distance;
				}
			}
			if (chair)
			{
				playerObject->mDirection = chair->mDirection;
			}

			if(chairCell)
			{
				gMessageLib->sendDataTransformWithParent053(playerObject);
			}
			else
			{
				gMessageLib->sendDataTransform053(playerObject);
			}

			//gMessageLib->sendUpdateMovementProperties(playerObject);
			//gMessageLib->sendPostureAndStateUpdate(playerObject);

			gMessageLib->sendSitOnObject(playerObject);

			// The chair state, which the client sits the player in the chair
			// by (it was never set: the player sat on the ground at the
			// chair). Set directly: the state's own rules refuse it once the
			// player's locomotion is sitting (sitting down first, then
			// choosing the chair). The posture change below sends it.
			playerObject->states.toggleActionOn(CreatureState_SittingOnChair);
            }
        }
        // sitting on ground
        else
        {
            //gMessageLib->sendPostureUpdate(playerObject);
            //gMessageLib->sendSelfPostureUpdate(playerObject);
        }
        gStateManager.setCurrentPostureState(playerObject, CreaturePosture_Sitting);
    }
}

//=============================================================================
//
// stand
//

void ObjectController::_handleStand(uint64 targetId,Message* message,ObjectControllerCmdProperties* cmdProperties)
{
    PlayerObject*	playerObject = dynamic_cast<PlayerObject*>(mObject);

    if(playerObject)
        gStateManager.setCurrentPostureState(playerObject, CreaturePosture_Upright);
}

//=============================================================================
//
// prone
//

void ObjectController::_handleProne(uint64 targetId,Message* message,ObjectControllerCmdProperties* cmdProperties)
{
    PlayerObject*	playerObject	= dynamic_cast<PlayerObject*>(mObject);

    if(playerObject)
        gStateManager.setCurrentPostureState(playerObject, CreaturePosture_Prone);
}

//=============================================================================
//
// kneel
//

void ObjectController::_handleKneel(uint64 targetId,Message* message,ObjectControllerCmdProperties* cmdProperties)
{
    PlayerObject*	playerObject = dynamic_cast<PlayerObject*>(mObject);

    if(playerObject)
		
		gStateManager.setCurrentPostureState(playerObject, CreaturePosture_Crouched);
}

//=============================================================================



