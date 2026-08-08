/*
 * Copyright (C) 2006-2019 Christopho, Solarus - http://www.solarus-games.org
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
#include "solarus/core/CurrentQuest.h"
#include "solarus/entities/EntityTypeInfo.h"
#include "solarus/entities/Separator.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"

#include <cmath>

namespace Solarus {

/**
 * \brief Implementation of separator:get_scrolling_speed().
 * \param separator The separator to query.
 * \return The camera scrolling speed when traversing this separator, in
 * pixels per second.
 */
static double get_scrolling_speed(Separator& separator) {
  return separator.get_scrolling_speed();
}

/**
 * \brief Implementation of separator:set_scrolling_speed().
 * \param context The calling Lua context.
 * \param separator The separator to update.
 * \param scrolling_speed The new camera scrolling speed when traversing
 * this separator, in pixels per second. Must be a positive, finite value.
 */
static void set_scrolling_speed(LuaContext& context, Separator& separator, double scrolling_speed) {
  if (!std::isfinite(scrolling_speed) || scrolling_speed <= 0.0) {
    LuaTools::arg_error(context.get_internal_state(), 2, "Invalid scrolling speed: must be a positive finite number");
  }
  separator.set_scrolling_speed(scrolling_speed);
}

/**
 * \brief Registers the separator entity type to Lua.
 */
void LuaContext::register_separator_entity(
    const std::vector<luaL_Reg>& common_methods,
    const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> separator_methods = {};

  if (CurrentQuest::is_format_at_least({ 2, 2 })) {
    separator_methods.insert(separator_methods.end(), {
      { "get_scrolling_speed", LUA_TO_C_BIND(get_scrolling_speed) },
      { "set_scrolling_speed", LUA_TO_C_BIND(set_scrolling_speed) },
    });
  }

  separator_methods.insert(separator_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
      get_entity_internal_type_name(EntityType::SEPARATOR),
      {},
      separator_methods,
      metamethods
  );
}

}  // namespace Solarus
