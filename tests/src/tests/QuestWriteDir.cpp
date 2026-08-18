/*
 * Copyright (C) 2006-2026 Christopho, Solarus - http://www.solarus-games.org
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
#include "solarus/core/Debug.h"
#include "solarus/core/QuestFiles.h"
#include "tools/TestEnvironment.h"
#include <filesystem>
#include <fstream>

// This test deliberately does *not* build a TestEnvironment/MainLoop: it
// only exercises the QuestFiles:: API directly against small synthetic
// quests, the same way the launcher's QuestListModel does to read the
// properties of several quests one after the other in a single process
// (see launcher/sources/quests/QuestListModel.cpp, makeQuestData()).
// Going through a real MainLoop here would open the shared testing_quest
// first and start its own resource loading, which would then race with
// this test's own open_quest()/close_quest() calls on the process-global
// PHYSFS state.

using namespace Solarus;
namespace fs = std::filesystem;

namespace {

/**
 * \brief Creates a minimal fake quest directory on disk.
 * \param root Directory to create the fake quest into.
 * \param name Name of the fake quest subdirectory.
 * \param write_dir Value to give to the "write_dir" quest.dat property.
 * \param author Value to give to the "author" quest.dat property.
 * \return Path of the fake quest (containing a "data" subdirectory).
 */
fs::path create_fake_quest(
    const fs::path& root,
    const std::string& name,
    const std::string& write_dir,
    const std::string& author
) {
  const fs::path quest_path = root / name;
  const fs::path data_path = quest_path / "data";
  fs::create_directories(data_path);

  // An empty quest database is enough for CurrentQuest::initialize()
  // to succeed without complaining.
  std::ofstream project_db((data_path / "project_db.dat").string());
  project_db.close();

  std::ofstream quest_dat((data_path / "quest.dat").string());
  quest_dat
      << "quest{\n"
      << "  solarus_version = \"2.2\",\n"
      << "  title = \"Write dir test\",\n"
      << "  write_dir = \"" << write_dir << "\",\n"
      << "  author = \"" << author << "\",\n"
      << "}\n";
  quest_dat.close();

  return quest_path;
}

/**
 * \brief Opens a fake quest with a given base write directory, and
 * returns the full path it actually resolves to for savegames/settings.
 *
 * The quest is closed again before returning, exactly like
 * QuestListModel::makeQuestData() already does in the launcher to read
 * the properties of several quests one after the other in a single
 * process.
 *
 * \param quest_path Path of the fake quest to open.
 * \param base_write_dir Base write directory to use (dynamic override).
 * \return The resolved full quest write directory.
 */
std::string open_and_get_write_dir(
    const fs::path& quest_path,
    const std::string& base_write_dir
) {
  TestEnvironment::verify(
      QuestFiles::open_quest("solarus-test-quest-writedir", quest_path.string(), base_write_dir),
      "Failed to open fake quest '" + quest_path.string() + "'"
  );
  const std::string result = QuestFiles::get_full_quest_write_dir();
  QuestFiles::close_quest();
  return result;
}

/**
 * \brief Checks that the quest write directory is namespaced by author
 * to avoid collisions between different quests sharing the same
 * write_dir, while staying backward-compatible with existing installs.
 */
void check_write_dir_namespacing() {

  const fs::path tmp_root = fs::temp_directory_path() / "solarus_test_write_dir_namespacing";
  std::error_code ec;
  fs::remove_all(tmp_root, ec);
  fs::create_directories(tmp_root);

  // Expected paths are built the same way QuestFiles.cpp builds them
  // internally (plain "/"-joined strings), rather than through
  // std::filesystem::path::operator/, whose stringified result would use
  // backslashes on Windows and could differ from the engine's output
  // despite pointing at the same directory.
  const fs::path base_write_dir_path = tmp_root / "write";
  fs::create_directories(base_write_dir_path);
  const std::string base_write_dir = base_write_dir_path.string();

  // Two quests sharing the same write_dir but with different authors
  // must not resolve to the same save directory.
  const fs::path quest_a = create_fake_quest(tmp_root, "quest_a", "shared", "Alice");
  const fs::path quest_b = create_fake_quest(tmp_root, "quest_b", "shared", "Bob");

  const std::string dir_a = open_and_get_write_dir(quest_a, base_write_dir);
  const std::string dir_b = open_and_get_write_dir(quest_b, base_write_dir);

  TestEnvironment::verify(dir_a != dir_b,
      "Two quests with the same write_dir but different authors should not "
      "resolve to the same save directory ('" + dir_a + "')");
  TestEnvironment::verify(dir_a == base_write_dir + "/Alice/shared",
      "Unexpected resolved write directory for quest A: '" + dir_a + "'");
  TestEnvironment::verify(dir_b == base_write_dir + "/Bob/shared",
      "Unexpected resolved write directory for quest B: '" + dir_b + "'");

  // A quest with no author set keeps the plain (non-namespaced) layout.
  const fs::path quest_c = create_fake_quest(tmp_root, "quest_c", "no_author_quest", "");
  const std::string dir_c = open_and_get_write_dir(quest_c, base_write_dir);
  TestEnvironment::verify(dir_c == base_write_dir + "/no_author_quest",
      "A quest without an author should keep the plain write directory: '" + dir_c + "'");

  // Backward compatibility: if the plain directory for a given write_dir
  // already exists (as if created by an earlier engine version, or by a
  // previous run of a quest with no author set), a quest with an author
  // set still keeps using it instead of a namespaced one, so existing
  // savegames are not "lost" by an engine upgrade.
  const fs::path quest_d1 = create_fake_quest(tmp_root, "quest_d1", "legacy_shared", "");
  const std::string dir_d1 = open_and_get_write_dir(quest_d1, base_write_dir);
  TestEnvironment::verify(dir_d1 == base_write_dir + "/legacy_shared",
      "Sanity check on the plain legacy directory failed: '" + dir_d1 + "'");

  const fs::path quest_d2 = create_fake_quest(tmp_root, "quest_d2", "legacy_shared", "Carol");
  const std::string dir_d2 = open_and_get_write_dir(quest_d2, base_write_dir);
  TestEnvironment::verify(dir_d2 == base_write_dir + "/legacy_shared",
      "A quest with an author set should keep using a pre-existing plain "
      "write directory for backward compatibility: '" + dir_d2 + "'");

  fs::remove_all(tmp_root, ec);
}

}

/**
 * \brief Tests that the quest write directory is namespaced by author.
 */
int main(int argc, char** argv) {

  Debug::set_show_popup_on_die(false);
  Debug::set_die_on_error(true);
  Debug::set_abort_on_die(true);

  (void) argc;
  (void) argv;

  check_write_dir_namespacing();

  return 0;
}
