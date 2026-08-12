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
#include "solarus/graphics/TextSurfaceInfo.h"

namespace Solarus {

const std::string EnumInfoTraits<TextSurface::HorizontalAlignment>::pretty_name = "horizontal alignment";

const EnumInfo<TextSurface::HorizontalAlignment>::names_type
    EnumInfoTraits<TextSurface::HorizontalAlignment>::names = {
    { TextSurface::HorizontalAlignment::LEFT,   "left" },
    { TextSurface::HorizontalAlignment::CENTER, "center" },
    { TextSurface::HorizontalAlignment::RIGHT,  "right" },
};

const std::string EnumInfoTraits<TextSurface::VerticalAlignment>::pretty_name = "vertical alignment";

const EnumInfo<TextSurface::VerticalAlignment>::names_type
    EnumInfoTraits<TextSurface::VerticalAlignment>::names = {
    { TextSurface::VerticalAlignment::TOP,    "top" },
    { TextSurface::VerticalAlignment::MIDDLE, "middle" },
    { TextSurface::VerticalAlignment::BOTTOM, "bottom" },
};

const std::string EnumInfoTraits<TextSurface::RenderingMode>::pretty_name = "rendering mode";

const EnumInfo<TextSurface::RenderingMode>::names_type
    EnumInfoTraits<TextSurface::RenderingMode>::names = {
    { TextSurface::RenderingMode::SOLID,        "solid" },
    { TextSurface::RenderingMode::ANTIALIASING, "antialiasing" },
};

const std::string EnumInfoTraits<TextSurface::HintingSetting>::pretty_name = "font hinting";

const EnumInfo<TextSurface::HintingSetting>::names_type
    EnumInfoTraits<TextSurface::HintingSetting>::names = {
    { TextSurface::HintingSetting::NORMAL, "normal" },
    { TextSurface::HintingSetting::LIGHT,  "light" },
    { TextSurface::HintingSetting::MONO,   "mono" },
    { TextSurface::HintingSetting::NONE,   "none" },
};

}
