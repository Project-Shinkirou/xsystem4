#define SDL_MAIN_HANDLED
#include "channel.h"
#include "child.h"
#include <SDL.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
static LONG ticks;
static void callback(void *ignored, Uint8 *buf, int len) {
  float *samples = (float *)buf;
  for (int i = 0; i < len / 4; i++)
    samples[i] = 0.125f;
  xs_pcm(buf, len);
  InterlockedIncrement(&ticks);
}
int main(void) {
  char name[64];
  sprintf(name, "xs-check-%lu", GetCurrentProcessId());
  HANDLE map = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0,
                                  sizeof(XChannel), name);
  assert(map && GetLastError() != ERROR_ALREADY_EXISTS);
  XChannel *c = MapViewOfFile(map, FILE_MAP_ALL_ACCESS, 0, 0, sizeof *c);
  assert(c);
  char *args[] = {"check", "--shinki-map", name, NULL};
  char **argv = args;
  int argc = 3;
  SDL_SetMainReady();
  assert(!xs_start(&argc, &argv) && argc == 1);
  assert(!SDL_Init(SDL_INIT_EVENTS | SDL_INIT_AUDIO));
  assert(!strcmp(SDL_GetCurrentAudioDriver(), "dummy"));
  SDL_AudioSpec spec = {.freq = 44100,
                        .format = AUDIO_F32,
                        .channels = 2,
                        .samples = 512,
                        .callback = callback};
  SDL_AudioDeviceID dev = SDL_OpenAudioDevice(NULL, 0, &spec, NULL, 0);
  assert(dev);
  SDL_PauseAudioDevice(dev, 0);
  SDL_Delay(250);
  SDL_CloseAudioDevice(dev);
  assert(ticks >= 3 && c->write_pcm > 100 && c->pcm[100][0] > 0.1f);
  c->events[0] =
      (XInput){.kind = 3, .pressed = 1, .button = 3, .x = 32, .y = 42};
  c->write_event = 1;
  xs_events();
  SDL_Event event;
  int found = 0;
  while (SDL_PollEvent(&event))
    if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == 3)
      found++;
  assert(found == 1);
  unsigned char *p = xs_begin(2, 3);
  assert(p);
  p[0] = 88;
  xs_end();
  assert(c->generation == 1 && c->rgba[0] == 88 && c->h == 3);
  printf(
      "dummy callbacks %ld, stereo PCM frames %ld, SDL button + channel OK\n",
      ticks, c->write_pcm);
  SDL_Quit();
  UnmapViewOfFile(c);
  CloseHandle(map);
}
