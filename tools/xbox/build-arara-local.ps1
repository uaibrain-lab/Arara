# SPDX-License-Identifier: GPL-3.0-or-later
# Incremental local Xbox preview: build the selected central revision, never repack an old host.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidatePattern('^[0-9a-fA-F]{40}$')][string] $ExpectedCommit,
    [Parameter(Mandatory)][string] $Ps2ForkSourceDir,
    [string] $Ps2RuntimeDir,
    [string] $SpirvToDxil,
    [string] $PfxPath,
    [switch] $Fast,
    [switch] $Unsigned
)
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
function Assert-Exit([string] $operation) {
    if ($LASTEXITCODE -ne 0) { throw "$operation failed (exit $LASTEXITCODE)" }
}
function Assert-CleanRevision([string] $root, [string] $expected) {
    $actual = (& git -C $root rev-parse HEAD).Trim()
    Assert-Exit 'Read Git revision'
    if ($actual -ne $expected) { throw "Wrong checkout at $root. Expected $expected, got $actual" }
    & git -C $root diff --quiet HEAD --
    Assert-Exit 'Check tracked source changes'
}
$ps2Source = (Resolve-Path -LiteralPath $Ps2ForkSourceDir).Path
$ps2Pin = (Get-Content -LiteralPath (Join-Path $PSScriptRoot 'ps2-source-revision.txt') -Raw).Trim()
Assert-CleanRevision $repo $ExpectedCommit
Assert-CleanRevision $ps2Source $ps2Pin
# This revision contains the Arara shell, portal and consolidated PS2 integration.
& git -C $repo merge-base --is-ancestor 3ce18634a80a68633e3e5a3c82c1ba52f89073f0 HEAD
Assert-Exit 'Check central lineage'
if ($Unsigned -and $PfxPath) { throw 'Choose unsigned verification or signing, not both' }
if ($PfxPath) { $PfxPath = (Resolve-Path -LiteralPath $PfxPath).Path }
if ($Ps2RuntimeDir) { $Ps2RuntimeDir = (Resolve-Path -LiteralPath $Ps2RuntimeDir).Path }
if ($SpirvToDxil) { $SpirvToDxil = (Resolve-Path -LiteralPath $SpirvToDxil).Path }
$preset = if ($Fast) { 'uwp-x64-nolto' } else { 'uwp-x64' }
$buildDir = if ($Fast) { 'build-uwp-nolto' } else { 'build-uwp' }
Push-Location $repo
try {
    if ($Fast) { Write-Warning 'No LTO: suitable for UI and smoke tests, not performance comparisons.' }
    # Fail quickly on the real portal regression before spending time compiling.
    & node tools/xbox/tests/network-portal-page.cjs
    Assert-Exit 'Portal regression'
    # Invalidate any old proof first: failure or interruption must not bless an old binary.
    $oldProof = Join-Path $repo "$buildDir/bin/Arara-Host-Provenance.json"
    if (Test-Path -LiteralPath $oldProof) { Remove-Item -LiteralPath $oldProof -Force }
    & tools/xbox/build-env.bat cmake --preset $preset
    Assert-Exit 'Configure UWP'
    & tools/xbox/build-env.bat cmake --build --preset $preset --target jadyx
    Assert-Exit 'Build Arara host'
    Assert-CleanRevision $repo $ExpectedCommit
    & tools/xbox/host-build-provenance.ps1 -BuildDir $buildDir -ExpectedCommit $ExpectedCommit
    if (!$SpirvToDxil) {
        & tools/xbox/build-spirv-to-dxil.ps1
        $SpirvToDxil = (Resolve-Path (Join-Path $repo '../mesa-build/build-uwp/src/microsoft/spirv_to_dxil/spirv_to_dxil.dll')).Path
    }
    $params = @{
        BuildDir = $buildDir
        OutDir = "$buildDir/package"
        Library = $true
        RequireShaders = $true
        RequireHostProvenance = $true
        Ps2ForkSourceDir = $ps2Source
        SpirvToDxil = $SpirvToDxil
    }
    if ($Ps2RuntimeDir) { $params.Ps2RuntimeDir = $Ps2RuntimeDir } else { $params.BuildPs2 = $true }
    if ($Unsigned) { $params.Unsigned = $true }
    if ($PfxPath) { $params.PfxPath = $PfxPath }
    & tools/xbox/package-appx.ps1 @params
    $appx = Join-Path $repo "$buildDir/package/jadyx.appx"
    if (!(Test-Path -LiteralPath $appx -PathType Leaf)) { throw 'Package missing' }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $archive = [IO.Compression.ZipFile]::OpenRead($appx)
    try {
        $entries = @{}
        foreach ($entry in $archive.Entries) { $entries[$entry.FullName.Replace('\','/')] = $entry }
        foreach ($name in @('AppxManifest.xml','jadyx.exe','Arara-Host-Provenance.json','uaibrain_ps2_embedded.dll','PS2-Build-Provenance.json','PS2-Native-Dependencies.json','resources.pri')) {
            if (!$entries.ContainsKey($name)) { throw "Package missing $name" }
        }
        if (!$Unsigned -and !$entries.ContainsKey('AppxSignature.p7x')) { throw 'Package signature missing' }
        $reader = New-Object IO.StreamReader($entries['Arara-Host-Provenance.json'].Open())
        try { $record = $reader.ReadToEnd() | ConvertFrom-Json } finally { $reader.Dispose() }
        if ($record.commit -ne $ExpectedCommit) { throw 'Package provenance differs from requested revision' }
        $sha = [Security.Cryptography.SHA256]::Create()
        try {
            foreach ($file in $record.files.PSObject.Properties) {
                if (!$entries.ContainsKey($file.Name)) { throw "Package missing provenance entry $($file.Name)" }
                $stream = $entries[$file.Name].Open()
                try { $digest = [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','').ToLowerInvariant() }
                finally { $stream.Dispose() }
                if ($digest -ne $file.Value) { throw "Package hash mismatch: $($file.Name)" }
            }
        } finally { $sha.Dispose() }
    } finally { $archive.Dispose() }
    Write-Host "Verified source: $ExpectedCommit"
    Write-Host "Package: $appx"
    Get-FileHash -LiteralPath $appx -Algorithm SHA256
    Write-Host 'Scope: Eden and PS2; no claim of hardware validation or other native engines.'
    if ($Unsigned) { Write-Warning 'Unsigned verification package, not an installable delivery.' }
} finally { Pop-Location }
