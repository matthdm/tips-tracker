<#
.SYNOPSIS
  Builds and tests the TIPS Tracker Toolbox plugin. A wrapper around CMake that finds Visual Studio's copy of it.
.EXAMPLE
  .\build.ps1 -Target tips_tests -Run
  .\build.ps1 -Target TipsTracker -Dist -ApiBase https://example.net
  .\build.ps1 -Target TipsTracker -ToolboxDir external\GWToolboxpp   # a checkout you already have
#>
[CmdletBinding()]
param(
    [ValidateSet('tips_tests', 'TipsTracker')][string]$Target = 'tips_tests',
    [switch]$Run,
    [switch]$Dist,
    [string]$Config = 'RelWithDebInfo',
    [string]$ApiBase = 'https://tips-run.com',
    [string]$ToolboxDir = ''
)
# Native tools (git, cmake) write progress to stderr; check exit codes instead of treating that as an error.
$ErrorActionPreference = 'Continue'
$root = $PSScriptRoot
$buildDir = Join-Path $root 'build\vs' # binaryDir in CMakePresets.json

# 1. Visual Studio's CMake (the VS 2026 generator, as Toolbox's own preset uses).
$vs = @('Community', 'Professional', 'Enterprise') |
    ForEach-Object { "C:\Program Files\Microsoft Visual Studio\18\$_" } |
    Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $vs) { throw 'Visual Studio 18 (2026) with the C++ desktop workload is required (Toolbox 8.34 builds with it).' }
$cmakeBin = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin'
$cmake = Join-Path $cmakeBin 'cmake.exe'

# 2. By default CMake downloads the pinned Toolbox source. A checkout of your own must be at the same commit.
$toolbox = ''
if ($ToolboxDir) {
    if (-not (Test-Path $ToolboxDir)) { throw "Toolbox source not found at $ToolboxDir" }
    $toolbox = (Resolve-Path $ToolboxDir).Path
    $pin = Get-Content (Join-Path $root 'TOOLBOX_VERSION')
    $head = (git -C $toolbox rev-parse HEAD | Out-String).Trim()
    if ($head -ne $pin[1].Trim()) {
        throw "Toolbox at $toolbox is $head but the plugin is pinned to $($pin[0]) ($($pin[1])). Check out the pinned commit."
    }
    $toolbox = $toolbox.Replace('\', '/') # CMake wants forward slashes
}

# 3. Configure every time: it takes seconds, and it is what picks up newly added source files.
& $cmake -S $root --preset default "-DTIPS_API_BASE=$ApiBase" "-DFETCHCONTENT_SOURCE_DIR_TOOLBOX=$toolbox"
if ($LASTEXITCODE -ne 0) { throw 'configure failed' }
& $cmake --build $buildDir --config $Config --target $Target -- /m /nologo /v:m
if ($LASTEXITCODE -ne 0) { throw "build of $Target failed" }

# 4. Run the tests / collect the DLL.
if ($Run -and $Target -eq 'tips_tests') {
    & (Join-Path $cmakeBin 'ctest.exe') --test-dir $buildDir -C $Config -V
    if ($LASTEXITCODE -ne 0) { throw 'tests failed' }
}
if ($Dist -and $Target -eq 'TipsTracker') {
    $out = Join-Path $root 'dist'
    New-Item -ItemType Directory -Force $out | Out-Null
    Copy-Item (Join-Path $buildDir "bin\$Config\TipsTracker.dll") $out -Force
    Write-Host "dist: $out\TipsTracker.dll"
}
