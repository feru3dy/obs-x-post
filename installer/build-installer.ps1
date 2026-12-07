# セットアップ exe（X投稿パネルを入れる.exe）を作る。ローカルでも GitHub Actions でも使う。
param(
    [string] $Configuration = 'RelWithDebInfo',
    [string] $DllPath = '',
    [string] $OutDir = ''
)
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$root = Split-Path $here -Parent
$spec = Get-Content (Join-Path $root 'buildspec.json') -Raw | ConvertFrom-Json
$name = $spec.name; $version = $spec.version
if (-not $OutDir) { $OutDir = Join-Path $here 'build' }

if (-not $DllPath) {
    $candidates = @(
        (Join-Path $root "release/$Configuration/$name/bin/64bit/$name.dll"),
        (Join-Path $root "build_x64/$Configuration/$name.dll")
    )
    $DllPath = $candidates | Where-Object { Test-Path $_ } | Select-Object -First 1
    if (-not $DllPath) { throw "プラグインの DLL が見つかりません（先にビルドしてください）: $($candidates -join ', ')" }
}

$build = Join-Path $here 'build'
New-Item -ItemType Directory -Force (Join-Path $build 'payload'), $OutDir | Out-Null
Copy-Item $DllPath (Join-Path $build 'payload/obs-x-post.dll') -Force
Copy-Item (Join-Path $root 'data/locale/en-US.ini') (Join-Path $build 'payload/en-US.ini') -Force

$nums = ($version -split '[.-]' | Select-Object -First 3) + @('0','0','0','0') | Select-Object -First 4
@"
#pragma once
#define XPOST_VERSION_W L"$version"
#define XPOST_VERSION_A "$version"
#define XPOST_VERSION_NUM $($nums -join ',')
"@ | Set-Content (Join-Path $build 'version.h') -Encoding ascii

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
if (-not (Test-Path $vcvars)) { throw "Visual Studio の C++ ツールが見つかりません" }

$exe = Join-Path $OutDir "$name-$version-windows-x64-setup.exe"
$cmd = @(
    "call `"$vcvars`" >nul",
    "cd /d `"$here`"",
    "rc /nologo /c65001 /i build /fo build\setup.res setup.rc",
    "cl /nologo /utf-8 /std:c++17 /O2 /MT /W4 /EHsc /DUNICODE /D_UNICODE /I build setup.cpp build\setup.res /Fo:build\setup.obj /Fe:`"$exe`" /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTUAC:`"level='requireAdministrator' uiAccess='false'`" shell32.lib ole32.lib advapi32.lib user32.lib"
) -join ' && '
cmd.exe /c $cmd
if ($LASTEXITCODE -ne 0) { throw "セットアップのビルドに失敗しました" }
Write-Host "Built: $exe"
