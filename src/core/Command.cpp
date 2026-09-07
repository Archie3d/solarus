/*
 * Copyright (C) 2018-2020 std::gregwar, Solarus - http://www.solarus-games.org
 *
 * Solarus is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Solarus is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */
#include "solarus/core/Command.h"
#include "solarus/core/Controls.h"

namespace Solarus {
  const std::string EnumInfoTraits<CommandId>::pretty_name = "command";

  const EnumInfo<CommandId>::names_type EnumInfoTraits<CommandId>::names = {
    { CommandId::NONE, "" },
    { CommandId::ACTION, "action" },
    { CommandId::ATTACK, "attack" },
    { CommandId::ITEM_1, "item_1" },
    { CommandId::ITEM_2, "item_2" },
    { CommandId::ITEM_3, "item_3" },
    { CommandId::ITEM_4, "item_4" },
    { CommandId::ITEM_5, "item_5" },
    { CommandId::ITEM_6, "item_6" },
    { CommandId::ITEM_7, "item_7" },
    { CommandId::ITEM_8, "item_8" },
    { CommandId::PAUSE, "pause" },
    { CommandId::RIGHT, "right" },
    { CommandId::UP, "up" },
    { CommandId::LEFT, "left" },
    { CommandId::DOWN, "down" }
  };

  const std::string EnumInfoTraits<AxisId>::pretty_name = "command axis";

  const EnumInfo<AxisId>::names_type EnumInfoTraits<AxisId>::names = {
    { AxisId::NONE, "" },
    { AxisId::X, "X"},
    { AxisId::Y, "Y"},
  };


  std::string ControlEvent::get_command_or_axis_name() const {
      return std::visit(overloaded{
                [&](const CommandPressed& cp) {
                    return Controls::get_command_name(cp.command);
                },
                [&](const CommandReleased& cp) {
                    return Controls::get_command_name(cp.command);
                },
                [&](const AxisMoved& am) {
                    return Controls::get_axis_name(am.axis);
                }
            }, data);
  }
}
