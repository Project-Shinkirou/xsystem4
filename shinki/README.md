# xsystem4 for ShinkiEMU

Local Windows development candidate. No release or game acceptance.

## Baseline

* Upstream nunuhara/xsystem4 5d7336a6eee927b63833bbba4c40316360238f35 and nunuhara/libsys4 5fdced55735778bb5d5856041930dbbc70daba2d. The VM stays upstream. See COPYING in both repositories and GPL-2.0-or-later notices in system4.c. Retain font licenses, shader sources and dependency notices. Check static FFmpeg configuration, dependency licensing and corresponding source before distribution.
* Manager 0.7.0 at 7adbee3900d7bdc53e78d1cd34730be0cc73b5e2 pins CoreKit e1de471b7ae6c54a6c1e7fe1b9f1f27cec92d922. Built against CoreKit c727bf162d479431254d859184dfad5d27778a6a. Both native headers use layout 53484b4900040002. The default local CoreKit directory is older.
* Standalone package and implementation xsystem4 under system4. The coordinator can review producer and runtime-cores records after acceptance. Keep CrySirror and its default selection intact. No Manager inventory changes.
* E:/Games recursive scans for *.ain, System40.ini and AliceStart.ini returned zero files. 无样本，未做游戏实测. No sample content or keys are included. Follow game_compatibility.md. Rance X and later games are unsupported.

## Reproduction

Run shinki/build.ps1 with -CoreKit pointing at the current layout 2 checkout and -SDL2 pointing at the local SDL2 development tree containing include/SDL2 and lib/SDL2.dll. Requires MinGW, Python, Git and both pinned CoreKit revisions in the checkout. The tests use SDL_AUDIODRIVER=dummy. out/diagnostic/core.json describes the DLL alone for inspection. Never install or publish this directory.

-Worker additionally requests the batch build lock and invokes Meson with -Dshinki=true and one compile job. Upstream defaults stay unchanged. Use a coherent MinGW development environment with the dependencies listed in meson.build, flex and bison. Stage a statically linked xsystem4.exe from this patched build alongside shinki_emu_xsystem4.dll, shaders, fonts and COPYING in a clean directory. Run python shinki/package.py DIRECTORY only after auditing every staged file. The script writes a v2 manifest and ZIP for the Windows x64 Manager target. No complete ZIP was produced.

## Coverage and checkpoint

| Area | Changed path and branches | Evidence and remaining limits |
| --- | --- | --- |
| Discovery | core.cpp resolves System40.ini or AliceStart.ini and CodeName, explicit INI or AIN. No title allowlist. | check.cpp dynamically loads the DLL using the 0.7.0 header. v4, descriptor, CPU behavior, probe, frame extension, negative probe/open, unknown extension and v3 rejection passed. No positive sample. An explicit AIN only has extension and size checks. |
| VM and HLL | No changes to opcode dispatch, HLLs, game hacks or save formats. Native worker isolates global state and exit calls. | No opcode or branch execution evidence. Worker build blocked. Manager UI and successful open unverified. |
| Lifecycle | Core creates a named mapping and waits up to 30 s for the first frame. Checks cancellation during open, joins audio, requests SDL_QUIT, forces worker exit after 2.5 s if hung. | Successful open, crash recovery, interrupted saves and close require runtime testing. Save override goes under LOCALAPPDATA/ShinkiEMU/xsystem4 with a per-path hash. No filesystem sandbox. |
| GL | Preserve shaders and upstream rendering. Hidden SDL window reads the final viewport before swap, core flips rows into owned RGBA leases. | channel_test.c verified mapping publication only. Fixed extent, bounded pixel count. GL readback, resize, HiDPI and GPU performance unverified. |
| Audio | Original SDL 44.1 kHz stereo float callback uses dummy clock in worker mode. SDL converts to 48 kHz for the named CoreKit audio_output service. | Local SDL 2.30.12 dummy test measured 21 callbacks and 11140 frames in 250 ms. Ring drops on overflow. Missing audio service drains silently. Host playback and movie sync unverified. |
| Input | Core queues keyboard, pointer and wheel into upstream SDL event loops. | SDL button injection passed. Key names, pointer scaling, cancellation, controllers, focus and gestures need further work. |
| Media, fonts and text | Original FFmpeg or pl_mpeg selection, FreeType and game-specific text logic preserved. | No movie, complex gameplay, font fallback or caption verification. No additional host text or GPU extensions claimed. |
| Web and other targets | Existing upstream non-Shinki builds kept. New transport depends on Windows APIs. | No Linux, macOS, Android or iOS adapter. Emscripten 6.0.6 with SDL 2.32.10 headers failed syntax checks on src/video.c, src/movie_ffmpeg.c and src/audio_mixer.c for cglm/cglm.h, libavcodec/avcodec.h and sndfile.h. LLVM 20.1 versus expected 24 warning. SDL port compilation stopped to avoid contention. No Worker v3 package. Web needs cooperative execution, file and PCM services and verified GLES shaders. |

Next verify full static Windows dependencies, worker startup and package import through the unchanged Manager with a legitimate sample. No synthetic game fixtures. Recheck probe identity, Unicode paths, per-game saves, PCM progress, input, exit and retained frame leases before considering metadata. No release, push or CI.
Native setup found an unexpanded @PKGCONFIG_DEPENDS@ in the local SDL2 .pc file. Direct SDL2 linking succeeded. The available MinGW pkg-config paths lack WebP, sndfile, cglm, GLEW and FFmpeg development packages. The batch lock was busy when the worker build was requested.
