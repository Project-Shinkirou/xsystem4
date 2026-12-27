# Windows candidate

The upstream base is alpha-5.1 (e73abc3cd6865403a30f710b9922ecc186a2c4c0). The adapter includes 5d7336a6eee927b63833bbba4c40316360238f35.
The local attribution file proposes sequence 1 for package verification. Check the allocation before tagging.

Build the Windows player using Meson with -Dshinki=true --buildtype=release and a matching MinGW pkg-config environment. Keep its DLL imports dynamic. Set SHINKI_XSYSTEM4_WORKER to the staged directory containing the player, its private DLLs including SDL3 for sdl2-compat, engine resources and dependency notices. Use a separate MSVC x64 developer prompt for the ABI library. Set SHINKI_COREKIT_ROOT to the CoreKit checkout.

Run the locked producer from the repository root.

    python .shinki/core-ci.py --target x86_64-pc-windows-msvc --mode standalone --out ../candidate-input
