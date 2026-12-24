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
    # A copy of each in the log, as a 1280x720 JPEG in base64 between markers, for whoever can read
    # the log but not the artifact.
    if ($env:SCREENS_IN_LOG) {
        Add-Type -AssemblyName System.Drawing
        $jpeg = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object { $_.MimeType -eq 'image/jpeg' }
        $quality = New-Object System.Drawing.Imaging.EncoderParameters 1
        $quality.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter ([System.Drawing.Imaging.Encoder]::Quality), 82L
        foreach ($png in Get-ChildItem $out -Filter *.png | Sort-Object Name) {
            $source = [System.Drawing.Image]::FromFile($png.FullName)
            $small = New-Object System.Drawing.Bitmap 1280, 720
            $graphics = [System.Drawing.Graphics]::FromImage($small)
            $graphics.InterpolationMode = 'HighQualityBicubic'
            $graphics.DrawImage($source, 0, 0, 1280, 720)
            $memory = New-Object System.IO.MemoryStream
            $small.Save($memory, $jpeg, $quality)
            $text = [Convert]::ToBase64String($memory.ToArray())
            Write-Host "=== screen $($png.BaseName) ==="
            for ($i = 0; $i -lt $text.Length; $i += 4000) { Write-Host $text.Substring($i, [Math]::Min(4000, $text.Length - $i)) }
            Write-Host "=== end $($png.BaseName) ==="
            $graphics.Dispose(); $small.Dispose(); $source.Dispose(); $memory.Dispose()
        }
    }
} finally { Pop-Location }
