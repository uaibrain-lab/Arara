// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/library/x360_content_page.h"

#include <algorithm>
#include <winrt/base.h>
#include "jadyx/i18n/localization.h"
#include "jadyx/library/x360_player.h"
#include "jadyx/storage/storage_path.h"
#include "jadyx/storage/utf8.h"
#include "jadyx/ui/ui_painter.h"

namespace Jadyx::X360 {
namespace {
using I18n::Tr;
using T = I18n::Text;

struct Words {
    const wchar_t *title, *hint, *install, *install_hint, *choose_source, *choose_file, *file, *review, *update, *dlc, *for_game, *version,
        *replaces, *again, *keeps, *edition, *confirm, *remove, *remove_question, *installed, *no_title, *no_usb, *empty,
        *package, *is_game, *kind, *other, *incomplete, *split, *space, *disk, *missing;
};
const Words& Say() {
    static constexpr Words pt{
        L"Atualizações e DLC", L"O que está instalado neste jogo", L"Instalar de um pendrive…",
        L"O arquivo é conferido antes de instalar. Sem pendrive, envie pelo Portal Arara.",
        L"Abra o pendrive ou a pasta com o arquivo", L"Escolha o pacote: ele costuma não ter extensão", L"Conferir este arquivo",
        L"Confira antes de instalar", L"Atualização", L"DLC", L"Jogo: ", L"Versão ",
        L"Toma o lugar da atualização instalada. Os saves ficam.", L"Este DLC já está instalado; ele será copiado de novo.",
        L"É copiado para o console. Depois o pendrive não é mais necessário. Os saves ficam.",
        L"Esta atualização parece ser de outra edição do disco. O Xenia não a aplica se não servir.",
        L"Instalar", L"Remover", L"Remover do console? O jogo e os saves ficam.", L"Instalado.",
        L"O arquivo do jogo não diz qual é o título, então nada pode ser instalado para ele.",
        L"Sem pendrive? No computador ou celular, abra o Portal Arara, escolha este jogo e envie o arquivo.",
        L"Nada instalado ainda",
        L"Este arquivo não é um pacote do Xbox 360. Se veio compactado, extraia antes.",
        L"Isto é um jogo, não uma atualização ou DLC. Ponha-o na pasta de jogos.",
        L"Este pacote não é uma atualização nem um DLC.", L"Este arquivo é de outro jogo: ",
        L"O arquivo está incompleto. Copie ou baixe de novo.", L"Este DLC vem em duas partes: o arquivo e a pasta de mesmo nome terminada em .data. Deixe as duas juntas no pendrive.",
        L"Não há espaço livre suficiente no console.", L"Não foi possível gravar no console. O que já estava instalado ficou.",
        L"Não foi possível ler o arquivo. Confira se o pendrive ainda está conectado."};
    static constexpr Words es{
        L"Actualizaciones y DLC", L"Lo que está instalado en este juego", L"Instalar desde un USB…",
        L"El archivo se comprueba antes de instalar. Sin USB, envíalo por el Portal Arara.",
        L"Abre el USB o la carpeta con el archivo", L"Elige el paquete: normalmente no tiene extensión", L"Comprobar este archivo",
        L"Comprueba antes de instalar", L"Actualización", L"DLC", L"Juego: ", L"Versión ",
        L"Ocupa el lugar de la actualización instalada. Las partidas se conservan.", L"Este DLC ya está instalado; se copiará de nuevo.",
        L"Se copia a la consola. Después el USB ya no hace falta. Las partidas se conservan.",
        L"Esta actualización parece ser de otra edición del disco. Xenia no la aplica si no sirve.",
        L"Instalar", L"Quitar", L"¿Quitar de la consola? El juego y las partidas se conservan.", L"Instalado.",
        L"El archivo del juego no dice cuál es el título, así que no se le puede instalar nada.",
        L"¿Sin USB? En el ordenador o el móvil, abre el Portal Arara, elige este juego y envía el archivo.",
        L"Todavía no hay nada instalado",
        L"Este archivo no es un paquete de Xbox 360. Si está comprimido, extráelo antes.",
        L"Esto es un juego, no una actualización ni un DLC. Ponlo en la carpeta de juegos.",
        L"Este paquete no es una actualización ni un DLC.", L"Este archivo es de otro juego: ",
        L"El archivo está incompleto. Cópialo o descárgalo de nuevo.", L"Este DLC viene en dos partes: el archivo y la carpeta del mismo nombre terminada en .data. Deja las dos juntas en el USB.",
        L"No hay espacio libre suficiente en la consola.", L"No se pudo guardar en la consola. Lo que ya estaba instalado se conserva.",
        L"No se pudo leer el archivo. Comprueba que el USB siga conectado."};
    static constexpr Words en{
        L"Updates and DLC", L"What is installed for this game", L"Install from a USB drive…",
        L"The file is checked before it is installed. Without a drive, send it through Arara Portal.",
        L"Open the USB drive or folder with the file", L"Choose the package: it usually has no extension", L"Check this file",
        L"Check before installing", L"Update", L"DLC", L"Game: ", L"Version ",
        L"Takes the place of the installed update. Your saves stay.", L"This DLC is already installed; it will be copied again.",
        L"It is copied to the console. The drive is not needed afterwards. Your saves stay.",
        L"This update looks like another edition's. Xenia does not apply it if it does not fit.",
        L"Install", L"Remove", L"Remove it from the console? The game and your saves stay.", L"Installed.",
        L"The game's file does not say which title it is, so nothing can be installed for it.",
        L"No USB drive? On a computer or phone, open Arara Portal, choose this game and send the file.",
        L"Nothing installed yet",
        L"This file is not an Xbox 360 package. If it came in an archive, extract it first.",
        L"This is a game, not an update or DLC. Put it in the games folder.",
        L"This package is neither an update nor DLC.", L"This file belongs to another game: ",
        L"The file is incomplete. Copy or download it again.", L"This DLC comes in two parts: the file and the folder of the same name ending in .data. Keep both together on the drive.",
        L"There is not enough free space on the console.", L"It could not be saved on the console. What was installed before stays.",
        L"The file could not be read. Check that the drive is still connected."};
    const auto& tag = I18n::CurrentUiLanguage().tag;
    return tag.starts_with(L"pt") ? pt : tag.starts_with(L"es") ? es : en;
}

std::wstring Size(std::uint64_t bytes) {
    return bytes < (1u << 20) ? std::to_wstring(std::max<std::uint64_t>(1, bytes >> 10)) + L" KB" : std::to_wstring(bytes >> 20) + L" MB";
}
std::wstring Name(const Package& package) {
    const auto& say = Say();
    if (package.kind == Kind::Update) {
        const auto number = UpdateNumber(package.title);
        return std::wstring{say.update} + (number ? L" " + std::to_wstring(number) : std::wstring{});
    }
    return package.name.empty() ? std::wstring{say.dlc} : Utf8ToUtf16(package.name);
}
std::wstring Detail(const Package& package) {
    // An update is already named by its kind, and so is a DLC without a name.
    return package.kind == Kind::Update || package.name.empty() ? Size(package.bytes) : std::wstring{Say().dlc} + L"  ·  " + Size(package.bytes);
}
} // namespace

std::wstring ContentErrorText(const std::string& error) {
    const auto& say = Say();
    if (error.empty()) return {};
    if (error == "x360_package") return say.package;
    if (error == "x360_is_game") return say.is_game;
    if (error == "x360_kind") return say.kind;
    if (error.starts_with("x360_other:")) return say.other + Utf8ToUtf16(error.substr(11));
    if (error == "x360_incomplete") return say.incomplete;
    if (error == "x360_split") return say.split;
    if (error == "x360_title") return say.no_title;
    if (error == "space") return say.space;
    if (error == "missing") return say.missing;
    if (error == "interrupted") return std::wstring{Tr(T::ContentCancelled)};
    return say.disk;
}

ContentPage::ContentPage(std::string path) : launch_path{std::move(path)} {
    Start([launch = launch_path](State& next, std::stop_token) {
        const auto file = IsStoragePath(launch) ? ResolveDirectExternalGame(launch) : std::wstring{winrt::to_hstring(launch)};
        if (file.empty()) next.error = "missing";
        else if (next.game = ReadTitle(file); !next.game) next.error = "x360_title";
        else next.installed = Store().List(next.game->id, ContentLanguage());
    });
}
ContentPage::~ContentPage() {
    worker.request_stop();
    if (worker.joinable()) worker.join();
}

void ContentPage::Start(std::function<void(State&, std::stop_token)> job) {
    if (Busy()) return;
    done = total = 0;
    auto next = state;
    next.error.clear();
    next.done = false;
    std::packaged_task<State(std::stop_token)> task{[job = std::move(job), next = std::move(next)](std::stop_token stop) mutable {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
        struct Apartment { ~Apartment() { winrt::uninit_apartment(); } } apartment;
        try { job(next, stop); }
        catch (const winrt::hresult_error&) { next.error = "missing"; }
        catch (const std::exception&) { next.error = "disk"; }
        return std::move(next);
    }};
    pending = task.get_future();
    worker = std::jthread(std::move(task));
}
bool ContentPage::Poll() {
    if (!Busy() || pending.wait_for(std::chrono::seconds{0}) != std::future_status::ready) return false;
    try { state = pending.get(); } catch (...) { state.error = "disk"; }
    if (worker.joinable()) worker.join();
    if (state.selected >= Count()) state.selected = Count() - 1;
    return true;
}
std::size_t ContentPage::Count() const {
    switch (state.screen) {
    case Screen::Installed: return state.installed.size() + 1;
    case Screen::Sources: return state.browser.size() + 1;
    case Screen::Browser: return std::max<std::size_t>(1, state.browser.size());
    default: return 1;
    }
}

/// Packages have no extension of their own, so every file is offered and its header decides. A split
/// one's ".data" folder is a part of it, not a place to look in.
static std::vector<StorageBrowserEntry> BrowsePackages(const std::string& folder, std::stop_token stop) {
    auto list = BrowseStorageFolder(folder, stop, [](std::string_view) { return true; });
    std::erase_if(list, [](const StorageBrowserEntry& entry) { return entry.folder && entry.name.ends_with(L".data"); });
    return list;
}
void ContentPage::Browse(std::string folder) {
    Start([folder = std::move(folder)](State& next, std::stop_token stop) {
        next.browser = BrowsePackages(folder, stop);
        next.folder = folder;
        next.screen = Screen::Browser;
        next.selected = 0;
    });
}
void ContentPage::AuthorizeFolder(const winrt::Windows::Storage::StorageFolder& folder) {
    Start([folder](State& next, std::stop_token stop) {
        next.folder = MakeStoragePath(RememberContentFolder(folder));
        next.browser = BrowsePackages(next.folder, stop);
        next.screen = Screen::Browser;
        next.selected = 0;
    });
}

bool ContentPage::Handle(Content::Input input) {
    using Input = Content::Input;
    if (Busy()) {
        if (input == Input::Back) worker.request_stop();
        return false;
    }
    const auto count = Count();
    if (input == Input::Up || input == Input::Down) {
        state.selected = (state.selected + (input == Input::Up ? count - 1 : 1)) % count;
        return false;
    }
    if (input == Input::Back) {
        state.error.clear();
        state.done = false;
        switch (state.screen) {
        case Screen::Installed: return true;
        case Screen::Browser: {
            const auto path = ParseStoragePath(state.folder);
            if (!path || path->relative.empty()) {
                Start([](State& next, std::stop_token) {
                    next.browser = ContentFolderSources();
                    next.screen = Screen::Sources;
                    next.selected = 0;
                });
            } else {
                const auto slash = path->relative.rfind('/');
                Browse(MakeStoragePath(path->token, slash == std::string::npos ? "" : path->relative.substr(0, slash)));
            }
            return false;
        }
        case Screen::Review: state.screen = Screen::Browser; state.selected = 0; return false;
        default: state.screen = Screen::Installed; state.selected = 0; return false;
        }
    }
    if (input != Input::Confirm) return false;
    switch (state.screen) {
    case Screen::Installed:
        if (state.selected == 0) {
            if (!state.game) { state.error = "x360_title"; return false; }
            Start([](State& next, std::stop_token) {
                next.browser = ContentFolderSources();
                next.screen = Screen::Sources;
                next.selected = 0;
            });
        } else {
            state.remove = state.installed[state.selected - 1].id;
            state.screen = Screen::Remove;
            state.error.clear();
            state.done = false;
        }
        break;
    case Screen::Sources:
        if (state.selected == 0) authorize = true;
        else Browse(state.browser[state.selected - 1].path);
        break;
    case Screen::Browser: {
        if (state.selected >= state.browser.size()) break;
        const auto item = state.browser[state.selected];
        if (item.folder) { Browse(item.path); break; }
        Start([item](State& next, std::stop_token) {
            const auto file = ResolveAuthorizedFile(item.path);
            if (file.empty()) { next.error = "missing"; return; }
            next.package = ReadPackage(file, ContentLanguage());
            next.error = CheckContent(next.package, *next.game);
            if (!next.error.empty()) return;
            next.file = item.path;
            next.file_name = Utf16ToUtf8(item.name);
            next.screen = Screen::Review;
            next.selected = 0;
        });
        break;
    }
    case Screen::Review:
        Start([this](State& next, std::stop_token stop) {
            const auto file = ResolveAuthorizedFile(next.file);
            if (file.empty()) { next.error = "missing"; return; }
            auto store = Store();
            next.error = store.Install(file, next.file_name, *next.game, stop, [this](auto d, auto t) { done = d; total = t; });
            next.installed = store.List(next.game->id, ContentLanguage());
            if (!next.error.empty()) return;
            next.done = true;
            next.screen = Screen::Installed;
            next.selected = 0;
        });
        break;
    case Screen::Remove:
        Start([](State& next, std::stop_token) {
            auto store = Store();
            next.error = store.Remove(next.game->id, next.remove);
            next.installed = store.List(next.game->id, ContentLanguage());
            next.screen = Screen::Installed;
            next.selected = 0;
        });
        break;
    }
    return false;
}

void DrawContentPage(UiPainter& paint, const ContentPage& page, std::wstring_view game, const Content::Keys& keys) {
    // The measures of the Switch content page (content_view.cpp), under the same tab bars.
    constexpr float Top = 214, Rows = 260, Stride = 60, Status = 632, Footer = 676;
    constexpr std::size_t Visible = 6;
    using Screen = ContentPage::Screen;
    const auto& view = page.View();
    const auto& say = Say();
    paint.Round(0, 0, 1280, 720, 0, Palette::Backdrop);
    paint.ManagementSurface(0, 0, 1280, 720, Footer);
    paint.Type(say.title, TypeRole::LabelLarge, 56, 100, 700, Palette::TextHint);
    paint.Type(game, TypeRole::HeadlineMedium, 56, 124, 1168, Palette::Text, 1, TextAlign::Leading, 2);
    paint.Round(56, Top, 1168, 34, 17, Palette::Surface);
    const auto header = view.screen == Screen::Sources ? say.choose_source : view.screen == Screen::Browser ? say.choose_file :
                        view.screen == Screen::Review ? say.review : view.screen == Screen::Remove ? say.remove : say.hint;
    paint.Type(header, TypeRole::LabelLarge, 80, Top + 8, 1120, Palette::TextHint);
    const auto back = [&](std::wstring_view text) { paint.Prompt(keys.back.letters, keys.back.color, text, 1100, Footer); };

    if (page.Busy()) {
        paint.Text(Tr(T::ContentWorking), 145, Rows + 16, 23, Palette::Text, 980, 55, true);
        paint.Round(145, Rows + 86, 980, 12, 6, Palette::Track);
        if (page.Total()) {
            paint.Round(145, Rows + 86, static_cast<float>(980 * std::min(1.0, static_cast<double>(page.Done()) / page.Total())), 12, 6, Palette::Text);
            paint.Text(Size(page.Done()) + L" / " + Size(page.Total()), 145, Rows + 112, 19, Palette::TextHint, 980);
        }
        back(Tr(T::Cancel));
        return;
    }
    if (view.screen == Screen::Review && view.package) {
        const auto& package = *view.package;
        paint.Card(56, Rows, 1168, 300, 24);
        paint.Icon(UiIcon::Folder, 88, Rows + 32, Palette::Text);
        paint.Type(Name(package), TypeRole::HeadlineMedium, 140, Rows + 28, 1050, Palette::Text);
        paint.Type(Detail(package) + (package.game.empty() ? L"" : L"  ·  " + std::wstring{say.for_game} + Utf8ToUtf16(package.game)),
                   TypeRole::BodyLarge, 140, Rows + 68, 1050, Palette::TextHint);
        const bool had = std::any_of(view.installed.begin(), view.installed.end(), [&](const Installed& item) {
            return item.package.kind == package.kind && (package.kind == Kind::Update || item.package.content_id == package.content_id);
        });
        paint.Type(say.keeps, TypeRole::BodyLarge, 88, Rows + 124, 1104, Palette::Text, 1, TextAlign::Leading, 2);
        if (had) paint.Type(package.kind == Kind::Update ? say.replaces : say.again, TypeRole::BodyLarge, 88, Rows + 180, 1104, Palette::Text, 1, TextAlign::Leading, 2);
        if (view.game && !SameEdition(package, *view.game))
            paint.Type(say.edition, TypeRole::BodyLarge, 88, Rows + 232, 1104, Palette::Warning, 1, TextAlign::Leading, 2);
    } else if (view.screen == Screen::Remove) {
        const auto item = std::find_if(view.installed.begin(), view.installed.end(), [&](const Installed& i) { return i.id == view.remove; });
        paint.Card(56, Rows, 1168, 160, 24);
        if (item != view.installed.end()) paint.Type(Name(item->package), TypeRole::HeadlineMedium, 88, Rows + 28, 1104, Palette::Text);
        paint.Type(say.remove_question, TypeRole::BodyLarge, 88, Rows + 84, 1104, Palette::Warning, 1, TextAlign::Leading, 2);
    } else {
        struct Row { std::wstring name, detail; UiIcon icon; };
        std::vector<Row> rows;
        if (view.screen == Screen::Installed) {
            rows.push_back({say.install, say.install_hint, UiIcon::Folder});
            for (const auto& item : view.installed) rows.push_back({Name(item.package), Detail(item.package), UiIcon::Game});
        } else {
            if (view.screen == Screen::Sources) rows.push_back({std::wstring{Tr(T::ContentAuthorize)}, std::wstring{Tr(T::ContentAuthorizeHint)}, UiIcon::Folder});
            for (const auto& item : view.browser)
                rows.push_back({item.name, item.folder || view.screen == Screen::Sources ? std::wstring{Tr(T::ContentFolder)} : std::wstring{say.file},
                                item.folder || view.screen == Screen::Sources ? UiIcon::Folder : UiIcon::Archive});
        }
        const auto first = view.selected / Visible * Visible;
        for (auto i = first; i < std::min(rows.size(), first + Visible); ++i) {
            const float y = Rows + static_cast<float>(i - first) * Stride;
            paint.SelectionCard(56, y, 1168, 54, i == view.selected, 12);
            paint.Icon(rows[i].icon, 76, y + 13, Palette::Text);
            paint.Text(rows[i].name, 126, y + 6, 17, Palette::Text, 1074, 24, true);
            paint.Text(rows[i].detail, 126, y + 31, 13, Palette::TextHint, 1074, 18);
        }
        paint.ScrollIndicator(1238, Rows, (Visible - 1) * Stride + 54, first, Visible, rows.size());
        if (view.screen == Screen::Installed && view.installed.empty())
            paint.Type(say.empty, TypeRole::BodyLarge, 80, Rows + 76, 1100, Palette::TextHint);
    }
    if (!view.error.empty()) paint.Text(ContentErrorText(view.error), 56, Status, 17, Palette::Warning, 1168, 32);
    else if (view.done) paint.Text(say.installed, 56, Status, 18, Palette::Text, 1168, 26, true);
    else if (view.screen == Screen::Sources) paint.Text(say.no_usb, 56, Status, 17, Palette::Text, 1168, 32);
    paint.Prompt(keys.confirm.letters, keys.confirm.color, view.screen == Screen::Review ? std::wstring_view{say.confirm} :
                 view.screen == Screen::Remove || (view.screen == Screen::Installed && view.selected) ? std::wstring_view{say.remove} : Tr(T::Select), 56, Footer);
    back(view.screen == Screen::Review || view.screen == Screen::Remove ? Tr(T::Cancel) : Tr(T::Back));
}

} // namespace Jadyx::X360
