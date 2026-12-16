// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/ps4/detroit_launch.h"
#include "jadyx/library/game_library.h"
#include "jadyx/app/boot_media_route.h"
#include <cassert>
#include <chrono>
#include <iostream>

int main() {
    namespace D = Jadyx::Detroit;
    namespace fs = std::filesystem;
    const auto root = fs::temp_directory_path() / ("arara-detroit-test-" +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    struct Cleanup { fs::path path; ~Cleanup() { fs::remove_all(path); } } cleanup{root};
    auto game = D::GameRoot(root);
    fs::create_directories(game / "GameBoot");
    fs::create_directories(game / "GameData");
    assert(!D::Prepared(game));
    std::ofstream(D::Boot(game)) << "synthetic fixture";
    assert(!D::Prepared(game));
    std::ofstream(game / "GameBoot/content.bin") << "fixture";
    assert(D::Prepared(game));
    std::ofstream(game / "GameData/not-a-switch-game.nsp") << "fixture";
    std::ofstream(root / "games/other.nsp") << "fixture";
    const auto scan = Jadyx::ScanGameLibrary(root / "games");
    assert(scan.entries.size() == 2);
    bool found = false;
    for (const auto& entry : scan.entries) {
        if (entry.platform == Jadyx::GamePlatform::PS4Runtime) {
            found = true;
            assert(entry.name == L"Detroit: Become Human" && entry.display_version == L"1.00");
            assert(entry.relative_path == "CUSA08344/GameBoot/boot-linked.bin");
            assert(Jadyx::IsForeignMedia(Jadyx::ClassifyMediaPath(entry.relative_path.string())));
            assert(Jadyx::HasNativeWindowAdapter(entry.relative_path.string()));
        }
    }
    assert(found);
    assert(D::Candidate("C:\\LocalState\\games\\CUSA08344\\GameBoot\\boot-linked.bin"));
    assert(!D::Candidate("CUSA07408/GameBoot/boot-linked.bin"));
    assert(!D::Queue(root, "../escape"));
    assert(!D::Queue(root, "a/b"));
    assert(D::Queue(root, "{test-profile-1}"));
    assert(!D::Queue(root, "another"));
    assert(D::Consume(root) == "{test-profile-1}");
    assert(!D::Consume(root));
    assert(D::SaveRoot(root, "a") != D::SaveRoot(root, "b"));
    assert(D::Queue(root, "a"));
    assert(D::Cancel(root));
    assert(!D::Consume(root));
    assert(Jadyx::WriteFileAtomically(D::Request(root), "malformed"));
    assert(!D::Consume(root) && !fs::exists(D::Request(root)));
    assert(Jadyx::WriteFileAtomically(D::Request(root), std::string(D::RequestPrefix) + "../escape\n"));
    assert(!D::Consume(root) && !fs::exists(D::Request(root)));
    assert(!D::Staged(root));
    fs::create_directories(root / "Engines/CUSA08344");
    std::ofstream(root / "Engines/CUSA08344/tlou-uwp-runtime.dll") << "pretend staged";
    std::ofstream(root / "Engines/CUSA08344/vulkan_dzn.dll") << "pretend staged";
    assert(!D::Staged(root));
    std::ofstream(root / "Detroit-Native-Dependencies.json") << "fixture";
    assert(D::Staged(root)); // presence gate only; package-time PE validation is separate.
    std::cout << "Detroit prepared-library, foreign routing, one-shot restart and profile isolation PASS\n";
}
