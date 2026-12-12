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

#include "Common/FactionRules.h"

#include <gtest/gtest.h>

using common::AreFactionEnemies;
using common::FactionSide;
using common::kFactionCovert;
using common::kFactionOnLeave;
using common::kFactionOvert;

namespace {
FactionSide Player(const char* faction, uint8_t status) { return FactionSide{faction, status, true}; }
FactionSide Npc(const char* faction) { return FactionSide{faction, 0, false}; }
}

TEST(FactionRulesTest, NeutralsAreNobodysEnemy) {
    EXPECT_FALSE(AreFactionEnemies(Player("neutral", kFactionOvert), Npc("imperial")));
    EXPECT_FALSE(AreFactionEnemies(Npc("imperial"), Npc("")));
}

TEST(FactionRulesTest, SameSideIsNotEnemy) {
    EXPECT_FALSE(AreFactionEnemies(Player("rebel", kFactionOvert), Npc("rebel")));
    EXPECT_FALSE(AreFactionEnemies(Player("imperial", kFactionOvert), Player("imperial", kFactionOvert)));
}

TEST(FactionRulesTest, NpcsAttackCovertAndOvertButNotOnLeave) {
    EXPECT_FALSE(AreFactionEnemies(Npc("imperial"), Player("rebel", kFactionOnLeave)));
    EXPECT_TRUE(AreFactionEnemies(Npc("imperial"), Player("rebel", kFactionCovert)));
    EXPECT_TRUE(AreFactionEnemies(Player("rebel", kFactionOvert), Npc("imperial")));
}

TEST(FactionRulesTest, PlayersOnlyWhenBothOvert) {
    EXPECT_FALSE(AreFactionEnemies(Player("rebel", kFactionCovert), Player("imperial", kFactionOvert)));
    EXPECT_FALSE(AreFactionEnemies(Player("rebel", kFactionOvert), Player("imperial", kFactionCovert)));
    EXPECT_TRUE(AreFactionEnemies(Player("rebel", kFactionOvert), Player("imperial", kFactionOvert)));
}

TEST(FactionRulesTest, NpcsOfOppositeSidesAreEnemies) {
    EXPECT_TRUE(AreFactionEnemies(Npc("imperial"), Npc("rebel")));
}
