param([Parameter(Mandatory)][string]$CoreKit,
      [Parameter(Mandatory)][string]$SDL2,
      [switch]$Worker)
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
$env:SDL_AUDIODRIVER='dummy'
$env:Path="$SDL2/lib;$env:Path"
$include='Source/FamilyApi/shinki-emu-abi/include'
function Assert-ToolSuccess { if($LASTEXITCODE){throw "Tool exited with $LASTEXITCODE"} }
New-Item -ItemType Directory -Force out/abi,out/diagnostic | Out-Null
git -C $CoreKit show "e1de471b7ae6c54a6c1e7fe1b9f1f27cec92d922:$include/shinki_emu.h" | Set-Content out/abi/shinki_emu.h -Encoding ascii
Assert-ToolSuccess
g++ -std=c++17 -static -shared "-I$CoreKit/$include" shinki/core.cpp -lole32 -o out/shinki_emu_xsystem4.dll
Assert-ToolSuccess
g++ -std=c++17 -static -Iout/abi shinki/check.cpp -o out/check.exe
Assert-ToolSuccess
& ./out/check.exe
Assert-ToolSuccess
gcc "-I$SDL2/include/SDL2" shinki/child.c shinki/channel_test.c "$SDL2/lib/SDL2.dll" -o out/channel_test.exe
Assert-ToolSuccess
& ./out/channel_test.exe
Assert-ToolSuccess
Copy-Item out/shinki_emu_xsystem4.dll out/diagnostic
python shinki/diagnostic.py out/diagnostic --diagnostic
Assert-ToolSuccess
if ($Worker) {
    $python=(Get-Command python).Source
    . ./shinki/windows-env.ps1
    $lock=$null
    for($i=0;$i -lt 60 -and !$lock;$i++) {
        try { $lock=[IO.File]::Open("D:\Workspace\shinki-new-build.lock",'OpenOrCreate','ReadWrite','None') }
        catch [IO.IOException] { Start-Sleep -Seconds 5 }
    }
    if (!$lock) { throw 'Shared build lock busy' }
    try {
        meson setup out/full -Dshinki=true -Dopengles=disabled --wrap-mode=nofallback -Dbuildtype=debug
        Assert-ToolSuccess
        python shinki/link-worker.py
        Assert-ToolSuccess
    } finally { $lock.Dispose() }
    $stage="out/xsystem4-$(Get-Date -Format yyyyMMddHHmmss)"
    & $python shinki/stage.py $stage out/full/src/xsystem4.exe out/shinki_emu_xsystem4.dll "$d/mingw64/bin" "$m/mingw64/bin" "$v/bin" out/manager
    Assert-ToolSuccess
}
