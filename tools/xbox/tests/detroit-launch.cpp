// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/ps4/detroit_launch.h"
#include "jadyx/library/game_library.h"
#include "jadyx/app/boot_media_route.h"
#include <cassert>
#include <chrono>
#include <iostream>
#include <set>

int main() {
    namespace P = Jadyx::PS4;
    namespace fs = std::filesystem;
    const auto root = fs::temp_directory_path() / ("arara-ps4-test-" +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    struct Cleanup { fs::path path; ~Cleanup() { fs::remove_all(path); } } cleanup{root};
    for (const auto& title : P::Titles) {
        auto game = P::GameRoot(root, title);
        auto boot = P::BootFolder(game, title);
        fs::create_directories(boot);
        fs::create_directories(game / std::string(title.data_folder));
        assert(!P::Prepared(game, title));
        std::ofstream(P::Boot(game, title)) << "fixture";
        assert(!P::Prepared(game, title));
        std::ofstream(boot / "content.bin") << "fixture";
        if (title.abi == 2) {
            assert(!P::Prepared(game, title));
            std::ofstream(boot / "boot-memory.bin") << "fixture";
            std::ofstream(boot / "patches.bin") << "fixture";
            assert(!P::Prepared(game, title));
            std::ofstream(boot / "patches-540p.bin") << "fixture";
        }
        assert(P::Prepared(game, title));
        std::ofstream(game / std::string(title.data_folder) / "not-a-switch-game.nsp") << "fixture";
        assert(P::CandidateTitle(P::Boot(game,title).string()) == &title);
        assert(!P::Queue(root, "../escape", title));
        assert(!P::Queue(root, "a/b", title));
        assert(P::Queue(root, "{test-profile-1}", title));
        assert(!P::Queue(root, "another",title));
        auto request = P::Consume(root);
        assert(request && request->profile == "{test-profile-1}" && request->title == &title);
        assert(!P::Consume(root));
        assert(P::SaveRoot(root,"a",title) != P::SaveRoot(root,"b",title));
        assert(P::SaveRoot(root,"a",title).filename() == std::string(title.id));
        assert(!P::Staged(root,title));
    }
    std::ofstream(root / "games/other.nsp") << "fixture";
    const auto scan = Jadyx::ScanGameLibrary(root / "games");
    assert(scan.entries.size() == 6);
    std::set<std::string> found;
    for (const auto& entry : scan.entries) {
        if (entry.platform != Jadyx::GamePlatform::PS4Runtime) continue;
        const auto* title=P::CandidateTitle(entry.relative_path.string());
        assert(title && entry.name == title->name && entry.display_version == title->version);
        found.insert(std::string(title->id));
        assert(Jadyx::IsForeignMedia(Jadyx::ClassifyMediaPath(entry.relative_path.string())));
        assert(Jadyx::HasNativeWindowAdapter(entry.relative_path.string()));
    }
    assert(found.size()==5);
    assert(P::Candidate("C:\\LocalState\\games\\CUSA08344\\GameBoot\\boot-linked.bin"));
    assert(!P::Candidate("CUSA00900/GameBoot/boot-linked.bin"));
    assert(!P::Candidate("CUSA99999/GameBoot/boot-linked.bin"));
    const auto& title=P::Titles[0];
    assert(P::Queue(root,"a",title) && P::Cancel(root) && !P::Consume(root));
    for (const auto& bytes : {std::string("malformed"),std::string(P::RequestPrefix)+"CUSA99999\nuser\n",
                              std::string(P::RequestPrefix)+"CUSA08344\n../escape\n"}) {
        assert(Jadyx::WriteFileAtomically(P::Request(root),bytes));
        assert(!P::Consume(root) && !fs::exists(P::Request(root)));
    }
    std::ofstream(root / "PS4-Native-Dependencies.json") << "fixture";
    auto engine=root/"Engines"/std::string(title.id);
    fs::create_directories(engine);
    std::ofstream(engine/std::string(title.runtime)) << "fixture";
    std::ofstream(engine/"vulkan_dzn.dll") << "fixture";
    assert(!P::Staged(root,title));
    std::ofstream(engine/"Arara-Native-Dependencies.json") << "fixture";
    assert(P::Staged(root,title));
    for (auto& other : P::Titles) if (&other != &title) assert(!P::Staged(root,other));
    std::cout << "All five PS4 prepared-library, routing, one-shot restart and profile isolation PASS\n";
}
