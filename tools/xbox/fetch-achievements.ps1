# SPDX-License-Identifier: GPL-3.0-or-later
# Puts the pinned achievement core and the SQLite source it needs under -OutDir and prints the
# CMake options that enable them. The core's repository may be private: -Token (or the variable
# ARARA_ACHIEVEMENTS_TOKEN) is a read-only token for it. Without access it prints nothing and the
# app builds without profiles, as a warning says.
param([string]$OutDir = "build-achievements", [string]$Token = $env:ARARA_ACHIEVEMENTS_TOKEN)
$ErrorActionPreference = "Stop"
$revision = (Get-Content (Join-Path $PSScriptRoot "achievements-source-revision.txt") -Raw).Trim()
if ($revision -notmatch '^[0-9a-f]{40}$') { throw "Invalid achievement core revision" }
New-Item -ItemType Directory -Force $OutDir | Out-Null
$root = (Resolve-Path $OutDir).Path
$core = Join-Path $root "core"

$env:GIT_TERMINAL_PROMPT = "0"
$git = @("-c", "credential.helper=", "-c", "core.autocrlf=false")
if ($Token) {
    $basic = [Convert]::ToBase64String([Text.Encoding]::ASCII.GetBytes("x-access-token:$Token"))
    $git += @("-c", "http.https://github.com/.extraheader=AUTHORIZATION: basic $basic")
}
if (Test-Path $core) { Remove-Item $core -Recurse -Force }
$ErrorActionPreference = "Continue" # git reports progress on stderr.
& git init -q $core 2>&1 | Out-Null
& git @git -C $core fetch -q --depth 1 https://github.com/uaibrain-lab/achievementstest $revision 2>&1 | Out-Null
$fetched = $LASTEXITCODE -eq 0
if ($fetched) { & git @git -C $core checkout -q --detach FETCH_HEAD 2>&1 | Out-Null; $fetched = $LASTEXITCODE -eq 0 }
$ErrorActionPreference = "Stop"
if (-not $fetched) {
    Write-Host "::warning title=Profiles left out::The achievement core is not readable from here: this build has no profile, achievements or recap."
    $global:LASTEXITCODE = 0 # The step that called this did not fail.
    return
}
if ((& git -C $core rev-parse HEAD).Trim() -ne $revision) { throw "Achievement core is not at the pinned revision" }

# SQLite 3.55.0, the amalgamation published on sqlite.org with this SHA3-256.
$zip = Join-Path $root "sqlite.zip"
Invoke-WebRequest "https://www.sqlite.org/2026/sqlite-amalgamation-3550000.zip" -OutFile $zip -UseBasicParsing
$hash = (& python -c "import hashlib,sys; print(hashlib.sha3_256(open(sys.argv[1],'rb').read()).hexdigest())" $zip).Trim()
if ($hash -ne "d1ae05ff834bde94ce8d795034d3727ea12fae09711b96703539ba580b824214") { throw "SQLite checksum mismatch: $hash" }
Expand-Archive $zip $root -Force
$sqlite = Join-Path $root "sqlite-amalgamation-3550000"
"-DARARA_ACHIEVEMENTS_SOURCE_DIR=$($core -replace '\\','/') -DARARA_ACHIEVEMENTS_SQLITE_SOURCE_DIR=$($sqlite -replace '\\','/')"
