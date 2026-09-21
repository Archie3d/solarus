/*
 * Copyright (C) 2014-2018 Christopho, Solarus - http://www.solarus-games.org
 *
 * Solarus Quest Editor is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Solarus Quest Editor is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */
#ifndef SOLARUSEDITOR_EDITOR_RESTART_H
#define SOLARUSEDITOR_EDITOR_RESTART_H

namespace SolarusEditor {

/**
 * @brief Requests that the application quits and relaunches itself.
 *
 * The actual relaunch happens in main() once the current QApplication
 * instance has been fully destroyed, so this only records the request
 * and quits the current event loop.
 */
void request_application_restart();

/**
 * @brief Returns whether a restart was requested via request_application_restart().
 */
bool is_application_restart_requested();

}

#endif
