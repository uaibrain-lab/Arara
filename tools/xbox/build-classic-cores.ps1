# SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Builds the classic consoles' libretro cores pinned in tools/xbox/classic-cores.txt as UWP DLLs, and
# leaves in -OutDir each DLL, its licence and Classic-Cores.json (what was built from which revision).
# Each DLL is checked before it is kept: the libretro functions are exported, and it imports nothing a
# UWP app may not load.
#
#   tools/xbox/build-classic-cores.ps1 -WorkDir C:\work\classic -OutDir classic-out [-Only mesen[,melonds]]
#       [-List <another list of the same columns>]
param(
    [Parameter(Mandatory = $true)] [string] $WorkDir,
    [Parameter(Mandatory = $true)] [string] $OutDir,
    [string] $Only = '',
    [string] $Generator = '',
    [string] $List = 'tools\xbox\classic-cores.txt'
)
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
New-Item -ItemType Directory -Force $WorkDir, $OutDir | Out-Null
$OutDir = (Resolve-Path $OutDir).Path

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$dumpbin = Get-ChildItem "$vs\VC\Tools\MSVC\*\bin\Hostx64\x64\dumpbin.exe" | Sort-Object FullName | Select-Object -Last 1
if (!$dumpbin) { throw 'dumpbin unavailable' }
if (!$Generator) {
    # The Visual Studio the runner has, by its own numbers: 17 is 2022, 18 is 2026.
    $major = ([version](& $vswhere -latest -products '*' -property installationVersion)).Major
    $year = @{ 16 = '2019'; 17 = '2022'; 18 = '2026' }[$major]
    if (!$year) { throw "Visual Studio $major is not known here" }
    $Generator = "Visual Studio $major $year"
}
Write-Host "classic: generator $Generator"

# What a core may import: the API sets, the app CRT and a few system libraries every UWP app has.
$allowed = '^(api-ms-win-.*|ext-ms-win-.*|vcruntime140(_1)?_app\.dll|msvcp140(_1|_2|_atomic_wait|_codecvt_ids)?_app\.dll|kernel32\.dll|ws2_32\.dll|bcrypt\.dll|ole32\.dll|oleaut32\.dll|d3d11\.dll|dxgi\.dll|d3dcompiler_47\.dll|iphlpapi\.dll)$'
$exports = 'retro_api_version', 'retro_init', 'retro_deinit', 'retro_get_system_info', 'retro_get_system_av_info',
    'retro_set_environment', 'retro_run', 'retro_load_game', 'retro_unload_game', 'retro_serialize',
    'retro_unserialize', 'retro_serialize_size', 'retro_get_memory_data', 'retro_get_memory_size'

$built = @()
$failed = @()
foreach ($line in Get-Content (Join-Path $repo $List)) {
    if ($line -match '^\s*(#|$)') { continue }
    $name, $url, $revision, $method, $licence = $line -split '\s+'
    if ($Only -and ($Only -split ',' | ForEach-Object { $_.Trim() }) -notcontains $name) { continue }
    # Every core is tried: one that fails does not hide what the others do.
    try {
    if ($revision -notmatch '^[0-9a-f]{40}$') { throw "$name : the revision must be a full commit" }
    $source = Join-Path $WorkDir "src-$name"
    if (!(Test-Path (Join-Path $source '.git'))) {
        git init -q $source
        git -C $source remote add origin $url
    }
    git -C $source fetch -q --depth 1 origin $revision
    if ($LASTEXITCODE) { throw "$name : fetch failed" }
    git -C $source checkout -q --force FETCH_HEAD
    git -C $source submodule update -q --init --depth 1 --recursive
    $head = (git -C $source rev-parse HEAD).Trim()
    if ($head -ne $revision) { throw "$name : checked out $head, not $revision" }
    # What a UWP build needs changed in the core's own code, kept beside its recipe.
    $patch = Join-Path $repo "tools\xbox\classic\patches\$name.patch"
    if (Test-Path $patch) {
        git -C $source apply --whitespace=nowarn $patch
        if ($LASTEXITCODE) { throw "$name : the patch does not apply" }
    }

    $build = Join-Path $WorkDir "build-$name"
    $common = @('-G', $Generator, '-A', 'x64', '-DCMAKE_SYSTEM_NAME=WindowsStore', '-DCMAKE_SYSTEM_VERSION=10.0')
    switch ($method) {
        'recipe' {
            # A recipe may ask for clang-cl ('# toolset: ClangCL'): Visual Studio has no clang-cl for UWP
            # projects, so that one is built with Ninja in Visual Studio's UWP environment (vcvarsall
            # x64 uwp), and the recipe's CMake sets the UWP definitions and links by hand.
            $recipe = Get-Content (Join-Path $repo "tools\xbox\classic\cores\$name.cmake") -Raw
            $target = "${name}_libretro"
            if ($recipe -match '(?m)^# toolset: ClangCL') {
                # Visual Studio's own clang-cl first: its STL expects that version.
                $clang = Join-Path $vs 'VC\Tools\Llvm\x64\bin\clang-cl.exe'
                if (!(Test-Path $clang)) {
                    $found = Get-Command clang-cl -ErrorAction SilentlyContinue
                    $clang = if ($found) { $found.Source } else { Join-Path $env:ProgramFiles 'LLVM\bin\clang-cl.exe' }
                }
                Write-Host "classic: $name with $clang"
                if (!(Test-Path $clang)) { throw "$name : clang-cl not found" }
                $vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvarsall.bat'
                $classic = Join-Path $repo 'tools\xbox\classic'
                cmd /c "call `"$vcvars`" x64 uwp >nul && cmake -S `"$classic`" -B `"$build`" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY -DCMAKE_C_COMPILER=`"$clang`" -DCMAKE_CXX_COMPILER=`"$clang`" -DCLASSIC_UWP_BY_HAND=ON -DCLASSIC_CORE=$name `"-DCLASSIC_CORE_SOURCE=$source`" && cmake --build `"$build`" --target $target -- -k 0"
                if ($LASTEXITCODE) { throw "$name : clang-cl build failed" }
            } else {
                cmake -S (Join-Path $repo 'tools\xbox\classic') -B $build @common "-DCLASSIC_CORE=$name" "-DCLASSIC_CORE_SOURCE=$source"
            }
        }
        'mgba-cmake' { # mGBA's own CMake; kept for comparing with the recipe.
            # mGBA builds with MSVC by itself; only the libretro core, with nothing optional.
            $off = 'BUILD_QT', 'BUILD_SDL', 'BUILD_GL', 'BUILD_GLES2', 'BUILD_GLES3', 'BUILD_SHARED', 'BUILD_STATIC',
                'USE_FFMPEG', 'USE_ZLIB', 'USE_MINIZIP', 'USE_PNG', 'USE_LIBZIP', 'USE_SQLITE3', 'USE_ELF', 'USE_LUA',
                'USE_JSON_C', 'USE_DISCORD_RPC', 'USE_EPOXY', 'USE_EDITLINE', 'ENABLE_SCRIPTING', 'ENABLE_DEBUGGERS',
                'ENABLE_GDB_STUB', 'BUILD_UPDATER', 'BUILD_PERF', 'BUILD_TEST', 'BUILD_SUITE', 'BUILD_CINEMA', 'BUILD_HEADLESS'
            $flags = @('-DBUILD_LIBRETRO=ON', '-DSKIP_LIBRARY=ON', '-DCMAKE_BUILD_TYPE=Release') + ($off | ForEach-Object { "-D$_=OFF" })
            cmake -S $source -B $build @common @flags
            $target = 'mgba_libretro'
        }
        'dolphin' { # Dolphin's own CMake (its libretro core), UWP by hand: classic/dolphin/uwp-cache.cmake.
            $vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvarsall.bat'
            $cache = Join-Path $repo 'tools\xbox\classic\dolphin\uwp-cache.cmake'
            $target = 'dolphin_libretro'
            cmd /c "call `"$vcvars`" x64 uwp >nul && cmake -S `"$source`" -B `"$build`" -G Ninja -C `"$cache`" && cmake --build `"$build`" --target $target -- -k 0"
            if ($LASTEXITCODE) { throw "$name : Dolphin build failed" }
        }
        'ppsspp' { # PPSSPP's libretro Makefile, which has a UWP build of its own, run with MSYS2's make.
            $msys = 'C:\msys64\usr\bin'
            if (!(Test-Path "$msys\make.exe")) { & "$msys\pacman.exe" -S --noconfirm --needed make | Out-Host }
            $target = 'ppsspp_libretro'
            $env:MSYSTEM = 'MSYS'
            $env:CHERE_INVOKING = '1'
            $unix = (& "$msys\cygpath.exe" -u $source).Trim()
            & "$msys\bash.exe" -lc "cd '$unix/libretro' && make platform=windows_msvc2019_uwp_x64 -j4 -k"
            if ($LASTEXITCODE) { throw "$name : PPSSPP build failed" }
            New-Item -ItemType Directory -Force $build | Out-Null
            Copy-Item (Join-Path $source "libretro\$target.dll") $build -Force
        }
        'msvc2017-make' { # A libretro Makefile with a UWP build for Visual Studio 2017 (ParaLLEl-N64), run
            # with MSYS2's make: given the runner's Visual Studio as its install root, it finds that one's
            # compiler, libraries and Windows SDK. Where each keeps its Makefile and what it needs said:
            # - parallel_n64: picture by angrylion (software), and the x64 recompiler (ari64) beside the
            #   interpreters. Its linkage is assembled with nasm, and the struct offsets the assembly uses
            #   are regenerated with this compiler first: the ones it ships are gcc's on Linux.
            $make = @{
                parallel_n64 = @{ dir = '.'; vars = "WITH_DYNAREC=x86_64 HAVE_ARI64_X64=1 WANT_HACKTARUX=0 'NASMFLAGS=-f win64 -DWIN64' 'STRINGS=strings -a'"; tools = @('nasm', 'binutils'); first = 'asm-defines-regen'; show = 'mupen64plus-core/src/device/r4300/new_dynarec/x64/asm_defines_nasm.h' }
            }[$name]
            if (!$make) { throw "$name : no Makefile settings for msvc2017-make" }
            $msys = 'C:\msys64\usr\bin'
            $needed = @('make') + @($make.tools | Where-Object { $_ })
            & "$msys\pacman.exe" -S --noconfirm --needed @needed | Out-Host
            $target = "${name}_libretro"
            $env:MSYSTEM = 'MSYS'
            $env:CHERE_INVOKING = '1'
            $unix = (& "$msys\cygpath.exe" -u $source).Trim()
            $vsUnix = (& "$msys\cygpath.exe" -u $vs).Trim()
            if ($make.first) {
                & "$msys\bash.exe" -lc "cd '$unix/$($make.dir)' && make platform=windows_msvc2017_uwp_x64 'VsInstallRoot=$vsUnix' $($make.vars) $($make.first)"
                if ($LASTEXITCODE) { throw "$name : make $($make.first) failed" }
                if ($make.show) { Get-Content (Join-Path $source $make.show) | ForEach-Object { Write-Host "classic: $name $_" } }
            }
            & "$msys\bash.exe" -lc "cd '$unix/$($make.dir)' && make platform=windows_msvc2017_uwp_x64 'VsInstallRoot=$vsUnix' $($make.vars) -j4 -k"
            if ($LASTEXITCODE) { throw "$name : make failed" }
            New-Item -ItemType Directory -Force $build | Out-Null
            Copy-Item (Join-Path $source "$($make.dir)\$target.dll") $build -Force
        }
        default { throw "$name : unknown method $method" }
    }
    if ($LASTEXITCODE) { throw "$name : configure failed" }
    if (!(Get-ChildItem $build -Recurse -Filter "$target.dll" -ErrorAction SilentlyContinue)) {
        cmake --build $build --config Release --target $target --parallel
        if ($LASTEXITCODE) { throw "$name : build failed" }
    }
    $dll = Get-ChildItem $build -Recurse -Filter "$target.dll" | Where-Object { $_.FullName -match '\\Release\\' } | Select-Object -First 1
    if (!$dll) { $dll = Get-ChildItem $build -Recurse -Filter "$target.dll" | Select-Object -First 1 }
    if (!$dll) { throw "$name : $target.dll not found" }

    $listed = & $dumpbin.FullName /exports $dll.FullName | Out-String
    foreach ($e in $exports) { if ($listed -notmatch "\b$e\b") { throw "$name : $e is not exported" } }
    $deps = & $dumpbin.FullName /dependents $dll.FullName | Where-Object { $_ -match '^\s+\S+\.dll\s*$' } | ForEach-Object { $_.Trim() }
    $bad = @($deps | Where-Object { $_.ToLowerInvariant() -notmatch $allowed })
    if ($bad) {
        foreach ($b in $bad) {
            $what = (& $dumpbin.FullName "/imports:$b" $dll.FullName | Where-Object { $_ -match '^\s+[0-9A-F]+\s+\w+\s*$' } | ForEach-Object { ($_.Trim() -split '\s+')[1] }) -join ', '
            Write-Host "classic: $name takes from ${b}: $what"
        }
        throw "$name : imports what a UWP app cannot load: $($bad -join ', ')"
    }
    if ($deps -contains 'KERNEL32.dll') {
        # kernel32 itself is fine for an app, but only for the functions in its app partition: name them, so
        # a desktop-only call shows up here and not as a load failure on the console.
        $k32 = (& $dumpbin.FullName /imports:KERNEL32.dll $dll.FullName | Where-Object { $_ -match '^\s+[0-9A-F]+\s+\w+\s*$' } | ForEach-Object { ($_.Trim() -split '\s+')[1] }) -join ', '
        Write-Host "classic: $name takes from KERNEL32.dll: $k32"
    }

    Copy-Item $dll.FullName (Join-Path $OutDir "$target.dll") -Force
    # Files the core reads from its system folder (fonts, shaders, game settings), beside it in the package.
    $assets = switch ($method) { 'ppsspp' { @('assets', 'PPSSPP') } 'dolphin' { @('Data\Sys', 'dolphin-emu\Sys') } default { $null } }
    if ($assets) {
        $to = Join-Path $OutDir $assets[1]
        if (Test-Path $to) { Remove-Item -Recurse -Force $to }
        New-Item -ItemType Directory -Force (Split-Path $to) | Out-Null
        Copy-Item -Recurse (Join-Path $source $assets[0]) $to
    }
    # ParaLLEl-N64 has no licence at its root; mupen64plus' is its core's.
    $licencePath = @{ parallel_n64 = 'mupen64plus-core\LICENSES' }[$name]
    $licenceFile = if ($licencePath) { Get-Item (Join-Path $source $licencePath) }
                   else { Get-ChildItem $source -File | Where-Object { $_.Name -match '^(LICEN[CS]E|COPYING)(\.(txt|md))?$' } | Select-Object -First 1 }
    if (!$licenceFile) { throw "$name : no licence file" }
    Copy-Item $licenceFile.FullName (Join-Path $OutDir "$target.LICENSE.txt") -Force
    $built += [ordered]@{
        name = $name; file = "$target.dll"; repository = $url; revision = $revision; licence = $licence
        sha256 = (Get-FileHash (Join-Path $OutDir "$target.dll") -Algorithm SHA256).Hash.ToLowerInvariant()
        imports = @($deps)
        assets = if ($assets) { $assets[1] -replace '\\', '/' } else { $null }
    }
    Write-Host "classic: $name $revision -> $target.dll ($((Get-Item (Join-Path $OutDir "$target.dll")).Length) bytes; imports $($deps -join ', '))"
    } catch {
        Write-Host "::error title=classic core $name::$($_ -replace "`r",'' -replace "`n",'%0A')"
        $failed += $name
    }
}
if (!$built -and !$failed -and $Only) { Write-Host "classic: nothing in $List matches -Only $Only"; return }
if (!$built) { throw 'No core was built' }
[ordered]@{ cores = $built } | ConvertTo-Json -Depth 4 | Set-Content -Encoding utf8 (Join-Path $OutDir 'Classic-Cores.json')
if ($failed) { throw "Cores that did not build: $($failed -join ', ')" }
