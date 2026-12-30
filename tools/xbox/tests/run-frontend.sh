#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# The frontend tests of run-frontend.ps1, built on Linux with the sanitizers, as settings-regression runs
# them on every change. Each one builds against the language catalogs; cheats-page also takes the cheat
# text reader. The system settings test is its own step in the workflow.
set -euo pipefail
out=${1:-/tmp/frontend-tests}
mkdir -p "$out"
tests=(frontend-input controller-selection pad-mapping player-slots stick-navigation game-menu right-stick
       game-keyboard graphics-settings cheats-page mods-page amiibo-page text-entry localization-catalogs play-history
       classic-rewind classic-netplay)
catalogs=(src/jadyx/i18n/localization.cpp src/jadyx/i18n/locales/en.cpp src/jadyx/i18n/locales/es.cpp
          src/jadyx/i18n/locales/pt_br.cpp src/jadyx/i18n/locales/registry.cpp)
for test in "${tests[@]}"; do
    extra=()
    [[ $test == cheats-page ]] && extra=(src/core/memory/cheat_text.cpp)
    g++ -std=c++20 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -DJADYX_NO_WINRT \
        -include tools/xbox/tests/posix-localtime.h -Isrc "tools/xbox/tests/$test.cpp" "${extra[@]}" "${catalogs[@]}" \
        -o "$out/$test"
    (cd "$out" && "./$test")
done
