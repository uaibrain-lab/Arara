# SPDX-License-Identifier: GPL-3.0-or-later
# Run immediately after a successful host build, or verify its proof before packing.
[CmdletBinding()]
param(
    [string] $BuildDir = 'build-uwp',
    [string] $ExpectedCommit,
    [string] $Executable,
    [switch] $Verify
)
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$commit = (& git -C $repo rev-parse HEAD).Trim()
if ($LASTEXITCODE -ne 0 -or $commit -notmatch '^[0-9a-f]{40}$') { throw 'Cannot determine source commit' }
if ($ExpectedCommit -and $commit -ne $ExpectedCommit) { throw 'Wrong source checkout' }
& git -C $repo diff --quiet HEAD --
if ($LASTEXITCODE -ne 0) { throw 'Tracked source changes must be committed before producing a verified package' }
$bin = Join-Path $repo "$BuildDir/bin"
if (!$Executable) { $Executable = Join-Path $bin 'jadyx.exe' }
$proof = Join-Path $bin 'Arara-Host-Provenance.json'
$manifestPath = Join-Path $repo 'dist/uwp/AppxManifest.xml'
[xml]$manifest = Get-Content -LiteralPath $manifestPath -Raw
if ($manifest.Package.Properties.DisplayName -ne 'Arara' -or $manifest.Package.Applications.Application.VisualElements.DisplayName -ne 'Arara') {
    throw 'Not an Arara manifest'
}
$files = [ordered]@{}
$files['jadyx.exe'] = (Get-FileHash -LiteralPath $Executable -Algorithm SHA256).Hash.ToLowerInvariant()
$assetDir = Join-Path $repo 'dist/uwp/Assets'
foreach ($asset in @('JadyxLogo.png','LaunchLogo.png','SplashScreen.scale-200.png','Square150x150Logo.scale-200.png','Square44x44Logo.scale-200.png','StoreLogo.scale-200.png','Wide310x150Logo.scale-200.png')) {
    $files["Assets/$asset"] = (Get-FileHash -LiteralPath (Join-Path $assetDir $asset) -Algorithm SHA256).Hash.ToLowerInvariant()
}
if ($Verify) {
    $record = Get-Content -LiteralPath $proof -Raw | ConvertFrom-Json
    if ($record.schema -ne 1 -or $record.commit -ne $commit -or @($record.files.PSObject.Properties).Count -ne $files.Count) { throw 'Host proof is stale or invalid' }
    foreach ($file in $files.Keys) {
        $item = $record.files.PSObject.Properties[$file]
        if (!$item -or $item.Value -ne $files[$file]) { throw "Host proof mismatch: $file" }
    }
    return $proof
}
[ordered]@{schema=1;commit=$commit;files=$files} | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $proof -Encoding UTF8
Write-Output $proof
