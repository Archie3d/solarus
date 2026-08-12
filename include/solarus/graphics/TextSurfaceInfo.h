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
#ifndef SOLARUS_TEXT_SURFACE_INFO_H
#define SOLARUS_TEXT_SURFACE_INFO_H

#include "solarus/core/Common.h"
#include "solarus/core/EnumInfo.h"
#include "solarus/graphics/TextSurface.h"
#include <map>
#include <string>

namespace Solarus {

template <>
struct SOLARUS_API EnumInfoTraits<TextSurface::HorizontalAlignment> {
  static const std::string pretty_name;
  static const EnumInfo<TextSurface::HorizontalAlignment>::names_type names;
};

template <>
struct SOLARUS_API EnumInfoTraits<TextSurface::VerticalAlignment> {
  static const std::string pretty_name;
  static const EnumInfo<TextSurface::VerticalAlignment>::names_type names;
};

template <>
struct SOLARUS_API EnumInfoTraits<TextSurface::RenderingMode> {
  static const std::string pretty_name;
  static const EnumInfo<TextSurface::RenderingMode>::names_type names;
};

template <>
struct SOLARUS_API EnumInfoTraits<TextSurface::HintingSetting> {
  static const std::string pretty_name;
  static const EnumInfo<TextSurface::HintingSetting>::names_type names;
};

}

#endif
