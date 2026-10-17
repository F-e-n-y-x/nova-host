/**
 * @file src/crash_reports.h
 * @brief Crash and error reports sent by paired Nebula clients (POST /nova/v1/reports).
 *
 * Each report is one JSON object stored as its own file under <config dir>/crash-reports, newest
 * kept, oldest pruned. Nothing leaves the host; the web UI (Logs page) and a shell can read them.
 */
#pragma once

// standard includes
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

// lib includes
#include <nlohmann/json.hpp>

namespace crash_reports {
  constexpr std::size_t kMaxBytes = 256 * 1024;  ///< Largest report body accepted.
  constexpr std::size_t kKeepFiles = 100;  ///< Reports kept on disk; older ones are deleted.
  constexpr int kPerWindow = 20;  ///< Reports one device may send per kWindow.
  constexpr std::chrono::minutes kWindow {10};

  /** @brief <config dir>/crash-reports. */
  std::filesystem::path dir();

  /**
   * @brief Rate limit: true when @p device may send another report at @p now (counts it).
   */
  bool allow(const std::string &device, std::chrono::steady_clock::time_point now);

  /**
   * @brief Validate @p body (a JSON object of at most kMaxBytes), stamp it with the receive time
   *        and the host's name for the device, write it to @p dir and prune old reports.
   * @return The new file name.
   * @throws std::invalid_argument when the body is too large or not a JSON object.
   */
  std::string store(const std::filesystem::path &dir, std::string_view body, const std::string &device, std::chrono::system_clock::time_point now);

  /** @brief Short summaries of the stored reports, newest first. */
  nlohmann::json list(const std::filesystem::path &dir);

  /** @brief One stored report by its file name; nullopt for an unknown or malformed name. */
  std::optional<std::string> read(const std::filesystem::path &dir, const std::string &name);
}  // namespace crash_reports
