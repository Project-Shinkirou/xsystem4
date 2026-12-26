#include "channel.h"
#include <atomic>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <objbase.h>
#include <shinki_emu.h>
#include <shinki_cpu_bytes.hpp>
#include <string>
#include <string_view>
#include <thread>
namespace fs = std::filesystem;
using B = ShinkiEmuBytes;
using E = ShinkiEmuError;
using H = ShinkiEmuSession;
static B bytes(const char *s) { return {(const uint8_t *)s, strlen(s)}; }
static std::string_view view(B b) {
  return b.data ? std::string_view((const char *)b.data, b.len)
                : std::string_view();
}
static int fail(E *e, const char *msg, int status = 6) {
  if (e) {
    *e = {};
    e->code_len = 8;
    memcpy(e->code, "xsystem4", 8);
    e->message_len = strlen(msg);
    memcpy(e->message, msg, e->message_len);
  }
  return status;
}
static int describe(ShinkiEmuDescriptor *d, E *) {
  if (!d)
    return 2;
  static B fmt = bytes("ain");
  *d = {{sizeof(*d), 4},
        bytes("system4"),
        bytes("xsystem4"),
        bytes("0.1.0"),
        shinki_cpu_behavior,
        &fmt,
        1,
        nullptr,
        0,
        bytes("xsystem4"),
        bytes("AliceSoft System4.X"),
        {}};
  return 0;
}

// Only inspect bounded metadata. Leave VM decoding to libsys4.
static bool plausible(const fs::path &file, bool explicitSelection) {
  if (!fs::is_regular_file(file) || fs::is_symlink(file))
    return false;
  unsigned char h[18]{};
  std::ifstream f(file, std::ios::binary);
  if (!f.read(reinterpret_cast<char *>(h), sizeof h))
    return false;
  if (memcmp(h, "AI2\0", 4))
    return explicitSelection;
  auto le = [&](int off) {
    uint32_t v = 0;
    for (int i = 0; i < 4; i++)
      v |= uint32_t(h[off + i]) << (i * 8);
    return v;
  };
  const auto decoded = le(8), stored = le(12);
  return decoded >= 8 && decoded <= INT32_MAX && stored >= 6 &&
         stored <= INT32_MAX && stored <= fs::file_size(file) - 16 &&
         (h[16] & 15) == 8 && (h[16] >> 4) <= 7 &&
         ((unsigned(h[16]) << 8) + h[17]) % 31 == 0;
}
static fs::path resolve(B path, fs::path *code = nullptr) {
  auto s = view(path);
  if (s.empty() || s.find('\0') != s.npos)
    return {};
  auto p = fs::canonical(fs::u8path(s));
  if (fs::is_directory(p))
    p /= fs::exists(p / L"System40.ini") ? L"System40.ini" : L"AliceStart.ini";
  if (!fs::is_regular_file(p))
    return {};
  if (!_wcsicmp(p.extension().c_str(), L".ain")) {
    if (code)
      *code = p;
    return plausible(p, true) ? p : fs::path();
  }
  if (_wcsicmp(p.extension().c_str(), L".ini") || fs::file_size(p) > 1048576)
    return {};
  std::ifstream in(p);
  std::string line;
  while (std::getline(in, line)) {
    auto pos = line.find('=');
    auto lhs = line.substr(0, pos);
    lhs.erase(0, lhs.find_first_not_of(" \t"));
    lhs.erase(lhs.find_last_not_of(" \t") + 1);
    if (pos == line.npos || lhs != "CodeName")
      continue;
    auto a = line.find('"', pos), b = line.find('"', a + 1);
    if (a == line.npos || b == line.npos)
      continue;
    auto name = line.substr(a + 1, b - a - 1);
    if (name.find_first_of("/\\:") != name.npos || name.find('\0') != name.npos)
      continue;
    for (unsigned cp : {932u, 65001u}) {
      wchar_t w[512] = {};
      if (!MultiByteToWideChar(cp, MB_ERR_INVALID_CHARS, name.c_str(), -1, w,
                               512))
        continue;
      auto f = p.parent_path() / w;
      if (!_wcsicmp(f.extension().c_str(), L".ain") && fs::is_regular_file(f) &&
          plausible(f, true)) {
        if (code)
          *code = f;
        return p;
      }
    }
  }
  return {};
}
static int probe(B path, ShinkiEmuProbeResult *r, E *) {
  if (!r)
    return 2;
  *r = {};
  try {
    fs::path code;
    auto p = resolve(path, &code);
    if (p.empty())
      return 8;
    static thread_local std::string id;
    id = code.stem().u8string();
    *r = {bytes(id.c_str()), bytes("ain"),
          plausible(code, false) ? 9500u : (code == p ? 3000u : 8000u), 0};
    return 0;
  } catch (...) {
    return 8;
  }
}
struct Session {
  HANDLE map = nullptr, process = nullptr;
  XChannel *c = nullptr;
  uint64_t epoch = 0;
  ShinkiEmuSurfaceInfo info{};
  const ShinkiEmuAudioOutputV1 *audio = nullptr;
  std::thread pump;
  std::atomic<bool> stopped{false};
  void stop() {
    if (stopped.exchange(true))
      return;
    if (c)
      InterlockedExchange(&c->quit, 1);
    if (audio && audio->cancel)
      audio->cancel(audio->context);
  }
  ~Session() {
    stop();
    if (pump.joinable())
      pump.join();
    if (process) {
      if (WaitForSingleObject(process, 2500) == WAIT_TIMEOUT) {
        TerminateProcess(process, 1);
        WaitForSingleObject(process, INFINITE);
      }
      CloseHandle(process);
    }
    if (c)
      UnmapViewOfFile(c);
    if (map)
      CloseHandle(map);
  }
  void play() {
    while (!stopped) {
      LONG r = c->read_pcm, w = c->write_pcm;
      if (r == w) {
        Sleep(3);
        continue;
      }
      int n = (w > r ? w : XS_AUDIO) - r;
      if (audio && audio->write) {
        int rc = audio->write(audio->context, c->pcm[r], n);
        if (rc == ShinkiEmuCAPACITY) {
          Sleep(2);
          continue;
        }
        if (rc)
          break;
      }
      InterlockedExchange(&c->read_pcm, (r + n) % XS_AUDIO);
    }
  }
};
extern "C" IMAGE_DOS_HEADER __ImageBase;
static int openGame(const ShinkiEmuOpenRequest *r, ShinkiEmuOpenResult *out,
                    E *e) {
  if (!out)
    return 2;
  *out = {};
  if (!r || r->header.version != 4 || r->header.size < sizeof(*r) ||
      !r->session_epoch || (!r->services && r->service_count))
    return 2;
  try {
    auto game = resolve(r->game_path);
    if (game.empty())
      return fail(e, "Missing System4 entry", 8);
    wchar_t path[32768];
    auto len = GetModuleFileNameW((HMODULE)&__ImageBase, path, 32768);
    if (!len || len >= 32768)
      return fail(e, "Module path unavailable");
    auto root = fs::path(path).parent_path();
    // CoreKit installs the worker and its private DLLs below Resources.
    // Keep older flat development bundles usable.
    auto bundled = root / L"Resources" / L"xsystem4";
    if (fs::is_directory(bundled))
      root = bundled;
    auto exe = root / L"xsystem4.exe";
    if (!fs::is_regular_file(exe))
      return fail(e, "Missing xsystem4.exe");
    auto local = _wgetenv(L"LOCALAPPDATA");
    if (!local)
      return fail(e, "No save root");
    uint64_t hash = 14695981039346656037ULL;
    for (auto ch : game.native())
      hash = (hash ^ ch) * 1099511628211ULL;
    auto save =
        fs::path(local) / L"ShinkiEMU" / L"xsystem4" / std::to_wstring(hash);
    fs::create_directories(save);
    auto s = std::make_unique<Session>();
    s->epoch = r->session_epoch;
    GUID guid;
    wchar_t name[48];
    if (FAILED(CoCreateGuid(&guid)) || !StringFromGUID2(guid, name, 48))
      return fail(e, "Map ID unavailable");
    s->map = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE,
                                0, sizeof(XChannel), name);
    if (!s->map || GetLastError() == ERROR_ALREADY_EXISTS)
      return fail(e, "Map creation failed");
    s->c = (XChannel *)MapViewOfFile(s->map, FILE_MAP_ALL_ACCESS, 0, 0,
                                     sizeof(XChannel));
    if (!s->c)
      return fail(e, "Map view failed");
    auto cmd = L"\"" + exe.wstring() + L"\" --shinki-map " + name +
               L" --save-folder \"" + save.wstring() + L"\" \"" +
               game.wstring() + L"\"";
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(exe.c_str(), cmd.data(), nullptr, nullptr, FALSE,
                        CREATE_NO_WINDOW, nullptr, root.c_str(), &si, &pi))
      return fail(e, "Worker launch failed");
    s->process = pi.hProcess;
    CloseHandle(pi.hThread);
    for (size_t i = 0; i < r->service_count; i++) {
      auto &a = r->services[i];
      if (view(a.name) == "shinki.emu.audio_output" && a.version == 1 &&
          a.size >= sizeof(ShinkiEmuAudioOutputV1))
        s->audio = (const ShinkiEmuAudioOutputV1 *)a.table;
    }
    s->pump = std::thread(&Session::play, s.get());
    auto start = GetTickCount64();
    auto c = s->c;
    for (;;) {
      auto cancel = r->host.cancellation;
      if (cancel.is_cancelled && cancel.is_cancelled(cancel.context, s->epoch))
        return fail(e, "Cancelled", 5);
      if (WaitForSingleObject(s->process, 5) != WAIT_TIMEOUT)
        return fail(e, "VM exited before first frame");
      if (GetTickCount64() - start > 30000)
        return fail(e, "First frame timeout");
      if (InterlockedCompareExchange(&c->lock, 1, 0))
        continue;
      auto w = c->w, h = c->h;
      auto gen = c->generation;
      InterlockedExchange(&c->lock, 0);
      if (!gen)
        continue;
      if (!w || !h || w > XS_PIXELS / h)
        return fail(e, "Invalid frame dimensions");
      s->info = {1, 1, 1, 1, 1, {w, h}, {w, h}, 4ull * w};
      out->surface = s->info;
      out->context_epoch = out->output_epoch = 1;
      out->session = s.release();
      return 0;
    }
  } catch (...) {
    return fail(e, "Worker setup failed");
  }
}
static int frame(H h, ShinkiEmuFrameIdentity last, ShinkiEmuFrameSurface *out,
                 E *e) {
  if (!h || !out)
    return 2;
  *out = {};
  auto s = (Session *)h;
  auto c = s->c;
  if (InterlockedCompareExchange(&c->lock, 1, 0))
    return 0;
  struct Unlock {
    XChannel *c;
    ~Unlock() { InterlockedExchange(&c->lock, 0); }
  } unlock{c};
  out->identity = {s->epoch, 1, c->generation};
  out->info = s->info;
  if (last.session_epoch == s->epoch && last.output_epoch == 1 &&
      last.generation == c->generation) {
    out->state = 2;
    return 0;
  }
  if (c->w != s->info.raster.width || c->h != s->info.raster.height)
    return fail(e, "Changed GL extent");
  auto stride = s->info.stride;
  out->cpu = shinki::copy_rows(c->rgba, sizeof c->rgba, stride, c->h, true);
  if (!out->cpu.owner)
    return fail(e, "Frame allocation failed");
  out->state = 1;
  out->timestamp_ns = GetTickCount64() * 1000000ULL;
  return 0;
}
static int input(H h, const ShinkiEmuInputEvent *events, size_t n, E *e) {
  if (!h || (!events && n))
    return 2;
  auto c = ((Session *)h)->c;
  LONG w = c->write_event;
  if (n > size_t((c->read_event + XS_EVENTS - w - 1) % XS_EVENTS))
    return fail(e, "Input queue full", 4);
  for (size_t i = 0; i < n; i++) {
    auto &a = events[i];
    if (a.kind == 5)
      continue;
    if (!std::isfinite(a.x) || !std::isfinite(a.y) || fabs(a.x) > INT_MAX ||
        fabs(a.y) > INT_MAX)
      return 2;
    XInput b{int(a.kind), int(a.pressed),
             a.button == 2   ? 3
             : a.button == 3 ? 2
                             : int(a.button),
             int(a.x), int(a.y)};
    auto key = view(a.physical_key);
    if (key.size() >= sizeof b.key)
      return 2;
    if (key.size())
      memcpy(b.key, key.data(), key.size());
    c->events[w] = b;
    w = (w + 1) % XS_EVENTS;
  }
  InterlockedExchange(&c->write_event, w);
  return 0;
}
static int state(H h, ShinkiEmuSessionState *out, E *) {
  if (!h || !out)
    return 2;
  auto s = (Session *)h;
  DWORD status;
  if (!GetExitCodeProcess(s->process, &status))
    return 6;
  *out = {status == STILL_ACTIVE ? 1u : status ? 4u : 5u, 0, 1, 1, {}};
  if (out->state == 4)
    fail(&out->error, "VM exited with error");
  return 0;
}
static int ext(B key, uint32_t v, const void **out) {
  if (!out)
    return 2;
  *out = nullptr;
  if (v != 1)
    return 1;
  static ShinkiEmuProbeV1 p{{sizeof p, 1}, probe};
  static ShinkiEmuCpuFrameV1 f{{sizeof f, 1}, frame};
  if (view(key) == "shinki.emu.probe")
    *out = &p;
  if (view(key) == "shinki.emu.cpu_frame")
    *out = &f;
  return *out ? 0 : 1;
}
extern "C" __declspec(dllexport) int
shinki_emu_query(uint32_t v, const ShinkiEmuCoreApi **out) {
  static_assert(ShinkiEmuCORE_LAYOUT == 0x53484b4900040002ULL);
  static const ShinkiEmuCoreApi api = {{sizeof api, 4},
                                       ShinkiEmuCORE_LAYOUT,
                                       describe,
                                       openGame,
                                       input,
                                       state,
                                       [](H h) {
                                         if (h)
                                           ((Session *)h)->stop();
                                       },
                                       [](H h, E *) {
                                         delete (Session *)h;
                                         return 0;
                                       },
                                       ext};
  if (!out)
    return 2;
  *out = v == 4 ? &api : nullptr;
  return *out ? 0 : 1;
}
