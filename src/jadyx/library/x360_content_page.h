// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// An Xbox 360 game's "Updates and DLC", on the console: what is installed, one more from a USB drive
// after showing what the file is, and removal. The work happens on a worker of its own; the rules are
// in x360_content.h, which the portal uses too.

#include <atomic>
#include <functional>
#include <future>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>
#include "jadyx/content/content_session.h"
#include "jadyx/content/content_view.h"
#include "jadyx/library/x360_content.h"
#include "jadyx/storage/uwp_rom_storage.h"

namespace Jadyx::X360 {

/// What an error word says to the player, in the interface's language.
std::wstring ContentErrorText(const std::string& error);

class ContentPage {
public:
    enum class Screen { Installed, Sources, Browser, Review, Remove };
    struct State {
        Screen screen{};
        std::size_t selected{};
        std::optional<Title> game; ///< Of the game's own file; nothing can be installed without it.
        std::vector<Installed> installed;
        std::vector<StorageBrowserEntry> browser;
        std::string folder;
        std::string file, file_name;
        std::optional<Package> package; ///< The chosen file's.
        std::string remove;             ///< The installed package asked about.
        std::string error;              ///< The last action's error word.
        bool done{};                    ///< The last action installed something.
    };

    explicit ContentPage(std::string launch_path);
    ~ContentPage();
    ContentPage(const ContentPage&) = delete;
    ContentPage& operator=(const ContentPage&) = delete;

    bool Poll();
    /// True asks the options to take the place of this page.
    bool Handle(Content::Input input);
    bool TakeAuthorizeRequest() { return std::exchange(authorize, false); }
    void AuthorizeFolder(const winrt::Windows::Storage::StorageFolder& folder);
    bool Busy() const { return pending.valid(); }
    const State& View() const { return state; }
    std::uint64_t Done() const { return done.load(); }
    std::uint64_t Total() const { return total.load(); }

private:
    void Start(std::function<void(State&, std::stop_token)> job);
    void Browse(std::string folder);
    std::size_t Count() const;

    std::string launch_path;
    State state;
    bool authorize{};
    std::atomic<std::uint64_t> done{}, total{};
    std::future<State> pending;
    std::jthread worker;
};

void DrawContentPage(UiPainter& painter, const ContentPage& page, std::wstring_view game, const Content::Keys& keys);

} // namespace Jadyx::X360
