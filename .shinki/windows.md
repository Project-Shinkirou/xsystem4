# Windows candidate

The upstream base is 1.0.0 (d3cb6b400155c9fb3001843331029b0f46565481). The adapter includes 5d7336a6eee927b63833bbba4c40316360238f35.
Release 1.0.0-shinki-1 uses adapter sequence 1.

Build the Windows player using Meson with -Dshinki=true --buildtype=release and a matching MinGW pkg-config environment. Keep its DLL imports dynamic. Set SHINKI_XSYSTEM4_WORKER to the staged directory containing the player, its private DLLs including SDL3 for sdl2-compat, engine resources and dependency notices. Use a separate MSVC x64 developer prompt for the ABI library. Set SHINKI_COREKIT_ROOT to the CoreKit checkout.

Run the locked producer from the repository root.

    python .shinki/core-ci.py --target x86_64-pc-windows-msvc --mode standalone --out ../candidate-input
