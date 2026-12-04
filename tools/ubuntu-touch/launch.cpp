#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <unistd.h>

int main(int /*argc*/, char** argv) {
  namespace fs = std::filesystem;

  fs::path data_dir;
  if (const char* xdg_data = std::getenv("XDG_DATA_HOME");
      xdg_data != nullptr && fs::path(xdg_data).is_absolute()) {
    data_dir = xdg_data;
  }
  else if (const char* home = std::getenv("HOME"); home != nullptr && *home) {
    data_dir = fs::path(home) / ".local/share";
  }
  else {
    std::cerr << "Could not locate the app's data directory.\n";
    return EXIT_FAILURE;
  }

  const fs::path save_dir = data_dir / SOLARUS_CLICK_APP_ID;
  std::error_code error;
  fs::create_directories(save_dir, error);
  if (error) {
    std::cerr << "Could not create " << save_dir << ": " << error.message() << '\n';
    return EXIT_FAILURE;
  }

  const fs::path app_dir = fs::absolute(argv[0]).parent_path();
  const fs::path runner = app_dir / "bin/solarus-run";
  const fs::path quest = app_dir / "quest";
  const std::string write_argument = "-base-write-dir=" + save_dir.string();

  setenv("SDL_VIDEODRIVER", "wayland", 1);
  execl(runner.c_str(), runner.c_str(), "-fullscreen=yes", "-cursor-visible=no",
        write_argument.c_str(), quest.c_str(), static_cast<char*>(nullptr));
  std::perror("Could not launch solarus-run");
  return EXIT_FAILURE;
}
