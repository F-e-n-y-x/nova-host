/**
 * @file src/process.h
 * @brief Declarations for the startup and shutdown of the apps started by a streaming Session.
 */
#pragma once

#ifndef __kernel_entry
  /**
   * @def __kernel_entry
   * @brief Macro for kernel entry.
   */
  #define __kernel_entry
#endif

// standard includes
#include <atomic>
#include <cstdint>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>

// local includes
#include "app_processes.h"
#include "config.h"
#include "nova_compat.h"
#include "nova_perf.h"
#include "platform/common.h"
#include "rtsp.h"
#include "src/boost_process_compat.h"
#include "utility.h"

/**
 * @def DEFAULT_APP_IMAGE_PATH
 * @brief Macro for DEFAULT APP IMAGE PATH.
 */
#define DEFAULT_APP_IMAGE_PATH SUNSHINE_ASSETS_DIR "/box.png"

namespace proc {
  /**
   * @brief Boost.Process pipe stream used for child-process I/O.
   */
  using file_t = util::safe_ptr_v2<FILE, int, fclose>;

  /**
   * @brief Parsed command arguments used when launching a child process.
   */
  typedef config::prep_cmd_t cmd_t;

  /**
   * pre_cmds -- guaranteed to be executed unless any of the commands fail.
   * detached -- commands detached from Sunshine
   * cmd -- Runs indefinitely until:
   *    No session is running and a different set of commands it to be executed
   *    Command exits
   * working_dir -- the process working directory. This is required for some games to run properly.
   * cmd_output --
   *    empty    -- The output of the commands are appended to the output of sunshine
   *    "null"   -- The output of the commands are discarded
   *    filename -- The output of the commands are appended to filename
   */
  struct ctx_t {
    std::vector<cmd_t> prep_cmds;  ///< Prep cmds.

    /**
     * Some applications, such as Steam, either exit quickly, or keep running indefinitely.
     *
     * Apps that launch normal child processes and terminate will be handled by the process
     * grouping logic (wait_all). However, apps that launch child processes indirectly or
     * into another process group (such as UWP apps) can only be handled by the auto-detach
     * heuristic which catches processes that exit 0 very quickly, but we won't have proper
     * process tracking for those.
     *
     * For cases where users just want to kick off a background process and never manage the
     * lifetime of that process, they can use detached commands for that.
     */
    std::vector<std::string> detached;

    std::string name;  ///< Human-readable name for this item.
    std::string cmd;  ///< Command line used to launch the application.
    std::string working_dir;  ///< Working dir.
    std::string output;  ///< Captured output from the launched process.
    std::string image_path;  ///< Image path.
    std::string id;  ///< Stable identifier for the configured application.
    bool elevated;  ///< Whether the process should be launched elevated.
    bool auto_detach;  ///< Whether the process should detach automatically.
    bool wait_all;  ///< Whether Sunshine waits for all child processes.
    std::chrono::seconds exit_timeout;  ///< Exit timeout.
    std::string nova_exe;  ///< Game executable checked before launch ("nova-exe"), or empty.
    std::uint32_t steam_appid = 0;  ///< Matched Steam app id ("nova-steam-appid"), or 0.
    nova_compat::options_t compat;  ///< Windows compatibility options ("nova-compat").
    bool vd_share_profile = false;  ///< Nova: on a virtual display, keep the desktop's browser profile and D-Bus ("nova-vd-share-profile").
    std::string vd_steam;  ///< Nova: "restart", "refuse" or "desktop" for a Steam already open on another display ("nova-vd-steam"); empty = virtual_display_steam.
    nova_perf::profile_t perf;  ///< Performance profile ("nova-perf", or the legacy "nova-compat" fields).
    nova_perf::launcher_e launcher = nova_perf::launcher_e::command;  ///< How the app starts.
  };

  /**
   * @brief Tracks launched child processes and terminates them during shutdown.
   */
  /**
   * @brief An atomic that proc_t can still be moved with (proc::parse() returns one by value).
   *
   * @tparam T Value type.
   */
  template<class T>
  class movable_atomic_t {
  public:
    movable_atomic_t(T value = {}):
        value_ {value} {
    }

    movable_atomic_t(movable_atomic_t &&other) noexcept:
        value_ {other.value_.load()} {
    }

    movable_atomic_t &operator=(movable_atomic_t &&other) noexcept {
      value_ = other.value_.load();
      return *this;
    }

    movable_atomic_t &operator=(T value) {
      value_ = value;
      return *this;
    }

    operator T() const {
      return value_.load();
    }

  private:
    std::atomic<T> value_;
  };

  /**
   * @brief A recursive mutex that proc_t can still be moved with (a moved-to proc_t gets a fresh one).
   */
  struct movable_mutex_t: std::recursive_mutex {
    movable_mutex_t() = default;

    movable_mutex_t(movable_mutex_t &&) noexcept {
    }

    movable_mutex_t &operator=(movable_mutex_t &&) noexcept {
      return *this;
    }
  };

  /**
   * @brief Nova: the controller choice handed to platf::virtualhid::set_app_gamepad() for an app.
   *
   * @param setting The app's `nova-perf` gamepad ("" = auto).
   * @param launcher How the app starts.
   * @return The setting; else "game" (an Xbox pad) for games Nova starts itself, "" for Steam games
   *         and the desktop (the client-based choice).
   */
  std::string_view app_gamepad_choice(const std::string &setting, nova_perf::launcher_e launcher);

  class proc_t {
  public:
    KITTY_DEFAULT_CONSTR_MOVE_THROW(proc_t)

    /**
     * @brief Construct a process manager.
     *
     * @param env Environment used when launching processes.
     * @param apps Application launch contexts.
     */
    proc_t(
      boost::process::v1::environment &&env,
      std::vector<ctx_t> &&apps
    ):
        _app_id(0),
        _env(std::move(env)),
        _apps(std::move(apps)) {
    }

    /**
     * @brief Launch the configured application process.
     *
     * @param app_id App ID.
     * @param launch_session Launch session.
     * @return Process exit code or launch error status.
     */
    int execute(int app_id, std::shared_ptr<rtsp_stream::launch_session_t> launch_session);

    /**
     * @brief User-facing reason the last execute() call failed, if it knows one.
     *
     * @return Message such as a missing game file, or empty for a generic failure.
     */
    const std::string &last_error() const;

    /**
     * @return `_app_id` if a process is running, otherwise returns `0`
     */
    int running();

    /**
     * @brief Nova: end the app when its game has exited and only Wine/Proton helpers keep it alive.
     *
     * Reads every process on the machine, so only the app watcher calls it, every few seconds.
     * running() must stay cheap: the thread that carries a stream's input asks it all the time.
     *
     * @return True when the app was ended.
     */
    bool end_lingering_game();

    ~proc_t();

    /**
     * @brief Return the configured applications.
     *
     * @return Immutable application list owned by the process manager.
     */
    const std::vector<ctx_t> &get_apps() const;
    /**
     * @brief Return the configured applications.
     *
     * @return Mutable application list owned by the process manager.
     */
    std::vector<ctx_t> &get_apps();
    /**
     * @brief Get app image.
     *
     * @param app_id App ID.
     * @return Validated image path for the requested application.
     */
    std::string get_app_image(int app_id);
    /**
     * @brief Get last run app name.
     *
     * @return Name of the most recently launched application.
     */
    std::string get_last_run_app_name();
    /**
     * @brief Terminate the launched application process.
     */
    void terminate();

    /**
     * @brief The running game's stream bitrate cap from its performance profile (Nova).
     *
     * @return Cap in kbps, or 0 when nothing runs or the game has no cap.
     */
    int running_bitrate_cap() const;

    /**
     * @brief When the running app was started (Nova).
     *
     * @return Unix time in seconds, or 0 when nothing was launched.
     */
    std::int64_t started_at() const;

    /**
     * @brief Take a freshly parsed app list, keeping track of the app that runs now (Nova).
     *
     * Replacing the whole proc_t (as a plain move did) forgot the running app's process: a
     * library scan or an edit in the web UI while a game ran made Nova think it had exited.
     *
     * @param parsed Result of parse().
     */
    void replace_apps(proc_t &&parsed);

    /**
     * @brief Whether execute() is starting an app right now (Nova: the idle watcher leaves it alone).
     *
     * @return True during execute().
     */
    bool executing() const;

    /**
     * @brief Nova: the app is being ended (terminate() runs); it no longer counts as running.
     * @return True while terminate() runs.
     */
    bool ending() const;

    /**
     * @brief Nova: whether Nova can see the running app's processes.
     *
     * False when the command exited at once and the app is treated as detached (auto-detach), so
     * Nova can't tell when it closes; it counts as running until it is quit.
     *
     * @return True for a tracked app (and for the Desktop entries).
     */
    bool tracked() const;

  private:
    /**
     * @brief Put back the variables the previous launch's performance profile replaced.
     */
    void undo_perf_env();

    /**
     * @brief Set the running app's performance-profile variables, undoing the previous launch's first.
     */
    void apply_perf_env();

    /// Nova: one thread at a time starts, checks or ends the app. running() doesn't wait for it.
    movable_mutex_t _mutex;
    movable_atomic_t<int> _app_id;
    std::string _last_error;

    boost::process::v1::environment _env;
    std::map<std::string, std::optional<std::string>> _vd_base_env;  ///< Desktop values of the variables a virtual-display launch overrides.
    /// Performance variables the last launch overrode, with their earlier values (nullopt = unset).
    std::vector<std::pair<std::string, std::optional<std::string>>> _perf_saved;
    std::vector<ctx_t> _apps;
    ctx_t _app;
    std::chrono::steady_clock::time_point _app_launch_time;
    movable_atomic_t<std::int64_t> _app_started_at {0};  ///< Nova: Unix time the running app was started, 0 when none.
    movable_atomic_t<bool> _executing {false};  ///< Nova: execute() is running.

    movable_atomic_t<bool> _ending {false};  ///< Nova: terminate() is running.
    movable_atomic_t<bool> _detached {false};  ///< Nova: the command exited at once and the app is treated as detached.
    app_processes::linger_t _linger;  ///< Nova: notices a game that exited while Wine/Proton helpers linger.

    /**
     * @brief Nova: make the app open on the virtual display it is launched on (see vd_app_launch.h):
     * its own browser/Electron profile and the desktop session's private D-Bus, unless the app
     * sets "nova-vd-share-profile".
     *
     * @param vd_session_dir The virtual display's desktop session directory (may be empty), or
     *        nullopt when no virtual display runs.
     */
    void adapt_for_virtual_display(const std::optional<std::string> &vd_session_dir);

    /**
     * @brief Nova: a Steam launch on a virtual display while Steam runs on another display would
     * open the game there. Close that Steam (virtual_display_steam = restart) so the launch starts
     * it on the virtual display, or refuse the launch, or leave it be.
     *
     * @return Why the launch is refused, or nullopt to go ahead.
     */
    std::optional<std::string> move_steam_to_virtual_display();

    /**
     * @brief Nova: the environment of an app launched on the desktop (the virtual-display variables put back).
     * @return The environment.
     */
    boost::process::v1::environment desktop_env();

    std::string _steam_moved;  ///< Nova: the Steam command (steam_prefix()) moved to the virtual display, to start on the desktop again afterwards; empty when none.

    // If no command associated with _app_id, yet it's still running
    bool placebo {};

    boost::process::v1::child _process;
    boost::process::v1::group _process_group;

    file_t _pipe;
    std::vector<cmd_t>::const_iterator _app_prep_it;
    std::vector<cmd_t>::const_iterator _app_prep_begin;
  };

  /**
   * @brief Calculate a stable id based on name and image data
   * @return Tuple of id calculated without index (for use if no collision) and one with.
   *
   * @param app_name App name.
   * @param app_image_path App image path.
   * @param index Zero-based index of the item being addressed.
   */
  std::tuple<std::string, std::string> calculate_app_id(const std::string &app_name, std::string app_image_path, int index);

  /**
   * @brief Prepare a configured command for execution.
   *
   * @param command Configured command line.
   * @return Command line with any package-specific launcher prefix applied.
   */
  std::string prepare_command(const std::string &command);

  bool check_valid_png(const std::filesystem::path &path);
  /**
   * @brief Validate app image path.
   *
   * @param app_image_path Candidate image path from the application configuration.
   * @return Existing PNG path, or the default application image when validation fails.
   */
  std::string validate_app_image_path(std::string app_image_path);
  /**
   * @brief Refresh cached platform state from the operating system.
   *
   * @param file_name File name.
   */
  void refresh(const std::string &file_name);
  /**
   * @brief Parse serialized text into the corresponding runtime representation.
   *
   * @param file_name File name.
   * @return Parsed value or parse status.
   */
  std::optional<proc::proc_t> parse(const std::string &file_name);

  /**
   * @brief Initialize proc functions
   * @return Unique pointer to `deinit_t` to manage cleanup
   */
  std::unique_ptr<platf::deinit_t> init();

  /**
   * @brief Terminates all child processes in a process group.
   * @param proc The child process itself.
   * @param group The group of all children in the process tree.
   * @param exit_timeout The timeout to wait for the process group to gracefully exit.
   */
  void terminate_process_group(boost::process::v1::child &proc, boost::process::v1::group &group, std::chrono::seconds exit_timeout);

  /**
   * @brief Wait for an undo command; one that hands a link to Steam only for a limited time.
   * @param child The running undo command.
   * @param command Its command line.
   * @param timeout Longest wait for a Steam link.
   * @param ec Error of the wait, clear on success and when the time is up.
   * @return `true` when the command ended and its exit code can be read.
   */
  bool wait_for_undo_command(boost::process::v1::child &child, const std::string &command, std::chrono::milliseconds timeout, std::error_code &ec);

  /**
   * @brief Ask the user's running Steam client to close.
   *
   * @param steam_cmd The Steam command (vd_app_launch::steam_prefix()).
   * @param env The desktop's environment.
   * @return The error when the request couldn't be started.
   */
  std::error_code close_steam(const std::string &steam_cmd, boost::process::v1::environment &env);

  /**
   * @brief Start Steam on the desktop again once the old client is gone. Never waits: a client that
   * is still closing is watched in the background.
   *
   * @param steam_cmd The Steam command.
   * @param env The desktop's environment.
   * @param old_pid The client that is closing, or 0.
   */
  void restore_desktop_steam(const std::string &steam_cmd, boost::process::v1::environment env, int old_pid);

  extern proc_t proc;
}  // namespace proc
