/**
 * @file src/process.cpp
 * @brief Definitions for the startup and shutdown of the apps started by a streaming Session.
 */
#define BOOST_BIND_GLOBAL_PLACEHOLDERS

// standard includes
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

// lib includes
#include <boost/algorithm/string.hpp>
#include <boost/crc.hpp>
#include <boost/filesystem.hpp>
#include <boost/program_options/parsers.hpp>
#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>
#include <boost/token_functions.hpp>
#include <openssl/evp.h>
#include <openssl/sha.h>

// local includes
#include "config.h"
#include "crypto.h"
#include "display_device.h"
#include "display_follow.h"
#include "input.h"
#include "logging.h"
#include "nova_compat.h"
#include "nova_perf.h"
#include "platform/common.h"
#include "platform/virtualhid_input.h"
#include "power_mode.h"
#include "process.h"
#include "system_tray.h"
#include "utility.h"
#include "vd_app_launch.h"
#include "virtual_display.h"

#ifdef _WIN32
  // from_utf8() string conversion function
  #include "platform/windows/utf_utils.h"

  // _SH constants for _wfsopen()
  #include <share.h>

  // GetModuleFileNameW() for SUNSHINE_ROOT
  #include <windows.h>
#endif

namespace proc {
  using namespace std::literals;
  namespace pt = boost::property_tree;

  proc_t proc;  ///< Global process registry used to track and terminate child processes.

  /**
   * @brief RAII helper that runs shutdown cleanup when destroyed.
   */
  class deinit_t: public platf::deinit_t {
  public:
    /**
     * @brief Destroy the process subsystem deinitializer.
     */
    ~deinit_t() {
      proc.terminate();
    }
  };

  std::unique_ptr<platf::deinit_t> init() {
    return std::make_unique<deinit_t>();
  }

  /**
   * @brief Let go of a child without leaving a zombie: a thread waits for it.
   *
   * Nova reaps only the children it started; a catch-all waitpid(-1) stole the exit codes its
   * helpers (clipboard tools, xrandr, prep commands) wait for.
   *
   * @param child The child to let go of.
   */
  void reap_in_background(boost::process::v1::child &&child) {
    if (!child.valid()) {
      return;
    }
    std::thread([child = std::move(child)]() mutable {
      std::error_code ec;
      child.wait(ec);
    }).detach();
  }

  void terminate_process_group(boost::process::v1::child &proc, boost::process::v1::group &group, std::chrono::seconds exit_timeout) {
    if (group.valid() && platf::process_group_running((std::uintptr_t) group.native_handle())) {
      if (exit_timeout.count() > 0) {
        // Request processes in the group to exit gracefully
        if (platf::request_process_group_exit((std::uintptr_t) group.native_handle())) {
          // If the request was successful, wait for a little while for them to exit.
          BOOST_LOG(info) << "Successfully requested the app to exit. Waiting up to "sv << exit_timeout.count() << " seconds for it to close."sv;

          // group::wait_for() and similar functions are broken and deprecated, so we use a simple polling loop
          while (platf::process_group_running((std::uintptr_t) group.native_handle()) && (--exit_timeout).count() >= 0) {
            std::this_thread::sleep_for(1s);
          }

          if (exit_timeout.count() < 0) {
            BOOST_LOG(warning) << "App did not fully exit within the timeout. Terminating the app's remaining processes."sv;
          } else {
            BOOST_LOG(info) << "All app processes have successfully exited."sv;
          }
        } else {
          BOOST_LOG(info) << "App did not respond to a graceful termination request. Forcefully terminating the app's processes."sv;
        }
      } else {
        BOOST_LOG(info) << "No graceful exit timeout was specified for this app. Forcefully terminating the app's processes."sv;
      }

      // We always call terminate() even if we waited successfully for all processes above.
      // This ensures the process group state is consistent with the OS in boost.
      std::error_code ec;
      group.terminate(ec);
      group.detach();
    }

    reap_in_background(std::move(proc));
  }

  /**
   * @brief Resolve the working directory for a configured command.
   *
   * @param cmd Command line to execute or inspect.
   * @param env Environment variables for the child process.
   * @return Directory used to launch the command, falling back to PATH lookup when needed.
   */
  boost::filesystem::path find_working_directory(const std::string &cmd, boost::process::v1::environment &env) {
    // Parse the raw command string into parts to get the actual command portion
    std::vector<std::string> parts;
    try {
#ifdef _WIN32
      parts = boost::program_options::split_winmain(cmd);
#else
      parts = boost::program_options::split_unix(cmd);
#endif
    } catch (boost::escaped_list_error &err) {
      BOOST_LOG(error) << "Boost failed to parse command ["sv << cmd << "] because " << err.what();
      return boost::filesystem::path();
    }
    if (parts.empty()) {
      BOOST_LOG(error) << "Unable to parse command: "sv << cmd;
      return boost::filesystem::path();
    }

    BOOST_LOG(debug) << "Parsed target ["sv << parts.at(0) << "] from command ["sv << cmd << ']';

    // If the target is a URL, don't parse any further here
    if (parts.at(0).find("://") != std::string::npos) {
      return boost::filesystem::path();
    }

    // If the cmd path is not an absolute path, resolve it using our PATH variable
    boost::filesystem::path cmd_path(parts.at(0));
    if (!cmd_path.is_absolute()) {
      // Search the child's PATH. Boost's default search list reads this process's environment through a
      // std::locale("") on POSIX, which throws when an LC_* variable names a locale that is not installed.
      if (const auto path_var = env.find("PATH"); path_var != env.end()) {
        const auto path_entries = path_var->to_vector();
        const std::vector<boost::filesystem::path> search_dirs {path_entries.begin(), path_entries.end()};
        cmd_path = boost::process::v1::search_path(parts.at(0), search_dirs);
      } else {
        cmd_path = boost::process::v1::search_path(parts.at(0));
      }
      if (cmd_path.empty()) {
        BOOST_LOG(error) << "Unable to find executable ["sv << parts.at(0) << "]. Is it in your PATH?"sv;
        return boost::filesystem::path();
      }
    }

    BOOST_LOG(debug) << "Resolved target ["sv << parts.at(0) << "] to path ["sv << cmd_path << ']';

    // Now that we have a complete path, we can just use parent_path()
    return cmd_path.parent_path();
  }

  std::string prepare_command(const std::string &command) {
#ifdef SUNSHINE_BUILD_FLATPAK
    constexpr auto host_command_prefix = "flatpak-spawn --host "sv;
    const auto stripped_command = boost::trim_copy(command);
    if (stripped_command.empty() || stripped_command.starts_with(host_command_prefix)) {
      if (!stripped_command.empty()) {
        BOOST_LOG(warning) << "Command ["sv << stripped_command << "] already includes [flatpak-spawn --host], which is no longer required for Flatpak builds."sv;
      }
      return stripped_command;
    }

    return std::string {host_command_prefix} + stripped_command;
#else
    return command;
#endif
  }

  void proc_t::undo_perf_env() {
    // Put back whatever the previous game's profile replaced (a user's global MANGOHUD=1 survives).
    for (const auto &[key, old] : _perf_saved) {
      if (old) {
        _env[key] = *old;
      } else {
        _env.erase(key);
      }
    }
    _perf_saved.clear();
  }

  void proc_t::apply_perf_env() {
    undo_perf_env();
    if (nova_perf::is_default(_app.perf)) {
      return;
    }
    // A frame cap already in force (the virtual display's, or a global one) is kept when it is lower.
    int outer_cap = 0;
    if (const auto it = _env.find("DXVK_FRAME_RATE"); it != _env.end()) {
      try {
        outer_cap = std::max(0, std::stoi(it->to_string()));
      } catch (const std::exception &) {
        outer_cap = 0;
      }
    }
    std::optional<std::filesystem::path> vkbasalt;
    if (_app.perf.vkbasalt) {
      vkbasalt = nova_perf::write_vkbasalt_config(nova_perf::vkbasalt_dir(), _app.name, _app.perf);
      if (!vkbasalt) {
        BOOST_LOG(warning) << "Couldn't write the vkBasalt config for ["sv << _app.name << "]; starting without vkBasalt"sv;
      }
    }
    for (const auto &[key, value] : nova_perf::build_env(_app.perf, _app.launcher, vkbasalt, outer_cap)) {
      const auto it = _env.find(key);
      _perf_saved.emplace_back(key, it != _env.end() ? std::optional<std::string> {it->to_string()} : std::nullopt);
      _env[key] = value;
    }
    BOOST_LOG(info) << "Performance profile for ["sv << _app.name << "]: "sv << nova_perf::to_json(_app.perf).dump();
  }

  std::string_view app_gamepad_choice(const std::string &setting, nova_perf::launcher_e launcher) {
    if (!setting.empty()) {
      return setting;
    }
    return launcher == nova_perf::launcher_e::none || launcher == nova_perf::launcher_e::steam ? ""sv : "game"sv;
  }

  int proc_t::execute(int app_id, std::shared_ptr<rtsp_stream::launch_session_t> launch_session) {
    _executing = true;
    auto executing_guard = util::fail_guard([this]() {
      _executing = false;
    });

    // Ask display_follow for the virtual display before taking our lock: it holds its own while it
    // ends the app (terminate()), so asking it with ours held could deadlock.
    std::string base_preload;
    {
      std::lock_guard lock {_mutex};
      // The desktop values of the variables a virtual-display launch overrides, read once.
      if (_vd_base_env.empty()) {
        for (const auto &key : virtual_display::app_env_keys()) {
          const auto it = _env.find(key);
          _vd_base_env.emplace(key, it == _env.end() ? std::nullopt : std::make_optional(it->to_string()));
        }
      }
      base_preload = _vd_base_env["LD_PRELOAD"].value_or(std::string {});
    }
    const auto vd_env = display_follow::app_env(launch_session->surround_info & 65535, launch_session->host_audio, base_preload);
    std::optional<std::string> vd_session_dir;
    if (const auto target = display_follow::virtual_target()) {
      vd_session_dir = target->session_dir;
    }

    std::lock_guard lock {_mutex};
    // Ensure starting from a clean slate
    terminate();
    _last_error.clear();

    auto iter = std::find_if(_apps.begin(), _apps.end(), [&app_id](const auto app) {
      return app.id == std::to_string(app_id);
    });

    if (iter == _apps.end()) {
      BOOST_LOG(error) << "Couldn't find app with ID ["sv << app_id << ']';
      return 404;
    }

    _app_id = app_id;
    _app = *iter;
    _app_prep_begin = std::begin(_app.prep_cmds);
    _app_prep_it = _app_prep_begin;

    // Add Stream-specific environment variables
    _env["SUNSHINE_APP_ID"] = std::to_string(_app_id);
    _env["SUNSHINE_APP_NAME"] = _app.name;
    _env["SUNSHINE_CLIENT_NAME"] = launch_session->client_name;
    _env["SUNSHINE_CLIENT_WIDTH"] = std::to_string(launch_session->width);
    _env["SUNSHINE_CLIENT_HEIGHT"] = std::to_string(launch_session->height);
    _env["SUNSHINE_CLIENT_FPS"] = std::to_string(launch_session->fps);
    _env["SUNSHINE_CLIENT_HDR"] = launch_session->enable_hdr ? "true" : "false";
    _env["SUNSHINE_CLIENT_GCMAP"] = std::to_string(launch_session->gcmap);
    _env["SUNSHINE_CLIENT_HOST_AUDIO"] = launch_session->host_audio ? "true" : "false";
    _env["SUNSHINE_CLIENT_ENABLE_SOPS"] = launch_session->enable_sops ? "true" : "false";
    // Nova display mode for prep commands: "virtual" (client's native mode) or "mirror" (leave the desktop as is).
    if (launch_session->display_mode.empty()) {
      _env.erase("NOVA_DISPLAY_MODE");
    } else {
      _env["NOVA_DISPLAY_MODE"] = launch_session->display_mode;
    }
    int channelCount = launch_session->surround_info & 65535;
    switch (channelCount) {
      case 2:
        _env["SUNSHINE_CLIENT_AUDIO_CONFIGURATION"] = "2.0";
        break;
      case 6:
        _env["SUNSHINE_CLIENT_AUDIO_CONFIGURATION"] = "5.1";
        break;
      case 8:
        _env["SUNSHINE_CLIENT_AUDIO_CONFIGURATION"] = "7.1";
        break;
    }
    _env["SUNSHINE_CLIENT_AUDIO_SURROUND_PARAMS"] = launch_session->surround_params;

    // Per-game settings for nova-proton-run; cleared first so one game's options never leak into the next.
    for (const auto &key : nova_compat::env_keys()) {
      _env.erase(key);
    }
    // The performance profile owns FSR, the frame cap and MangoHud, so the wrapper doesn't set them twice.
    auto compat = _app.compat;
    compat.fsr = 0;
    compat.fps_cap = 0;
    compat.mangohud = false;
    for (const auto &[key, value] : nova_compat::build_env(_app.name, _app.steam_appid, compat, config::library.proton_auto_update)) {
      _env[key] = value;
    }
    // The previous game's profile variables go before the desktop values are read below; this
    // game's are applied once the virtual display has set its own frame cap.
    undo_perf_env();

    // Nova virtual display: the app gets DISPLAY/XAUTHORITY of the virtual display, PULSE_SINK and a
    // frame cap. Put the desktop values back first so a desktop launch never inherits them.
    for (const auto &[key, value] : _vd_base_env) {
      if (value) {
        _env[key] = *value;
      } else {
        _env.erase(key);
      }
    }
    for (const auto &[key, value] : vd_env) {
      _env[key] = value;
    }
    const bool on_virtual_display = !vd_env.empty();
    if (on_virtual_display) {
      BOOST_LOG(info) << "Launching ["sv << _app.name << "] on virtual display "sv << _env["DISPLAY"].to_string();
      adapt_for_virtual_display(vd_session_dir);
    }
    apply_perf_env();

    // Fail the launch with a clear reason instead of streaming a desktop while the game silently exits.
    if (auto missing = nova_compat::check_launch_target(_app.nova_exe)) {
      BOOST_LOG(error) << "Not launching ["sv << _app.name << "]: "sv << *missing;
      _last_error = std::move(*missing);
      _app_id = 0;
      return 404;
    }
    if (on_virtual_display) {
      if (auto why = move_steam_to_virtual_display()) {
        BOOST_LOG(warning) << "Not launching ["sv << _app.name << "]: "sv << *why;
        _last_error = std::move(*why);
        _app_id = 0;
        return 503;
      }
    }

    // Nova: this game's streaming power mode (raise, leave alone, or follow the host setting).
    power_mode::set_app_override(nova_perf::power_override(_app.perf));
    // Nova: the virtual pad type for this game: its own setting, else Xbox, which every game reads.
    // Steam games keep the client-based choice: Steam Input serves PlayStation pads (and their gyro)
    // to any game. The desktop keeps it too.
    platf::virtualhid::set_app_gamepad(app_gamepad_choice(_app.perf.gamepad, _app.launcher));

    if (!_app.output.empty() && _app.output != "null"sv) {
#ifdef _WIN32
      // fopen() interprets the filename as an ANSI string on Windows, so we must convert it
      // to UTF-16 and use the wchar_t variants for proper Unicode log file path support.
      auto woutput = utf_utils::from_utf8(_app.output);

      // Use _SH_DENYNO to allow us to open this log file again for writing even if it is
      // still open from a previous execution. This is required to handle the case of a
      // detached process executing again while the previous process is still running.
      _pipe.reset(_wfsopen(woutput.c_str(), L"a", _SH_DENYNO));
#else
      _pipe.reset(fopen(_app.output.c_str(), "a"));
#endif
    }

    std::error_code ec;
    // Executed when returning from function
    auto fg = util::fail_guard([&]() {
      terminate();
    });

    for (; _app_prep_it != std::end(_app.prep_cmds); ++_app_prep_it) {
      auto &cmd = *_app_prep_it;

      // Skip empty commands
      if (cmd.do_cmd.empty()) {
        continue;
      }

      const auto command = prepare_command(cmd.do_cmd);
      boost::filesystem::path working_dir = _app.working_dir.empty() ?
                                              find_working_directory(command, _env) :
                                              boost::filesystem::path(_app.working_dir);
      BOOST_LOG(info) << "Executing Do Cmd: ["sv << command << ']';
      auto child = platf::run_command(cmd.elevated, true, command, working_dir, _env, _pipe.get(), ec, nullptr);

      if (ec) {
        BOOST_LOG(error) << "Couldn't run ["sv << command << "]: System: "sv << ec.message();
        // We don't want any prep commands failing launch of the desktop.
        // This is to prevent the issue where users reboot their PC and need to log in with Sunshine.
        // permission_denied is typically returned when the user impersonation fails, which can happen when user is not signed in yet.
        if (!(_app.cmd.empty() && ec == std::errc::permission_denied)) {
          return -1;
        }
      }

      child.wait(ec);
      if (ec) {
        BOOST_LOG(error) << '[' << command << "] wait failed with error code ["sv << ec << ']';
        return -1;
      }
      auto ret = child.exit_code();
      if (ret != 0) {
        BOOST_LOG(error) << '[' << command << "] exited with code ["sv << ret << ']';
        return -1;
      }
    }

    for (auto &cmd : _app.detached) {
      const auto command = prepare_command(cmd);
      boost::filesystem::path working_dir = _app.working_dir.empty() ?
                                              find_working_directory(command, _env) :
                                              boost::filesystem::path(_app.working_dir);
      BOOST_LOG(info) << "Spawning ["sv << command << "] in ["sv << working_dir << ']';
      auto child = platf::run_command(_app.elevated, true, command, working_dir, _env, _pipe.get(), ec, nullptr);
      if (ec) {
        BOOST_LOG(warning) << "Couldn't spawn ["sv << command << "]: System: "sv << ec.message();
      } else {
        reap_in_background(std::move(child));
      }
    }

    if (_app.cmd.empty()) {
      BOOST_LOG(info) << "Executing [Desktop]"sv;
      placebo = true;
    } else {
      const auto command = prepare_command(_app.cmd);
      boost::filesystem::path working_dir = _app.working_dir.empty() ?
                                              find_working_directory(command, _env) :
                                              boost::filesystem::path(_app.working_dir);
      BOOST_LOG(info) << "Executing: ["sv << command << "] in ["sv << working_dir << ']';
      _process = platf::run_command(_app.elevated, true, command, working_dir, _env, _pipe.get(), ec, &_process_group);
      if (ec) {
        BOOST_LOG(warning) << "Couldn't run ["sv << command << "]: System: "sv << ec.message();
        return -1;
      }
    }

    _app_launch_time = std::chrono::steady_clock::now();
    _app_started_at = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();

    fg.disable();

    return 0;
  }

  void proc_t::adapt_for_virtual_display(const std::optional<std::string> &vd_session_dir) {
    const auto display = _env["DISPLAY"].to_string();
    if (_app.vd_share_profile) {
      BOOST_LOG(info) << "Virtual display: ["sv << _app.name << "] keeps the desktop's profile and D-Bus (nova-vd-share-profile); "
                                                               "if it already runs on the desktop, it may open there instead of "sv
                      << display;
      return;
    }
    if (vd_session_dir && vd_app_launch::uses_session_bus(_app.cmd)) {
      const auto bus_env = vd_app_launch::session_env(*vd_session_dir, 3s);
      for (const auto &[key, value] : bus_env) {
        _env[key] = value;
      }
      if (!bus_env.empty()) {
        BOOST_LOG(info) << "Virtual display: ["sv << _app.name << "] runs on the virtual desktop's own D-Bus, so single-instance apps "
                                                               "(terminal, file manager) open on "sv
                        << display << " instead of joining the desktop's"sv;
      } else if (!vd_session_dir->empty()) {
        BOOST_LOG(warning) << "Virtual display: the desktop session on "sv << display << " didn't publish its D-Bus address; ["sv << _app.name
                           << "] uses the desktop's bus, so a single-instance app may open on the desktop"sv;
      }
    }
    const auto home_it = _env.find("HOME");
    const std::filesystem::path home = home_it != _env.end() ? std::filesystem::path {home_it->to_string()} : std::filesystem::path {};
    const auto adapt_one = [&](std::string &cmd) {
      const auto adapted = vd_app_launch::adapt(cmd, platf::appdata(), home, vd_app_launch::looks_electron);
      if (adapted.changed()) {
        std::error_code ec;
        std::filesystem::create_directories(adapted.profile, ec);
        std::filesystem::permissions(adapted.profile, std::filesystem::perms::owner_all, ec);
        const auto *what = adapted.kind == vd_app_launch::kind_e::firefox ? "Firefox" :
                           adapted.kind == vd_app_launch::kind_e::electron ? "an Electron app" :
                                                                            "a Chromium browser";
        BOOST_LOG(info) << "Virtual display: ["sv << _app.name << "] is "sv << what << ", which hands a second start to the copy already running "
                        << "on the desktop; giving it its own profile so it opens on "sv << display << ": ["sv << adapted.cmd
                        << "] (set \"nova-vd-share-profile\": true on the app to keep the desktop's profile)"sv;
        cmd = adapted.cmd;
      } else if (!adapted.note.empty()) {
        BOOST_LOG(info) << "Virtual display: left ["sv << cmd << "] as it is: "sv << adapted.note;
      }
    };
    adapt_one(_app.cmd);
    for (auto &cmd : _app.detached) {
      adapt_one(cmd);
    }
  }

  std::error_code close_steam(const std::string &steam_cmd, boost::process::v1::environment &env) {
    std::error_code ec;
    const auto command = steam_cmd + " -shutdown";
    auto working_dir = find_working_directory(command, env);
    auto child = platf::run_command(false, true, command, working_dir, env, nullptr, ec, nullptr);
    if (!ec) {
      reap_in_background(std::move(child));
    }
    return ec;
  }

  static void start_desktop_steam(const std::string &steam_cmd, boost::process::v1::environment &env) {
    // In a scope of its own, so restarting Nova's service doesn't take the desktop's Steam with it.
    const char *runtime = std::getenv("XDG_RUNTIME_DIR");
    const bool scope = runtime && vd_app_launch::bus_reachable("unix:path="s + runtime + "/bus") && !boost::process::v1::search_path("systemd-run").empty();
    const auto command = (scope ? "systemd-run --user --scope --quiet --collect "s : ""s) + steam_cmd + " -silent";
    BOOST_LOG(info) << "Starting Steam on the desktop again: ["sv << command << ']';
    std::error_code ec;
    auto working_dir = find_working_directory(steam_cmd, env);
    auto child = platf::run_command(false, true, command, working_dir, env, nullptr, ec, nullptr);
    if (ec) {
      BOOST_LOG(warning) << "Couldn't start Steam on the desktop again: "sv << ec.message();
    } else {
      reap_in_background(std::move(child));
    }
  }

  void restore_desktop_steam(const std::string &steam_cmd, boost::process::v1::environment env, const int old_pid) {
    if (!vd_app_launch::find_steam("/proc")) {
      start_desktop_steam(steam_cmd, env);
      return;
    }
    std::thread([steam_cmd, env = std::move(env), old_pid]() mutable {
      if (old_pid != 0 && !vd_app_launch::wait_exited("/proc", old_pid, 60s)) {
        BOOST_LOG(warning) << "Steam didn't close within a minute, so it wasn't started on the desktop again"sv;
        return;
      }
      // The `steam -shutdown` helper counts as a Steam too and may outlive the client for a moment.
      // One that stays was started by the next game or the user.
      for (int i = 0; i < 100; ++i) {
        if (!vd_app_launch::find_steam("/proc")) {
          start_desktop_steam(steam_cmd, env);
          return;
        }
        std::this_thread::sleep_for(100ms);
      }
    }).detach();
  }

  boost::process::v1::environment proc_t::desktop_env() {
    auto env = _env;
    for (const auto &[key, value] : _vd_base_env) {
      if (value) {
        env[key] = *value;
      } else {
        env.erase(key);
      }
    }
    for (const auto &[key, old] : _perf_saved) {
      if (old) {
        env[key] = *old;
      } else {
        env.erase(key);
      }
    }
    for (const auto &key : nova_compat::env_keys()) {
      env.erase(key);
    }
    return env;
  }

  std::optional<std::string> proc_t::move_steam_to_virtual_display() {
    const auto steam_cmd = vd_app_launch::steam_prefix(_app.cmd);
    if (steam_cmd.empty()) {
      return std::nullopt;
    }
    const auto display = _env["DISPLAY"].to_string();
    const auto steam = vd_app_launch::find_steam("/proc");
    if (!steam || steam->display == display) {
      return std::nullopt;  // Steam starts with this launch, or already runs here
    }
    const auto &mode = _app.vd_steam.empty() ? config::video.virtual_display_steam : _app.vd_steam;
    if (mode == "desktop") {
      BOOST_LOG(warning) << "Virtual display: Steam already runs on "sv << steam->display << ", so ["sv << _app.name
                         << "] opens there, not on "sv << display << " (virtual_display_steam = desktop)"sv;
      return std::nullopt;
    }
    if (mode == "refuse") {
      return "Steam is open on the host's screen, so the game would start there instead of on this stream. Close Steam on the host and try again."s;
    }
    if (steam->game_running) {
      return "A Steam game is running on the host's screen. Close it first: Nova moves Steam to this stream only when no Steam game is running."s;
    }
    BOOST_LOG(info) << "Virtual display: Steam runs on "sv << steam->display << "; closing it so ["sv << _app.name << "] starts it on "sv << display
                    << " (it starts on the desktop again after the stream; virtual_display_steam = restart)"sv;
    auto env = desktop_env();
    if (const auto ec = close_steam(steam_cmd, env)) {
      return "Couldn't close Steam on the host's screen (" + ec.message() + "). Close it on the host and try again.";
    }
    if (!vd_app_launch::wait_exited("/proc", steam->pid, 20s)) {
      // It may still close later; then it comes back where the user had it.
      restore_desktop_steam(steam_cmd, std::move(env), steam->pid);
      return "Steam on the host's screen didn't close within 20 seconds. Close it on the host and try again."s;
    }
    _steam_moved = steam_cmd;
    return std::nullopt;
  }

  const std::string &proc_t::last_error() const {
    return _last_error;
  }

  int proc_t::running() {
    std::unique_lock lock {_mutex, std::try_to_lock};
    if (!lock.owns_lock()) {
      // Another thread is starting or quitting the app. The stream threads poll this every few ms,
      // so answer from that state instead of waiting for it.
      return _ending ? 0 : std::max(0, static_cast<int>(_app_id));
    }
    // Nova: the launched process is asked first. Boost only learns its exit code when it reaps it
    // itself; the group check below would reap it too and leave auto-detach without an exit code.
    if (placebo) {
      return _app_id;
    } else if (_process.running()) {
      // The app is still running only if the initial process launched is still running
      return _app_id;
    } else if (_app.wait_all && _process_group && platf::process_group_running((std::uintptr_t) _process_group.native_handle())) {
      // The app is still running if any process in the group is still running
      return _app_id;
    } else if (_app.auto_detach && _process.native_exit_code() == 0 && std::chrono::steady_clock::now() - _app_launch_time < 5s) {
      BOOST_LOG(info) << "App exited gracefully within 5 seconds of launch. Treating the app as a detached command."sv;
      BOOST_LOG(info) << "Adjust this behavior in the Applications tab or apps.json if this is not what you want."sv;
      placebo = true;
      _detached = true;
      return _app_id;
    }

    // Perform cleanup actions now if needed
    if (_process) {
      BOOST_LOG(info) << "App exited with code ["sv << _process.native_exit_code() << ']';
      terminate();
    }

    return 0;
  }

  bool proc_t::end_lingering_game() {
    std::unique_lock lock {_mutex, std::try_to_lock};
    if (!lock.owns_lock() || _app_id <= 0 || placebo || !_process.valid()) {
      return false;
    }
    const int root = static_cast<int>(_process.id());
    const int pgid = _process_group.valid() ? static_cast<int>(_process_group.native_handle()) : 0;
    const auto seen = app_processes::members(app_processes::snapshot(), root, pgid);
    if (!_linger.update(seen, std::chrono::steady_clock::now())) {
      return false;
    }
    BOOST_LOG(info) << "App ["sv << _app.name << "]: the game exited; only Wine/Proton helpers remain ("sv << seen.helper_names()
                    << "), ending the app"sv;
    terminate();
    return true;
  }

  bool proc_t::ending() const {
    return _ending;
  }

  bool proc_t::tracked() const {
    return !_detached;
  }

  bool wait_for_undo_command(boost::process::v1::child &child, const std::string &command, std::chrono::milliseconds timeout, std::error_code &ec) {
    // With Steam already closed, its "close Big Picture" link starts Steam again and stays with it.
    if (command.find("steam://") == std::string::npos) {
      child.wait(ec);
      return !ec;
    }

    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (child.running(ec)) {
      if (std::chrono::steady_clock::now() >= deadline) {
        return false;
      }
      std::this_thread::sleep_for(50ms);
    }
    return !ec;
  }

  void proc_t::terminate() {
    // /cancel, the web UI, the idle watcher and the app exiting by itself can all end it at once.
    std::lock_guard lock {_mutex};
    _ending = true;
    auto ending_guard = util::fail_guard([this]() {
      _ending = false;
    });
    input::terminate_gamepads();
    std::error_code ec;
    placebo = false;
    _detached = false;
    _linger.reset();
    // Nova: Steam was moved to the virtual display for this app. Ask it to close there before the
    // app's processes are killed. The wait is short: stopping Nova has to finish within 10 seconds.
    const auto steam_cmd = std::exchange(_steam_moved, {});
    auto steam_env = steam_cmd.empty() ? boost::process::v1::environment {} : desktop_env();
    int steam_pid = 0;
    if (!steam_cmd.empty()) {
      const auto steam = vd_app_launch::find_steam("/proc");
      if (steam && steam->display != steam_env["DISPLAY"].to_string()) {
        steam_pid = steam->pid;
        if (!close_steam(steam_cmd, steam_env)) {
          vd_app_launch::wait_exited("/proc", steam_pid, 4s);
        }
      }
    }
    terminate_process_group(_process, _process_group, _app.exit_timeout);
    _process = boost::process::v1::child();
    _process_group = boost::process::v1::group();
    if (!steam_cmd.empty()) {
      restore_desktop_steam(steam_cmd, std::move(steam_env), steam_pid);
    }

    for (; _app_prep_it != _app_prep_begin; --_app_prep_it) {
      auto &cmd = *(_app_prep_it - 1);

      if (cmd.undo_cmd.empty()) {
        continue;
      }

      const auto command = prepare_command(cmd.undo_cmd);
      boost::filesystem::path working_dir = _app.working_dir.empty() ?
                                              find_working_directory(command, _env) :
                                              boost::filesystem::path(_app.working_dir);
      BOOST_LOG(info) << "Executing Undo Cmd: ["sv << command << ']';
      auto child = platf::run_command(cmd.elevated, true, command, working_dir, _env, _pipe.get(), ec, nullptr);

      if (ec) {
        BOOST_LOG(warning) << "Couldn't run undo command ["sv << command << "]: "sv << ec.message();
        ec.clear();
        continue;
      }

      if (!wait_for_undo_command(child, command, _app.exit_timeout, ec)) {
        if (ec) {
          BOOST_LOG(warning) << "Waiting for undo command ["sv << command << "] failed: "sv << ec.message();
          ec.clear();
        } else {
          BOOST_LOG(warning) << "Steam is still busy with ["sv << command << "]. Leaving it running and finishing the clean-up."sv;
          reap_in_background(std::move(child));
        }
      } else if (const auto ret = child.exit_code(); ret != 0) {
        BOOST_LOG(warning) << "Return code ["sv << ret << ']';
      }
    }

    _pipe.reset();

    bool has_run = _app_id > 0;

    // Only show the Stopped notification if we actually have an app to stop
    // Since terminate() is always run when a new app has started
    if (proc::proc.get_last_run_app_name().length() > 0 && has_run) {
#if defined SUNSHINE_TRAY && SUNSHINE_TRAY >= 1
      system_tray::update_tray_stopped(proc::proc.get_last_run_app_name());
#endif

      display_device::revert_configuration();
    }

    _app_id = -1;
    _app_started_at = 0;
    // Nova: no game, no per-game power mode or controller type.
    power_mode::set_app_override(std::nullopt);
    platf::virtualhid::set_app_gamepad(""sv);
  }

  int proc_t::running_bitrate_cap() const {
    return _app_id > 0 ? _app.perf.bitrate_kbps : 0;
  }

  std::int64_t proc_t::started_at() const {
    return _app_started_at;
  }

  void proc_t::replace_apps(proc_t &&parsed) {
    std::lock_guard lock {_mutex};
    _apps = std::move(parsed._apps);
    if (_app_id <= 0 && !placebo && !_process.valid()) {
      // Nothing runs: the environment (from the new config) can be replaced too. A running app
      // keeps the one its undo commands expect.
      _env = std::move(parsed._env);
      _vd_base_env = std::move(parsed._vd_base_env);
      _perf_saved.clear();
    }
  }

  bool proc_t::executing() const {
    return _executing;
  }

  const std::vector<ctx_t> &proc_t::get_apps() const {
    return _apps;
  }

  std::vector<ctx_t> &proc_t::get_apps() {
    return _apps;
  }

  // Gets application image from application list.
  // Returns image from assets directory if found there.
  // Returns default image if image configuration is not set.
  // Returns http content-type header compatible image type.
  std::string proc_t::get_app_image(int app_id) {
    auto iter = std::find_if(_apps.begin(), _apps.end(), [&app_id](const auto app) {
      return app.id == std::to_string(app_id);
    });
    auto app_image_path = iter == _apps.end() ? std::string() : iter->image_path;

    return validate_app_image_path(app_image_path);
  }

  std::string proc_t::get_last_run_app_name() {
    return _app.name;
  }

  proc_t::~proc_t() {
    // It's not safe to call terminate() here because our proc_t is a static variable
    // that may be destroyed after the Boost loggers have been destroyed. Instead,
    // we return a deinit_t to main() to handle termination when we're exiting.
    // Once we reach this point here, termination must have already happened.
    assert(!placebo);
    assert(!_process.running());
  }

  /**
   * @brief Find the closing parenthesis for an environment-variable expression.
   *
   * @param begin Iterator positioned at the opening parenthesis.
   * @param end End iterator for the expression being scanned.
   * @return Iterator for the matching closing parenthesis, or end when unmatched.
   */
  std::string_view::iterator find_match(std::string_view::iterator begin, std::string_view::iterator end) {
    int stack = 0;

    --begin;
    do {
      ++begin;
      switch (*begin) {
        case '(':
          ++stack;
          break;
        case ')':
          --stack;
      }
    } while (begin != end && stack != 0);

    if (begin == end) {
      throw std::out_of_range("Missing closing bracket \')\'");
    }
    return begin;
  }

  /**
   * @brief Parse env val.
   *
   * @param env Environment variables for the child process.
   * @param val_raw Raw value that may contain $(NAME) substitutions.
   * @return Value with recognized environment-variable substitutions expanded.
   */
  std::string parse_env_val(boost::process::v1::native_environment &env, const std::string_view &val_raw) {
    auto pos = std::begin(val_raw);
    auto dollar = std::find(pos, std::end(val_raw), '$');

    std::stringstream ss;

    while (dollar != std::end(val_raw)) {
      auto next = dollar + 1;
      if (next != std::end(val_raw)) {
        switch (*next) {
          case '(':
            {
              ss.write(pos, (dollar - pos));
              auto var_begin = next + 1;
              auto var_end = find_match(next, std::end(val_raw));
              auto var_name = std::string {var_begin, var_end};

#ifdef _WIN32
              // Windows treats environment variable names in a case-insensitive manner,
              // so we look for a case-insensitive match here. This is critical for
              // correctly appending to PATH on Windows.
              auto itr = std::find_if(env.cbegin(), env.cend(), [&](const auto &e) {
                return boost::iequals(e.get_name(), var_name);
              });
              if (itr != env.cend()) {
                // Use an existing case-insensitive match
                var_name = itr->get_name();
              }
#endif

              ss << env[var_name].to_string();

              pos = var_end + 1;
              next = var_end;

              break;
            }
          case '$':
            ss.write(pos, (next - pos));
            pos = next + 1;
            ++next;
            break;
        }

        dollar = std::find(next, std::end(val_raw), '$');
      } else {
        dollar = next;
      }
    }

    ss.write(pos, (dollar - pos));

    return ss.str();
  }

  /**
   * @brief Validates a path whether it is a valid PNG.
   * @param path The path to the PNG file.
   * @return true if the file has a valid PNG signature, false otherwise.
   */
  bool check_valid_png(const std::filesystem::path &path) {
    // PNG signature as defined in PNG specification
    // http://www.libpng.org/pub/png/spec/1.2/PNG-Structure.html
    static constexpr std::array<unsigned char, 8> PNG_SIGNATURE = {
      0x89,
      0x50,
      0x4E,
      0x47,
      0x0D,
      0x0A,
      0x1A,
      0x0A
    };

    std::ifstream file(path, std::ios::binary);
    if (!file) {
      return false;
    }

    std::array<unsigned char, 8> header;
    file.read(reinterpret_cast<char *>(header.data()), 8);

    if (file.gcount() != 8) {
      return false;
    }

    return header == PNG_SIGNATURE;
  }

  /**
   * @brief Validate app image path.
   */
  std::string validate_app_image_path(std::string app_image_path) {
    if (app_image_path.empty()) {
      return DEFAULT_APP_IMAGE_PATH;
    }

    // get the image extension and convert it to lowercase
    auto image_extension = std::filesystem::path(app_image_path).extension().string();
    boost::to_lower(image_extension);

    // return the default box image if the extension is not "png"
    if (image_extension != ".png") {
      return DEFAULT_APP_IMAGE_PATH;
    }

    // check if image is in assets directory
    if (auto full_image_path = std::filesystem::path(SUNSHINE_ASSETS_DIR) / app_image_path; std::filesystem::exists(full_image_path)) {
      // Validate PNG signature
      if (!check_valid_png(full_image_path)) {
        BOOST_LOG(warning) << "Invalid PNG file at path ["sv << full_image_path << ']';
        return DEFAULT_APP_IMAGE_PATH;
      }
      return full_image_path.string();
    }

    if (app_image_path == "./assets/steam.png") {
      // handle old default steam image definition
      return SUNSHINE_ASSETS_DIR "/steam.png";
    }

    // check if specified image exists
    if (std::error_code code; !std::filesystem::exists(app_image_path, code)) {
      // return default box image if image does not exist
      BOOST_LOG(warning) << "Couldn't find app image at path ["sv << app_image_path << ']';
      return DEFAULT_APP_IMAGE_PATH;
    }

    // Validate PNG signature
    if (!check_valid_png(app_image_path)) {
      BOOST_LOG(warning) << "Invalid PNG file at path ["sv << app_image_path << ']';
      return DEFAULT_APP_IMAGE_PATH;
    }

    // image is a png, and not in assets directory
    // return only "content-type" http header compatible image type
    return app_image_path;
  }

  /**
   * @brief Calculate the SHA-256 digest for a file.
   *
   * @param filename File path whose contents should be hashed.
   * @return Lowercase hexadecimal SHA-256 digest, or std::nullopt on read/hash failure.
   */
  std::optional<std::string> calculate_sha256(const std::string &filename) {
    crypto::md_ctx_t ctx {EVP_MD_CTX_create()};
    if (!ctx) {
      return std::nullopt;
    }

    if (!EVP_DigestInit_ex(ctx.get(), EVP_sha256(), nullptr)) {
      return std::nullopt;
    }

    // Read file and update calculated SHA
    char buf[1024 * 16];
    std::ifstream file(filename, std::ifstream::binary);
    while (file.good()) {
      file.read(buf, sizeof(buf));
      if (!EVP_DigestUpdate(ctx.get(), buf, file.gcount())) {
        return std::nullopt;
      }
    }
    file.close();

    unsigned char result[SHA256_DIGEST_LENGTH];
    if (!EVP_DigestFinal_ex(ctx.get(), result, nullptr)) {
      return std::nullopt;
    }

    // Transform byte-array to string
    std::stringstream ss;
    ss << std::hex << std::setfill('0');
    for (const auto &byte : result) {
      ss << std::setw(2) << (int) byte;
    }
    return ss.str();
  }

  /**
   * @brief Calculate the CRC-32 checksum for a string.
   *
   * @param input Bytes to include in the checksum.
   * @return CRC-32 value for the input bytes.
   */
  uint32_t calculate_crc32(const std::string &input) {
    boost::crc_32_type result;
    result.process_bytes(input.data(), input.length());
    return result.checksum();
  }

  std::tuple<std::string, std::string> calculate_app_id(const std::string &app_name, std::string app_image_path, int index) {
    // Generate id by hashing name with image data if present
    std::vector<std::string> to_hash;
    to_hash.push_back(app_name);
    auto file_path = validate_app_image_path(app_image_path);
    if (file_path != DEFAULT_APP_IMAGE_PATH) {
      auto file_hash = calculate_sha256(file_path);
      if (file_hash) {
        to_hash.push_back(file_hash.value());
      } else {
        // Fallback to just hashing image path
        to_hash.push_back(file_path);
      }
    }

    // Create combined strings for hash
    std::stringstream ss;
    for_each(to_hash.begin(), to_hash.end(), [&ss](const std::string &s) {
      ss << s;
    });
    auto input_no_index = ss.str();
    ss << index;
    auto input_with_index = ss.str();

    // CRC32 then truncate to signed 32-bit range due to client limitations
    auto id_no_index = std::to_string(abs((int32_t) calculate_crc32(input_no_index)));
    auto id_with_index = std::to_string(abs((int32_t) calculate_crc32(input_with_index)));

    return std::make_tuple(id_no_index, id_with_index);
  }

  /**
   * @brief Parse serialized text into the corresponding runtime representation.
   */
  std::optional<proc::proc_t> parse(const std::string &file_name) {
    pt::ptree tree;

    try {
      pt::read_json(file_name, tree);

      auto &apps_node = tree.get_child("apps"s);
      auto &env_vars = tree.get_child("env"s);

      auto this_env = boost::this_process::environment();

#ifdef _WIN32
      // $(SUNSHINE_ROOT) in apps.json = the install directory, so default
      // apps can reference bundled scripts without hardcoding install paths
      // (prep-cmds inherit their working dir from the executable, which for
      // powershell.exe would be System32).
      {
        wchar_t module_path[MAX_PATH];
        if (GetModuleFileNameW(nullptr, module_path, MAX_PATH) != 0) {
          this_env["SUNSHINE_ROOT"] = std::filesystem::path(module_path).parent_path().string();
        }
      }
#endif

      for (auto &[name, val] : env_vars) {
        this_env[name] = parse_env_val(this_env, val.get_value<std::string>());
      }

      std::set<std::string> ids;
      std::vector<proc::ctx_t> apps;
      int i = 0;
      for (auto &[_, app_node] : apps_node) {
        proc::ctx_t ctx;

        auto prep_nodes_opt = app_node.get_child_optional("prep-cmd"s);
        auto detached_nodes_opt = app_node.get_child_optional("detached"s);
        auto exclude_global_prep = app_node.get_optional<bool>("exclude-global-prep-cmd"s);
        auto output = app_node.get_optional<std::string>("output"s);
        auto name = parse_env_val(this_env, app_node.get<std::string>("name"s));
        auto cmd = app_node.get_optional<std::string>("cmd"s);
        auto image_path = app_node.get_optional<std::string>("image-path"s);
        auto working_dir = app_node.get_optional<std::string>("working-dir"s);
        auto elevated = app_node.get_optional<bool>("elevated"s);
        auto auto_detach = app_node.get_optional<bool>("auto-detach"s);
        auto wait_all = app_node.get_optional<bool>("wait-all"s);
        auto exit_timeout = app_node.get_optional<int>("exit-timeout"s);
        auto nova_exe = app_node.get_optional<std::string>("nova-exe"s);
        auto steam_appid = app_node.get_optional<std::uint32_t>("nova-steam-appid"s);

        std::vector<proc::cmd_t> prep_cmds;
        if (!exclude_global_prep.value_or(false)) {
          prep_cmds.reserve(config::sunshine.prep_cmds.size());
          for (auto &prep_cmd : config::sunshine.prep_cmds) {
            auto do_cmd = parse_env_val(this_env, prep_cmd.do_cmd);
            auto undo_cmd = parse_env_val(this_env, prep_cmd.undo_cmd);

            prep_cmds.emplace_back(
              std::move(do_cmd),
              std::move(undo_cmd),
              std::move(prep_cmd.elevated)
            );
          }
        }

        if (prep_nodes_opt) {
          auto &prep_nodes = *prep_nodes_opt;

          prep_cmds.reserve(prep_cmds.size() + prep_nodes.size());
          for (auto &[_, prep_node] : prep_nodes) {
            auto do_cmd = prep_node.get_optional<std::string>("do"s);
            auto undo_cmd = prep_node.get_optional<std::string>("undo"s);
            auto elevated = prep_node.get_optional<bool>("elevated");

            prep_cmds.emplace_back(
              parse_env_val(this_env, do_cmd.value_or("")),
              parse_env_val(this_env, undo_cmd.value_or("")),
              std::move(elevated.value_or(false))
            );
          }
        }

        std::vector<std::string> detached;
        if (detached_nodes_opt) {
          auto &detached_nodes = *detached_nodes_opt;

          detached.reserve(detached_nodes.size());
          for (auto &[_, detached_val] : detached_nodes) {
            detached.emplace_back(parse_env_val(this_env, detached_val.get_value<std::string>()));
          }
        }

        if (output) {
          ctx.output = parse_env_val(this_env, *output);
        }

        if (cmd) {
          ctx.cmd = parse_env_val(this_env, *cmd);
        }

        if (working_dir) {
          ctx.working_dir = parse_env_val(this_env, *working_dir);
#ifdef _WIN32
          // The working directory, unlike the command itself, should not be quoted
          // when it contains spaces. Unlike POSIX, Windows forbids quotes in paths,
          // so we can safely strip them all out here to avoid confusing the user.
          boost::erase_all(ctx.working_dir, "\"");
#endif
        }

        if (image_path) {
          ctx.image_path = parse_env_val(this_env, *image_path);
        }

        ctx.elevated = elevated.value_or(false);
        ctx.auto_detach = auto_detach.value_or(true);
        ctx.wait_all = wait_all.value_or(true);
        ctx.exit_timeout = std::chrono::seconds {exit_timeout.value_or(5)};
        if (nova_exe) {
          ctx.nova_exe = parse_env_val(this_env, *nova_exe);
        }
        ctx.steam_appid = steam_appid.value_or(0);
        ctx.vd_share_profile = app_node.get<bool>("nova-vd-share-profile"s, false);
        ctx.vd_steam = app_node.get<std::string>("nova-vd-steam"s, "");
        if (ctx.vd_steam != "restart" && ctx.vd_steam != "refuse" && ctx.vd_steam != "desktop") {
          ctx.vd_steam.clear();
        }
        // The launcher kind and performance profile come from the same rules the Nova API uses.
        {
          nlohmann::json view = nlohmann::json::object();
          view["cmd"] = ctx.cmd;
          view["nova-exe"] = ctx.nova_exe;
          view["nova-source"] = app_node.get<std::string>("nova-source"s, "");
          if (auto perf = app_node.get_child_optional("nova-perf"s)) {
            view["nova-perf"] = {
              {"fps_cap", perf->get<int>("fps_cap"s, 0)},
              {"fsr", perf->get<int>("fsr"s, 0)},
              {"vkbasalt", perf->get<bool>("vkbasalt"s, false)},
              {"vkbasalt_cas", perf->get<int>("vkbasalt_cas"s, nova_perf::DEFAULT_CAS)},
              {"mangohud", perf->get<bool>("mangohud"s, false)},
              {"bitrate_kbps", perf->get<int>("bitrate_kbps"s, 0)},
              {"power", perf->get<std::string>("power"s, "default")},
              {"gamepad", perf->get<std::string>("gamepad"s, "")},
            };
          } else if (auto compat = app_node.get_child_optional("nova-compat"s)) {
            view["nova-compat"] = {
              {"fsr", compat->get<int>("fsr"s, 0)},
              {"fps_cap", compat->get<int>("fps_cap"s, 0)},
              {"mangohud", compat->get<bool>("mangohud"s, false)},
            };
          }
          ctx.perf = nova_perf::for_app(view);
          ctx.launcher = nova_perf::launcher_of(view);
        }
        if (auto compat = app_node.get_child_optional("nova-compat"s)) {
          ctx.compat.prefix = compat->get<std::string>("prefix"s, "");
          ctx.compat.fsr = compat->get<int>("fsr"s, 0);
          ctx.compat.fps_cap = compat->get<int>("fps_cap"s, 0);
          ctx.compat.mangohud = compat->get<bool>("mangohud"s, false);
          ctx.compat.proton_version = compat->get<std::string>("proton_version"s, "");
          if (auto extra = compat->get_child_optional("extra_env"s)) {
            for (auto &[_, kv] : *extra) {
              ctx.compat.extra_env.emplace_back(kv.get_value<std::string>());
            }
          }
        }

        auto possible_ids = calculate_app_id(name, ctx.image_path, i++);
        if (ids.count(std::get<0>(possible_ids)) == 0) {
          // Avoid using index to generate id if possible
          ctx.id = std::get<0>(possible_ids);
        } else {
          // Fallback to include index on collision
          ctx.id = std::get<1>(possible_ids);
        }
        ids.insert(ctx.id);

        ctx.name = std::move(name);
        ctx.prep_cmds = std::move(prep_cmds);
        ctx.detached = std::move(detached);

        apps.emplace_back(std::move(ctx));
      }

      return proc::proc_t {
        std::move(this_env),
        std::move(apps)
      };
    } catch (std::exception &e) {
      BOOST_LOG(error) << e.what();
    }

    return std::nullopt;
  }

  /**
   * @brief Refresh cached platform state from the operating system.
   */
  void refresh(const std::string &file_name) {
    auto proc_opt = proc::parse(file_name);

    if (proc_opt) {
      proc.replace_apps(std::move(*proc_opt));
    }
  }
}  // namespace proc
