/**
 * @file src/host_info.h
 * @brief Host facts for the web UI: hardware/encoder summary, displays, audio sinks,
 *        desktop preview and the setup-doctor health checks.
 */
#pragma once

// standard includes
#include <filesystem>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// lib includes
#include <nlohmann/json.hpp>

// local includes
#include "platform/common.h"

namespace host_info {

  /**
   * @brief Severity of a health check.
   */
  enum class health_status_e {
    ok,  ///< Working as expected.
    warn,  ///< Works, but something is degraded or needs attention.
    error,  ///< Broken; streaming or a feature won't work.
  };

  /**
   * @brief How the web UI can help fix a failed check.
   */
  enum class fix_kind_e {
    none,  ///< No fix to offer.
    command,  ///< A shell command the user can run.
    setting,  ///< A setting key to change in the web UI.
    doc,  ///< A documentation link.
  };

  /**
   * @brief One setup-doctor result.
   */
  struct health_check_t {
    std::string id;  ///< Stable identifier, e.g. `encoder`.
    health_status_e status = health_status_e::ok;  ///< Result severity.
    std::string title;  ///< Short headline.
    std::string detail;  ///< One-sentence explanation.
    fix_kind_e fix_kind = fix_kind_e::none;  ///< Kind of fix offered.
    std::string fix_value;  ///< Command, setting key or URL for the fix.
  };

  /**
   * @brief Everything the health rules look at, gathered separately so the rules stay testable.
   */
  struct health_probes_t {
    bool encoder_probed = false;  ///< Whether an encoder has been selected.
    std::string encoder_name;  ///< Chosen encoder family, e.g. `nvenc` or `software`.
    std::string encoder_setting;  ///< The `encoder` setting; empty means pick automatically.
    std::string capture_method;  ///< Capture backend, e.g. `nvfbc`.
    std::optional<bool> zero_copy;  ///< Whether frames stay on the GPU; unknown when empty.
    std::string window_system;  ///< `x11`, `wayland`, `windows`, `macos` or `none`.
    bool clipboard_enabled = false;  ///< Whether clipboard sync is enabled in the config.
    bool xclip_found = false;  ///< Whether `xclip` is on PATH.
    bool wl_clipboard_found = false;  ///< Whether both `wl-copy` and `wl-paste` are on PATH.
    bool check_input_devices = false;  ///< Whether uinput/uhid checks apply on this platform.
    bool uinput_writable = false;  ///< Whether the host can open uinput for writing.
    bool uhid_writable = false;  ///< Whether the host can open uhid for writing.
    bool udev_rules_installed = false;  ///< Whether Nova's udev rules are installed.
    bool check_audio_server = false;  ///< Whether the sound-server check applies on this platform.
    bool audio_server_reachable = false;  ///< Whether PulseAudio/PipeWire answered.
    std::string virtual_display_problem;  ///< Why Virtual display streams get the desktop instead; empty when they work.
    bool app_running = false;  ///< Whether an app (and its prep commands) is active.
    std::vector<platf::capture_output_t> outputs;  ///< Display outputs.
    std::optional<bool> nvidia_drm_modeset;  ///< `nvidia-drm` modeset state; empty when not loaded.
    std::string origin_web_ui_allowed;  ///< `origin_web_ui_allowed` setting.
    bool check_wake_on_lan = false;  ///< Whether the Wake-on-LAN check applies on this platform.
    std::string wol_interface;  ///< Physical NIC that receives magic packets; empty when none was found.
    std::string wol_mac;  ///< Its MAC (what /serverinfo reports).
    bool ethtool_found = false;  ///< Whether `ethtool` is on PATH.
    std::optional<bool> wol_supported;  ///< NIC supports magic-packet wake; empty when unknown.
    std::optional<bool> wol_enabled;  ///< Magic-packet wake is enabled; empty when unknown.
    bool pcsleep_enabled = false;  ///< `pcsleep_enabled` setting.
    std::string can_suspend;  ///< logind CanSuspend: yes, challenge, no, na or unknown; empty when not checked.
    std::vector<std::string> exposed_files;  ///< Private files or folders still readable by other users after Nova tried to tighten them.
  };

  /**
   * @brief Turn gathered facts into health checks.
   *
   * @param probes Facts about the host.
   * @return Checks in display order.
   */
  std::vector<health_check_t> evaluate_health(const health_probes_t &probes);

  /**
   * @brief Gather health facts from the running host.
   *
   * @return Current facts.
   */
  health_probes_t collect_health_probes();

  /**
   * @brief Serialize checks for `/api/health`.
   *
   * @param checks Checks to serialize.
   * @return JSON array of check objects.
   */
  nlohmann::json health_to_json(const std::vector<health_check_t> &checks);

  /**
   * @brief Build the `/api/host/info` document.
   *
   * @return Host facts.
   */
  nlohmann::json host_info_json();

  /**
   * @brief Addresses a device can type in to add this host by hand: private LAN IPv4 addresses
   *        first, then Tailscale ones. Loopback, link-local, public and container-bridge
   *        (docker, veth, virbr, …) addresses are left out.
   *
   * @param interfaces (interface name, IP address) pairs, e.g. from getifaddrs().
   * @return JSON array of `{address, kind: lan|tailscale}`.
   */
  nlohmann::json pair_addresses_json(const std::vector<std::pair<std::string, std::string>> &interfaces);

  /**
   * @brief The addresses of pair_addresses_json() for this PC, with the port devices connect to.
   *
   * Told to paired devices, so they find this PC away from home without anybody typing an address.
   *
   * @param http_port GameStream HTTP port.
   * @return JSON array of `{address, kind: lan|tailscale, port}`.
   */
  nlohmann::json client_addresses_json(int http_port);

  /**
   * @brief Build the `/api/displays` document.
   *
   * @param outputs Display outputs to describe.
   * @return JSON array of outputs.
   */
  nlohmann::json displays_json(const std::vector<platf::capture_output_t> &outputs);

  /**
   * @brief Build the `/api/audio/sinks` document.
   *
   * @param sinks Sinks reported by the sound server.
   * @param configured Value of the `audio_sink` setting.
   * @return JSON object with a `sinks` array.
   */
  nlohmann::json audio_sinks_json(const std::vector<platf::sink_desc_t> &sinks, const std::string &configured);

  /**
   * @brief Downscale a BGRA frame to RGB with a box filter.
   *
   * @param frame Source frame.
   * @param max_width Largest output width; the frame is never upscaled.
   * @param out_width Receives the output width.
   * @param out_height Receives the output height.
   * @return Tightly packed RGB pixels.
   */
  std::vector<std::uint8_t> downscale_to_rgb(const platf::preview_frame_t &frame, int max_width, int &out_width, int &out_height);

  /**
   * @brief Encode RGB pixels as a baseline JPEG.
   *
   * @param rgb Tightly packed RGB pixels.
   * @param width Image width.
   * @param height Image height.
   * @param quality JPEG quality, 1–100.
   * @return JPEG bytes; empty on failure.
   */
  std::string encode_jpeg(const std::vector<std::uint8_t> &rgb, int width, int height, int quality);

  /**
   * @brief Fixed-window rate limiter.
   */
  class rate_limiter_t {
  public:
    /**
     * @brief Create a limiter.
     *
     * @param max_events Events allowed per window.
     * @param window Window length.
     */
    rate_limiter_t(int max_events, std::chrono::steady_clock::duration window);

    /**
     * @brief Try to take one slot.
     *
     * @param now Current time.
     * @return True when the event is allowed.
     */
    bool try_acquire(std::chrono::steady_clock::time_point now);

  private:
    std::mutex mutex;  ///< Guards the window state.
    int max_events;  ///< Events allowed per window.
    std::chrono::steady_clock::duration window;  ///< Window length.
    std::chrono::steady_clock::time_point window_start {};  ///< Start of the current window.
    int count = 0;  ///< Events in the current window.
  };

  /**
   * @brief Result of a preview request.
   */
  struct preview_result_t {
    std::string jpeg;  ///< JPEG bytes when successful.
    std::string error;  ///< Reason when unsuccessful.
    int http_status = 200;  ///< HTTP status to reply with.
  };

  /**
   * @brief Produce a JPEG preview of a display, rate-limited and cached for about a second.
   *
   * @param display Output name; empty for the configured or whole desktop.
   * @param width Requested width, clamped to 160–1280.
   * @return JPEG or an error with the HTTP status to use.
   */
  preview_result_t preview_jpeg(const std::string &display, int width);

  /**
   * @brief Health checks, cached for about ten seconds.
   *
   * @return Current checks.
   */
  std::vector<health_check_t> cached_health();

  /**
   * @brief A whole desktop the preview can show, besides the monitor outputs.
   */
  struct desktop_entry_t {
    std::string name;  ///< DISPLAY value, e.g. ":20"; what `/api/preview?display=` takes.
    std::string kind;  ///< `screen` (the main desktop without a monitor), `virtual` (Nova's Virtual display) or `other`.
    int width = 0;  ///< Width in pixels.
    int height = 0;  ///< Height in pixels.
    int fps = 0;  ///< Frame rate, 0 when unknown.
  };

  /**
   * @brief Display list of the web UI: the outputs (`kind` = `output`) followed by whole desktops.
   *
   * @param outputs Monitor outputs.
   * @param desktops Other desktops; a `screen` entry is left out while a monitor is connected.
   * @return JSON array.
   */
  nlohmann::json displays_json(const std::vector<platf::capture_output_t> &outputs, const std::vector<desktop_entry_t> &desktops);

  /**
   * @brief Whole desktops running now, cached for a few seconds.
   *
   * @return The main desktop, Nova's Virtual display and this user's other X11 desktops.
   */
  std::vector<desktop_entry_t> cached_desktops();

  /**
   * @brief Whether an address belongs to this PC.
   *
   * @param address IPv4 or IPv6 address, without a zone.
   * @return True when one of its network interfaces has it.
   */
  bool is_own_address(const std::string &address);

  /**
   * @brief Whether a Tailscale interface is up on this PC.
   *
   * @return True when there is one.
   */
  bool has_tailscale();

  /**
   * @brief The checks as JSON, each with `ignored`: the owner chose not to be reminded of it.
   *
   * @param checks Current checks.
   * @param ignored Check id to the status it had when ignored (`warn` or `error`). A warning that
   *        turned into an error is shown again.
   * @return JSON array.
   */
  nlohmann::json health_to_json(const std::vector<health_check_t> &checks, const nlohmann::json &ignored);

  /**
   * @brief Read the ignored checks.
   *
   * @param file JSON file; a missing or damaged one means nothing is ignored.
   * @return Object of check id to status.
   */
  nlohmann::json load_ignored_checks(const std::filesystem::path &file);

  /**
   * @brief Ignore a check, or show it again.
   *
   * @param file JSON file, created when needed.
   * @param check The check with its current status.
   * @param ignore False to show it again.
   * @return True when saved.
   */
  bool set_check_ignored(const std::filesystem::path &file, const health_check_t &check, bool ignore);

  /**
   * @brief Display outputs, cached for about two seconds.
   *
   * @return Current outputs.
   */
  std::vector<platf::capture_output_t> cached_outputs();

}  // namespace host_info
