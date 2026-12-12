#include "core/update.h"

#include <monocypher/monocypher-ed25519.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <vector>

namespace lumen {

namespace {

// "0.10.53" -> {0, 10, 53}; empty when anything else is in it.
std::vector<long> versionParts(const std::string &v) {
  std::vector<long> parts;
  long cur = -1;
  for (char c : v) {
    if (c >= '0' && c <= '9') {
      cur = (cur < 0 ? 0 : cur) * 10 + (c - '0');
      if (cur > 1000000) return {};
    } else if (c == '.' && cur >= 0) {
      parts.push_back(cur);
      cur = -1;
    } else {
      return {};
    }
  }
  if (cur < 0) return {};
  parts.push_back(cur);
  return parts;
}

std::string lower(std::string s) {
  for (char &c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

bool isHex(const std::string &s) {
  return std::all_of(s.begin(), s.end(), [](char c) { return std::isxdigit(static_cast<unsigned char>(c)) != 0; });
}

} // namespace

int compareVersions(const std::string &a, const std::string &b) {
  std::vector<long> x = versionParts(a), y = versionParts(b);
  if (x.empty() || y.empty()) return 0;
  for (size_t i = 0; i < std::max(x.size(), y.size()); ++i) {
    long p = i < x.size() ? x[i] : 0, q = i < y.size() ? y[i] : 0;
    if (p != q) return p < q ? -1 : 1;
  }
  return 0;
}

bool isNewerVersion(const std::string &candidate, const std::string &current) {
  return compareVersions(candidate, current) > 0;
}

bool trustedUpdateUrl(const std::string &url) {
  // GitHub takes the owner and repository names in any case.
  static const std::string prefix = "https://github.com/digowmarques-pixel/megalume-warp/releases/download/";
  if (url.size() <= prefix.size() || lower(url.substr(0, prefix.size())) != prefix) return false;
  // One tag and one file name after it: no "..", queries or other hosts in disguise.
  const std::string rest = url.substr(prefix.size());
  if (rest.find("..") != std::string::npos || rest.find_first_of("?#\\@ \t\r\n") != std::string::npos) return false;
  return std::count(rest.begin(), rest.end(), '/') == 1 && rest.front() != '/' && rest.back() != '/';
}

std::string sha512Hex(const void *data, size_t size) {
  uint8_t h[64];
  crypto_sha512(h, static_cast<const uint8_t *>(data), size);
  static const char *digits = "0123456789abcdef";
  std::string out;
  out.reserve(128);
  for (uint8_t b : h) {
    out += digits[b >> 4];
    out += digits[b & 15];
  }
  return out;
}

bool parseUpdateManifest(const std::string &text, UpdateInfo &out, std::string &err) {
  nlohmann::json j = nlohmann::json::parse(text, nullptr, false);
  if (!j.is_object()) {
    err = "o arquivo de atualização não é válido";
    return false;
  }
  UpdateInfo u;
  auto str = [&](const char *k) { return j.contains(k) && j[k].is_string() ? j[k].get<std::string>() : std::string(); };
  u.version = str("version");
  u.url = str("url");
  u.sha512 = lower(str("sha512"));
  u.notes = str("notes");
  if (j.contains("size") && j["size"].is_number_integer()) u.size = j["size"].get<long long>();
  if (versionParts(u.version).empty()) {
    err = "versão inválida no arquivo de atualização";
    return false;
  }
  if (!trustedUpdateUrl(u.url)) {
    err = "endereço de download fora das versões do Lumen no GitHub";
    return false;
  }
  if (u.sha512.size() != 128 || !isHex(u.sha512)) {
    err = "soma de verificação ausente no arquivo de atualização";
    return false;
  }
  if (u.size <= 0 || u.size > (1LL << 31)) {
    err = "tamanho inválido no arquivo de atualização";
    return false;
  }
  if (u.notes.size() > 20000) u.notes.resize(20000);
  out = u;
  return true;
}

std::string makeUpdateManifest(const UpdateInfo &u) {
  nlohmann::json j = {{"version", u.version}, {"url", u.url}, {"sha512", u.sha512}, {"size", u.size}, {"notes", u.notes}};
  return j.dump(2, ' ', false, nlohmann::json::error_handler_t::replace) + "\n";
}

bool verifyUpdateFile(const std::string &data, const UpdateInfo &u, std::string &err) {
  if (static_cast<long long>(data.size()) != u.size) {
    err = "o download veio incompleto (" + std::to_string(data.size()) + " de " + std::to_string(u.size) + " bytes)";
    return false;
  }
  if (sha512Hex(data.data(), data.size()) != u.sha512) {
    err = "o arquivo baixado não confere com a versão publicada";
    return false;
  }
  return true;
}

std::string relaunchToJson(const UpdateRelaunch &r) {
  nlohmann::json j = {{"project", r.project}, {"outputs", r.outputs}, {"to", r.toVersion}, {"at", r.writtenAt}};
  return j.dump(2, ' ', false, nlohmann::json::error_handler_t::replace) + "\n";
}

bool relaunchFromJson(const std::string &text, UpdateRelaunch &out) {
  nlohmann::json j = nlohmann::json::parse(text, nullptr, false);
  if (!j.is_object()) return false;
  UpdateRelaunch r;
  if (j.contains("project") && j["project"].is_string()) r.project = j["project"].get<std::string>();
  if (j.contains("outputs") && j["outputs"].is_boolean()) r.outputs = j["outputs"].get<bool>();
  if (j.contains("to") && j["to"].is_string()) r.toVersion = j["to"].get<std::string>();
  if (j.contains("at") && j["at"].is_number_integer()) r.writtenAt = j["at"].get<long long>();
  out = r;
  return true;
}

} // namespace lumen
