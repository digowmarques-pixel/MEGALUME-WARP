#include "platform/updater.h"

#include "platform/platform.h"
#include "platform/process.h"

#include <cstdio>
#include <filesystem>
#include <memory>

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#include <winhttp.h>
#ifndef WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY
#define WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY 4 // Windows 8.1 and later: the system's proxy settings
#endif
#else
#include <unistd.h>
#endif

namespace lumen::platform {

#ifdef _WIN32
namespace {

std::wstring wide(const std::string &s) {
  if (s.empty()) return {};
  int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0);
  std::wstring w(size_t(n), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), n);
  return w;
}

struct HttpHandle {
  HINTERNET h = nullptr;
  ~HttpHandle() {
    if (h) WinHttpCloseHandle(h);
  }
};

std::string lastError(const char *what) {
  return std::string(what) + " (erro " + std::to_string(GetLastError()) + ")";
}

} // namespace

bool httpGet(const std::string &url, std::string &body, std::string &err, size_t maxBytes,
             const std::function<bool(size_t, size_t)> &progress) {
  body.clear();
  std::wstring wurl = wide(url);
  URL_COMPONENTS uc{};
  uc.dwStructSize = sizeof(uc);
  uc.dwHostNameLength = DWORD(-1);
  uc.dwUrlPathLength = DWORD(-1);
  uc.dwExtraInfoLength = DWORD(-1);
  if (!WinHttpCrackUrl(wurl.c_str(), 0, 0, &uc) || uc.nScheme != INTERNET_SCHEME_HTTPS) {
    err = "endereço inválido";
    return false;
  }
  const std::wstring host(uc.lpszHostName, uc.dwHostNameLength);
  const std::wstring object = std::wstring(uc.lpszUrlPath, uc.dwUrlPathLength) + std::wstring(uc.lpszExtraInfo, uc.dwExtraInfoLength);
  const std::wstring agent = wide(std::string("Lumen/") + LUMEN_VERSION);
  HttpHandle session;
  session.h = WinHttpOpen(agent.c_str(), WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
  if (!session.h) // older Windows: the proxy set with netsh
    session.h = WinHttpOpen(agent.c_str(), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
  if (!session.h) {
    err = lastError("sem acesso à internet");
    return false;
  }
  // A small file (the version check) gives up sooner: closing Lumen waits
  // for a check that is under way.
  const int receive = maxBytes <= (1u << 20) ? 15000 : 60000;
  WinHttpSetTimeouts(session.h, 10000, 10000, 15000, receive);
  HttpHandle connection;
  connection.h = WinHttpConnect(session.h, host.c_str(), uc.nPort, 0);
  HttpHandle request;
  if (connection.h)
    request.h = WinHttpOpenRequest(connection.h, L"GET", object.c_str(), nullptr, WINHTTP_NO_REFERER,
                                   WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
  if (!request.h || !WinHttpSendRequest(request.h, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
      !WinHttpReceiveResponse(request.h, nullptr)) {
    err = lastError("não foi possível falar com o GitHub (sem internet?)");
    return false;
  }
  DWORD status = 0, size = sizeof(status);
  WinHttpQueryHeaders(request.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                      &status, &size, WINHTTP_NO_HEADER_INDEX);
  if (status != 200) {
    err = status == 404 ? std::string("nenhuma versão publicada encontrada")
                        : "o servidor respondeu " + std::to_string(status);
    return false;
  }
  DWORD length = 0;
  size = sizeof(length);
  size_t total = 0;
  if (WinHttpQueryHeaders(request.h, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                          &length, &size, WINHTTP_NO_HEADER_INDEX))
    total = length;
  if (total > maxBytes) {
    err = "arquivo maior que o esperado";
    return false;
  }
  if (total) body.reserve(total);
  std::string chunk;
  for (;;) {
    DWORD avail = 0;
    if (!WinHttpQueryDataAvailable(request.h, &avail)) {
      err = lastError("a conexão caiu durante o download");
      return false;
    }
    if (avail == 0) break;
    chunk.resize(avail);
    DWORD got = 0;
    if (!WinHttpReadData(request.h, chunk.data(), avail, &got)) {
      err = lastError("a conexão caiu durante o download");
      return false;
    }
    body.append(chunk.data(), got);
    if (body.size() > maxBytes) {
      err = "arquivo maior que o esperado";
      return false;
    }
    if (progress && !progress(body.size(), total)) {
      err = "download cancelado";
      return false;
    }
  }
  return true;
}

bool canSelfUpdate(std::string *why) {
#ifdef LUMEN_ASIO
  if (why) *why = "versão interna com ASIO: atualize à mão (a atualização automática instalaria a versão sem ASIO)";
  return false;
#else
  wchar_t dir[MAX_PATH * 2] = {};
  DWORD bytes = sizeof(dir);
  const LSTATUS r = RegGetValueW(HKEY_LOCAL_MACHINE, L"Software\\Lumen", L"InstallDir", RRF_RT_REG_SZ | RRF_SUBKEY_WOW6464KEY,
                                 nullptr, dir, &bytes);
  std::error_code ec;
  if (r == ERROR_SUCCESS &&
      std::filesystem::equivalent(std::filesystem::path(dir), toPath(executableDir()), ec))
    return true;
  if (why) *why = "esta cópia não foi instalada pelo instalador (versão portátil): baixe a versão nova na página de downloads";
  return false;
#endif
}

bool startUpdateInstaller(const std::string &installer, std::string &err) {
  const std::wstring file = wide(installer);
  SHELLEXECUTEINFOW info{};
  info.cbSize = sizeof(info);
  info.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
  info.lpVerb = L"open"; // the installer asks for administrator rights itself
  info.lpFile = file.c_str();
  info.lpParameters = L"/S /UPDATE";
  info.nShow = SW_SHOWNORMAL;
  if (!ShellExecuteExW(&info)) {
    err = GetLastError() == ERROR_CANCELLED ? "a permissão de administrador foi recusada: nada foi instalado"
                                             : lastError("o instalador não abriu");
    return false;
  }
  if (info.hProcess) CloseHandle(info.hProcess);
  return true;
}

#else // not Windows: curl for the downloads (the tests); no installer to run.

bool httpGet(const std::string &url, std::string &body, std::string &err, size_t maxBytes,
             const std::function<bool(size_t, size_t)> &progress) {
  body.clear();
  std::error_code ec;
  const auto tmp = std::filesystem::temp_directory_path(ec) / ("lumen-download-" + std::to_string(::getpid()));
  ChildProcess curl;
  if (!curl.start({"curl", "-fsSL", "--proto", "=https", "--max-time", "900", "--max-filesize", std::to_string(maxBytes),
                   "-A", std::string("Lumen/") + LUMEN_VERSION, "-o", toUtf8(tmp), url},
                  &err))
    return false;
  std::string line, last;
  while (curl.readLine(line))
    if (!line.empty()) last = line;
  const int code = curl.wait();
  const bool ok = code == 0 && readFile(toUtf8(tmp), body);
  std::filesystem::remove(tmp, ec);
  if (!ok) {
    err = last.empty() ? "download falhou (código " + std::to_string(code) + ")" : last;
    body.clear();
    return false;
  }
  if (progress) progress(body.size(), body.size());
  return true;
}

bool canSelfUpdate(std::string *why) {
  if (why) *why = "a atualização automática é só para o Windows";
  return false;
}

bool startUpdateInstaller(const std::string &, std::string &err) {
  err = "a atualização automática é só para o Windows";
  return false;
}

#endif

Updater::~Updater() {
  cancel_ = true;
  if (worker_.joinable()) worker_.join();
}

void Updater::start(std::function<void()> job) {
  if (busy_) return;
  if (worker_.joinable()) worker_.join(); // the previous job has finished
  busy_ = true;
  cancel_ = false;
  worker_ = std::thread([this, job = std::move(job)] {
    job();
    busy_ = false;
  });
}

void Updater::check(double now) {
  start([this, now] {
    std::string readyVersion; // already downloaded and checked (a click on "Atualizar" was put off)
    {
      std::lock_guard<std::mutex> lock(m_);
      if (s_.state == State::Ready) readyVersion = s_.info.version;
      s_.state = State::Checking;
      s_.error.clear();
    }
    std::string text, err;
    UpdateInfo info;
    const bool ok = httpGet(kUpdateManifestUrl, text, err, 1 << 20) && parseUpdateManifest(text, info, err);
    std::lock_guard<std::mutex> lock(m_);
    s_.finishedAt = now;
    if (!ok) {
      s_.state = State::Failed;
      s_.error = err;
      std::printf("[update] verificação falhou: %s\n", err.c_str());
      return;
    }
    const bool newer = isNewerVersion(info.version, current_);
    std::printf("[update] versão publicada %s (esta %s)\n", info.version.c_str(), current_.c_str());
    if (!newer) {
      s_.state = State::UpToDate;
      return;
    }
    if (info.version == readyVersion && !s_.installer.empty()) {
      s_.state = State::Ready;
      return;
    }
    s_.info = info;
    s_.installer.clear();
    s_.state = State::Available;
  });
}

void Updater::download() {
  UpdateInfo info;
  {
    std::lock_guard<std::mutex> lock(m_);
    if (s_.state != State::Available && s_.state != State::Failed) return;
    if (s_.info.url.empty()) return;
    info = s_.info;
    s_.state = State::Downloading;
    s_.received = 0;
    s_.total = size_t(info.size);
    s_.error.clear();
  }
  start([this, info] {
    std::string data, err;
    bool ok = httpGet(info.url, data, err, size_t(info.size) + 4096, [this](size_t got, size_t total) {
      std::lock_guard<std::mutex> lock(m_);
      s_.received = got;
      if (total) s_.total = total;
      return !cancel_;
    });
    ok = ok && verifyUpdateFile(data, info, err);
    std::string path;
    if (ok) {
      std::error_code ec;
      const auto dir = std::filesystem::temp_directory_path(ec) / "Lumen-atualizacao";
      std::filesystem::create_directories(dir, ec);
      path = toUtf8(dir / ("Lumen-" + info.version + "-setup.exe"));
      if (!writeFile(path, data)) {
        ok = false;
        err = "não foi possível gravar o instalador em " + toUtf8(dir);
      }
    }
    std::lock_guard<std::mutex> lock(m_);
    if (!ok) {
      s_.state = State::Failed;
      s_.error = err;
      std::printf("[update] download falhou: %s\n", err.c_str());
      return;
    }
    s_.installer = path;
    s_.state = State::Ready;
    std::printf("[update] %s baixada e conferida: %s\n", info.version.c_str(), path.c_str());
  });
}

void Updater::cancel() { cancel_ = true; }

Updater::Status Updater::status() const {
  std::lock_guard<std::mutex> lock(m_);
  return s_;
}

} // namespace lumen::platform
