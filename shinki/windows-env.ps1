if (!$env:MSYS2_ROOT -or !$env:VCPKG_ROOT) { throw "Set MSYS2_ROOT and VCPKG_ROOT before staging the worker" }
$m=$env:MSYS2_ROOT.Replace('\','/')
if (!$env:PKG_CONFIG) { $env:PKG_CONFIG=(Get-Command pkg-config -ErrorAction Stop).Source }
$d="$PWD/out/deps".Replace('\','/')
$v=(Join-Path $env:VCPKG_ROOT "installed/x64-windows").Replace('\','/')
$env:Path="$(Split-Path $env:PKG_CONFIG);$d/mingw64/bin;$m/mingw64/bin;$d/usr/bin;$env:Path;$m/usr/bin;$v/bin"
$env:PKG_CONFIG_PATH="$d/pc"
$env:CC='gcc'
$env:SDL_AUDIODRIVER='dummy'
$env:CMAKE_PREFIX_PATH=''
New-Item -ItemType Directory -Force "$d/pc" | Out-Null
foreach($root in "$m/mingw64","$d/mingw64",$v){
 foreach($file in Get-ChildItem "$root/lib/pkgconfig/*.pc"){
 if($file.BaseName -notin 'zlib','libwebp','libsharpyuv','libpng','libpng16','libturbojpeg','libffi','glew','cglm','freetype2','sdl2','sndfile','libavcodec','libavformat','libavutil','libswscale'){continue}
 if($root -eq $v -and $file.BaseName -notlike 'libav*' -and $file.BaseName -ne 'libswscale'){continue}
 $pc=(Get-Content $file.FullName -Raw).Replace('/mingw64',$root).Replace('${pcfiledir}/../..',$root) -replace '(?m)^(Requires.private|Libs.private):.*',''
 if($root -eq $v){$pc=$pc -replace '(?m)^Libs:.*',("Libs: $root/lib/"+$file.BaseName.Substring(3)+'.lib')}
 [IO.File]::WriteAllText("$d/pc/$($file.Name)",$pc)
 }
}
@"
Name: GL
Description: Windows OpenGL
Version: 1.1
Libs: -lopengl32
"@ | Set-Content "$d/pc/gl.pc" -Encoding ascii
$env:LDFLAGS="-L$m/mingw64/lib -liconv"
$env:BISON_PKGDATADIR="$d/usr/share/bison"
$env:M4="$d/usr/bin/m4.exe"
