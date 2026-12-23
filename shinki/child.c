#include "channel.h"
#include <SDL.h>
#include <string.h>
static XChannel *channel;
static int mx, my;
static SDL_AudioStream *convert;

int xs_start(int *argc, char ***argv) {
  if (*argc < 3 || strcmp((*argv)[1], "--shinki-map"))
    return 0;
  HANDLE map = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, (*argv)[2]);
  if (!map)
    return -1;
  channel = MapViewOfFile(map, FILE_MAP_ALL_ACCESS, 0, 0, sizeof *channel);
  CloseHandle(map);
  if (!channel)
    return -1;
  (*argv)[2] = (*argv)[0];
  *argv += 2;
  *argc -= 2;
  SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);
  convert = SDL_NewAudioStream(AUDIO_F32, 2, 44100, AUDIO_F32, 2, 48000);
  return convert ? 0 : -1;
}
int xs_hidden(void) { return channel != NULL; }
unsigned char *xs_begin(unsigned w, unsigned h) {
  if (!channel || !w || !h || w > XS_PIXELS / h ||
      InterlockedCompareExchange(&channel->lock, 1, 0))
    return NULL;
  channel->w = w;
  channel->h = h;
  return channel->rgba;
}
void xs_end(void) {
  channel->generation++;
  InterlockedExchange(&channel->lock, 0);
}
void xs_pcm(Uint8 *p, int len) {
  if (!channel || SDL_AudioStreamPut(convert, p, len) < 0)
    return;
  float data[512][2];
  int n;
  while ((n = SDL_AudioStreamGet(convert, data, sizeof data)) > 0) {
    LONG w = channel->write_pcm;
    for (int i = 0; i < n / 8; i++) {
      LONG next = (w + 1) % XS_AUDIO;
      if (next == channel->read_pcm)
        break;
      memcpy(channel->pcm[w], data[i], 8);
      w = next;
    }
    InterlockedExchange(&channel->write_pcm, w);
  }
}
void xs_mouse(int *x, int *y) {
  if (channel) {
    *x = mx;
    *y = my;
  } else
    SDL_GetMouseState(x, y);
}
void xs_events(void) {
  if (!channel)
    return;
  SDL_Event e = {0};
  if (channel->quit) {
    e.type = SDL_QUIT;
    SDL_PushEvent(&e);
    return;
  }
  while (channel->read_event != channel->write_event) {
    LONG r = channel->read_event;
    XInput a = channel->events[r];
    InterlockedExchange(&channel->read_event, (r + 1) % XS_EVENTS);
    SDL_zero(e);
    if (a.kind == 1) {
      e.type = a.pressed ? SDL_KEYDOWN : SDL_KEYUP;
      e.key.state = a.pressed ? SDL_PRESSED : SDL_RELEASED;
      const char *name = a.key;
      if (!strncmp(name, "Key", 3))
        name += 3;
      else if (!strncmp(name, "Arrow", 5))
        name += 5;
      else if (!strncmp(name, "Digit", 5))
        name += 5;
      else if (!strcmp(name, "Enter"))
        name = "Return";
      e.key.keysym.scancode = SDL_GetScancodeFromName(name);
      e.key.keysym.sym = SDL_GetKeyFromScancode(e.key.keysym.scancode);
    } else if (a.kind == 4) {
      e.type = SDL_MOUSEWHEEL;
      e.wheel.x = a.x;
      e.wheel.y = a.y;
    } else if (a.kind == 2 || a.kind == 3) {
      mx = a.x;
      my = a.y;
      if (a.kind == 2) {
        e.type = SDL_MOUSEMOTION;
        e.motion.x = mx;
        e.motion.y = my;
      } else {
        e.type = a.pressed ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
        e.button.button = a.button;
        e.button.state = a.pressed;
        e.button.x = mx;
        e.button.y = my;
      }
    } else
      continue;
    SDL_PushEvent(&e);
  }
}
