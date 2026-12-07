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

#ifndef SRC_COMMON_FACTION_RULES_H_
#define SRC_COMMON_FACTION_RULES_H_

#include <cstdint>
#include <string>

namespace common {

// The Galactic Civil War's sides (docs/FACTIONS.md). A player who joined
// the Empire or the Rebellion is on leave (left alone by both sides),
// covert (a combatant: the other side's NPCs attack them) or overt
// (special forces: the other side's overt players may attack them too).
// NPCs of a side are always combatants.
enum FactionStatus : uint8_t {
    kFactionOnLeave = 0,
    kFactionCovert = 1,
    kFactionOvert = 2,
};

struct FactionSide {
    std::string faction;  // "imperial", "rebel", or anything else (neutral)
    uint8_t status;       // FactionStatus; players only
    bool player;
};

inline bool IsFactionMember(const std::string& faction) {
    return faction == "imperial" || faction == "rebel";
}

// Whether a and b fight each other on sight.
inline bool AreFactionEnemies(const FactionSide& a, const FactionSide& b) {
    if (!IsFactionMember(a.faction) || !IsFactionMember(b.faction) || a.faction == b.faction) {
        return false;
    }
    if ((a.player && a.status == kFactionOnLeave) || (b.player && b.status == kFactionOnLeave)) {
        return false;
    }
    // Two players: only when both are overt.
    if (a.player && b.player) {
        return a.status == kFactionOvert && b.status == kFactionOvert;
    }
    return true;
}

}  // namespace common

#endif  // SRC_COMMON_FACTION_RULES_H_
