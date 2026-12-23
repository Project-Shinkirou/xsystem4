#include <cassert>
#include <cstdio>
#include <cstring>
#include <shinki_emu.h>
#include <windows.h>
static ShinkiEmuBytes b(const char *s) {
  return {(const uint8_t *)s, strlen(s)};
}
int main() {
  auto lib = LoadLibraryW(L"shinki_emu_xsystem4.dll");
  if (!lib) {
    printf("LoadLibrary %lu\n", GetLastError());
    return 1;
  }
  auto query = (ShinkiEmuQuery)GetProcAddress(lib, "shinki_emu_query");
  assert(query);
  const ShinkiEmuCoreApi *a = nullptr;
  assert(!query(4, &a) && a && a->layout == ShinkiEmuCORE_LAYOUT &&
         a->header.size == sizeof(*a) && a->header.version == 4);
  ShinkiEmuDescriptor d{};
  ShinkiEmuError e{};
  assert(!a->describe(&d, &e) && d.family_id.len == 7 &&
         !memcmp(d.family_id.data, "system4", 7) && d.plugin_id.len == 8 &&
         !memcmp(d.plugin_id.data, "xsystem4", 8));
  assert(!d.behavior(b("shinki.emu.cpu_surface"), 1));
  const void *t = nullptr;
  assert(!a->extension(b("shinki.emu.cpu_frame"), 1, &t) && t);
  assert(!a->extension(b("shinki.emu.probe"), 1, &t) && t);
  ShinkiEmuProbeResult r{};
  assert(((const ShinkiEmuProbeV1 *)t)->probe(b("."), &r, &e) ==
         ShinkiEmuNO_MATCH);
  ShinkiEmuOpenRequest req{};
  req.header = {sizeof req, 4};
  req.game_path = b(".");
  req.session_epoch = 1;
  ShinkiEmuOpenResult result{};
  assert(a->open(&req, &result, &e) == ShinkiEmuNO_MATCH && !result.session);
  assert(a->extension(b("shinki.emu.unknown"), 1, &t) == 1 && !t);
  printf("xsystem4 system4 layout %llx, describe, cpu_frame, probe, rejected "
         "open OK\n",
         (unsigned long long)a->layout);
  assert(query(3, &a) == 1 && !a);
  FreeLibrary(lib);
}
