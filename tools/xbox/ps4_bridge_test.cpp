// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/ps4/xstation_bridge.h"
#include <cstring>
#include <iostream>
using namespace Arara::PS4;
namespace {
int calls = 0;
std::uint32_t version = 1;
std::uint32_t V() { return version; }
std::uint32_t Init() { return 0x1480; }
int PlayFake(const char*, const char*, const Host* h, int cpu) {
    ++calls;
    return h->closed(h->context) == 0 && cpu == 0 ? 42 : -1;
}
Symbol ResolveFake(void*, const char* name) {
    if (!std::strcmp(name, "tlou_uwp_abi_version")) return reinterpret_cast<Symbol>(V);
    if (!std::strcmp(name, "tlou_uwp_initialize")) return reinterpret_cast<Symbol>(Init);
    if (!std::strcmp(name, "tlou_uwp_run_game")) return reinterpret_cast<Symbol>(PlayFake);
    return nullptr;
}
Symbol Missing(void*, const char*) { return nullptr; }
}
#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL " << #x << '\n'; return 1; } } while (0)
int main() {
    CHECK(FindTitle("CUSA08344") && FindTitle("CUSA08344")->supported_abi);
    CHECK(FindTitle("CUSA00900") && !FindTitle("CUSA00900")->supported_abi);
    CHECK(!FindTitle("CUSA00000"));
    CHECK(Preflight("CUSA00000", {}, {}, {}) == Error::UnknownTitle);
    CHECK(Preflight("CUSA07408", {}, {}, {}) == Error::NotEnabled);
    int ctx = 1;
    Api api;
    CHECK(BindDetroit(&ctx, Missing, api) == Error::MissingExport && !api.play);
    version = 2;
    CHECK(BindDetroit(&ctx, ResolveFake, api) == Error::WrongAbi && !api.play);
    version = 1;
    CHECK(BindDetroit(&ctx, ResolveFake, api) == Error::Ok);
    WorkerRun worker;
    Host host{sizeof(Host), 1, &ctx,
        [](void*, std::uint32_t*, std::uint32_t*) {},
        [](void*, void*) -> std::int32_t { return 0; },
        [](void*, Pad*) {}, [](void*) -> int { return 0; }};
    Host bad = host; bad.closed = nullptr;
    CHECK(worker.Run(api, "local", "game", bad).error == Error::BadHost);
    CHECK(worker.Run(api, "", "game", host).error == Error::BadPaths);
    const auto result = worker.Run(api, "local", "game", host);
    CHECK(result.error == Error::Ok && result.runtime_code == 42 && calls == 1);
    WorkerRun another;
    CHECK(another.Run(api, "local", "game", host).error == Error::AlreadyStarted);
    CHECK(calls == 1);
    std::cout << "PS4 ABI bridge mock tests passed\n";
}
