// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/classic/classic_achievements.h"

#include <algorithm>
#include <atomic>
#include <cstring>
#include <system_error>

#include "jadyx/classic/classic_core.h"
#include "jadyx/storage/atomic_file.h"

extern "C" {
#include "rc_api_user.h"
#include "rc_client.h"
#include "rc_consoles.h"
#include "rc_hash.h"
#include "rc_libretro.h"
}

namespace Jadyx::Classic {

unsigned RaConsole(System system, bool wii) {
    switch (system) {
    case System::Nes: return RC_CONSOLE_NINTENDO;
    case System::Snes: return RC_CONSOLE_SUPER_NINTENDO;
    case System::MegaDrive: return RC_CONSOLE_MEGA_DRIVE;
    case System::MasterSystem: return RC_CONSOLE_MASTER_SYSTEM;
    case System::GameGear: return RC_CONSOLE_GAME_GEAR;
    case System::GameBoy: return RC_CONSOLE_GAMEBOY;
    case System::GameBoyColor: return RC_CONSOLE_GAMEBOY_COLOR;
    case System::GameBoyAdvance: return RC_CONSOLE_GAMEBOY_ADVANCE;
    case System::PlayStation: return RC_CONSOLE_PLAYSTATION;
    case System::Dreamcast: return RC_CONSOLE_DREAMCAST;
    case System::Psp: return RC_CONSOLE_PSP;
    case System::GameCube: return wii ? RC_CONSOLE_WII : RC_CONSOLE_GAMECUBE;
    }
    return 0;
}

std::string SerializeRaAccount(const RaAccount& account) {
    return "user=" + account.user + "\ntoken=" + account.token + "\n";
}

RaAccount ParseRaAccount(std::string_view text) {
    RaAccount account;
    std::size_t start = 0;
    while (start < text.size()) {
        auto end = text.find('\n', start);
        if (end == std::string_view::npos) end = text.size();
        auto line = text.substr(start, end - start);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        start = end + 1;
        if (line.starts_with("user=")) account.user = line.substr(5);
        else if (line.starts_with("token=")) account.token = line.substr(6);
    }
    return account;
}

static std::filesystem::path AccountFile(const std::filesystem::path& root) { return root / L"retroachievements.txt"; }

RaAccount ReadRaAccount(const std::filesystem::path& classic_root) {
    const auto text = ReadWholeFile(AccountFile(classic_root));
    return text ? ParseRaAccount(*text) : RaAccount{};
}
bool WriteRaAccount(const std::filesystem::path& classic_root, const RaAccount& account) {
    return account.Valid() && WriteFileAtomically(AccountFile(classic_root), SerializeRaAccount(account));
}
bool ForgetRaAccount(const std::filesystem::path& classic_root) {
    std::error_code ec;
    std::filesystem::remove(AccountFile(classic_root), ec);
    return !ec;
}

namespace {
constexpr const char* Agent = "Arara/0.5 rcheevos/11.6";

/// Discs are read for their hash as RetroAchievements reads them (cue, iso); rcheevos' own file
/// reader takes UTF-8 names on Windows.
void UseDiscReader() {
    static std::once_flag once;
    std::call_once(once, [] { rc_hash_init_default_cdreader(); });
}
} // namespace

RaSignIn SignInToRetroAchievements(const std::string& user, const std::string& password, const RaSender& send, std::stop_token stop) {
    RaSignIn result;
    rc_api_login_request_t params{};
    params.username = user.c_str();
    params.password = password.c_str();
    rc_api_request_t request{};
    if (rc_api_init_login_request(&request, &params) != RC_OK) { result.error = "request"; return result; }
    const auto answer = send(request.url ? request.url : "", request.post_data ? request.post_data : "",
                             request.content_type ? request.content_type : "", Agent, stop);
    rc_api_destroy_request(&request);
    if (answer.status == 0) { result.error = "network"; return result; }
    rc_api_server_response_t server{answer.body.c_str(), answer.body.size(), answer.status};
    rc_api_login_response_t response{};
    const int code = rc_api_process_login_server_response(&response, &server);
    if (code == RC_OK && response.response.succeeded && response.api_token && response.username) {
        result.account = {response.username, response.api_token};
    } else {
        result.error = response.response.error_message ? response.response.error_message : "login";
    }
    rc_api_destroy_login_response(&response);
    return result;
}

struct Achievements::Impl {
    Core& core;
    unsigned console;
    RaAccount account;
    RaSender send;
    rc_client_t* client{};
    rc_libretro_memory_regions_t regions{};
    bool regions_ready{};
    std::atomic<State> state{State::Off};
    std::mutex mutex; ///< The notices and the workers.
    std::deque<Notice> notices;
    struct Worker {
        std::shared_ptr<std::atomic<bool>> done;
        std::jthread thread;
    };
    std::vector<Worker> workers;
    std::stop_source closing;

    Impl(Core& core_, unsigned console_, RaAccount account_, RaSender send_)
        : core{core_}, console{console_}, account{std::move(account_)}, send{std::move(send_)} {}

    static inline Impl* active{}; ///< rc_libretro asks for memory with no context of its own.

    void Say(Notice notice) {
        std::lock_guard lock{mutex};
        if (notices.size() < 8) notices.push_back(std::move(notice));
    }

    static uint32_t RC_CCONV ReadMemory(uint32_t address, uint8_t* buffer, uint32_t bytes, rc_client_t* client) {
        auto* self = static_cast<Impl*>(rc_client_get_userdata(client));
        if (!self || !self->regions_ready) return 0;
        return rc_libretro_memory_read(&self->regions, address, buffer, bytes);
    }
    static void RC_CCONV CoreMemory(uint32_t id, rc_libretro_core_memory_info_t* info) {
        info->data = nullptr;
        info->size = 0;
        if (!active) return;
        const auto memory = active->core.Memory(id);
        info->data = memory.data();
        info->size = memory.size();
    }
    static void RC_CCONV ServerCall(const rc_api_request_t* request, rc_client_server_callback_t callback, void* data, rc_client_t* client) {
        auto* self = static_cast<Impl*>(rc_client_get_userdata(client));
        std::string url = request->url ? request->url : "", body = request->post_data ? request->post_data : "",
                    type = request->content_type ? request->content_type : "";
        std::lock_guard lock{self->mutex};
        std::erase_if(self->workers, [](const Worker& worker) { return worker.done->load(); }); // joins them, at once
        // Each call on its own worker: the game never waits on the network.
        auto done = std::make_shared<std::atomic<bool>>(false);
        self->workers.push_back({done, std::jthread{[self, url, body, type, callback, data, done] {
            const auto stop = self->closing.get_token();
            RaResponse answer;
            try { answer = self->send(url, body, type, Agent, stop); } catch (...) {}
            rc_api_server_response_t server{answer.body.c_str(), answer.body.size(),
                                            answer.status ? answer.status : RC_API_SERVER_RESPONSE_RETRYABLE_CLIENT_ERROR};
            callback(&server, data);
            *done = true;
        }}});
    }
    static void RC_CCONV Event(const rc_client_event_t* event, rc_client_t* client) {
        auto* self = static_cast<Impl*>(rc_client_get_userdata(client));
        if (!self || !event) return;
        using Kind = Notice::Kind;
        switch (event->type) {
        case RC_CLIENT_EVENT_ACHIEVEMENT_TRIGGERED:
            if (const auto* item = event->achievement)
                self->Say({Kind::Unlock, item->title ? item->title : "", item->description ? item->description : "", item->points});
            break;
        case RC_CLIENT_EVENT_GAME_COMPLETED: {
            const auto* game = rc_client_get_game_info(client);
            self->Say({Kind::Mastered, game && game->title ? game->title : "", {}, 0});
            break;
        }
        case RC_CLIENT_EVENT_DISCONNECTED: self->Say({Kind::Offline, {}, {}, 0}); break;
        case RC_CLIENT_EVENT_RECONNECTED: self->Say({Kind::Online, {}, {}, 0}); break;
        default: break;
        }
    }
    static void RC_CCONV LoggedIn(int result, const char* error, rc_client_t*, void* userdata) {
        auto* self = static_cast<Impl*>(userdata);
        if (result == RC_OK) return;
        self->state = State::Failed;
        self->Say({Notice::Kind::SignInFailed, {}, error ? error : "", 0});
    }
    static void RC_CCONV GameLoaded(int result, const char* error, rc_client_t* client, void* userdata) {
        auto* self = static_cast<Impl*>(userdata);
        if (result != RC_OK) {
            // An unknown game is no failure of the player's: the game plays on, nothing follows it.
            const bool unknown = result == RC_NO_GAME_LOADED;
            if (self->state != State::Failed) {
                self->state = unknown ? State::Unknown : State::Failed;
                self->Say({unknown ? Notice::Kind::Unknown : Notice::Kind::SignInFailed, {}, error ? error : "", 0});
            }
            return;
        }
        self->state = State::Ready;
        rc_client_user_game_summary_t summary{};
        rc_client_get_user_game_summary(client, &summary);
        const auto* game = rc_client_get_game_info(client);
        self->Say({Notice::Kind::Game, game && game->title ? game->title : "",
                   std::to_string(summary.num_unlocked_achievements) + "/" + std::to_string(summary.num_core_achievements), 0});
    }
};

Achievements::Achievements(Core& core, unsigned console, RaAccount account, RaSender send)
    : impl{std::make_unique<Impl>(core, console, std::move(account), std::move(send))} {
    UseDiscReader();
    Impl::active = impl.get();
    impl->client = rc_client_create(&Impl::ReadMemory, &Impl::ServerCall);
    if (!impl->client) return;
    rc_client_set_userdata(impl->client, impl.get());
    rc_client_set_event_handler(impl->client, &Impl::Event);
    // Softcore: the game keeps its save states, rewind and cheats, which hardcore forbids.
    rc_client_set_hardcore_enabled(impl->client, 0);
    if (impl->account.Valid())
        rc_client_begin_login_with_token(impl->client, impl->account.user.c_str(), impl->account.token.c_str(), &Impl::LoggedIn, impl.get());
}

Achievements::~Achievements() {
    impl->closing.request_stop();
    // Join every worker, so that no answer reaches the client once it is gone; an answer can ask
    // for another call meanwhile, which the loop then joins too.
    for (;;) {
        std::vector<Impl::Worker> workers;
        {
            std::lock_guard lock{impl->mutex};
            workers.swap(impl->workers);
        }
        if (workers.empty()) break;
    }
    if (impl->client) rc_client_destroy(impl->client);
    if (impl->regions_ready) rc_libretro_memory_destroy(&impl->regions);
    if (Impl::active == impl.get()) Impl::active = nullptr;
}

void Achievements::BeginGame(const std::string& path_utf8, std::span<const std::uint8_t> data) {
    if (!impl->client || !impl->account.Valid() || !impl->console) return;
    impl->state = State::Waiting;
    impl->regions_ready = rc_libretro_memory_init(&impl->regions, impl->core.MemoryMap(), &Impl::CoreMemory, impl->console) != 0;
    rc_client_begin_identify_and_load_game(impl->client, impl->console, path_utf8.c_str(), data.empty() ? nullptr : data.data(),
                                           data.size(), &Impl::GameLoaded, impl.get());
}

void Achievements::Frame() { if (impl->client && impl->state == State::Ready) rc_client_do_frame(impl->client); }
void Achievements::Idle() { if (impl->client && impl->account.Valid()) rc_client_idle(impl->client); }
void Achievements::Reset() { if (impl->client && impl->state == State::Ready) rc_client_reset(impl->client); }

std::optional<Achievements::Notice> Achievements::TakeNotice() {
    std::lock_guard lock{impl->mutex};
    if (impl->notices.empty()) return std::nullopt;
    auto notice = std::move(impl->notices.front());
    impl->notices.pop_front();
    return notice;
}

Achievements::State Achievements::Now() const { return impl->state; }

std::vector<Achievements::Row> Achievements::List() {
    std::vector<Row> rows;
    if (!impl->client || impl->state != State::Ready) return rows;
    auto* list = rc_client_create_achievement_list(impl->client, RC_CLIENT_ACHIEVEMENT_CATEGORY_CORE,
                                                   RC_CLIENT_ACHIEVEMENT_LIST_GROUPING_LOCK_STATE);
    if (!list) return rows;
    for (uint32_t b = 0; b < list->num_buckets; ++b)
        for (uint32_t a = 0; a < list->buckets[b].num_achievements; ++a) {
            const auto* item = list->buckets[b].achievements[a];
            rows.push_back({item->title ? item->title : "", item->description ? item->description : "", item->points,
                            item->unlocked != RC_CLIENT_ACHIEVEMENT_UNLOCKED_NONE, item->measured_progress});
        }
    rc_client_destroy_achievement_list(list);
    return rows;
}

std::string Achievements::Title() {
    if (!impl->client || impl->state != State::Ready) return {};
    const auto* game = rc_client_get_game_info(impl->client);
    return game && game->title ? game->title : "";
}

std::pair<unsigned, unsigned> Achievements::Count() {
    if (!impl->client || impl->state != State::Ready) return {};
    rc_client_user_game_summary_t summary{};
    rc_client_get_user_game_summary(impl->client, &summary);
    return {summary.num_unlocked_achievements, summary.num_core_achievements};
}

} // namespace Jadyx::Classic
