# SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
# SPDX-License-Identifier: GPL-3.0-or-later
# The library's screens as pictures (tools/xbox/tests/library-screens.cpp): links jadyx's objects
# again as a console program, after the host build, and draws each screen in Portuguese, Spanish
# and English into build-uwp/test-results/library-screens.
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '../../..')).Path
Push-Location $root
try {
    cmd /c "tools\xbox\build-env.bat cmake --build --preset uwp-x64 --target arara_screens 2>&1" | Tee-Object screens-build.log
    if ($LASTEXITCODE) {
        $lines = Select-String -Path screens-build.log -Pattern ' error [A-Z]+\d+|fatal error|CMake Error|unresolved external' | Select-Object -First 60 -ExpandProperty Line
        throw ("The screens program did not build:`n" + ($lines -join "`n"))
    }
    $exe = Get-ChildItem build-uwp -Recurse -Filter arara_screens.exe | Select-Object -First 1
    if (!$exe) { throw 'arara_screens.exe not found' }
    # The objects import the Store CRT, which lives in the VCLibs framework package: its DLLs go
    # beside the program, as a package would bring them.
    $vclibs = $null
    foreach ($pf in @(${env:ProgramFiles(x86)}, $env:ProgramFiles)) {
        if (-not $pf) { continue }
        $candidate = Join-Path $pf 'Microsoft SDKs\Windows Kits\10\ExtensionSDKs\Microsoft.VCLibs\14.0\Appx\Retail\x64\Microsoft.VCLibs.x64.14.00.appx'
        if (Test-Path -LiteralPath $candidate) { $vclibs = $candidate; break }
    }
    if (!$vclibs) { throw 'Microsoft.VCLibs.x64.14.00.appx not found' }
    $crt = Join-Path $env:RUNNER_TEMP 'vclibs'
    if (!$env:RUNNER_TEMP) { $crt = Join-Path $env:TEMP 'vclibs' }
    Remove-Item -Recurse -Force $crt -ErrorAction SilentlyContinue
    Copy-Item -LiteralPath $vclibs (Join-Path $env:TEMP 'vclibs.zip') -Force
    Expand-Archive (Join-Path $env:TEMP 'vclibs.zip') $crt -Force
    Get-ChildItem $crt -Filter *.dll | Copy-Item -Destination $exe.DirectoryName -Force
    $out = Join-Path $root 'build-uwp/test-results/library-screens'
    New-Item -ItemType Directory -Force $out | Out-Null
    & $exe.FullName (Join-Path $root 'dist/uwp/Assets') $out
    if ($LASTEXITCODE) { throw "The screens program failed ($LASTEXITCODE)" }
    $count = (Get-ChildItem $out -Filter *.png).Count
    Write-Host "library screens: $count pictures"
    if ($count -eq 0) { throw 'No screen was drawn' }
} finally { Pop-Location }
