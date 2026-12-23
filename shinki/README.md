# xsystem4 for ShinkiEMU

Local Windows development candidate. No release or game acceptance.

## Baseline

* Upstream nunuhara/xsystem4 5d7336a6eee927b63833bbba4c40316360238f35 and nunuhara/libsys4 5fdced55735778bb5d5856041930dbbc70daba2d. The VM stays upstream. See COPYING in both repositories and GPL-2.0-or-later notices in system4.c. Retain font licenses, shader sources and dependency notices. Check static FFmpeg configuration, dependency licensing and corresponding source before distribution.
* Manager 0.7.0 at 7adbee3900d7bdc53e78d1cd34730be0cc73b5e2 pins CoreKit e1de471b7ae6c54a6c1e7fe1b9f1f27cec92d922. Built against CoreKit c727bf162d479431254d859184dfad5d27778a6a. Both native headers use layout 53484b4900040002. The default local CoreKit directory is older.
* Standalone package and implementation xsystem4 under system4. The coordinator can review producer and runtime-cores records after acceptance. Keep CrySirror and its default selection intact. No Manager inventory changes.
* E:/Games recursive scans for *.ain, System40.ini and AliceStart.ini returned zero files. 无样本，未做游戏实测. No sample content or keys are included. Follow game_compatibility.md. Rance X and later games are unsupported.

## Reproduction

Run shinki/build.ps1 with -CoreKit pointing at the current layout 2 checkout and -SDL2 pointing at the local SDL2 development tree containing include/SDL2 and lib/SDL2.dll. Requires MinGW, Python, Git and both pinned CoreKit revisions in the checkout. The tests use SDL_AUDIODRIVER=dummy. out/diagnostic/core.json describes the DLL alone for inspection. Never install or publish this directory.

-Worker additionally requests the batch build lock and invokes Meson with -Dshinki=true and one compile job. Upstream defaults stay unchanged. Use a coherent MinGW development environment with the dependencies listed in meson.build, flex and bison. Stage the dynamically linked xsystem4.exe and its DLL dependencies from this patched build alongside shinki_emu_xsystem4.dll, shaders, fonts and COPYING in a clean directory. Run python shinki/package.py DIRECTORY only after auditing every staged file. The script writes a v2 manifest and ZIP for the Windows x64 Manager target. No complete ZIP was produced.

## Coverage and checkpoint

| Area | Changed path and branches | Evidence and remaining limits |
| --- | --- | --- |
| Discovery | core.cpp resolves System40.ini or AliceStart.ini and CodeName, explicit INI or AIN. No title allowlist. | check.cpp dynamically loads the DLL using the 0.7.0 header. v4, descriptor, CPU behavior, probe, frame extension, negative probe/open, unknown extension and v3 rejection passed. No positive sample. See detection.md. Older opaque AIN files are weak matches and may require manual selection. |
| VM and HLL | No changes to opcode dispatch, HLLs, game hacks or save formats. Native worker isolates global state and exit calls. | No opcode or branch execution evidence. Worker build blocked. Manager UI and successful open unverified. |
| Lifecycle | Core creates a named mapping and waits up to 30 s for the first frame. Checks cancellation during open, joins audio, requests SDL_QUIT, forces worker exit after 2.5 s if hung. | Successful open, crash recovery, interrupted saves and close require runtime testing. Save override goes under LOCALAPPDATA/ShinkiEMU/xsystem4 with a per-path hash. No filesystem sandbox. |
| GL | Preserve shaders and upstream rendering. Hidden SDL window reads the final viewport before swap, core flips rows into owned RGBA leases. | channel_test.c verified mapping publication only. Fixed extent, bounded pixel count. GL readback, resize, HiDPI and GPU performance unverified. |
| Audio | Original SDL 44.1 kHz stereo float callback uses dummy clock in worker mode. SDL converts to 48 kHz for the named CoreKit audio_output service. | Local SDL 2.30.12 dummy test measured 21 callbacks and 11140 frames in 250 ms. Ring drops on overflow. Missing audio service drains silently. Host playback and movie sync unverified. |
| Input | Core queues keyboard, pointer and wheel into upstream SDL event loops. | SDL button injection passed. Key names, pointer scaling, cancellation, controllers, focus and gestures need further work. |
| Media, fonts and text | Original FFmpeg or pl_mpeg selection, FreeType and game-specific text logic preserved. | No movie, complex gameplay, font fallback or caption verification. No additional host text or GPU extensions claimed. |
| Web and other targets | Existing upstream non-Shinki builds kept. New transport depends on Windows APIs. | No Linux, macOS, Android or iOS adapter. Emscripten 6.0.6 with SDL 2.32.10 headers failed syntax checks on src/video.c, src/movie_ffmpeg.c and src/audio_mixer.c for cglm/cglm.h, libavcodec/avcodec.h and sndfile.h. LLVM 20.1 versus expected 24 warning. SDL port compilation stopped to avoid contention. No Worker v3 package. Web needs cooperative execution, file and PCM services and verified GLES shaders. |

Next verify full static Windows dependencies, worker startup and package import through the unchanged Manager with a legitimate sample. No synthetic game fixtures. Recheck probe identity, Unicode paths, per-game saves, PCM progress, input, exit and retained frame leases before considering metadata. No release, push or CI.

## Local dynamic build

Run python shinki/fetch_msys.py D:/Scoop/Global/apps/msys2/current from this checkout. The 13 locked archives total 6,483,026 bytes. Their SHA-256 values were checked against the installed MSYS2 repository databases. The development packages, flex and m4 are unpacked only under out/deps. shinki/windows-env.ps1 uses the local MSYS2 mingw64 tree, Scoop pkg-config, and existing D:/vcpkg/installed/x64-windows FFmpeg import libraries. It generates private .pc metadata in out/deps/pc without changing global installations. See shinki/build.ps1 -Worker for lock handling. Staging requires Python pefile and a clean directory. The DLL import scanner follows ordinary PE imports. Check delay loads, platform runtimes and redistribution rights separately.

Meson configured out/full successfully with SDL2 2.32.10, libffi 3.5.2, cglm 0.9.6, sndfile 1.2.2, GLEW 2.2.0, libavcodec and libavformat 63.1.102, libavutil 61.1.102 and libswscale 10.1.102. Ninja selected movie_ffmpeg.c. Chibi Scheme and readline were unavailable. The upstream fallback to zlib is active. Using compile_commands.json, GCC syntax checks passed for child.c, audio_mixer.c, ffi.c, input.c, parts/input.c, video.c and movie_ffmpeg.c. A preliminary traversal of 67 named PE imports from the selected dependency roots found no missing import.

Web follow-up used the Emscripten SDL 2.32.10 port headers, cglm and sndfile headers from the locked packages and FFmpeg headers from vcpkg. emcc -DUSE_GLES -fsyntax-only succeeded for video.c, movie_ffmpeg.c and audio_mixer.c. This only checks source syntax. The libraries are Windows binaries. src/ffi.c still needs target libffi for ffi_prep_cif and ffi_call, and linked Wasm variants of the other libraries are missing. The local Emscripten ports directory contains SDL2, PNG, JPEG, FreeType and Vorbis but no ready libffi, libsndfile or FFmpeg port. Keep full movie and HLL support when cross-building.

Manager 0.7.0 windows-x86_64 ZIP was extracted to out/manager after matching release digest 3495eeb6669e2269a9a814a8de15f4da84c974e88b32db8a824078da6e849b03. The official Manager invokes run_manager_cli. Source/Programs/shinki-emu-headless/src/lib.rs performs recognized game directory detection before files::library and load_for_game. An empty directory cannot validate this route. Do not fabricate a game.
