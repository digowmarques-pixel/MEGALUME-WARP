// Automatic updates, the system side: downloads (Windows: WinHTTP, with the
// system's proxy settings; elsewhere: curl), checking for a newer version in
// the background, and starting the installer. The decisions (which version,
// which address, whether a file is intact) are in core/update.h.
#pragma once

#include "core/update.h"

#include <atomic>
#include <functional>
#include <mutex>
#include <string>
#include <thread>

namespace lumen::platform {

// GET over HTTPS. progress(received, total or 0) returns false to cancel.
bool httpGet(const std::string &url, std::string &body, std::string &err, size_t maxBytes,
             const std::function<bool(size_t, size_t)> &progress = nullptr);

// Whether this copy can update itself: Windows, the public build (the internal
// ASIO one would be replaced by one without ASIO) and installed by the
// installer (a portable copy is updated by hand). `why` says what is missing.
bool canSelfUpdate(std::string *why = nullptr);

// Starts the installer of a new version silently, as administrator (Windows
// asks), in update mode: it waits for Lumen to close and opens it again.
// False when it did not start (the permission was refused, for one).
bool startUpdateInstaller(const std::string &installer, std::string &err);

// The update window's worker: one job at a time on its own thread.
class Updater {
public:
  enum class State { Idle, Checking, UpToDate, Available, Downloading, Ready, Failed };
  struct Status {
    State state = State::Idle;
    UpdateInfo info;         // the newest version (Available and later)
    size_t received = 0, total = 0;
    std::string error;       // Failed
    std::string installer;   // Ready: the checked installer on disk
    double finishedAt = 0;   // when the last check ended (seconds, the app's clock)
  };

  explicit Updater(std::string currentVersion) : current_(std::move(currentVersion)) {}
  ~Updater();
  Updater(const Updater &) = delete;
  Updater &operator=(const Updater &) = delete;

  // Looks for a newer version (nothing if a job is running).
  void check(double now);
  // Downloads and checks the newest version found (needs Available).
  void download();
  void cancel(); // stops a download
  Status status() const;
  bool busy() const { return busy_; }

private:
  void start(std::function<void()> job);
  std::string current_;
  mutable std::mutex m_;
  Status s_;
  std::thread worker_;
  std::atomic<bool> busy_{false}, cancel_{false};
};

} // namespace lumen::platform
