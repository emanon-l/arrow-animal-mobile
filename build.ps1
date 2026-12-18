param([string]$Tools = "$PSScriptRoot/../tmp/mobile-tools")
$ErrorActionPreference="Stop"
Set-Location $PSScriptRoot
$Tools=[IO.Path]::GetRelativePath($PSScriptRoot,(Resolve-Path $Tools).Path)
$bt="$Tools/android-15"
$api="$Tools/android-35/android.jar"
$llvm="$Tools/android-ndk-r28c/toolchains/llvm/prebuilt/windows-x86_64/bin"
function Invoke-BuildStep(${buildExecutable}) { & ${buildExecutable} @args; if($LASTEXITCODE -ne 0){ throw "${buildExecutable} exited with $LASTEXITCODE" } }
$work="build/job-"+[guid]::NewGuid().ToString("N")
New-Item -ItemType Directory -Force "$work/classes","$work/dex","release" | Out-Null
$env:TEMP=(Resolve-Path $work).Path
$env:TMP=$env:TEMP
foreach($pair in @("arm64-v8a:aarch64-linux-android","armeabi-v7a:armv7a-linux-androideabi","x86_64:x86_64-linux-android")){
    $abi,$target=$pair.Split(":")
    $out="$work/lib/$abi"
    New-Item -ItemType Directory -Force $out | Out-Null
    Invoke-BuildStep "$llvm/clang.exe" "--target=${target}26" -Wno-empty-body -std=c17 -O2 -fPIC -shared -fvisibility=hidden "-Wl,-z,max-page-size=16384" "-Wl,-soname,libarrow.so" "-Wl,--no-undefined" "-Wl,-s" native/game_api.c native/bridge.c -o "$out/libarrow.so"
}
Invoke-BuildStep "$bt/aapt2.exe" compile --dir res -o "$work/res.zip"
Invoke-BuildStep "$bt/aapt2.exe" link -I $api --manifest AndroidManifest.xml -o "$work/base.apk" "$work/res.zip"
Invoke-BuildStep javac -encoding UTF-8 -source 8 -target 8 -bootclasspath "$api;$bt/core-lambda-stubs.jar" -d "$work/classes" src/Engine.java src/Main.java
Invoke-BuildStep jar cf "$work/app.jar" -C "$work/classes" .
Invoke-BuildStep java -cp "$bt/lib/d8.jar" com.android.tools.r8.D8 --min-api 26 --lib $api --output "$work/dex" "$work/app.jar"
Invoke-BuildStep jar uf "$work/base.apk" -C "$work/dex" classes.dex -C $work lib -C . assets
$entries= & jar tf "$work/base.apk"
if($entries -match "\\" -or ($entries -match "^assets/levels/[0-9]+.json$").Count -ne 48){ throw "Invalid asset paths" }
Invoke-BuildStep "$bt/zipalign.exe" -f -P 16 4 "$work/base.apk" "$work/aligned.apk"
$ks='build/preview.jks'
if(!(Test-Path $ks)){
    Invoke-BuildStep keytool -genkeypair -keystore $ks -storepass android -keypass android -alias preview -keyalg RSA -keysize 3072 -validity 3650 -dname "CN=Jieguo Mobile Local Preview"
}
$apk="release/ArrowAnimal-v0.1.0.apk"
Invoke-BuildStep java -jar "$bt/lib/apksigner.jar" sign --ks $ks --ks-pass pass:android --out $apk "$work/aligned.apk"
Invoke-BuildStep java -jar "$bt/lib/apksigner.jar" verify --verbose $apk
Invoke-BuildStep "$bt/zipalign.exe" -c -P 16 4 $apk
Invoke-BuildStep "$bt/aapt2.exe" dump badging $apk | Select-String "package:|sdkVersion|application-label:|launchable-activity|native-code"
Get-FileHash $apk | Format-List
