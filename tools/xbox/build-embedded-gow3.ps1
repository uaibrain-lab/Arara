#requires -Version 7.2
# Build the real GoW III DLL without packaging, signing or running the game.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$ForkSourceDir,
    [Parameter(Mandatory)][string]$DozenDll,
    [Parameter(Mandatory)][string]$MesaLicense,
    [Parameter(Mandatory)][string]$DxcRoot,
    [string]$ExpectedRevision = '06752c827b3c8030cc1e6b9934f4f0e00ebb2386',
    # Only for an explicitly selected engineering build; normal packaging retains the default.
    [switch]$ExperimentalNxStop,
    [string]$Python = 'python',
    [ValidateRange(1,64)][int]$Jobs = 4
)
$ErrorActionPreference = 'Stop'
$source = (Resolve-Path -LiteralPath $ForkSourceDir).Path
$dozen = (Resolve-Path -LiteralPath $DozenDll).Path
$mesa = (Resolve-Path -LiteralPath $MesaLicense).Path
$dxc = (Resolve-Path -LiteralPath $DxcRoot).Path
$revision = (& git -C $source rev-parse HEAD | Out-String).Trim()
if ($LASTEXITCODE -or $revision -ne $ExpectedRevision) { throw 'GoW III checkout revision mismatch' }
$dirty = (& git -C $source status --porcelain --untracked-files=no | Out-String).Trim()
if ($LASTEXITCODE -or $dirty) { throw 'GoW III source must be clean' }
$submodules = & git -C $source submodule status --recursive
if ($LASTEXITCODE -or ($submodules | Where-Object { $_ -match '^[-+U]' })) {
    throw 'Initialize pinned GoW III submodules before building'
}
$root = Join-Path $source 'xbox'
$local = Join-Path $root '.local'
$build = Join-Path $local 'arara-embedded-build'
New-Item -ItemType Directory -Force $local | Out-Null
if (!(Test-Path -LiteralPath (Join-Path $local 'deps/ffmpeg-install/lib/libavcodec.a'))) {
    & (Join-Path $root 'scripts/build-deps.ps1') -Python $Python
    if ($LASTEXITCODE) { throw 'GoW III dependency build failed' }
}
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$vs = & $vswhere -latest -property installationPath
if (!$vs) { throw 'Visual Studio C++ tools missing' }
& "$vs/Common7/Tools/Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation | Out-Null
$env:PATH = "$vs/VC/Tools/Llvm/x64/bin;$vs/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin;C:/Program Files/CMake/bin;C:/Program Files/Ninja;$env:PATH"
$nx = if ($ExperimentalNxStop) { 'ON' } else { 'OFF' }
& cmake -S $root -B $build -G Ninja -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl -DCMAKE_BUILD_TYPE=RelWithDebInfo -DGOW3_BUILD_GRAPHICS=ON -DGOW3_LINK_RENDERER=ON -DGOW3_EMBEDDED_HOST=ON -DGOW3_EMBEDDED_DLL=ON "-DGOW3_EXPERIMENTAL_NX_STOP=$nx" "-DGOW3_DOZEN_DLL=$dozen" "-DGOW3_MESA_LICENSE=$mesa" "-DGOW3_DXC_ROOT=$dxc"
if ($LASTEXITCODE) { throw 'Embedded GoW III configure failed' }
& cmake --build $build --target gow3_uwp --parallel $Jobs *> (Join-Path $local 'arara-embedded-build.log')
if ($LASTEXITCODE) {
    Get-Content (Join-Path $local 'arara-embedded-build.log') -Tail 50
    throw 'Embedded GoW III compile/link failed'
}
$layout = Join-Path $build 'embedded-layout'
# Refresh staged artifacts even after an incremental no-op build.
Copy-Item -LiteralPath $dozen -Destination (Join-Path $layout 'vulkan_dzn.dll') -Force
Copy-Item -LiteralPath (Join-Path $dxc 'bin/x64/dxil.dll') -Destination $layout -Force
Copy-Item -LiteralPath $mesa -Destination (Join-Path $layout 'ThirdParty/Mesa-MIT.txt') -Force
foreach ($name in @('LICENCE-MIT.txt','LICENSE-LLVM.txt','LICENSE-MS.txt')) {
    Copy-Item -LiteralPath (Join-Path $dxc $name) -Destination (Join-Path $layout "ThirdParty/DXC-$name") -Force
}
& (Join-Path $root 'scripts/check-imports.ps1') -Folder $layout
if ($LASTEXITCODE) { throw 'GoW III import gate failed' }
$dirty = (& git -C $source status --porcelain --untracked-files=no | Out-String).Trim()
$after = (& git -C $source rev-parse HEAD | Out-String).Trim()
if ($LASTEXITCODE -or $dirty -or $after -ne $revision) { throw 'GoW III checkout changed during build' }
[IO.File]::WriteAllText((Join-Path $layout 'source-revision.txt'), $revision + [Environment]::NewLine)
Write-Output "GOW3_RUNTIME_DIR=$layout"
