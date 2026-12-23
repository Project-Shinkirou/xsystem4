#pragma once
#define WIN32_LEAN_AND_MEAN
#include <stdint.h>
#include <windows.h>
#define XS_PIXELS (4096 * 2160)
#define XS_AUDIO 32768
#define XS_EVENTS 256
typedef struct {
  int kind, pressed, button, x, y;
  char key[48];
} XInput;
typedef struct {
  volatile LONG lock, quit, read_event, write_event, read_pcm, write_pcm;
  XInput events[XS_EVENTS];
  float pcm[XS_AUDIO][2];
  unsigned w, h;
  uint64_t generation;
  unsigned char rgba[XS_PIXELS * 4];
} XChannel;
