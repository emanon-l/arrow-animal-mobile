param([string]$Tools="$PSScriptRoot/../tmp/mobile-tools")
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$bin="$Tools/android-ndk-r28c/toolchains/llvm/prebuilt/windows-x86_64/bin"
$sys="$Tools/wasi-sysroot"
New-Item -ItemType Directory -Force build | Out-Null
$env:TMP=$env:TEMP=(Resolve-Path build).Path
& "$bin/clang.exe" --target=wasm32-wasi "--sysroot=$sys" -nostdlib -std=c17 -O3 -Wno-empty-body -ffunction-sections -fdata-sections "-Wl,--no-entry,--export=input,--export=output,--export=create_level,--export-memory,--gc-sections,--strip-all,-z,stack-size=2097152" native/creator/mobile.c native/creator/vision.c native/creator/board.c native/creator/mixed.c native/game_api.c -lc -lm -o build/creator.wasm
if ($LASTEXITCODE) {throw 'Could not build creator'}
$encoded=[Convert]::ToBase64String([IO.File]::ReadAllBytes((Resolve-Path build/creator.wasm)))
[IO.File]::WriteAllText("$PSScriptRoot/assets/engine.js","const creatorBytes='$encoded';",[Text.Encoding]::ASCII)
node -e "console.log(WebAssembly.Module.imports(new WebAssembly.Module(require('fs').readFileSync('build/creator.wasm'))))"
