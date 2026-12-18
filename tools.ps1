# Optional setup on a new Windows workstation. Run from PowerShell 7.
param([string]$Tools="$PSScriptRoot/../tmp/mobile-tools")
$ErrorActionPreference="Stop"
New-Item -ItemType Directory -Force $Tools | Out-Null
$packages=@(
 @("build-tools_r35_windows.zip","af059bb67cf7786f45ee0db85e2d24985df1b4b6","android-15/aapt2.exe"),
 @("platform-35_r02.zip","0bb560a90a7a2cbd0dd8348224d518b638fe7949","android-35/android.jar"),
 @("android-ndk-r28c-windows.zip","086bba43ff2f5eb0e387b15c8278bb4e0d89ba1d","android-ndk-r28c/source.properties")
)
foreach($pkg in $packages){
    $name,$digest,$marker=$pkg
    if(Test-Path "$Tools/$marker"){continue}
    $archive=Join-Path $Tools $name
    curl.exe -fsSL --retry 2 "https://dl.google.com/android/repository/$name" -o $archive
    if($LASTEXITCODE -or (Get-FileHash $archive -Algorithm SHA1).Hash -ne $digest){throw "Download verification failed for $name"}
    tar.exe -xf $archive -C $Tools
    if($LASTEXITCODE){throw "Extraction failed for $name"}
}
