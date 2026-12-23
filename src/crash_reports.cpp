/**
 * @file src/crash_reports.cpp
 * @brief Storage and rate limiting for client crash/error reports.
 */
// standard includes
#include <algorithm>
#include <deque>
#include <format>
#include <fstream>
#include <map>
#include <mutex>
#include <random>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <vector>

// local includes
#include "crash_reports.h"
#include "platform/common.h"

namespace fs = std::filesystem;

namespace crash_reports {
  namespace {
    const std::regex kName {R"(^\d{8}-\d{6}-\d{3}-[0-9a-f]{6}\.json$)"};

    std::vector<fs::path> report_files(const fs::path &dir) {
      std::vector<fs::path> files;
      std::error_code ec;
      for (const auto &e : fs::directory_iterator(dir, ec)) {
        if (std::regex_match(e.path().filename().string(), kName)) {
          files.push_back(e.path());
        }
      }
      // Names start with the UTC time, so name order is age order.
      std::ranges::sort(files);
      return files;
    }

    std::string summary_text(const nlohmann::json &j, const char *key, std::size_t max = 200) {
      if (!j.contains(key) || !j[key].is_string()) {
        return {};
      }
      auto s = j[key].get<std::string>();
      if (const auto nl = s.find('\n'); nl != std::string::npos) {
        s.resize(nl);
      }
      if (s.size() > max) {
        // Cut between characters: half of one is invalid UTF-8, and the JSON reply would throw on it.
        while (max > 0 && (static_cast<unsigned char>(s[max]) & 0xC0) == 0x80) {
          --max;
        }
        s.resize(max);
      }
      return s;
    }
  }  // namespace

  fs::path dir() {
    return platf::appdata() / "crash-reports";
  }

  bool allow(const std::string &device, std::chrono::steady_clock::time_point now) {
    static std::mutex mutex;
    static std::map<std::string, std::deque<std::chrono::steady_clock::time_point>> sent;
    std::scoped_lock lock(mutex);
    auto &times = sent[device];
    while (!times.empty() && now - times.front() >= kWindow) {
      times.pop_front();
    }
    if (times.size() >= kPerWindow) {
      return false;
    }
    times.push_back(now);
    return true;
  }

  std::string store(const fs::path &dir, std::string_view body, const std::string &device, std::chrono::system_clock::time_point now) {
    if (body.size() > kMaxBytes) {
      throw std::invalid_argument("report too large");
    }
    auto report = nlohmann::json::parse(body, nullptr, false);
    if (!report.is_object()) {
      throw std::invalid_argument("report must be a JSON object");
    }
    // The host's own facts win over anything the client put under these keys.
    const auto ms = std::chrono::floor<std::chrono::milliseconds>(now);
    report["received_at"] = std::format("{:%FT%TZ}", ms);
    report["client_name"] = device;

    static std::mt19937 rng {std::random_device {}()};
    static std::mutex rng_mutex;
    unsigned suffix;
    {
      std::scoped_lock lock(rng_mutex);
      suffix = rng() & 0xffffff;
    }
    const auto secs = std::chrono::floor<std::chrono::seconds>(now);
    const auto name = std::format("{:%Y%m%d-%H%M%S}-{:03}-{:06x}.json", secs, (ms - secs).count(), suffix);

    fs::create_directories(dir);
    {
      std::ofstream out(dir / name, std::ios::binary | std::ios::trunc);
      out << report.dump(2);
      if (!out) {
        throw std::runtime_error("couldn't write the report");
      }
    }
    auto files = report_files(dir);
    for (std::size_t i = 0; i + kKeepFiles < files.size(); ++i) {
      std::error_code ec;
      fs::remove(files[i], ec);
    }
    return name;
  }

  nlohmann::json list(const fs::path &dir) {
    auto out = nlohmann::json::array();
    auto files = report_files(dir);
    for (auto it = files.rbegin(); it != files.rend(); ++it) {
      std::ifstream in(*it, std::ios::binary);
      const auto j = nlohmann::json::parse(in, nullptr, false);
      if (!j.is_object()) {
        continue;
      }
      out.push_back({
        {"file", it->filename().string()},
        {"received_at", summary_text(j, "received_at")},
        {"client_name", summary_text(j, "client_name")},
        {"kind", summary_text(j, "kind")},
        {"app_version", summary_text(j, "app_version")},
        {"device", summary_text(j, "device")},
        {"android", summary_text(j, "android")},
        {"message", summary_text(j, "message")},
      });
    }
    return out;
  }

  std::optional<std::string> read(const fs::path &dir, const std::string &name) {
    if (!std::regex_match(name, kName)) {
      return std::nullopt;
    }
    std::ifstream in(dir / name, std::ios::binary);
    if (!in) {
      return std::nullopt;
    }
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
  }
}  // namespace crash_reports
