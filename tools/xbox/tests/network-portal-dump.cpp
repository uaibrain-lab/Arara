// SPDX-License-Identifier: GPL-3.0-or-later
// The God of War III folder upload, native saves and PS2/native deletion over real HTTP, against the
// production portal. Run by run-network-portal-dump.ps1; not an AppContainer or Xbox test.
#include <winsock2.h>
#include <ws2tcpip.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <nlohmann/json.hpp>
#include "common/httplib.h"
#include "jadyx/library/foreign_game_files.h"
#include "jadyx/mods/mod_archive.h"
#include "jadyx/storage/network_portal.h"
using Json = nlohmann::json;
namespace fs = std::filesystem;
// Only the PS2 card routes use archives; they are not exercised here.
namespace Jadyx { std::string ExportSaveFolder(const fs::path&, std::string&, bool, const std::string&) { return "disk"; } }
namespace Jadyx::Mods {
bool SafeRelativePath(std::string_view) { return false; }
std::unique_ptr<ArchiveSource> OpenFileSource(const std::filesystem::path& path) { return {}; }
ArchiveListing ListArchive(std::vector<std::unique_ptr<ArchiveSource>>& volumes,
                           std::stop_token stop) { return {}; }
ArchiveError ExtractArchive(std::vector<std::unique_ptr<ArchiveSource>>& volumes,
                            const std::vector<LayoutFile>& files,
                            const std::filesystem::path& destination, std::uint64_t max_bytes,
                            std::stop_token stop, const ArchiveProgress& progress,
                            std::string* detail) { return {}; }
}
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); std::fflush(stderr); ExitProcess(1); } } while (0)
static int Status(const httplib::Result& r) { return r ? r->status : 0; }

int main() {
    WSADATA data{};
    CHECK(!WSAStartup(MAKEWORD(2, 2), &data));
    const auto root = fs::absolute("build-uwp/test-results/network-portal-dump");
    fs::remove_all(root);
    fs::create_directories(root / "games");
    std::string sfo(36, '\0');
    const auto put = [&](std::size_t at, std::uint32_t v) { std::memcpy(sfo.data() + at, &v, 4); };
    sfo[1] = 'P'; sfo[2] = 'S'; sfo[3] = 'F';
    put(8, 36); put(12, 48); put(16, 1); put(20, 0x02040000); put(24, 10); put(28, 12); put(32, 0);
    sfo += std::string{"TITLE_ID\0\0\0\0", 12} + "CUSA01623" + std::string(3, '\0');
    std::string big(5u << 20, '\0');
    for (std::size_t i = 0; i < big.size(); ++i) big[i] = static_cast<char>(i * 31 + (i >> 9));
    const std::vector<std::pair<std::string, std::string>> content{{"data/big.psarc", big}, {"data/empty", ""},
        {"eboot.bin", std::string{"\x7f" "ELF"} + std::string(60, 'e')}, {"sce_module/libSceFios2.prx", "fios"},
        {"sce_module/libc.prx", "libc"}, {"sce_sys/param.sfo", sfo}};
    Json list = Json::array();
    for (const auto& [path, bytes] : content) list.push_back({path, bytes.size()});

    Jadyx::NetworkPortal portal{root / "games"};
    constexpr std::uint64_t native = 0xff00000000000001ull, ps2 = native + 1, fixed = native + 2;
    std::atomic<int> listed{};
    portal.SetLibrary({
        .games = [] { return std::pair{std::uint64_t{1}, std::vector<Jadyx::PortalGame>{
            {.program_id = native, .name = "GoW", .removable = true, .native = true},
            {.program_id = ps2, .name = "PS2", .removable = true, .ps2 = true}, {.program_id = fixed, .name = "USB", .ps2 = true}}}; },
        .cover = [](std::uint64_t) { return std::optional<std::string>{"\x89PNG..."}; },
        .native_saves = [&](std::uint64_t id) { ++listed; return id == native ? std::vector<Jadyx::PortalSave>{{.id = "1/T/S", .title = "Ol\xc3\xadmpia", .bytes = 3}} : std::vector<Jadyx::PortalSave>{}; },
        .native_save_export = [](std::uint64_t, const std::string& id, std::string& zip) -> std::string { zip = "PK"; return id == "1/T/S" ? "" : "no_save"; },
    });
    constexpr int port = 18097;
    CHECK(portal.Start("127.0.0.1", port));
    httplib::Client client("127.0.0.1", port);
    client.set_read_timeout(20);
    const auto origin = "http://127.0.0.1:" + std::to_string(port);
    const auto paired = client.Post("/api/v1/pair", {{"Origin", origin}}, Json{{"code", portal.Status().code}}.dump(), "application/json");
    CHECK(Status(paired) == 200);
    const auto token = Json::parse(paired->body).at("session").get<std::string>();
    httplib::Headers headers{{"Authorization", "Bearer " + token}, {"Origin", origin}};
    const auto body = Json{{"destination", "internal"}, {"files", list}}.dump();
    const auto create = [&](const std::string& text) { return client.Post("/api/v1/dumps", headers, text, "application/json"); };
    const auto send = [&](const Json& at, std::size_t limit) {
        const auto path = at.at("path").get<std::string>();
        const auto offset = at.at("offset").get<std::size_t>();
        const auto found = std::find_if(content.begin(), content.end(), [&](const auto& f) { return f.first == path; });
        CHECK(found != content.end());
        auto with = headers;
        with.emplace("Upload-Offset", std::to_string(offset));
        return client.Patch("/api/v1/dumps/" + at.at("id").get<std::string>() + "/" + std::to_string(at.at("index").get<int>()), with,
                            found->second.substr(offset, limit), "application/offset+octet-stream");
    };

    CHECK(Status(client.Post("/api/v1/dumps", {{"Origin", origin}}, body, "application/json")) == 401);
    CHECK(Status(create(body)) == 409); // The console has not opened storage yet.
    portal.SetUploadsAvailable(true);
    for (const auto* bad : {"{}", "[", R"({"destination":"x","files":[]})", R"({"destination":"internal","files":[["a",-1]]})", R"({"destination":"internal","files":[[1,1]]})"})
        CHECK(Status(create(bad)) == 400);
    CHECK(Json::parse(create(Json{{"destination", "internal"}, {"files", Json::array({Json::array({"../a", 1})})}}.dump())->body).at("error") == "dump_path");
    // A list far above every other route's limit is accepted here only.
    Json many = list;
    for (int i = 0; i < 14000; ++i) many.push_back({"data/" + std::string(40, 'f') + std::to_string(i), 1});
    const auto large = create(Json{{"destination", "internal"}, {"files", many}}.dump());
    CHECK(Status(large) == 201);
    CHECK(Status(client.Delete("/api/v1/dumps/" + Json::parse(large->body).at("id").get<std::string>(), headers)) == 200);
    CHECK(Status(client.Post("/api/v1/nextendo/callback", headers, std::string(5000, 'x'), "application/json")) == 413);

    auto next = create(body);
    CHECK(Status(next) == 201 && Json::parse(next->body).at("path") == "sce_sys/param.sfo");
    // Nothing else may touch the storage while it arrives.
    auto tus = headers;
    tus.emplace("Tus-Resumable", "1.0.0"); tus.emplace("Upload-Length", "10");
    CHECK(Status(client.Post("/api/v1/uploads", tus, "", "application/json")) == 409);
    CHECK(Status(client.Delete("/api/v1/library/ff00000000000001", headers)) == 409 && !portal.BlockForLocalOperation());
    auto at = Json::parse(next->body);
    while (at.at("path") != "data/big.psarc") { next = send(at, 1 << 20); CHECK(Status(next) == 200); at = Json::parse(next->body); }
    next = send(at, 1 << 20);
    CHECK(Status(next) == 200);
    const auto old = at;
    at = Json::parse(next->body);
    CHECK(at.at("offset") == 1 << 20 && Json::parse(send(old, 1 << 20)->body).at("error") == "offset");
    // The connection dies in the middle of a chunk.
    const auto peer = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in address{};
    address.sin_family = AF_INET; address.sin_port = htons(port);
    InetPtonA(AF_INET, "127.0.0.1", &address.sin_addr);
    CHECK(!::connect(peer, reinterpret_cast<sockaddr*>(&address), sizeof(address)));
    const auto partial = "PATCH /api/v1/dumps/" + at.at("id").get<std::string>() + "/" + std::to_string(at.at("index").get<int>()) + " HTTP/1.1\r\nHost: 127.0.0.1:" +
        std::to_string(port) + "\r\nOrigin: " + origin + "\r\nAuthorization: Bearer " + token + "\r\nContent-Type: application/offset+octet-stream\r\nUpload-Offset: 1048576\r\nContent-Length: 1048576\r\n\r\n" + std::string(300000, '!');
    CHECK(::send(peer, partial.data(), static_cast<int>(partial.size()), 0) == static_cast<int>(partial.size()));
    ::Sleep(300);
    ::closesocket(peer);
    for (int i = 0; i < 100 && Status(next = create(body)) == 409; ++i) ::Sleep(50);
    CHECK(Status(next) == 200 && Json::parse(next->body).at("offset") == 1 << 20);
    // The app closes and opens again: the same folder goes on from the confirmed byte.
    portal.Stop();
    CHECK(portal.Status().dump.phase == "paused" && portal.Start("127.0.0.1", port));
    portal.SetUploadsAvailable(true);
    const auto again = client.Post("/api/v1/pair", {{"Origin", origin}}, Json{{"code", portal.Status().code}}.dump(), "application/json");
    CHECK(Status(again) == 200);
    headers = httplib::Headers{{"Authorization", "Bearer " + Json::parse(again->body).at("session").get<std::string>()}, {"Origin", origin}};
    next = create(body);
    CHECK(Status(next) == 200 && Json::parse(next->body).at("offset") == 1 << 20);
    for (at = Json::parse(next->body); at.at("phase") == "receiving"; at = Json::parse(next->body)) { next = send(at, 700000); CHECK(Status(next) == 200); }
    CHECK(at.at("phase") == "ready" && Jadyx::ScanGameLibrary(root / "games").entries.empty());
    CHECK(portal.FinalizeDump().empty());
    const auto status = Json::parse(client.Get("/api/v1/status", headers)->body);
    CHECK(status.at("dump").at("phase") == "complete" && status.at("dump").at("supported") == true);
    for (const auto& [path, bytes] : content) {
        std::ifstream in{root / "games" / Jadyx::DumpUpload::FolderName / path, std::ios::binary};
        CHECK(in && std::string(std::istreambuf_iterator<char>{in}, {}) == bytes);
    }
    CHECK(Jadyx::ScanGameLibrary(root / "games").entries.size() == 1);
    CHECK(Json::parse(create(body)->body).at("error") == "exists");

    const auto games = Json::parse(client.Get("/api/v1/library", headers)->body).at("games");
    CHECK(games[0].at("platform") == "native" && games[1].at("platform") == "ps2");
    CHECK(client.Get("/api/v1/library/ff00000000000001/cover", headers)->get_header_value("Content-Type") == "image/png");
    const auto saves = Json::parse(client.Get("/api/v1/library/ff00000000000001/saves", headers)->body).at("saves");
    CHECK(saves.size() == 1 && saves[0].at("title") == "Ol\xc3\xadmpia" && listed == 1);
    CHECK(client.Get("/api/v1/library/ff00000000000001/saves/file?id=1%2FT%2FS", headers)->body == "PK");
    CHECK(Status(client.Get("/api/v1/library/ff00000000000001/saves/file?id=..%2Fx", headers)) == 404);
    CHECK(Status(client.Get("/api/v1/library/ff00000000000001/saves")) == 401);
    // Whole PS2 and native games delete; one on a USB drive does not, and neither has content to move.
    CHECK(Status(client.Delete("/api/v1/library/ff00000000000003", headers)) == 404);
    CHECK(Status(client.Delete("/api/v1/library/ff00000000000002/content/" + std::string(64, 'a'), headers)) == 404);
    for (const auto id : {native, ps2}) {
        CHECK(Status(client.Delete(id == native ? "/api/v1/library/ff00000000000001" : "/api/v1/library/ff00000000000002", headers)) == 202);
        CHECK(Status(create(body)) == 409);
        std::uint64_t asked{};
        CHECK(portal.RunRemoval([&](const Jadyx::PortalRemoval& r) { asked = r.application; return std::string{}; }).empty() && asked == id);
    }
    portal.Stop();
    std::puts("PASS: GoW III folder upload, resume, native saves and PS2/native deletion over HTTP");
    std::fflush(stdout);
}
