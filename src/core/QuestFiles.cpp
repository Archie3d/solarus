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
#include "solarus/core/Arguments.h"
#include "solarus/core/CurrentQuest.h"
#include "solarus/core/Debug.h"
#include "solarus/core/QuestFiles.h"
#include "solarus/core/QuestProperties.h"
#include "solarus/lua/LuaContext.h"
#include <physfs.h>
#include <fstream>
#include <cstdlib>  // exit(), mkstemp(), tmpnam()
#include <cstdio>   // remove()
#include <filesystem>
#ifdef SOLARUS_HAVE_UNISTD_H
#  include <unistd.h>  // close()
#endif

#ifdef __ANDROID__
#include <SDL_filesystem.h>
#include <SDL_system.h>
#endif

#if defined(SOLARUS_OSX) || defined(SOLARUS_IOS)
#   include "solarus/core/AppleInterface.h"
#endif

namespace Solarus {

namespace QuestFiles {

namespace {

/**
 * \brief Path of the data/ directory, the data.solarus archive
 * or the data.solarus.zip archive,
 * absolute or relative to the current directory. */
std::string quest_path_;

/**
 * \brief Absolute path to the directory where the engine can write files.
 *
 * This is the base path for the quest write directory.
 *
 * Left empty by set_base_write_dir() on the Windows/Linux platform default,
 * until set_quest_write_dir() resolves it for the specific quest being
 * opened -- see legacy_base_write_dir_ below.
 */
std::string base_write_dir_;

/**
 * \brief Candidate legacy base write directory, to be checked against a
 * specific quest's write directory by set_quest_write_dir().
 *
 * Only used on the Windows/Linux platform default, where the choice between
 * the legacy directory and the modern one must be made per quest: a quest
 * that already has a save in the legacy directory must keep using it, but a
 * quest with no legacy save should go straight to the modern location, even
 * if the legacy directory already has data for other quests.
 * Empty if not applicable (static/dynamic override, macOS/iOS, Android).
 */
std::string legacy_base_write_dir_;

/**
 * \brief Write directory of the current quest, as declared by the
 * "write_dir" property of quest.dat.
 *
 * This is the value returned by get_quest_write_dir(): it never includes
 * the author-namespacing performed by set_quest_write_dir() below, so that
 * quests reading it back (including from Lua) keep seeing exactly what
 * they declared.
 */
std::string quest_write_dir_;

/**
 * \brief Subdirectory of base_write_dir_ actually used by PHYSFS to read
 * and write savegames and settings of the current quest.
 *
 * Equal to quest_write_dir_, unless the quest has a non-empty "author"
 * property and no legacy save already exists in the plain
 * "<base_write_dir_>/<quest_write_dir_>" location, in which case it is
 * "<sanitized author>/<quest_write_dir_>" instead. See
 * set_quest_write_dir() for details.
 */
std::string resolved_quest_write_dir_;

/**
 * \brief Name of all temporary files created.
 */
std::vector<std::string> temporary_files_;

/**
 * \brief Turns arbitrary text from quest.dat (typically the "author"
 * property) into a string safe to use as a single path component.
 *
 * Strips path separators, characters invalid in Windows paths, and
 * control characters, trims leading/trailing spaces and dots, and caps
 * the length. This is a defense in depth measure: quest.dat is free-form
 * text that could otherwise be used to escape the write directory (e.g.
 * an author of "..").
 *
 * \param text Arbitrary text coming from quest.dat.
 * \return The sanitized text, or an empty string if nothing usable
 * remains.
 */
std::string sanitize_path_component(const std::string& text) {

  std::string result;
  result.reserve(text.size());
  for (char c : text) {
    // Reject path separators and characters invalid in Windows paths
    // (also awkward or invalid on other platforms).
    if (c == '/' || c == '\\' ||
        c == ':' || c == '*' || c == '?' || c == '"' ||
        c == '<' || c == '>' || c == '|') {
      continue;
    }
    // Reject control characters.
    if (static_cast<unsigned char>(c) < 0x20) {
      continue;
    }
    result += c;
  }

  // Trim leading/trailing spaces and dots
  // (a name of only dots could otherwise resolve to "." or "..").
  const auto is_trimmable = [](char c) {
    return c == ' ' || c == '\t' || c == '.';
  };
  size_t begin = 0;
  while (begin < result.size() && is_trimmable(result[begin])) {
    ++begin;
  }
  size_t end = result.size();
  while (end > begin && is_trimmable(result[end - 1])) {
    --end;
  }
  result = result.substr(begin, end - begin);

  // Cap the length to something reasonable for a directory name.
  constexpr size_t max_length = 64;
  if (result.size() > max_length) {
    result.resize(max_length);
  }

  return result;
}

/**
 * \brief Returns whether an absolute directory already exists on disk.
 *
 * Used before that directory has been mounted or set as the PHYSFS write
 * directory, so PHYSFS_exists() (which only looks at the current search
 * path) cannot be used. Instead, this relies on the fact that
 * PHYSFS_setWriteDir() only succeeds if the directory already exists.
 * This mirrors the technique already used below to detect the legacy
 * base write directory.
 *
 * \param absolute_dir_path Absolute path of the directory to check.
 * \return \c true if the directory exists.
 */
bool absolute_dir_exists(const std::string& absolute_dir_path) {
  return PHYSFS_setWriteDir(absolute_dir_path.c_str()) != 0;
}

/**
 * \brief Returns the directory where the engine can write files.
 *
 * Must set the base write directory first.
 *
 * \returns The full path to the engine write directory.
 */
const std::string& get_base_write_dir() {

  SOLARUS_REQUIRE(!base_write_dir_.empty(),
      "The Solarus write directory has not been set.");

  return base_write_dir_;
}

/**
 * \brief Sets the directory where the engine can write files.
 *
 * This should only be called once, and calculates the platform dependent
 * write directory.
 *
 * \param path Dynamic override of the base write directory (absolute path),
 * or an empty string to fall back to the static override
 * (SOLARUS_BASE_WRITE_DIR) or the platform default.
 */
void set_base_write_dir(const std::string& path) {

  // This setting never changes at runtime.
  // Allowing to change it would be complex and we don't need that.
  SOLARUS_REQUIRE(base_write_dir_.empty(),
      "The Solarus write directory is already set");

  // Dynamic Override:
  if (!path.empty()) {
    base_write_dir_ = path;
  } else {
    // Static Override:
#if defined(SOLARUS_BASE_WRITE_DIR)
    base_write_dir_ = std::string(SOLARUS_BASE_WRITE_DIR);

    // Platform Defaults:
#elif defined(SOLARUS_OSX) || defined(SOLARUS_IOS)
    base_write_dir_ = get_user_application_support_directory();

    // First check that we can write in a directory.
    if (!PHYSFS_setWriteDir(base_write_dir_.c_str())) {
      Debug::die(std::string("Cannot write in user directory '")
          + base_write_dir_.c_str() + "': " + PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
    }

    // Create the directory.
    PHYSFS_mkdir(SOLARUS_WRITE_DIR);

    // Update the target directory.
    base_write_dir_ = base_write_dir_ + "/" + SOLARUS_WRITE_DIR;
#elif defined(__ANDROID__)
    char *base_path = SDL_GetPrefPath("org.solarus-games", "solarus");
    base_write_dir_ = base_path;
    SDL_free(base_path);
#else
    // Whether the legacy write directory should be used depends on the
    // specific quest being opened (does *this* quest already have a save
    // there?), which isn't known yet at this point. Just remember the
    // legacy candidate; set_quest_write_dir() makes the actual decision.
    // PHYSFS_getUserDir is deprecated, but we still have to check it to make
    // sure we don't "lose" saves that already exist.
    legacy_base_write_dir_ = std::string(PHYSFS_getUserDir()) + SOLARUS_WRITE_DIR;
#endif
  }

  // Set the write directory to its final location.
  // (Left unset here if the platform default deferred the decision to
  // set_quest_write_dir() -- see legacy_base_write_dir_.)
  if (!base_write_dir_.empty()) {
    if (!PHYSFS_setWriteDir(base_write_dir_.c_str())) {
      Debug::die(std::string("Cannot set Solarus write directory to '")
          + base_write_dir_ + "': " + PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
    }
  }

  // The quest subdirectory may be new, create it if needed.
  if (!quest_write_dir_.empty()) {
    set_quest_write_dir(quest_write_dir_);
  }
}

} // Anonymous namespace

/**
 * \brief Opens a quest.
 *
 * Only one quest can be open at a time.
 * If a quest is already open, it is automatically closed.
 *
 * \param program_name Program name passed as first command-line argument.
 * Necessary for the quest file management system.
 * \param quest_path Path of the quest to open, in UTF-8 encoding.
 * \param base_write_dir Dynamic override of the base write directory
 * (absolute path), or an empty string to use the static override
 * (SOLARUS_BASE_WRITE_DIR) or the platform default.
 * \return \c true if the quest was found.
 */
SOLARUS_API bool open_quest(const std::string& program_name, const std::string& quest_path, const std::string& base_write_dir) {

  if (is_open()) {
    close_quest();
  }

  char *argv0 = nullptr;

#ifdef __ANDROID__
  PHYSFS_Version pver;
  PHYSFS_VERSION(&pver);
  if (pver.major >= 3 && (pver.major > 3 || pver.minor >= 2)) {
    PHYSFS_AndroidInit init = {SDL_AndroidGetJNIEnv(), SDL_AndroidGetActivity()};
    argv0 = (char *)&init;
  }
#endif

  if (argv0 == nullptr && !program_name.empty()) {
    argv0 = strdup(program_name.c_str());
  }

  PHYSFS_init(argv0);

  quest_path_ = quest_path;

  //Allow physfs to follow symbolic links
  PHYSFS_permitSymbolicLinks(true);

  //quest path is a file, try to open it directly
  PHYSFS_mount(quest_path.c_str(), nullptr , 1);

  //quest path is a folder or anything else, do as usual
  std::string dir_quest_path = quest_path + "/data";
  std::string archive_quest_path_1 = quest_path + "/data.solarus";
  std::string archive_quest_path_2 = quest_path + "/data.solarus.zip";

  const std::string& base_dir = PHYSFS_getBaseDir();
  PHYSFS_mount(dir_quest_path.c_str(), nullptr, 1);   // data directory
  PHYSFS_mount(archive_quest_path_1.c_str(), nullptr, 1); // data.solarus archive
  PHYSFS_mount(archive_quest_path_2.c_str(), nullptr, 1); // data.solarus.zip archive
  PHYSFS_mount((base_dir + "/" + dir_quest_path).c_str(), nullptr, 1);
  PHYSFS_mount((base_dir + "/" + archive_quest_path_1).c_str(), nullptr, 1);
  PHYSFS_mount((base_dir + "/" + archive_quest_path_2).c_str(), nullptr, 1);

  // Set the engine root write directory.
  set_base_write_dir(base_write_dir);

  if (!quest_exists()) {
    return false;
  }

  // Set the quest write directory.
  CurrentQuest::initialize();
  set_quest_write_dir(CurrentQuest::get_properties().get_quest_write_dir());

  return true;
}

/**
 * \brief Closes the quest.
 */
SOLARUS_API void close_quest() {

  if (!is_open()) {
    return;
  }

  CurrentQuest::quit();

  remove_temporary_files();

  quest_path_ = "";
  base_write_dir_ = "";
  legacy_base_write_dir_ = "";
  quest_write_dir_ = "";
  resolved_quest_write_dir_ = "";

  PHYSFS_deinit();
}

/**
 * @brief Returns whether a quest is open.
 * @return @c true if a quest is open, even if missing.
 */
SOLARUS_API bool is_open() {

  return !quest_path_.empty();
}

/**
 * \brief Returns the path of the quest, relative to the current directory.
 * \return Path of the data/ directory, the data.solarus archive or the
 * data.solarus.zip archive, relative to the current directory.
 * Encoded in UTF-8.
 */
SOLARUS_API const std::string& get_quest_path() {
  return quest_path_;
}

/**
 * @brief Returns whether there is a quest in the directory QuestFiles
 * were initialized with.
 *
 * A quest is considered to be found if there is at a least quest.dat file.
 *
 * @return @c true if the quest exists.
 */
SOLARUS_API bool quest_exists() {

  const std::string file_name = "quest.dat";
  return data_file_exists(file_name) &&
      !data_file_is_dir(file_name);
}

/**
 * \brief Returns the physical location of a data file.
 *
 * This function is not often necessary since the whole point of this class
 * is to access files independently of their real file location
 * (in the quest write directory, in the data directory or in the data archive).
 *
 * \param file_name The file to look for.
 * \return Where it is actually located, or LOCATION_NONE if not found.
 */
SOLARUS_API DataFileLocation data_file_get_location(
    const std::string& file_name) {

  const char* path_ptr = PHYSFS_getRealDir(file_name.c_str());
  std::string path = path_ptr == nullptr ? "" : path_ptr;
  if (path.empty()) {
    // File does not exist.
    return DataFileLocation::LOCATION_NONE;
  }

  if (!get_quest_write_dir().empty() && path == PHYSFS_getWriteDir()) {
    return DataFileLocation::LOCATION_WRITE_DIRECTORY;
  }

  if (path.rfind("/data") == path.size() - 5) {
    return DataFileLocation::LOCATION_DATA_DIRECTORY;
  }

  return DataFileLocation::LOCATION_DATA_ARCHIVE;
}

/**
 * \brief Returns whether a file or directory exists
 * in the quest data directory or in the quest write directory.
 * \param file_name A file name relative to the quest data directory,
 * to the current language directory or to Solarus write directory.
 * \param language_specific \c true if the file is relative to the current
 * language directory.
 * \return \c true if this file exists.
 */
SOLARUS_API bool data_file_exists(
    const std::string& file_name,
    bool language_specific
) {
  const std::string& actual_file_name = get_actual_file_name(file_name, language_specific);
  return PHYSFS_exists(actual_file_name.c_str());
}

/**
 * \brief Returns a file name after resolving whether it is a language-specific one.
 * \param file_name The file name possibly relative to the current language.
 * \param language_specific \c true if the file name is relative to the current language.
 * \return \c The actual file name.
 */
SOLARUS_API std::string get_actual_file_name(
    const std::string& file_name,
    bool language_specific
) {
  std::string full_file_name;
  if (language_specific) {
    SOLARUS_REQUIRE(!CurrentQuest::get_language().empty(),
        std::string("Cannot open language-specific file '") + file_name
        + "': no language was set"
    );
    full_file_name = std::string("languages/") +
        CurrentQuest::get_language() + "/" + file_name;
  }
  else {
    full_file_name = file_name;
  }

  return full_file_name;
}

/**
 * \brief Opens a data file an loads its content into memory.
 * \param file_name Name of the file to open.
 * \return The content of the file.
 */
SOLARUS_API std::string data_file_read(
    const std::string& file_name
) {
  // Open the file.
  SOLARUS_REQUIRE(PHYSFS_exists(file_name.c_str()),
      std::string("Data file '") + file_name + "' does not exist"
  );

  SOLARUS_REQUIRE(!data_file_is_dir(file_name.c_str()),
      std::string("Data file '") + file_name + "' is a directory"
  );
  PHYSFS_file* file = PHYSFS_openRead(file_name.c_str());
  SOLARUS_REQUIRE(file != nullptr,
      std::string("Cannot open data file '") + file_name + "'"
  );

  // Load it into memory.
  size_t size =  static_cast<size_t>(PHYSFS_fileLength(file));
  std::vector<char> buffer(size);

  PHYSFS_readBytes(file, buffer.data(), (PHYSFS_uint32) size);
  PHYSFS_close(file);

  return std::string(buffer.data(), size);
}

/**
 * \brief Opens a data file an loads its content into memory.
 * \param file_name Name of the file to open.
 * \param language_specific \c true if the file is specific to the current language.
 * \return The content of the file.
 */
SOLARUS_API std::string data_file_read(
    const std::string& file_name,
    bool language_specific
) {
  return data_file_read(get_actual_file_name(file_name, language_specific));
}

/**
 * \brief Saves a buffer into a data file.
 * \param file_name Name of the file to write, relative to Solarus write directory.
 * \param buffer The buffer to save.
 * \return \c true in case of success.
 */
SOLARUS_API bool data_file_save(
    const std::string& file_name,
    const std::string& buffer
) {
  // open the file to write
  PHYSFS_file* file = PHYSFS_openWrite(file_name.c_str());
  if (file == nullptr) {
    Debug::error(std::string("Cannot open file '") + file_name
        + "' for writing: " + PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode())
    );
    return false;
  }

  // save the memory buffer
  bool success = true;
  if (PHYSFS_writeBytes(file, buffer.data(), (PHYSFS_uint32) buffer.size()) == -1) {
    Debug::error(std::string("Cannot write file '") + file_name + "': "
        + PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
    success = false;
  }
  PHYSFS_close(file);
  return success;
}

/**
 * \brief Removes a file from the write directory.
 * \param file_name Name of the file to delete, relative to the Solarus
 * write directory.
 * \return \c true in case of success.
 */
SOLARUS_API bool data_file_delete(const std::string& file_name) {

  if (!PHYSFS_delete(file_name.c_str())) {
    return false;
  }

  return true;
}

/**
 * \brief Creates a directory in the write directory.
 * \param dir_name Name of the directory to delete, relative to the Solarus
 * write directory.
 * \return \c true in case of success.
 */
SOLARUS_API bool data_file_mkdir(const std::string& dir_name) {

  if (!PHYSFS_mkdir(dir_name.c_str())) {
    return false;
  }

  return true;
}

/**
 * \brief Renames or moves a file or directory in the write directory.
 *
 * If a file already exists at the new location, it is replaced.
 *
 * \param old_name Current name of the file, relative to the Solarus
 * write directory.
 * \param new_name New name of the file, relative to the Solarus
 * write directory.
 * \return \c true in case of success.
 */
SOLARUS_API bool data_file_rename(
    const std::string& old_name,
    const std::string& new_name
) {
  if (resolved_quest_write_dir_.empty()) {
    return false;
  }

  // Paths must stay inside the write directory.
  const auto is_valid = [](const std::filesystem::path& path) {
    if (path.empty() || path.has_root_name() || path.has_root_directory()) {
      return false;
    }
    for (const auto& component : path) {
      if (component == "..") {
        return false;
      }
    }
    return true;
  };

  const std::filesystem::path old_path = std::filesystem::u8path(old_name);
  const std::filesystem::path new_path = std::filesystem::u8path(new_name);
  if (!is_valid(old_path) || !is_valid(new_path)) {
    return false;
  }

  const std::filesystem::path write_dir =
      std::filesystem::u8path(get_full_quest_write_dir());
  std::error_code error;
  std::filesystem::rename(write_dir / old_path, write_dir / new_path, error);
  return !error;
}

/**
 * \brief Returns whether a directory exists in the quest data directory or
 * in Solarus write directory and is a directory.
 * \param file_name A file name relative to the quest data directory
 * or to Solarus write directory.
 * \return \c true if this file exists and is a directory.
 */
SOLARUS_API bool data_file_is_dir(const std::string& file_name) {

  if (PHYSFS_exists(file_name.c_str())) {
    PHYSFS_Stat stat;
    if (PHYSFS_stat(file_name.c_str(), &stat)) {
        return stat.filetype == PHYSFS_FileType::PHYSFS_FILETYPE_DIRECTORY;
    }
  }

  return false;
}

/**
 * \brief Lists files of a directory.
 * \param dir_path Name of the directory to list, relative to the quest data
 * directory or to the write directory.
 * \return The files and directories in this directory.
 * Returns an empty list if there is no such directory
 * or if the directory is empty.
 */
SOLARUS_API std::vector<std::string> data_file_list_dir(
    const std::string& dir_path
) {
  if (!data_file_is_dir(dir_path)) {
    return {};
  }

  std::vector<std::string> result;
  if (PHYSFS_exists(dir_path.c_str())) {
    char** files = PHYSFS_enumerateFiles(dir_path.c_str());
    for (char** file = files; *file != nullptr; ++file) {
      result.push_back(std::string(*file));
    }
    PHYSFS_freeList(files);
  }

  return result;
}

/**
 * \brief Returns the subdirectory where files specific to the quest are
 * saved, like savegames and configuration files.
 * \return The quest write directory, relative to the Solarus write directory,
 * or an empty string if it has not been set yet.
 */
SOLARUS_API const std::string& get_quest_write_dir() {
  return quest_write_dir_;
}

/**
 * \brief Sets the subdirectory where files specific to the quest are
 * saved, like savegames and configuration files.
 *
 * You have to call this function before loading or saving savegames and
 * configuration files.
 * This directory should typically be named like your quest, to be sure other
 * quests will not interfere.
 *
 * \param quest_write_dir The quest write directory, relative to the Solarus
 * write directory.
 */
SOLARUS_API void set_quest_write_dir(const std::string& quest_write_dir) {

  if (!quest_write_dir_.empty()) {
    // There was already a previous quest subdirectory: remove it from the
    // search path.
    PHYSFS_unmount(PHYSFS_getWriteDir());
  }

  quest_write_dir_ = quest_write_dir;

  if (base_write_dir_.empty()) {
    // The platform default deferred the legacy-vs-modern base directory
    // choice to here (see legacy_base_write_dir_): keep using the legacy
    // directory only if this specific quest already has a save there,
    // regardless of whether other quests do. Otherwise, use the modern
    // per-OS location so quests with no legacy save don't get stuck in it.
    SOLARUS_REQUIRE(!legacy_base_write_dir_.empty(),
        "The Solarus write directory has not been set.");
    const std::string legacy_quest_dir = legacy_base_write_dir_ + "/" + quest_write_dir;
    if (PHYSFS_setWriteDir(legacy_quest_dir.c_str())) {
      base_write_dir_ = legacy_base_write_dir_;
    }
    else {
      base_write_dir_ = PHYSFS_getPrefDir("org.solarus-games", "solarus");
    }
  }

  // Determine the subdirectory of the base write directory that will
  // actually hold this quest's savegames and settings.
  //
  // Two different quests can end up with the same "write_dir" by mistake
  // (typically when a quest is built by copying another quest's project
  // without changing that property), which would make them silently share
  // -- and corrupt -- each other's savegames. To reduce that risk, the
  // quest subdirectory is namespaced by a sanitized version of the
  // quest's "author" property when one is set.
  //
  // For backward compatibility, if the plain (non-namespaced) directory
  // already exists for this specific write_dir, it is kept as is: this
  // quest is assumed to already have its data there from an earlier
  // version of the engine, or from a previous run without an author set.
  resolved_quest_write_dir_ = quest_write_dir;
  if (!quest_write_dir.empty()) {
    const std::string& author = CurrentQuest::get_properties().get_author();
    const std::string sanitized_author = sanitize_path_component(author);
    if (!sanitized_author.empty()) {
      const std::string plain_quest_dir = get_base_write_dir() + "/" + quest_write_dir;
      if (!absolute_dir_exists(plain_quest_dir)) {
        resolved_quest_write_dir_ = sanitized_author + "/" + quest_write_dir;
      }
    }
  }

  // Reset the write directory to the Solarus directory
  // so that we can create the new quest subdirectory.
  std::string full_write_dir = get_base_write_dir();
  if (!PHYSFS_setWriteDir(full_write_dir.c_str())) {
    Debug::die(std::string("Cannot set Solarus write directory to '")
        + full_write_dir + "': " + PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
  }

  if (!resolved_quest_write_dir_.empty()) {
    // Create the quest subdirectory (if not existing)
    // in the Solarus write directory. PHYSFS_mkdir() also creates the
    // intermediate author subdirectory when resolved_quest_write_dir_ is
    // namespaced.
    PHYSFS_mkdir(resolved_quest_write_dir_.c_str());

    // Set the write directory to this new place.
    full_write_dir = get_base_write_dir() + "/" + resolved_quest_write_dir_;
    PHYSFS_setWriteDir(full_write_dir.c_str());

    // Also allow the quest to read savegames, settings and data files there.
    PHYSFS_mount(PHYSFS_getWriteDir(), nullptr, 0);
  }
}

/**
 * \brief Returns the absolute path of the quest write directory.
 */
SOLARUS_API std::string get_full_quest_write_dir() {
  return get_base_write_dir() + "/" + resolved_quest_write_dir_;
}

/**
 * \brief Creates a temporary file with the specified content and closes it.
 * \param content Content of the file to create.
 * \return Full name of the file created, or an empty string in case of failure.
 */
SOLARUS_API std::string create_temporary_file(const std::string& content) {

  // Determine the name of our temporary file.
  std::string file_name;

#ifdef SOLARUS_HAVE_MKSTEMP
  // mkstemp+close is safer than tmpnam, but POSIX only.
  char name_template[] = "/tmp/solarus.XXXXXX";
  int file_descriptor = mkstemp(name_template);
  if (file_descriptor == -1) {
    // Failure.
    return "";
  }
  close(file_descriptor);
  file_name = name_template;
#else
  file_name = std::tmpnam(nullptr);
#endif

  std::ofstream out(file_name.c_str());

  if (!out) {
    return "";
  }

  // File successfully created.
  temporary_files_.push_back(file_name);

  if (!content.empty()) {
    out.write(content.data(), content.size());
    if (!out) {
      file_name = "";
    }
  }

  out.close();

  return file_name;
}

/**
 * \brief Deletes all files previously created with create_temporary_file().
 * \return \c true in case of success, \c false if at least one file could not
 * be deleted.
 */
SOLARUS_API bool remove_temporary_files() {

  bool success = true;
  for (const std::string& file_name: temporary_files_) {
    if (std::remove(file_name.c_str()) != 0) {
      success = false;
    }
  }
  temporary_files_.clear();

  return success;
}

}  // namespace QuestFiles

}  // namespace Solarus

