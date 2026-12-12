// Automatic updates: each release on GitHub carries lumen-update.json (the
// version, the installer's address, size and SHA-512). Lumen reads it, offers
// the newer version, downloads the installer, checks it and installs it with
// one click. This part has no network or window code (the tests use it).
#pragma once

#include <cstddef>
#include <string>

namespace lumen {

// Where the releases are. Moving the repository means changing these two
// addresses (and publishing a version with them from the old place first).
constexpr const char *kUpdateManifestUrl =
    "https://github.com/digowmarques-pixel/MEGALUME-WARP/releases/latest/download/lumen-update.json";
constexpr const char *kReleasesPageUrl = "https://github.com/digowmarques-pixel/MEGALUME-WARP/releases/latest";

struct UpdateInfo {
  std::string version; // "0.10.53"
  std::string url;     // the installer (Lumen-V-setup.exe)
  std::string sha512;  // 128 hex digits, lower case
  long long size = 0;  // bytes
  std::string notes;   // what changed (shown before updating)
};

// Reads lumen-update.json. False (with a reason) for anything incomplete or
// not from the project's own releases.
bool parseUpdateManifest(const std::string &json, UpdateInfo &out, std::string &err);
std::string makeUpdateManifest(const UpdateInfo &u); // what the release workflow writes

// "0.10.53" vs "0.10.9": by numbers. Negative, zero or positive like strcmp;
// a version that is not numbers compares as equal (never offered).
int compareVersions(const std::string &a, const std::string &b);
bool isNewerVersion(const std::string &candidate, const std::string &current);

// Only files from the project's own GitHub releases (https) are downloaded.
bool trustedUpdateUrl(const std::string &url);

std::string sha512Hex(const void *data, size_t size);
// The downloaded installer matches the manifest (size and SHA-512).
bool verifyUpdateFile(const std::string &data, const UpdateInfo &u, std::string &err);

// Written just before the installer runs, read at the next start: the same
// project opens again, with the outputs as they were.
struct UpdateRelaunch {
  std::string project;    // empty: a new project
  bool outputs = false;   // the outputs were open
  std::string toVersion;  // the version being installed
  long long writtenAt = 0; // seconds since 1970 (an old leftover is ignored)
};
std::string relaunchToJson(const UpdateRelaunch &r);
bool relaunchFromJson(const std::string &json, UpdateRelaunch &out);

} // namespace lumen
