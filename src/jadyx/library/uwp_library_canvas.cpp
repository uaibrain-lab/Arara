// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/library/uwp_library_canvas.h"
#include "jadyx/library/cover_geometry.h"
#include "jadyx/storage/ps2_save_icon.h"
#include "jadyx/updates/update_ui.h"
#include <ctime>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <future>
#include <memory>
#include <atomic>
#include <unordered_map>
#include <utility>
#include <vector>
#include <d3d11.h>
#include <d2d1_1.h>
#include <d2d1effects.h>
#include <dwrite.h>
#include <dxgi1_2.h>
#include <wrl/client.h>
#include <wincodec.h>
#include <winrt/Windows.Gaming.Input.h>
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.ViewManagement.h>
#include "common/logging.h"
#include "jadyx/cheats/cheats_view.h"
#include "jadyx/library/game_library.h"
#include "jadyx/library/play_history.h"
#include "jadyx/library/game_options_page.h"
#include "jadyx/library/controller_sections.h"
#include "jadyx/library/library_layout.h"
#include "jadyx/content/content_view.h"
#include "jadyx/storage/storage_path.h"
#include "jadyx/mods/mods_view.h"
#include "jadyx/i18n/localization.h"
#include "jadyx/storage/network_portal.h"
#include "jadyx/network/room_ping.h"
#include "jadyx/ui/qr_code.h"
#include "jadyx/ui/ui_painter.h"
#include "jadyx/ui/text_entry_panel.h"
#include "jadyx/ui/arara_intro.h"
#include "jadyx/ui/tween.h"
#include "jadyx/ui/uwp_startup_chime.h"
#include "jadyx/ui/ui_text.h"
#include "jadyx/input/uwp_input.h"
#include "jadyx/input/dsu_client.h"
#include "jadyx/input/dsu_text.h"

namespace Jadyx {
using Microsoft::WRL::ComPtr;
using I18n::Tr;
using T = I18n::Text;
namespace {
/// What settings show for the keys and the firmware: their versions once they are known.
std::wstring KeysValue(const FileSetupStatus& status) {
    if (!status.keys_ready) return std::wstring{Tr(T::KeysMissing)};
    return status.versions.key_generation < 0 ? std::wstring{Tr(T::KeysReady)} :
        I18n::Format(T::KeysGeneration, {std::to_wstring(status.versions.key_generation)});
}
std::wstring FirmwareValue(const FileSetupStatus& status) {
    return status.versions.firmware.empty() ? I18n::Format(T::FirmwareFiles, {std::to_wstring(status.firmware_files)}) :
        I18n::Format(T::FirmwareVersion, {std::wstring{winrt::to_hstring(status.versions.firmware)}});
}
/// The gyro's shake button by the Xbox pad's names, as the in-game menu shows it.
std::wstring ShakeButtonName(MotionShakeButton button, MotionSource source) {
    switch (button) {
    case MotionShakeButton::LB: return L"LB";
    case MotionShakeButton::RB: return L"RB";
    case MotionShakeButton::LT: return L"LT";
    case MotionShakeButton::RT: return L"RT";
    case MotionShakeButton::StickClick: break;
    }
    return std::wstring{Tr(source == MotionSource::Mouse ? T::GyroShakeRightStickClick : T::GyroShakeStickClick)};
}
/// What moves the gyro, as Settings > Controller > Gyro names it.
std::wstring GyroSourceName(MotionSource source) {
    return std::wstring{Tr(source == MotionSource::Phone ? T::GyroPhone :
                           source == MotionSource::Mouse ? T::MousePage :
                           source == MotionSource::LeftStick ? T::GyroStickLeft : T::GyroStickRight)};
}
/// What the mouse does, as Settings > Controller > Mouse names it.
T MouseUseName(MouseUse use) {
    return use == MouseUse::Gyro ? T::GyroPage : use == MouseUse::RightStick ? T::GyroStickRight : T::MouseUseOff;
}
} // namespace
// The launcher owns a small D3D11/Direct2D surface only while selecting a game.
// Release every reference (including the swapchain) before D3D12 starts.
struct LibraryCanvas::Impl : UiPainter {
public:
    Impl(void* window, unsigned width, unsigned height) {
        ComPtr<ID3D11Device> device;
        winrt::check_hresult(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
            D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION,
            &device, nullptr, &context));
        ComPtr<IDXGIDevice> dxgi;
        winrt::check_hresult(device.As(&dxgi));
        ComPtr<IDXGIAdapter> adapter;
        winrt::check_hresult(dxgi->GetAdapter(&adapter));
        ComPtr<IDXGIFactory2> factory;
        winrt::check_hresult(adapter->GetParent(IID_PPV_ARGS(&factory)));
        DXGI_SWAP_CHAIN_DESC1 desc{};
        desc.Width = std::max(1U, width);
        desc.Height = std::max(1U, height);
        desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.BufferCount = 2;
        desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        // The window may still be bound to the launch splash's swapchain: when a game fails to
        // load at once, the splash is released just before this and DXGI lets the window go on
        // this (the UI) thread's event pump. A foreign engine's is the same. Pump and retry for 5 s.
        HRESULT created = E_FAIL;
        for (int attempt = 0; attempt < 200; ++attempt) {
            created = factory->CreateSwapChainForCoreWindow(device.Get(),
                static_cast<IUnknown*>(window), &desc, nullptr, &swapchain);
            if (SUCCEEDED(created)) {
                if (attempt > 0) {
                    LOG_INFO(Frontend, "Library: window free after {} retries", attempt);
                }
                break;
            }
            winrt::Windows::UI::Core::CoreWindow core{nullptr};
            winrt::copy_from_abi(core, window);
            core.Dispatcher().ProcessEvents(
                winrt::Windows::UI::Core::CoreProcessEventsOption::ProcessAllIfPresent);
            ::Sleep(25);
        }
        winrt::check_hresult(created);
        ComPtr<ID2D1Factory1> d2d;
        winrt::check_hresult(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,
                                              IID_PPV_ARGS(&d2d)));
        ComPtr<ID2D1Device> d2d_device;
        winrt::check_hresult(d2d->CreateDevice(dxgi.Get(), &d2d_device));
        winrt::check_hresult(d2d_device->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE,
                                                           &target));
        ComPtr<IDXGISurface> backbuffer;
        winrt::check_hresult(swapchain->GetBuffer(0, IID_PPV_ARGS(&backbuffer)));
        const auto properties = D2D1::BitmapProperties1(
            D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
            D2D1::PixelFormat(desc.Format, D2D1_ALPHA_MODE_IGNORE));
        ComPtr<ID2D1Bitmap1> bitmap;
        winrt::check_hresult(target->CreateBitmapFromDxgiSurface(backbuffer.Get(),
                                                                &properties, &bitmap));
        target->SetTarget(bitmap.Get());
        ComPtr<IDWriteFactory> factory_write;
        winrt::check_hresult(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
            __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(factory_write.GetAddressOf())));
        Attach(target.Get(), factory_write.Get());
        winrt::check_hresult(CoCreateInstance(CLSID_WICImagingFactory, nullptr,
            CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic)));
        // Cache the installed version so the footer follows manifest updates
        // without a second version constant or per-frame WinRT calls.
        const auto version = winrt::Windows::ApplicationModel::Package::Current().Id().Version();
        version_text = L"v" + std::to_wstring(version.Major) + L"." +
            std::to_wstring(version.Minor) + L"." + std::to_wstring(version.Build) +
            L"." + std::to_wstring(version.Revision);
        try {
            asset_root = std::filesystem::path{
                winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path().c_str()} / L"Assets";
        } catch (const winrt::hresult_error&) { /* Pictures from the package stay unavailable. */ }
        const float scale = std::min(width / 1280.0f, height / 720.0f);
        target->SetTransform(D2D1::Matrix3x2F::Scale(std::max(scale, 0.01f), std::max(scale, 0.01f)) *
            D2D1::Matrix3x2F::Translation((width - 1280 * scale) / 2, (height - 720 * scale) / 2));
    }
    ~Impl() {
        intro_chime.Stop();
        target->SetTarget(nullptr);
        target.Reset();
        swapchain.Reset();
        context->ClearState();
        context->Flush();
    }
    void Draw(const LibraryView& view) {
        const auto& scan = view.scan;
        const auto& options = view.options;
        const auto& panel = view.panel;
        const auto& configuration = view.configuration;
        const auto now = Tween::Clock::now();
        SyncLanguage();
        if((configuration.engines.pane!=EngineSettingsPane::Ps2ManageSaves&&configuration.engines.pane!=EngineSettingsPane::Ps2ConfirmDelete&&configuration.engines.pane!=EngineSettingsPane::Ps2CopyDestination&&configuration.engines.pane!=EngineSettingsPane::Ps2SaveActions)||!configuration.open||configuration.network_screen||configuration.confirm_import)StopPs2IconPreview();
        prompt_family = PromptFamily::Keyboard;
        if (panel.xbox) prompt_family = PromptFamily::Xbox;
        else if (const auto index = SelectController(panel.devices, options.controller_id))
            prompt_family = panel.devices[*index].pro ? PromptFamily::Nintendo : PromptFamily::Xbox;
        swap_prompt_faces = false;
        if (const auto active = SelectController(panel.devices, options.controller_id))
            swap_prompt_faces = SwapControllerFaceButtons(panel.devices[*active], options.swap_face_buttons);
        if(configuration.first_use.open&&!configuration.network_screen&&!configuration.confirm_import&&!view.app_mode){
            hits.clear();ambient=false;target->BeginDraw();target->Clear(D2D1::ColorF(Palette::Canvas));
            DrawFirstUse(view);
            DrawIntro(now);
            winrt::check_hresult(target->EndDraw());winrt::check_hresult(swapchain->Present(1,0));animating=IntroActive();return;
        }
        if (view.app_mode) {
            EndIntro();
            DrawAppMode(view.app_memory_mib);
            return;
        }
#ifdef ARARA_ACHIEVEMENTS_ENABLED
        if(view.profile_navigation&&view.profile_navigation->route!=AchievementView::ProfileRoute::closed&&
           !view.configuration.confirm_import){
            if(view.profile_navigation->route!=AchievementView::ProfileRoute::menu){
                EndIntro();
                hits.clear();ambient=false;target->BeginDraw();target->Clear(D2D1::ColorF(Palette::Canvas));
                const auto& n=*view.profile_navigation;
                AchievementView::DrawProfileRoute(*this,n,I18n::CurrentUiLanguage().tag,
                    [&](std::string_view key,float x,float y,float w,float h){
                        if(key==n.active.avatar&&n.avatar_image&&w==h){
                            if(auto* bitmap=LocalProfileBitmap(n.avatar_image)){RoundPicture(bitmap,x,y,w);return true;}
                            return false;
                        }
                        const auto found=n.pictures.find(key);
                        return found!=n.pictures.end()&&DrawProfilePicture(found->second,x,y,w,h,n.route==AchievementView::ProfileRoute::profiles);
                    });
                DrawAchievementToast(n);
                if(n.route==AchievementView::ProfileRoute::edit&&!n.loading&&!n.failed){
                    for(unsigned i=0;i<4;++i)AddHit(448,122+i*102.f,768,88,LibraryHit::ProfileRoute,i);
                }
                if(n.route==AchievementView::ProfileRoute::profiles&&!n.loading&&!n.failed){
                    const auto count=n.profiles.Profiles().size();
                    for(auto i=n.profiles.First();i<std::min(count,n.profiles.First()+AchievementView::ProfilePage::Visible);++i)
                        AddHit(64,116+88.f*float(i-n.profiles.First()),1152,78,LibraryHit::ProfileRoute,i);
                    if(!count)AddHit(64,574,1152,64,LibraryHit::ProfileRoute,count);
                }
                if(view.system.name_editor)DrawNameEditor(view.system);
                winrt::check_hresult(target->EndDraw());winrt::check_hresult(swapchain->Present(1,0));animating=false;return;
            }
        }
#endif
        using LibraryLayout::LibraryTab;
        const bool library = !view.loading && view.selected < scan.entries.size();
        const LibraryEntry* game = library ? &scan.entries[view.selected] : nullptr;
        // Each tab enters settled: no scroll or focus transition carried over from another.
        if (view.tab != shown_tab) {
            shown_tab = view.tab;
            rows_shown = false;
        }
        const bool management = view.game_options.game || view.game_options.content;
        // Only the active library content prepares and draws its backdrop.
        if (!management && !configuration.network_screen) UpdateBackdrop(game, now);
        hits.clear();
        target->BeginDraw();
        target->Clear(D2D1::ColorF(Palette::Canvas));
        if (!management && !configuration.network_screen) DrawBackdrop(now);
        // The backdrop moves on its own while it shows (AmbientDue).
        ambient = !management && !configuration.network_screen && !backdrop_now.empty();
        last_frame = now;
        online_pulse = false; // The header sets it again while it marks the room.
        if(configuration.confirm_import){
            rows_shown=false;
            Type(Tr(T::SystemImportReview),TypeRole::HeadlineLarge,80,80,1120,Palette::Text);
            Type(configuration.review_text,TypeRole::BodyLarge,80,190,1120,Palette::Warning,1,TextAlign::Leading,10);
#ifdef ARARA_ACHIEVEMENTS_ENABLED
            if(view.profile_navigation&&view.profile_navigation->review_image)
                if(auto* bitmap=LocalProfileBitmap(view.profile_navigation->review_image))RoundPicture(bitmap,850,270,240);
#endif
            for(size_t i=0;i<2;++i){const float x=80+static_cast<float>(i)*570;const bool focused=configuration.network_action==i;
                Round(x,590,540,64,14,focused?Palette::Accent:Palette::Surface);
                Type(Tr(i==0?T::Cancel:T::Import),TypeRole::LabelLarge,x+20,611,500,focused?Palette::OnAccent:Palette::Text);
                AddHit(x,590,540,64,LibraryHit::NetworkAction,i);
            }
        } else if (configuration.network_screen && configuration.network_update) {
            rows_shown = false; DrawUpdateGuide(configuration, view.system.update);
        } else if (view.system.updates_open) {
            rows_shown = false; DrawUpdates(view.system);
        } else if (configuration.network_screen) {
            // A dedicated page: only its controls populate the pointer hit map.
            rows_shown = false;
            DrawNetworkConnection(configuration);
        } else if (management) {
            rows_shown = false;
        } else if (view.tab == LibraryTab::Online) {
            rows_shown = false;
            // Like Settings: its own page over the dimmed art.
            Round(0, 0, 1280, 720, 0, Palette::Canvas, 0.62f);
            DrawOnline(view, now);
        } else if (view.tab == LibraryTab::Settings) {
            rows_shown = false;
            // Settings dims the art further: its own page, not a dialog over the library.
            Round(0, 0, 1280, 720, 0, Palette::Canvas, 0.62f);
            DrawSettings(view);
        } else if (view.tab == LibraryTab::Library && !view.loading) {
            // The collection's import tile must exist even on a fresh install.
            DrawShelf(view, now);
        } else if (game) {
            if (view.tab == LibraryTab::Home) {
                DrawRows(view, now);
                DrawHero(view, *game, now);
            } else {
                DrawShelf(view, now);
            }
        } else {
            rows_shown = false;
            Type(Tr(view.loading ? T::LoadingTitle : T::EmptyTitle), TypeRole::HeadlineLarge,
                 LibraryLayout::Margin, 220, 1000, Palette::Text, 1, TextAlign::Leading, 2);
            Type(Tr(view.loading ? T::LoadingBody : T::EmptyBody), TypeRole::BodyLarge,
                 LibraryLayout::Margin, 290, 860, Palette::TextSecondary, 1, TextAlign::Leading, 3);
            if (!view.loading) {
                // The two ways in, with the buttons that take them (HandleAddGames).
                const auto portal = PromptKey(Navigation::Play), drive = PromptKey(Navigation::Options);
                const float first = PillButton(Tr(T::AddFromPortal), portal.letters, portal.color,
                                               LibraryLayout::Margin, 400, true, LibraryLayout::PillHeight);
                AddHit(LibraryLayout::Margin, 400, first, LibraryLayout::PillHeight, LibraryHit::Import);
                const float next = LibraryLayout::Margin + first + 14;
                const float second = PillButton(Tr(T::AddFromDrive), drive.letters, drive.color, next, 400, false,
                                                LibraryLayout::PillHeight);
                AddHit(next, 400, second, LibraryLayout::PillHeight, LibraryHit::ImportDrive);
            }
            if (!view.notice.empty())
                Type(view.notice, TypeRole::Body, LibraryLayout::Margin, 480, 1000, Palette::Warning,
                     1, TextAlign::Leading, 2);
        }
        if (!management && !configuration.network_screen && !configuration.confirm_import && !view.system.updates_open) {
            DrawHeader(view, now);
            DrawFooter(view);
        }
        // On the Settings tab the controller's rows are its page; only the device list floats.
        // New room messages on the other tabs: a card under the header, top right.
        if (view.tab != LibraryTab::Online && !view.online.toast.empty() && !management)
            ChatNotice(view.online.toast, view.online.toast_more, Tr(T::ChatTitle), Tr(T::ChatAnswerOnline),
                       1280 - LibraryLayout::Margin - ChatNoticeWidth, 104);
        if (view.controller_panel && view.tab != LibraryTab::Settings) DrawControllerPanel(view);
        else if (view.controller_panel && panel.expanded) DrawControllerChoices(view, true);
        if (panel.keyboard.open) {
            DrawBindingEditor(panel.keyboard, 0, Tr(T::KeyboardTitle), Tr(T::KeyboardSubtitle), T::PressAKey, T::WaitingForKey, T::Back,
                              [&](size_t action) { return KeyboardKeyName(panel.keyboard.bindings[action]); },
                              [](size_t) { return false; });
        } else if (panel.pad_map.open) {
            const auto& map = panel.pad_map;
            const bool on_shortcut = map.selected == MenuShortcutAction;
            DrawBindingEditor(map, map.number, Tr(T::PadMapTitle), map.device_name,
                              on_shortcut ? T::PressACombination : T::PressAnInput,
                              on_shortcut ? T::WaitingForCombination : T::WaitingForInput, T::SaveAndBack,
                              [&](size_t action) {
                                  return action == MenuShortcutAction ?
                                      PadMenuShortcutName(map.menu_shortcut, map.bindings, map.standard) :
                                      PadSourceName(map.bindings[action], map.standard);
                              },
                              [&](size_t action) { return PadActionRequired(map.bindings, action); });
        } else if (panel.pad_picker.open) {
            DrawPadPicker(panel.pad_picker, panel.notice);
        }
        if (view.system.name_editor && ((configuration.open && view.system.open) || view.tab == LibraryTab::Online ||
                                        view.system.editor_purpose == EditorPurpose::DsuAddress ||
                                        view.system.editor_purpose == EditorPurpose::RaUser ||
                                        view.system.editor_purpose == EditorPurpose::RaPassword ||
                                        view.system.editor_purpose == EditorPurpose::LibrarySearch))
            DrawNameEditor(view.system);
        if (management) {
            DrawGameOptions(view.game_options);
            // The library owns the header. Pages replace its content, never its chrome.
            Round(0, 0, 1280, 94, 0, Palette::Canvas);
            DrawHeader(view, now);
            if (view.system.name_editor && view.system.editor_purpose == EditorPurpose::GameName) DrawNameEditor(view.system);
        }
        if(view.game_options.page.ps2_wizard.Active())DrawPs2Wizard(view.game_options.page.ps2_wizard);
        else if(configuration.engines.ps2_wizard.Active())DrawPs2Wizard(configuration.engines.ps2_wizard);
        if (!view.system.updates_open && !management && !configuration.network_screen && !configuration.open &&
            view.tab != LibraryTab::Settings && view.tab != LibraryTab::Online && !view.controller_panel &&
            !view.missing_content && !panel.BindingEditorOpen()) {
            if (view.system.updated) DrawUpdatedNotice(view.system.update.installed);
            else if (view.system.update.notice && view.system.update.release) DrawUpdateNotice(*view.system.update.release);
        }
        if (!view.game_options.game) management_collapse.Snap(0);
        if(view.profile_menu&&!management&&!view.missing_content&&!configuration.network_screen&&!configuration.confirm_import&&!view.system.name_editor&&!view.controller_panel)DrawProfilePopover();
#ifdef ARARA_ACHIEVEMENTS_ENABLED
        if(view.profile_navigation&&view.profile_navigation->route==AchievementView::ProfileRoute::menu&&
           !configuration.confirm_import&&!configuration.network_screen&&!management){
            hits.clear();AchievementView::DrawProfilePopover(*this,*view.profile_navigation,I18n::CurrentUiLanguage().tag);
            for(unsigned k=0;k<view.profile_navigation->MenuCount();++k)AddHit(80,100+k*65.f,338,54,LibraryHit::ProfileRoute,k);
        }
        if(view.profile_navigation)DrawAchievementToast(*view.profile_navigation);
#endif
        if (view.missing_content) Content::DrawMissingContent(*this);
        if (view.drive_question) DrawDriveQuestion(*view.drive_question);
        if (view.console_question) DrawConsoleQuestion(*view.console_question);
        if (view.menu_hint) DrawMenuHint();
        if (view.quit_question) DrawQuitQuestion(view.quit_choice);
        // Over the Home as it loads; any page opened meanwhile ends it.
        if (view.tab == LibraryTab::Home && !management && !configuration.open && !configuration.network_screen &&
            !configuration.confirm_import && !view.system.updates_open && !view.controller_panel &&
            !view.missing_content && !view.drive_question && !view.console_question && !view.menu_hint &&
            !view.quit_question && !panel.BindingEditorOpen() && !view.system.name_editor)
            DrawIntro(now);
        else EndIntro();
        // A text whose fallback font the system cannot read (0x8007067D, now and then on the
        // console) fails the frame, not the library: the next frame draws again.
        if (const HRESULT drawn = target->EndDraw(); FAILED(drawn)) {
            if (drawn == D2DERR_RECREATE_TARGET) winrt::throw_hresult(drawn);
            if (drawn != last_draw_error) LOG_WARNING(Frontend, "Library: frame failed: {:08X}", static_cast<u32>(drawn));
            last_draw_error = drawn;
        }
        winrt::check_hresult(swapchain->Present(1, 0));
        animating = IntroActive() || scroll.Running(now) || focus_in.Running(now) || focus_out.Running(now) ||
                    hero.Running(now) || backdrop_fade.Running(now) || tab_slide.Running(now) ||
                    filter_slide.Running(now) || management_collapse.Running(now) ||
                    list_scroll.Running(now) || grid_scroll.Running(now) || ps2_focus_in.Running(now);
    }
    /// Only this, over the whole screen, while Jadyx runs as an App: games do not fit its memory.
    void DrawAppMode(std::uint64_t memory_mib) {
        hits.clear();
        ambient = false;
        target->BeginDraw();
        target->Clear(D2D1::ColorF(Palette::Canvas));
        Card(140, 150, 1000, 420, 24);
        Type(Tr(T::AppModeTitle), TypeRole::HeadlineLarge, 190, 200, 900, Palette::Warning, 1, TextAlign::Leading, 2);
        Type(I18n::Format(T::AppModeBody, {std::to_wstring(memory_mib)}), TypeRole::BodyLarge, 190, 300, 900,
             Palette::Text, 1, TextAlign::Leading, 6);
        ControlPrompt(Navigation::Back, Tr(T::Exit), 190, 500);
        if (const HRESULT drawn = target->EndDraw(); FAILED(drawn)) {
            if (drawn == D2DERR_RECREATE_TARGET) winrt::throw_hresult(drawn);
            last_draw_error = drawn;
        }
        winrt::check_hresult(swapchain->Present(1, 0));
        animating = false;
    }
    /// The library's corner card for a new version: Y opens the update page, X hides it a day.
    void DrawUpdateNotice(const Updates::Release& release) {
        const auto version = winrt::to_hstring(Updates::FormatVersion(release.version));
        const auto text = I18n::Format(T::UpdaterNotice, {version.c_str()});
        const auto view_label = Tr(T::UpdaterView), hide_label = Tr(T::UpdaterHide);
        const float text_width = std::min(300.0f, MeasureType(text, TypeRole::LabelLarge) + 4);
        const float view_width = PromptWidth(Navigation::Pin, view_label);
        const float width = 20 + text_width + 24 + view_width + PromptWidth(Navigation::Rescan, hide_label) - 28 + 16;
        const float x = 1280 - LibraryLayout::Margin - width, y = 98;
        // Dot, text (20 px line) and prompts (32 px line) share the card's center line.
        const float center = y + 24;
        Card(x, y, width, 48, 14);
        Round(x + 12, center - 4, 8, 8, 4, Palette::Accent);
        Type(text, TypeRole::LabelLarge, x + 28, center - 10, text_width, Palette::Text);
        float next = x + 28 + text_width + 16;
        AddHit(next - 4, y, view_width - 20, 48, LibraryHit::UpdateNotice, 0);
        next += ControlPrompt(Navigation::Pin, view_label, next, center - 16);
        AddHit(next - 4, y, x + width - next + 4, 48, LibraryHit::UpdateNotice, 1);
        ControlPrompt(Navigation::Rescan, hide_label, next, center - 16);
    }
    /// The library's corner card after a guided install: this launch runs the new version.
    void DrawUpdatedNotice(const Updates::Version& installed) {
        const auto version = winrt::to_hstring(Updates::FormatVersion(installed));
        const auto text = I18n::Format(T::UpdaterUpdatedTo, {version.c_str()});
        const float text_width = std::min(360.0f, MeasureType(text, TypeRole::LabelLarge) + 4);
        const float width = 28 + text_width + 20;
        const float x = 1280 - LibraryLayout::Margin - width, y = 98, center = y + 24;
        Card(x, y, width, 48, 14);
        Round(x + 12, center - 4, 8, 8, 4, Palette::Accent);
        Type(text, TypeRole::LabelLarge, x + 28, center - 10, text_width, Palette::Text);
    }
    /// The update page's footer: A selects (when a row is there), B goes back.
    void DrawUpdatesFooter(bool select) {
        const float y = LibraryLayout::FooterTop + 12;
        float x = LibraryLayout::Margin;
        if (select) x += ControlPrompt(Navigation::Play, Tr(T::Select), x, y);
        const auto back = Tr(T::UpdaterBack);
        AddHit(x - 4, y - 6, PromptWidth(Navigation::Back, back) - 20, 44, LibraryHit::UpdateAction, UpdateBackHit);
        ControlPrompt(Navigation::Back, back, x, y);
    }
    void DrawUpdates(const SystemPage& page) {
        using namespace LibraryLayout;
        const auto& state = page.update;
        const auto release_version =
            state.release ? std::wstring{winrt::to_hstring(Updates::FormatVersion(state.release->version))} : std::wstring{};
        Round(0, 0, 1280, 720, 0, Palette::Canvas);
        if (page.update_detail && state.release) {
            // Every note, scrolled with the d-pad.
            Type(I18n::Format(T::UpdaterNotesTitle, {release_version}), TypeRole::HeadlineLarge, Margin, 40, 1150, Palette::Text);
            const auto language = I18n::CurrentUiLanguage().tag;
            if (update_detail_revision != state.revision || update_detail_language != language) {
                update_detail_revision = state.revision; update_detail_language = language;
                auto& lines = update_detail_lines; lines.clear();
                const std::wstring text = winrt::to_hstring(state.release->notes).c_str();
                for (std::size_t start = 0; start < text.size();) {
                    const auto newline = text.find(L'\n', start);
                    auto end = std::min(start + 110, newline == text.npos ? text.size() : newline);
                    if (end < text.size() && end > start && end != newline) {
                        auto space = text.rfind(L' ', end); if (space != text.npos && space > start) end = space;
                        if (end > start && text[end] >= 0xDC00 && text[end] <= 0xDFFF) --end;
                    }
                    lines.push_back(text.substr(start, end - start)); start = end;
                    if (start < text.size() && (text[start] == L' ' || text[start] == L'\n')) ++start;
                }
            }
            const auto& lines = update_detail_lines;
            constexpr std::size_t shown = 16;
            const auto first = std::min(page.update_scroll, lines.size() > shown ? lines.size() - shown : 0);
            for (std::size_t n = 0; n < shown && first + n < lines.size(); ++n)
                Type(lines[first + n], TypeRole::Body, Margin, 116 + static_cast<float>(n) * 32, 1150, Palette::Text);
            DrawUpdatesFooter(false);
            return;
        }
        Type(Tr(T::UpdaterTitle), TypeRole::HeadlineLarge, Margin, 40, 700, Palette::Text);
        // The state card: what is happening, the versions and what comes next.
        constexpr float card_x = Margin, card_y = 112, card_w = 660, card_h = 236, inner = card_x + 28, inner_w = card_w - 56;
        Card(card_x, card_y, card_w, card_h);
        Type(Tr(Updates::PhaseText(state)), TypeRole::HeadlineMedium, inner, card_y + 24, inner_w, Palette::Text);
        const auto installed = winrt::to_hstring(Updates::FormatVersion(state.installed));
        Type(state.release ? I18n::Format(T::UpdaterVersions, {installed.c_str(), release_version})
                           : I18n::Format(T::UpdaterInstalled, {installed.c_str()}),
             TypeRole::BodyLarge, inner, card_y + 70, inner_w, Palette::TextHint);
        if (state.release) {
            const auto published = winrt::to_hstring(state.release->published.substr(0, 10));
            Type(I18n::Format(T::UpdaterReleaseInfo, {std::to_wstring(state.release->size / (1024 * 1024)), published.c_str()}),
                 TypeRole::Body, inner, card_y + 100, inner_w, Palette::TextSecondary);
        }
        const bool progress = state.received && state.total &&
            (state.phase == Updates::Phase::Downloading || state.phase == Updates::Phase::Paused ||
             state.phase == Updates::Phase::Verifying || state.phase == Updates::Phase::Failed);
        float body_y = card_y + 140;
        if (progress) {
            const auto pct = std::min<std::uint64_t>(100, state.received * 100 / state.total);
            Round(inner, body_y, inner_w, 10, 5, Palette::Graphite);
            if (pct) Round(inner, body_y, inner_w * static_cast<float>(pct) / 100, 10, 5, Palette::Accent);
            auto eta = std::wstring{Tr(T::UpdaterEta)};
            if (state.bytes_per_second > 0 && state.total >= state.received) {
                const auto seconds = static_cast<unsigned>(std::min(3599999.0, (state.total - state.received) / state.bytes_per_second));
                eta = std::to_wstring(seconds / 3600) + L"h " + std::to_wstring(seconds / 60 % 60) + L"m " + std::to_wstring(seconds % 60) + L"s";
            }
            const auto speed = std::to_wstring(static_cast<unsigned>(state.bytes_per_second * 10 / (1024 * 1024)));
            const auto speed_text = speed.size() > 1 ? speed.substr(0, speed.size() - 1) + L"." + speed.back() : L"0." + speed;
            const bool moving = state.phase == Updates::Phase::Downloading;
            Type(moving ? I18n::Format(T::UpdaterProgress, {std::to_wstring(pct), std::to_wstring(state.received / (1024 * 1024)),
                              std::to_wstring(state.total / (1024 * 1024)), speed_text, eta})
                        : std::to_wstring(pct) + L"% · " + std::to_wstring(state.received / (1024 * 1024)) + L" / " +
                              std::to_wstring(state.total / (1024 * 1024)) + L" MiB",
                 TypeRole::Body, inner, body_y + 16, inner_w, Palette::TextSecondary);
            body_y += 46;
        }
        // One line on what happens next, or what went wrong.
        std::optional<T> body;
        unsigned body_color = Palette::TextSecondary;
        if (state.error != Updates::Error::None && state.phase != Updates::Phase::Checking) {
            body = Updates::ErrorText(state.error); body_color = Palette::Warning;
        } else switch (state.phase) {
        case Updates::Phase::Idle: case Updates::Phase::Confirmed:
            body = state.release ? T::UpdaterAvailableBody : T::UpdaterIdleBody; break;
        case Updates::Phase::Available: body = T::UpdaterAvailableBody; break;
        case Updates::Phase::Paused: body = state.received ? T::UpdaterDownloadingBody : T::UpdaterAvailableBody; break;
        case Updates::Phase::Downloading: case Updates::Phase::Verifying: body = T::UpdaterDownloadingBody; break;
        case Updates::Phase::Ready: case Updates::Phase::Requested: body = T::UpdaterReadyBody; break;
        case Updates::Phase::Preparing: body = T::UpdaterInstallHint; break;
        case Updates::Phase::Assistance: body = T::UpdaterHelp; break;
        default: break;
        }
        if (body) Type(Tr(*body), TypeRole::Body, inner, body_y, inner_w, body_color, 1, TextAlign::Leading,
                       static_cast<unsigned>(std::max(1.0f, (card_y + card_h - 16 - body_y) / 22)));
        // The release notes, on the page: the full list is one row away.
        if (state.release && !state.release->notes.empty()) {
            Type(I18n::Format(T::UpdaterNotesTitle, {release_version}), TypeRole::HeadlineSmall, Margin, 376, card_w, Palette::Text);
            Type(winrt::to_hstring(state.release->notes).c_str(), TypeRole::Body, Margin, 414, card_w, Palette::TextHint, 1,
                 TextAlign::Leading, 9);
        }
        std::wstring checked = std::wstring{Tr(T::UpdaterNever)};
        if (state.last_check) {
            const std::time_t stamp = state.last_check; std::tm local{}; localtime_s(&local, &stamp);
            wchar_t date[64]{}; std::wcsftime(date, 64, L"%Y-%m-%d %H:%M", &local); checked = date;
        }
        Type(I18n::Format(T::UpdaterLastCheck, {checked}), TypeRole::Label, 1280 - Margin - 400, FooterTop + 20, 400,
             Palette::TextSecondary, 1, TextAlign::Trailing);
        // The rows: only what can be done now; the focused one explains itself underneath.
        const auto actions = Updates::Actions(state);
        constexpr float rows_x = 780, rows_w = 1280 - Margin - rows_x;
        for (std::size_t i = 0; i < actions.size(); ++i) {
            const bool focused = i == std::min(page.update_row, actions.size() - 1);
            const float y = card_y + static_cast<float>(i) * 64;
            Round(rows_x, y, rows_w, 54, 12, focused ? Palette::Accent : Palette::Surface);
            Type(Updates::ActionLabel(actions[i], state), TypeRole::BodyLarge, rows_x + 20, y + 14, rows_w - 40,
                 focused ? Palette::OnAccent : Palette::Text);
            AddHit(rows_x, y, rows_w, 54, LibraryHit::UpdateAction, i);
        }
        if (!actions.empty()) {
            const auto focused = actions[std::min(page.update_row, actions.size() - 1)];
            float y = card_y + static_cast<float>(actions.size()) * 64 + 8;
            y += Type(Tr(Updates::ActionHint(focused, state)), TypeRole::Body, rows_x + 4, y, rows_w - 8, Palette::TextSecondary, 1,
                      TextAlign::Leading, 5);
            if (focused == Updates::Action::Channel && state.channel == Updates::Channel::Preview)
                Type(Tr(T::UpdaterPreviewWarning), TypeRole::Body, rows_x + 4, y + 8, rows_w - 8, Palette::Warning, 1,
                     TextAlign::Leading, 3);
        }
        DrawUpdatesFooter(!actions.empty());
    }
    void InvalidateCovers() { avatar_source.reset(); avatar_bitmap.Reset(); covers.clear(); pictures.clear(); backdrops.clear(); backdrop_now.clear(); backdrop_before.clear(); }
    /// What a row of the Xbox 360 display settings is called, and its value.
    std::pair<std::wstring, std::wstring> XeniaRowText(const XeniaDisplaySettings& v, std::size_t row) const {
        const bool pt = I18n::CurrentUiLanguage().tag.starts_with(L"pt"), es = Spanish();
        const std::wstring_view effect[]{L"Bilinear",L"CAS",L"FSR"};
        const std::wstring_view names[]{
            pt?L"Filtro de imagem":es?L"Filtro de imagen":L"Image filter",
            pt?L"Nitidez":es?L"Nitidez":L"Sharpness",
            pt?L"Permitir recorte de tela":es?L"Permitir recorte de pantalla":L"Allow screen cropping",
            pt?L"Dithering":es?L"Tramado":L"Dithering",
            pt?L"Limite de FPS":es?L"Límite de FPS":L"Frame limit",
            L"VSync",
            pt?L"Shaders assíncronos":es?L"Shaders asíncronos":L"Async shaders",
            pt?L"Filtragem anisotrópica":es?L"Filtrado anisotrópico":L"Anisotropic filtering"};
        const std::wstring fps=v.fps?std::to_wstring(v.fps):L"Auto";
        const std::wstring aniso=v.anisotropy<0?std::wstring{L"Auto"}:v.anisotropy==0?
            std::wstring{pt?L"Desligada":es?L"Desactivado":L"Off"}:std::to_wstring(1u<<(v.anisotropy-1))+L"x";
        const std::array<std::wstring,XeniaDisplayRows> values{
            std::wstring{effect[v.effect]},std::to_wstring(v.sharpness)+L"%",
            std::wstring{Tr(v.overscan?T::Yes:T::No)},std::wstring{Tr(v.dither?T::Yes:T::No)},
            fps,std::wstring{Tr(v.vsync?T::Yes:T::No)},std::wstring{Tr(v.async_shaders?T::Yes:T::No)},aniso};
        return {std::wstring{names[row]}, values[row]};
    }
    bool IntroActive() const { return intro_clock < Intro::Length; }
    void EndIntro() {
        intro_clock = Intro::Length;
        intro_chime.Stop();
    }
    /// A press during the opening only hurries it out: nobody plays a game they cannot see yet.
    bool DismissIntro() {
        if (!intro_last || intro_clock >= Intro::LeaveAt) return false;
        intro_clock = Intro::LeaveAt;
        return true;
    }
    void DrawIntro(Tween::Clock::time_point now) {
        if (!IntroActive()) {
            // The last of its sound rings over the library.
            if (intro_last && now - *intro_last > std::chrono::milliseconds{1200}) { intro_last.reset(); intro_chime.Stop(); }
            return;
        }
        if (intro_last) intro_clock += std::min(std::chrono::duration<float>(now - *intro_last).count(), 0.05f);
        if (!intro_last && !intro_chime_tried) intro_chime.Prepare();
        intro_last = now;
        hits.clear(); // Nothing under it can be pressed.
        if (!intro_chime_tried && intro_clock >= Intro::ChimeAt) {
            intro_chime_tried = true;
            // An unavailable audio endpoint must never prevent opening the library.
            (void)intro_chime.Start();
        }
        const auto frame = Intro::At(intro_clock);
        const auto matrix = [](const Intro::Affine& a) {
            return D2D1::Matrix3x2F(a.m11, a.m12, a.m21, a.m22, a.dx, a.dy);
        };
        D2D1::Matrix3x2F base;
        target->GetTransform(&base);
        D2D1_LAYER_PARAMETERS1 layer{};
        layer.contentBounds = D2D1::InfiniteRect();
        layer.maskAntialiasMode = D2D1_ANTIALIAS_MODE_PER_PRIMITIVE;
        layer.maskTransform = D2D1::Matrix3x2F::Identity();
        layer.opacity = frame.opacity;
        const bool leaving = frame.opacity < 1;
        if (leaving) target->PushLayer(&layer, nullptr);
        brush->SetOpacity(1);
        brush->SetColor(D2D1::ColorF(Intro::Background));
        target->FillRectangle(D2D1::RectF(-1280, -720, 2560, 1440), brush.Get());
        for (std::size_t i = 0; i < frame.parts.size(); ++i) {
            const auto& part = frame.parts[i];
            if (!part.visible) continue;
            target->SetTransform(matrix(part.place) * matrix(frame.stage) * base);
            brush->SetColor(D2D1::ColorF(part.color));
            if (part.points.empty()) {
                target->FillEllipse(D2D1::Ellipse({Intro::EyeCentre.x, Intro::EyeCentre.y}, Intro::EyeRadius,
                                                  Intro::EyeRadius), brush.Get());
                continue;
            }
            auto& shape = intro_shapes[i];
            if (!shape) {
                ComPtr<ID2D1Factory> factory;
                target->GetFactory(&factory);
                ComPtr<ID2D1GeometrySink> sink;
                if (FAILED(factory->CreatePathGeometry(&shape)) || FAILED(shape->Open(&sink))) { shape.Reset(); continue; }
                sink->BeginFigure({part.points[0].x, part.points[0].y}, D2D1_FIGURE_BEGIN_FILLED);
                for (std::size_t k = 1; k < part.points.size(); ++k) sink->AddLine({part.points[k].x, part.points[k].y});
                sink->EndFigure(D2D1_FIGURE_END_CLOSED);
                if (FAILED(sink->Close())) { shape.Reset(); continue; }
            }
            target->FillGeometry(shape.Get(), brush.Get());
            if (part.seam) target->DrawGeometry(shape.Get(), brush.Get(), 0.3f);
        }
        target->SetTransform(base);
        if (leaving) target->PopLayer();
    }
    bool Animating() const {
        const auto since = Tween::Clock::now() - last_frame;
        return animating || (ambient && since >= AmbientFrame) || (online_pulse && since >= PulseFrame) || (ps2_preview_active && since >= std::chrono::milliseconds{32});
    }
    LibraryTarget HitAt(float x, float y) const {
        // Drawn last is on top: the header over the rows scrolling under it.
        for (auto hit = hits.rbegin(); hit != hits.rend(); ++hit)
            if (x >= hit->rect.left && x < hit->rect.right && y >= hit->rect.top && y < hit->rect.bottom)
                return hit->target;
        return {};
    }
private:
    std::uint64_t update_detail_revision{~std::uint64_t{0}};
    std::wstring update_detail_language;
    std::vector<std::wstring> update_detail_lines;
    bool manager_targets{};
    float manager_offset{};
    float manager_bottom{GameOptionsLayout::ListBottom};
    bool manager_clip{};
    void Target(UiTarget kind, std::size_t index, float x, float y, float w, float h) override {
        if (!manager_targets) return;
        const auto hit = kind == UiTarget::ManagerTab ? LibraryHit::ManagerTab :
                         kind == UiTarget::ManagerRow ? LibraryHit::ManagerRow : LibraryHit::ManagerCard;
        y -= manager_offset;
        if (manager_clip) {
            const float bottom = std::min(y + h, manager_bottom);
            y = std::max(y, GameOptionsLayout::BodyTop - manager_offset);
            h = bottom - y;
            if (h <= 0) return;
        }
        AddHit(x, y, w, h, hit, index);
    }
    void AddHit(float x, float y, float w, float h, LibraryHit hit, std::size_t index = 0) {
        hits.push_back({D2D1::RectF(x, y, x + w, y + h), {hit, index}});
    }
    /// A segment's place in a segmented control.
    struct Segment {
        float x, width;
    };
    static constexpr float SegmentPad = 18, SegmentInset = 4;
    float SegmentedWidth(const std::vector<std::wstring_view>& labels) {
        float width = 2 * SegmentInset;
        for (const auto label : labels) width += MeasureType(label, TypeRole::LabelLarge) + 2 * SegmentPad;
        return width;
    }
    /// Capsules with labels in a graphite track, the white one at `slide` (a fractional segment,
    /// from its tween) and ringed when `focused`. Each segment is a press target.
    void Segmented(const std::vector<std::wstring_view>& labels, float x, float y, float height, float slide,
                   std::size_t active, bool focused, LibraryHit hit) {
        std::vector<Segment> places;
        float cursor = x + SegmentInset;
        for (const auto label : labels) {
            const float width = MeasureType(label, TypeRole::LabelLarge) + 2 * SegmentPad;
            places.push_back({cursor, width});
            cursor += width;
        }
        const float total = cursor + SegmentInset - x;
        Round(x, y, total, height, height / 2, Palette::Graphite, 0.78f);
        Outline(x + 0.5f, y + 0.5f, total - 1, height - 1, height / 2 - 0.5f, 0xffffff, focused ? 0.85f : 0.12f,
                focused ? 1.5f : 1.0f);
        // The capsule between the two segments it is passing.
        const std::size_t from = std::min(static_cast<std::size_t>(std::max(slide, 0.0f)), places.size() - 1);
        const std::size_t to = std::min(from + 1, places.size() - 1);
        const float t = std::clamp(slide - static_cast<float>(from), 0.0f, 1.0f);
        const float capsule_x = places[from].x + (places[to].x - places[from].x) * t;
        const float capsule_w = places[from].width + (places[to].width - places[from].width) * t;
        constexpr float inset = SegmentInset;
        Round(capsule_x, y + inset, capsule_w, height - 2 * inset, (height - 2 * inset) / 2, Palette::Accent);
        for (std::size_t i = 0; i < labels.size(); ++i) {
            Type(labels[i], TypeRole::LabelLarge, places[i].x, y + (height - 20) / 2, places[i].width,
                 i == active ? Palette::OnAccent : Palette::TextSecondary, 1, TextAlign::Center);
            AddHit(places[i].x, y, places[i].width, height, hit, i);
        }
    }
    /// The Online tab's mark, so the room is not forgotten on the other tabs: a green dot that
    /// breathes beside its label while the console is in a room, white and blinking while it joins,
    /// amber when the room dropped it.
    void DrawOnlineMark(const LibraryView& view, float cx, Tween::Clock::time_point now) {
        constexpr unsigned Live = 0x5ad08a;
        const auto& status = view.online.status;
        // In an Eden room, or on Nextendo with the account ready: the same live dot.
        const bool joined = status.phase == Online::Phase::Joined || NextendoLiveNow(view.online.nx);
        const bool joining = status.phase == Online::Phase::Joining;
        const bool dropped = status.phase == Online::Phase::Idle && (status.failure == Online::Failure::LostConnection ||
                                                                     status.failure == Online::Failure::Kicked);
        online_pulse = joined || joining;
        if (!joined && !joining && !dropped) return;
        const float cy = LibraryLayout::HeaderTop + 10;
        const float seconds = std::chrono::duration<float>(now - ambient_epoch).count();
        constexpr float r = 3.5f;
        if (joined) {
            // A halo that grows and fades every 2.4 s, under a steady dot.
            const float t = std::fmod(seconds, 2.4f) / 2.4f;
            const float halo = r + 5 * t;
            Round(cx - halo, cy - halo, 2 * halo, 2 * halo, halo, Live, 0.45f * (1 - t));
            Round(cx - r, cy - r, 2 * r, 2 * r, r, Live);
        } else if (joining) {
            const float t = 0.5f + 0.5f * std::sin(6.2831853f * seconds);
            Round(cx - r, cy - r, 2 * r, 2 * r, r, Palette::Text, 0.3f + 0.7f * t);
        } else {
            Round(cx - r, cy - r, 2 * r, 2 * r, r, Palette::Warning);
        }
    }
    /// Local player identity, fixed centred navigation, independent device status.
    void DrawHeader(const LibraryView& view, Tween::Clock::time_point now) {
        using namespace LibraryLayout;
        std::wstring_view name=view.system.settings.user_name.empty()?
            std::wstring_view{DefaultUserName}:std::wstring_view{view.system.settings.user_name};
#ifdef ARARA_ACHIEVEMENTS_ENABLED
        std::wstring local_name;
        if(view.profile_navigation){
            local_name=Utf8ToUtf16(view.profile_navigation->active.name);
            if(!local_name.empty())name=local_name;
        }
#endif
        constexpr float width=4*112.f,left=(1280-width)/2,profile_width=280;
        const float middle=HeaderTop+HeaderButtonHeight/2;
        const bool pf=view.header_focus&&*view.header_focus==0;
        if(pf||view.profile_menu){
            Round(Margin-8,HeaderTop-4,profile_width,HeaderButtonHeight+8,14,Palette::RowActive);
            FocusGlow(Margin-8,HeaderTop-4,profile_width,HeaderButtonHeight+8,14,1);
        }
        // Legacy local name is the fallback until the universal Store is connected.
        // Never substitute the Nextendo account or display its photo as local identity.
        Round(Margin,middle-19,38,38,19,Palette::Graphite);
        Outline(Margin+.5f,middle-18.5f,37,37,18.5f,0xffffff,.24f);
#ifdef ARARA_ACHIEVEMENTS_ENABLED
        if(view.profile_navigation&&view.profile_navigation->avatar_image){
            if(auto* image=LocalProfileBitmap(view.profile_navigation->avatar_image))RoundPicture(image,Margin,middle-19,38);
            else Type(Upper(name.substr(0,1)),TypeRole::BodyLarge,Margin,middle-13,38,Palette::Text,1,TextAlign::Center);
        }else
#endif
        Type(Upper(name.substr(0,1)),TypeRole::BodyLarge,Margin,middle-13,38,Palette::Text,1,TextAlign::Center);
        Type(name,TypeRole::BodyLarge,Margin+50,middle-13,198,Palette::Text);
        // Chevron points down: the profile opens a menu, not a navigation tab.
        const float ax=Margin+50+std::min(MeasureType(name,TypeRole::BodyLarge),198.f)+16,ay=middle;
        MoreBelow(ax,ay,.9f);
        AddHit(Margin-8,HeaderTop-4,profile_width,HeaderButtonHeight+8,LibraryHit::Profile);
        const std::array<std::wstring_view,4> tabs{Tr(T::TabHome),Tr(T::TabLibrary),Tr(T::Online),Tr(T::TabSettings)};
        constexpr std::array nav_icons{UiIcon::Home,UiIcon::Library,UiIcon::Globe,UiIcon::Settings};
        const auto active=static_cast<std::size_t>(view.tab);
        if(header_shown)tab_slide.Set(static_cast<float>(active),now);
        else tab_slide.Snap(static_cast<float>(active));
        header_shown=true;
        const float mark_x=left+112*tab_slide.Value(now);
        Round(mark_x+9,HeaderTop-7,94,54,14,Palette::RowActive);
        Round(mark_x+44,HeaderTop+44,24,3,1.5f,Palette::Accent);
        for(std::size_t k=0;k<tabs.size();++k){
            const float x=left+112*k;
            const bool focused=view.header_focus&&*view.header_focus==k+1;
            if(focused)FocusGlow(x+9,HeaderTop-7,94,54,14,1);
            const auto color=(k==active||focused)?Palette::Text:Palette::TextSecondary;
            Icon(nav_icons[k],x+44,HeaderTop-2,color,24);
            Type(tabs[k],TypeRole::LabelLarge,x+2,HeaderTop+23,108,color,1,TextAlign::Center);
            AddHit(x+4,HeaderTop-7,104,54,LibraryHit::Tab,k);
        }
        DrawOnlineMark(view,left+2*112+78,now);
        const bool main_tabs=!view.game_options.game&&!view.game_options.content;
        if(main_tabs){
            const bool keyboard=prompt_family==PromptFamily::Keyboard,nintendo=prompt_family==PromptFamily::Nintendo;
            const std::wstring_view previous=keyboard?L"Q":nintendo?L"L":L"LB";
            const std::wstring_view next=keyboard?L"E":nintendo?L"R":L"RB";
            Badge(previous,left-16-BadgeWidth(previous)/2,middle,Palette::TextSecondary);
            Badge(next,left+width+16+BadgeWidth(next)/2,middle,Palette::TextSecondary);
        }
        SYSTEMTIME time_of_day{};GetLocalTime(&time_of_day);
        const auto clock=FormatClock(time_of_day.wHour,time_of_day.wMinute,view.system.settings.clock_24h);
        const float clock_width=MeasureType(clock,TypeRole::LabelLarge)+2;
        float right=1280-Margin-clock_width;
        Type(clock,TypeRole::LabelLarge,right,middle-10,clock_width,Palette::Text);
        const float status_right=right-16;
        if(view.battery.known){
            right-=16+BatteryWidth;
            DrawBattery(view.battery,right,middle);
            right+=8;
        }
        right-=16+PadWidth;
        const bool connected=view.panel.xbox||!view.panel.devices.empty();
        DrawPadGlyph(right,middle,connected?Palette::Text:Palette::TextSecondary,connected?1.f:.7f);
        AddHit(right-6,HeaderTop,status_right-right+12,HeaderButtonHeight,LibraryHit::Controller);
    }
    void DrawProfilePopover(){
        const auto lang=I18n::CurrentUiLanguage().tag;
        const bool pt=lang.starts_with(L"pt"),es=lang.starts_with(L"es");
        // Only show a route that is already functional. The other four routes
        // will be populated by the real universal profile/achievements host.
        const float x=LibraryLayout::Margin-8,y=88;
        Card(x,y,284,80,14);
        SelectionCard(x+8,y+8,268,64,true,10);
        Icon(UiIcon::User,x+22,y+27,Palette::Text,24);
        Type(pt?L"Editar perfil":es?L"Editar perfil":L"Edit profile",TypeRole::BodyLarge,x+58,y+25,198,Palette::Text);
        AddHit(x+8,y+8,268,64,LibraryHit::ProfileEdit);
    }
    /// The header's controller: an Xbox pad's silhouette, drawn as a line icon in a 32x22 box.
    static constexpr float PadWidth = 30;
    void DrawPadGlyph(float x, float middle, unsigned color, float alpha) {
        const float scale = PadWidth / 32;
        if (!pad_outline) {
            ComPtr<ID2D1Factory> factory;
            target->GetFactory(&factory);
            ComPtr<ID2D1GeometrySink> sink;
            if (FAILED(factory->CreatePathGeometry(&pad_outline)) || FAILED(pad_outline->Open(&sink))) {
                pad_outline.Reset();
                return;
            }
            const auto bezier = [&](float x1, float y1, float x2, float y2, float x3, float y3) {
                sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(x1, y1), D2D1::Point2F(x2, y2), D2D1::Point2F(x3, y3)));
            };
            sink->BeginFigure(D2D1::Point2F(9.5f, 1.6f), D2D1_FIGURE_BEGIN_FILLED);
            bezier(13, 0.9f, 19, 0.9f, 22.5f, 1.6f);             // The top edge, under the bumpers.
            bezier(26.5f, 1.6f, 29.2f, 3, 30.2f, 6.5f);          // The right shoulder.
            sink->AddLine(D2D1::Point2F(31.7f, 14));
            bezier(32.4f, 18, 31, 21.4f, 28.4f, 21.6f);          // The right grip's end.
            bezier(26.6f, 21.7f, 25.4f, 20.4f, 24, 18.4f);
            bezier(22.6f, 16.4f, 19.8f, 15.2f, 16, 15.2f);       // The arch between the grips.
            bezier(12.2f, 15.2f, 9.4f, 16.4f, 8, 18.4f);
            bezier(6.6f, 20.4f, 5.4f, 21.7f, 3.6f, 21.6f);       // The left grip's end.
            bezier(1, 21.4f, -0.4f, 18, 0.3f, 14);
            sink->AddLine(D2D1::Point2F(1.8f, 6.5f));
            bezier(2.8f, 3, 5.5f, 1.6f, 9.5f, 1.6f);             // The left shoulder.
            sink->EndFigure(D2D1_FIGURE_END_CLOSED);
            if (FAILED(sink->Close())) {
                pad_outline.Reset();
                return;
            }
        }
        D2D1_MATRIX_3X2_F previous;
        target->GetTransform(&previous);
        target->SetTransform(D2D1::Matrix3x2F::Scale(scale, scale) *
                             D2D1::Matrix3x2F::Translation(x, middle - 11 * scale) * previous);
        brush->SetColor(D2D1::ColorF(color, 0.10f * alpha));
        target->FillGeometry(pad_outline.Get(), brush.Get());
        brush->SetColor(D2D1::ColorF(color, alpha));
        target->DrawGeometry(pad_outline.Get(), brush.Get(), 1.7f);
        // As on an Xbox Series pad: the left stick high and the face buttons' diamond across
        // from it, the d-pad and the right stick low and inward, the Xbox button between the
        // bumpers with View and Menu under it.
        target->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(8.4f, 7), 2.4f, 2.4f), brush.Get(), 1.4f);
        target->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(20, 11.8f), 2.1f, 2.1f), brush.Get(), 1.4f);
        target->DrawLine(D2D1::Point2F(10.3f, 11.8f), D2D1::Point2F(13.7f, 11.8f), brush.Get(), 1.4f);
        target->DrawLine(D2D1::Point2F(12, 10.1f), D2D1::Point2F(12, 13.5f), brush.Get(), 1.4f);
        constexpr D2D1_POINT_2F face[] = {{23.6f, 4.8f}, {23.6f, 9.2f}, {21.4f, 7}, {25.8f, 7}};
        for (const auto button : face) target->FillEllipse(D2D1::Ellipse(button, 1.05f, 1.05f), brush.Get());
        target->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(16, 4.4f), 1.7f, 1.7f), brush.Get(), 1.2f);
        target->FillEllipse(D2D1::Ellipse(D2D1::Point2F(16, 4.4f), 0.8f, 0.8f), brush.Get());
        for (const float side : {13.8f, 18.2f})
            target->FillEllipse(D2D1::Ellipse(D2D1::Point2F(side, 8), 0.6f, 0.6f), brush.Get());
        target->SetTransform(previous);
    }
    /// The battery: four bars inside a rounded case, amber when low, a bolt while charging.
    static constexpr float BatteryWidth = 24;
    void DrawBattery(const ControllerBattery& battery, float x, float middle) {
        const float height = 12, top = middle - height / 2, body = BatteryWidth - 3;
        const bool low = battery.level < 0.2f && !battery.charging;
        const unsigned color = low ? Palette::Warning : Palette::Text;
        Outline(x + 0.5f, top + 0.5f, body - 1, height - 1, 3, color, 0.75f, 1.2f);
        Round(x + body, middle - 2.5f, 2, 5, 1, color, 0.75f);
        // Bars from the level, at least one while there is charge left.
        const int bars = battery.level <= 0 ? 0 : std::clamp(static_cast<int>(std::ceil(battery.level * 4 - 0.01f)), 1, 4);
        const float inner = body - 6, gap = 1.5f, bar = (inner - 3 * gap) / 4;
        for (int i = 0; i < bars; ++i)
            Round(x + 3 + i * (bar + gap), top + 3, bar, height - 6, 0.8f, color);
        if (battery.charging) {
            // A bolt over the case, cut out of it with the canvas colour.
            const float cx = x + body / 2, cy = middle;
            ComPtr<ID2D1Factory> factory;
            target->GetFactory(&factory);
            ComPtr<ID2D1PathGeometry> bolt;
            ComPtr<ID2D1GeometrySink> sink;
            if (SUCCEEDED(factory->CreatePathGeometry(&bolt)) && SUCCEEDED(bolt->Open(&sink))) {
                sink->BeginFigure(D2D1::Point2F(cx + 1.5f, cy - 7), D2D1_FIGURE_BEGIN_FILLED);
                const D2D1_POINT_2F points[] = {{cx - 3.5f, cy + 1}, {cx - 0.2f, cy + 1}, {cx - 1.5f, cy + 7},
                                                {cx + 3.5f, cy - 1}, {cx + 0.2f, cy - 1}};
                sink->AddLines(points, 5);
                sink->EndFigure(D2D1_FIGURE_END_CLOSED);
                if (SUCCEEDED(sink->Close())) {
                    brush->SetColor(D2D1::ColorF(Palette::Canvas));
                    target->DrawGeometry(bolt.Get(), brush.Get(), 2.4f);
                    brush->SetColor(D2D1::ColorF(Palette::Text));
                    target->FillGeometry(bolt.Get(), brush.Get());
                }
            }
        }
    }
    static std::wstring TitlesCount(std::size_t count) {
        return I18n::Format(count == 1 ? T::TitlesCountOne : T::TitlesCountOther, {std::to_wstring(count)});
    }
    /// A tile: an entry, in the rail or in the collection.
    struct TileKey {
        std::size_t index{static_cast<std::size_t>(-1)};
        bool rail{};
        bool operator==(const TileKey&) const = default;
    };
    /// The focus moving to a tile: the one it leaves eases out while the new one eases in.
    void FocusTile(std::size_t index, bool rail, Tween::Clock::time_point now) {
        const TileKey key{index, rail};
        if (!rows_shown) {
            focused_tile = key;
            left_tile = {};
            focus_in.Snap(1);
            focus_out.Snap(0);
        } else if (key != focused_tile) {
            left_tile = focused_tile;
            focused_tile = key;
            focus_out.Snap(focus_in.Value(now));
            focus_out.Set(0, now);
            focus_in.Snap(0);
            focus_in.Set(1, now);
        }
    }
    float TileAmount(TileKey tile, Tween::Clock::time_point now) const {
        return tile == focused_tile ? focus_in.Value(now) : tile == left_tile ? focus_out.Value(now) : 0.0f;
    }
    /// The focused game, large: who makes it, its title, what is known about it, and its actions.
    void DrawHero(const LibraryView& view, const LibraryEntry& game, Tween::Clock::time_point now) {
        using namespace LibraryLayout;
        if (game.launch_path != hero_path) {
            hero_path = game.launch_path;
            hero.Snap(0);
            hero.Set(1, now);
        }
        const float shown = hero.Value(now);
        const float lift = (1 - shown) * 10;
        constexpr float width = 860;
        const auto display_title = LibraryDisplayTitle(game);
        const unsigned lines = MeasureType(display_title, TypeRole::Hero) > width ? 2 : 1;
        const float title = 336 - 64.0f * lines + lift;
        // The hero is a game launcher, not a file inspector. Show just its own platform,
        // title and actions; storage, format, version and history belong in game details.
        Type(LibraryPlatformLabel(game), TypeRole::Caps, Margin, title - 27, width,
             Palette::TextSecondary, shown);
        Type(display_title, TypeRole::Hero, Margin, title, width, Palette::Text, shown, TextAlign::Leading, lines);
        const auto play = PromptKey(Navigation::Play);
        const auto menu = PromptKey(Navigation::Options);
        const float play_width = PillButton(Tr(T::Play), play.letters, play.color, Margin, PillTop, true, PillHeight);
        AddHit(Margin, PillTop, play_width, PillHeight, LibraryHit::Play);
        const float options_x = Margin + play_width + 14;
        const float options_width = PillButton(Tr(T::Options), menu.letters, menu.color, options_x, PillTop,
                                               false, PillHeight);
        AddHit(options_x, PillTop, options_width, PillHeight, LibraryHit::Options);
        if (!view.notice.empty() || (game.platform == GamePlatform::Switch && !view.configuration.status.keys_ready &&
                                     game.relative_path.extension() != L".nro" && game.relative_path.extension() != L".NRO")) {
            const float notice_x = options_x + options_width + 24;
            const std::wstring_view notice = !view.notice.empty() ? std::wstring_view{view.notice} : Tr(T::ImportKeysFirst);
            Type(notice, TypeRole::Body, notice_x, PillTop + 11, 1280 - Margin - notice_x, Palette::Warning);
        }
    }
    /// The rows of covers: the focused one where the hero ends, the rows above fading under it.
    void DrawRows(const LibraryView& view, Tween::Clock::time_point now) {
        using namespace LibraryLayout;
        const auto& entries = view.scan.entries;
        const std::size_t count = entries.size();
        const std::size_t rail = RailCount(entries);
        const Focus focus{view.selected, view.rail && view.selected < rail};
        const float settled = RowContentTop(RowOf(focus, rail), rail);
        if (rows_shown) scroll.Set(settled, now);
        else scroll.Snap(settled);
        FocusTile(focus.selected, focus.rail, now);
        rows_shown = true;
        const float offset = scroll.Value(now);
        const std::size_t rows = (rail ? 1 : 0) + (count + Columns - 1) / Columns;
        struct Lifted {
            const LibraryEntry* entry;
            float x, y, amount, alpha;
        };
        std::array<Lifted, 2> lifted{}; // The cover leaving focus, then the focused one.
        for (std::size_t row = 0; row < rows; ++row) {
            const float top = RowTop + RowContentTop(row, rail) - offset;
            if (top > 720 || top < RowTop - 2 * RowHeight) continue;
            const float alpha = RowAlpha(top);
            if (alpha <= 0) continue;
            const bool in_rail = rail && row == 0;
            const std::size_t first = in_rail ? 0 : (row - (rail ? 1 : 0)) * Columns;
            const std::size_t end = in_rail ? rail : std::min(count, first + Columns);
            if (in_rail || first == 0) {
                Type(Tr(in_rail ? T::RecentAndPinned : T::FullCollection), TypeRole::HeadlineSmall, Margin,
                     top - HeadingHeight, 700, Palette::Text, alpha);
                const auto kicker = in_rail ? Upper(TitlesCount(rail))
                                  : focus.rail ? TitlesCount(count)
                                               : std::to_wstring(focus.selected + 1) + L" / " + std::to_wstring(count);
                Type(kicker, in_rail ? TypeRole::Caps : TypeRole::Label, 1280 - Margin - 240,
                     top - HeadingHeight + 8, 240, Palette::TextSecondary, alpha, TextAlign::Trailing);
            }
            for (std::size_t i = first; i < end; ++i) {
                const float x = TileLeft(i - first);
                const TileKey tile{i, in_rail};
                const float amount = TileAmount(tile, now);
                if (amount > 0.001f) lifted[tile == focused_tile ? 1 : 0] = {&entries[i], x, top, amount, alpha};
                else DrawTile(view, entries[i], x, top, 0, alpha);
                // Rows fading under the hero do not take presses.
                if (alpha > 0.5f) AddHit(x, top, Tile, Tile + 44, in_rail ? LibraryHit::RailTile : LibraryHit::Tile, i);
            }
        }
        for (const auto& tile : lifted)
            if (tile.entry) DrawTile(view, *tile.entry, tile.x, tile.y, tile.amount, tile.alpha);
        // The last row's covers end under the prompts: say there is more down there.
        if (rows && RowTop + RowContentTop(rows - 1, rail) - offset + Tile > FooterTop)
            MoreBelow(1280 - Margin / 2, FooterTop - 20, 0.8f);
    }
    /// Rows settle at RowTop; above it they fade out before reaching the hero's actions.
    static float RowAlpha(float top) {
        return std::clamp((top - 330) / 144, 0.0f, 1.0f);
    }
    /// A cover, its title and its meta line; `amount` (0..1) of the way into focus: larger,
    /// lifted, ringed and with a brighter title.
    void DrawTile(const LibraryView& view, const LibraryEntry& entry, float x, float y, float amount, float alpha) {
        using LibraryLayout::Tile;
        const float size = Tile * (1 + 0.06f * amount);
        const float left = x + (Tile - size) / 2;
        const float top = y + (Tile - size) / 2 - 8 * amount;
        const auto extent=CoverExtentFor(entry,size);
        const float cover_left=left+(size-extent.width)/2;
        const float cover_top=top+(size-extent.height)/2;
        FocusGlow(cover_left,cover_top,extent.width,extent.height,12,amount*alpha);
        Cover(entry,left,top,size,alpha);
        if (entry.pinned) {
            // A pin's head: a white dot in a graphite disc, at the top right.
            const float cx = cover_left + extent.width - 18, cy = cover_top + 18;
            Round(cx - 10, cy - 10, 20, 20, 10, Palette::Graphite, 0.9f * alpha);
            Round(cx - 4, cy - 4, 8, 8, 4, Palette::Text, alpha);
        }
        const float text = y + Tile + 10 + 6 * amount;
        const auto title = LibraryDisplayTitle(entry);
        const bool lit = amount > 0.5f, shelf = view.tab == LibraryLayout::LibraryTab::Library;
        // Home spells the focused title out in its hero; here it takes a second line when it needs one.
        const bool two = shelf && lit && MeasureType(title, TypeRole::LabelLarge) > Tile;
        Type(title, TypeRole::LabelLarge, x, text, Tile, lit ? Palette::Text : Palette::TextHint, alpha,
             TextAlign::Leading, two ? 2 : 1);
        if (shelf && !two)
            Type(LibraryPlatformLabel(entry), TypeRole::Label, x, text + 20, Tile, Palette::TextSecondary, alpha);
    }
    /// The Library tab: the heading and the filter on one line; the toolbar (search, platform,
    /// arrangement) and the count under them; the collection under those, in one grid or a
    /// section for each platform.
    void DrawShelf(const LibraryView& view, Tween::Clock::time_point now) {
        using namespace LibraryLayout;
        const auto& entries = view.scan.entries;
        static const ShelfGrid empty_grid;
        static const ShelfQuery no_query;
        const auto& grid = view.shelf_grid ? *view.shelf_grid : empty_grid;
        const auto& query = view.shelf_query ? *view.shelf_query : no_query;
        const auto& shelf = grid.items;
        const std::size_t count = grid.Count();
        const bool on_filter = view.filter_focus && view.shelf_bar == ShelfBar::Filter && !view.platform_picker;
        const bool on_toolbar = view.filter_focus && view.shelf_bar == ShelfBar::Toolbar;

        const std::vector<std::wstring_view> filters{Tr(T::FilterAll),    Tr(T::FilterPlayed), Tr(T::FilterAlphabetical),
                                                     Tr(T::FilterPinned), Tr(T::FilterRecent), Tr(T::FilterPulse)};
        const float filter_x = 1280 - Margin - SegmentedWidth(filters);
        // The heading names what the grid shows: a search, a platform or the whole collection.
        const std::wstring heading = !query.search.empty() ? I18n::Format(T::ShelfSearchHeading, {query.search})
                                     : !query.platform.empty() ? query.platform
                                                               : std::wstring{Tr(T::FullCollection)};
        Type(heading, TypeRole::HeadlineLarge, Margin, ShelfHeadingTop - 6, filter_x - Margin - 24, Palette::Text);
        const auto active = static_cast<std::size_t>(view.filter);
        if (rows_shown) filter_slide.Set(static_cast<float>(active), now);
        else filter_slide.Snap(static_cast<float>(active));
        Segmented(filters, filter_x, FilterTop, FilterHeight, filter_slide.Value(now), active, on_filter,
                  LibraryHit::Filter);
        const float platform_x = DrawShelfToolbar(view, query, on_toolbar);
        Type(TitlesCount(shelf.size()), TypeRole::Body, 1280 - Margin - 240, ToolbarTop + 7, 240, Palette::TextSecondary,
             1, TextAlign::Trailing);

        const std::size_t focus = std::min(view.shelf_focus, count ? count - 1 : 0);
        const float settled = grid.Scroll(focus);
        if (rows_shown) scroll.Set(settled, now);
        else scroll.Snap(settled);
        // On a bar no cover is lifted.
        FocusTile(view.filter_focus ? static_cast<std::size_t>(-1) : focus, false, now);
        rows_shown = true;
        if (count == 0) {
            const auto message = !query.search.empty() ? I18n::Format(T::ShelfSearchEmpty, {query.search})
                                 : view.filter == Filter::Pinned
                                     ? I18n::Format(T::FilterPinnedEmpty, {std::wstring{PromptKey(Navigation::Pin).letters}})
                                 : !query.platform.empty() ? std::wstring{Tr(T::ShelfPlatformEmpty)}
                                                           : std::wstring{Tr(T::FilterEmpty)};
            Type(message, TypeRole::BodyLarge, Margin, ShelfTop + 20, 900, Palette::TextSecondary, 1,
                 TextAlign::Leading, 2);
            if (view.platform_picker) DrawPlatformPicker(view, query, platform_x);
            return;
        }
        const float offset = scroll.Value(now);
        // Rows and titles fade out under the toolbar and into the prompts.
        const auto fade = [&](float top) {
            return std::clamp((top - (ShelfTop - 150)) / 150, 0.0f, 1.0f) *
                   std::clamp((FooterTop - 8 - top) / 130, 0.0f, 1.0f);
        };
        struct Lifted {
            const LibraryEntry* entry;
            float x, y, amount, alpha;
        };
        std::array<Lifted, 2> lifted{}; // The cover leaving focus, then the focused one.
        for (const auto& row : grid.rows) {
            const float top = ShelfTop + row.top - offset;
            if (top < ShelfTop - ShelfRowHeight - SectionHeadingHeight || top > FooterTop) continue;
            if (!row.heading.empty()) {
                // A platform's title, its count beside it, and a hairline to the edge.
                const float title_top = top - SectionHeadingHeight + 4;
                const float alpha = fade(title_top + 40);
                if (alpha > 0) {
                    const float width = MeasureType(row.heading, TypeRole::HeadlineSmall);
                    Type(row.heading, TypeRole::HeadlineSmall, Margin, title_top, 600, Palette::Text, alpha);
                    const auto n = std::to_wstring(row.section_count);
                    Type(n, TypeRole::Body, Margin + width + 12, title_top + 4, 80, Palette::TextSecondary, alpha);
                    const float line_x = Margin + width + 20 + MeasureType(n, TypeRole::Body);
                    Round(line_x, title_top + 15, 1280 - Margin - line_x, 1, 0.5f, 0xffffff, 0.08f * alpha);
                }
            }
            const float alpha = fade(top);
            if (alpha <= 0) continue;
            for (std::size_t column = 0; column < row.count; ++column) {
                const std::size_t i = row.first + column;
                const float x = TileLeft(column);
                const TileKey tile{i, false};
                const float amount = TileAmount(tile, now);
                if (i == shelf.size()) DrawImportTile(x, top, amount, alpha);
                else if (amount > 0.001f) lifted[tile == focused_tile ? 1 : 0] = {&entries[shelf[i]], x, top, amount, alpha};
                else DrawTile(view, entries[shelf[i]], x, top, 0, alpha);
                if (alpha > 0.5f)
                    AddHit(x, top, Tile, Tile + 44, i == shelf.size() ? LibraryHit::Import : LibraryHit::ShelfTile, i);
            }
        }
        for (const auto& tile : lifted)
            if (tile.entry) DrawTile(view, *tile.entry, tile.x, tile.y, tile.amount, tile.alpha);
        // The last row's covers end under the prompts: say there is more down there.
        if (ShelfTop + grid.Height() - offset > FooterTop) MoreBelow(1280 - Margin / 2, FooterTop - 20, 0.8f);
        if (view.platform_picker) DrawPlatformPicker(view, query, platform_x);
    }
    /// A capsule of the toolbar: graphite, ringed when focused; returns its width.
    float ToolCapsule(float x, float width, bool focused, std::size_t tool) {
        using namespace LibraryLayout;
        const float y = ToolbarTop, h = ToolbarHeight;
        if (focused) FocusGlow(x, y, width, h, h / 2, 0.55f);
        Round(x, y, width, h, h / 2, Palette::Graphite, 0.78f);
        Outline(x + 0.5f, y + 0.5f, width - 1, h - 1, h / 2 - 0.5f, 0xffffff, focused ? 0.85f : 0.12f,
                focused ? 1.5f : 1.0f);
        AddHit(x, y, width, h, LibraryHit::ShelfTool, tool);
        return width;
    }
    /// The toolbar under the heading: search, platform and arrangement. Returns where the
    /// platform capsule starts, for its list.
    float DrawShelfToolbar(const LibraryView& view, const LibraryLayout::ShelfQuery& query, bool focused) {
        using namespace LibraryLayout;
        const auto tool_focused = [&](ShelfTool tool) {
            return focused && view.shelf_tool == static_cast<std::size_t>(tool);
        };
        const float y = ToolbarTop, h = ToolbarHeight;
        float x = Margin;
        // Search: a magnifier and the search, or what to do when there is none.
        {
            constexpr float width = 300;
            ToolCapsule(x, width, tool_focused(ShelfTool::Search), static_cast<std::size_t>(ShelfTool::Search));
            Icon(UiIcon::Search, x + 14, y + 9, query.search.empty() ? Palette::TextSecondary : Palette::Text, 18);
            Type(query.search.empty() ? Tr(T::ShelfSearch) : std::wstring_view{query.search}, TypeRole::LabelLarge,
                 x + 42, y + (h - 20) / 2, width - 58, query.search.empty() ? Palette::TextSecondary : Palette::Text);
            x += width + 12;
        }
        // Platform: the one shown (every one by default) and a "v" for its list.
        const float platform_x = x;
        {
            const std::wstring_view label = query.platform.empty() ? Tr(T::ShelfPlatformAll) : std::wstring_view{query.platform};
            const float width = std::max(200.0f, MeasureType(label, TypeRole::LabelLarge) + 64);
            ToolCapsule(x, width, tool_focused(ShelfTool::Platform) || view.platform_picker,
                        static_cast<std::size_t>(ShelfTool::Platform));
            Icon(UiIcon::Controller, x + 14, y + 9, query.platform.empty() ? Palette::TextSecondary : Palette::Text, 18);
            Type(label, TypeRole::LabelLarge, x + 42, y + (h - 20) / 2, width - 70,
                 query.platform.empty() ? Palette::TextSecondary : Palette::Text);
            MoreBelow(x + width - 18, y + h / 2, view.platform_picker ? 1.0f : 0.7f);
            x += width + 12;
        }
        // Arrangement: the collection or by platform, a capsule for each, the chosen one white.
        {
            const bool by_platform = query.arrangement == Arrangement::ByPlatform;
            const std::array<std::wstring_view, 2> labels{Tr(T::ShelfArrangeCollection), Tr(T::ShelfArrangePlatform)};
            std::array<float, 2> widths{};
            for (std::size_t i = 0; i < 2; ++i) widths[i] = MeasureType(labels[i], TypeRole::LabelLarge) + 2 * SegmentPad;
            const float width = 2 * SegmentInset + widths[0] + widths[1] + 30;
            ToolCapsule(x, width, tool_focused(ShelfTool::Arrangement), static_cast<std::size_t>(ShelfTool::Arrangement));
            Icon(by_platform ? UiIcon::Sections : UiIcon::Library, x + 10, y + 9, Palette::TextSecondary, 18);
            float cursor = x + 30 + SegmentInset;
            for (std::size_t i = 0; i < 2; ++i) {
                const bool chosen = (i == 1) == by_platform;
                if (chosen)
                    Round(cursor, y + SegmentInset, widths[i], h - 2 * SegmentInset, (h - 2 * SegmentInset) / 2,
                          Palette::Accent);
                Type(labels[i], TypeRole::LabelLarge, cursor, y + (h - 20) / 2, widths[i],
                     chosen ? Palette::OnAccent : Palette::TextSecondary, 1, TextAlign::Center);
                cursor += widths[i];
            }
        }
        return platform_x;
    }
    /// The platform list under its capsule: every platform, then each one the library holds,
    /// with its count; the one shown is marked.
    void DrawPlatformPicker(const LibraryView& view, const LibraryLayout::ShelfQuery& query, float x) {
        using namespace LibraryLayout;
        static const std::vector<PlatformCount> none;
        const auto& platforms = view.platforms ? *view.platforms : none;
        constexpr float RowH = 40, Width = 320, Pad = 8;
        const std::size_t rows = platforms.size() + 1;
        // At most as many rows as fit above the prompts; the list scrolls with its focus.
        const std::size_t visible = std::min<std::size_t>(rows, 10);
        const std::size_t first = view.platform_row >= visible ? view.platform_row + 1 - visible : 0;
        const float top = ToolbarTop + ToolbarHeight + 8;
        const float height = static_cast<float>(visible) * RowH + 2 * Pad;
        Round(x - 4, top + 6, Width + 8, height, 18, 0x000000, 0.35f); // A soft shadow.
        Card(x, top, Width, height, 16);
        std::size_t total = 0;
        for (const auto& platform : platforms) total += platform.count;
        for (std::size_t r = first; r < first + visible; ++r) {
            const float y = top + Pad + static_cast<float>(r - first) * RowH;
            const bool focused = r == view.platform_row;
            const std::wstring_view label = r == 0 ? Tr(T::ShelfPlatformAll) : platforms[r - 1].label;
            const std::size_t n = r == 0 ? total : platforms[r - 1].count;
            const bool shown = r == 0 ? query.platform.empty() : query.platform == platforms[r - 1].label;
            if (focused) Round(x + Pad, y, Width - 2 * Pad, RowH, 12, Palette::RowActive);
            if (shown) Round(x + Pad + 12, y + RowH / 2 - 3, 6, 6, 3, Palette::Accent);
            Type(label, TypeRole::LabelLarge, x + Pad + 28, y + (RowH - 20) / 2, Width - 110,
                 focused || shown ? Palette::Text : Palette::TextSecondary);
            Type(std::to_wstring(n), TypeRole::Label, x + Width - Pad - 70, y + (RowH - 17) / 2, 56,
                 Palette::TextSecondary, 1, TextAlign::Trailing);
            AddHit(x + Pad, y, Width - 2 * Pad, RowH, LibraryHit::PlatformChoice, r);
        }
        if (first + visible < rows) MoreBelow(x + Width / 2, top + height - 6, 0.8f);
    }
    /// The collection's last tile: opens Arara Portal to add games.
    void DrawImportTile(float x, float y, float amount, float alpha) {
        using LibraryLayout::Tile;
        const float size = Tile * (1 + 0.06f * amount);
        const float left = x + (Tile - size) / 2;
        const float top = y + (Tile - size) / 2 - 8 * amount;
        FocusGlow(left, top, size, size, 12, amount * alpha);
        Round(left, top, size, size, 12, Palette::Graphite, 0.55f * alpha);
        Outline(left + 0.5f, top + 0.5f, size - 1, size - 1, 11.5f, 0xffffff, 0.16f * alpha);
        const float cx = left + size / 2, cy = top + size / 2 - 8;
        Round(cx - 14, cy - 1.5f, 28, 3, 1.5f, Palette::Text, alpha);
        Round(cx - 1.5f, cy - 14, 3, 28, 1.5f, Palette::Text, alpha);
        const float text = y + Tile + 10 + 6 * amount;
        Type(Tr(T::ImportTitle), TypeRole::LabelLarge, x, text, Tile,
             amount > 0.5f ? Palette::Text : Palette::TextSecondary, alpha);
        Type(Tr(T::ImportTitleHint), TypeRole::Label, x, text + 20, Tile, Palette::TextSecondary,
             alpha * (0.7f + 0.3f * amount));
    }
    /// What the tab's buttons do, along the bottom; the installed version at the right.
    void DrawFooter(const LibraryView& view) {
        using namespace LibraryLayout;
        const float y = FooterTop + 12;
        float x = Margin;
        const auto& entries = view.scan.entries;
        const bool game = !view.loading && view.selected < entries.size();
        // Only what a press does here: moving with the d-pad and the tabs' bumpers (shown on
        // the header) go without saying.
        if (view.tab == LibraryTab::Online) {
            DrawOnlineFooter(view, x, y);
            return;
        }
        if (view.tab == LibraryTab::Settings) {
            const auto& configuration = view.configuration;
            const bool change = view.system.open || view.graphics.open || view.controller_panel;
            x += ControlPrompt(Navigation::Play, Tr(change ? T::Change : T::Open), x, y);
            if (view.graphics.open) x += ControlPrompt(Navigation::Refresh, Tr(T::GraphicsReset), x, y);
            ControlPrompt(Navigation::Back, Tr(configuration.busy ? T::Cancel : T::Back), x, y);
            // Notices take the corner; the build stays visible when there is no notice.
            std::wstring notice;
            unsigned color = Palette::TextHint;
            if (configuration.busy) {
                notice = I18n::Format(T::Importing, {std::to_wstring(configuration.completed),
                                                     std::to_wstring(configuration.total)});
            } else if ((view.system.open || view.graphics.open) && !view.system.notice.empty()) {
                notice = view.system.notice;
            } else if (view.controller_panel && !view.panel.notice.empty()) {
                notice = view.panel.notice;
            } else if (!configuration.notice.empty()) {
                notice = configuration.notice;
                color = Palette::Warning;
            }
            Type(notice.empty() ? version_text : notice, TypeRole::Label, 1280 - Margin - 600, y + 8, 600,
                 notice.empty() ? Palette::TextSecondary : color, 1, TextAlign::Trailing);
            return;
        } else {
            const bool shelf = view.tab == LibraryTab::Library;
            const bool import = shelf && view.shelf && view.shelf_focus >= view.shelf->size();
            const bool narrowed = shelf && view.shelf_query && view.shelf_query->Narrowed();
            if (shelf && (view.platform_picker || (view.filter_focus && view.shelf_bar == LibraryLayout::ShelfBar::Toolbar))) {
                // The toolbar: A opens the search, the platform list or switches the arrangement.
                x += ControlPrompt(Navigation::Play, Tr(view.platform_picker ? T::ShelfChoose : T::Open), x, y);
                ControlPrompt(Navigation::Back, Tr(view.platform_picker ? T::Cancel : narrowed ? T::ShelfClear : T::Back), x, y);
                Type(version_text, TypeRole::Label, 1280 - Margin - 160, y + 8, 160, Palette::TextSecondary, 0.7f,
                     TextAlign::Trailing);
                return;
            }
            if (!(shelf && view.filter_focus)) {
                // On Home the hero's pills already show Play and Options with their buttons.
                if (import) {
                    x += ControlPrompt(Navigation::Play, Tr(T::AddFromPortal), x, y);
                    x += ControlPrompt(Navigation::Options, Tr(T::AddFromDrive), x, y);
                }
                else if (game && shelf) x += ControlPrompt(Navigation::Play, Tr(T::Play), x, y);
                if (game && !import) {
                    if (shelf) x += ControlPrompt(Navigation::Options, Tr(T::Options), x, y);
                    x += ControlPrompt(Navigation::Pin, Tr(entries[view.selected].pinned ? T::Unpin : T::Pin), x, y);
                }
            }
            x += ControlPrompt(Navigation::Rescan, Tr(T::Refresh), x, y);
            ControlPrompt(Navigation::Back, Tr(narrowed ? T::ShelfClear : shelf ? T::Back : T::Exit), x, y);
        }
        Type(version_text, TypeRole::Label, 1280 - Margin - 160, y + 8, 160, Palette::TextSecondary, 0.7f,
             TextAlign::Trailing);
    }
    void DrawControllerPanel(const LibraryView& view) {
        const auto& options = view.options;
        const auto& panel = view.panel;
        brush->SetColor(D2D1::ColorF(0, 0, 0, 0.72f));
        target->FillRectangle(D2D1::RectF(0, 0, 1280, 720), brush.Get());
        Round(620, 133, 586, 487, 24, Palette::Surface);
        Text(Tr(T::ControllerTitle), 658, 168, 34, Palette::Text, 490, 55, true);
        Text(Tr(T::ControllerSubtitle), 658, 227, 21, Palette::TextSecondary, 490);
        const auto active = SelectController(panel.devices, options.controller_id);
        const bool nintendo = active && panel.devices[*active].nintendo;
        const bool mapped = active && panel.devices[*active].bindings;
        for (unsigned row = 0; row < 4; ++row) {
            const float y = ControllerRowTop + row * ControllerRowHeight;
            Round(648, y, 530, 56, 14, row == view.controller_row ? Palette::RowActive : Palette::Row);
            const bool device = row == 0;
            const bool type = row == 1;
            const bool face = row == 2;
            Text(Tr(device ? T::ControllerDevice : type ? T::ControllerSeenAs :
                    face ? T::FaceButtons : T::DeadZone),
                 669, y + 2, 19, Palette::Text, 400, 28, true);
            if (device || type)
                Text(device ? L"v" : L"<  >", 1080, y + 2, 19, Palette::Text, 80, 28, true, false, false, true);
            std::wstring value;
            if (device) {
                const auto label = ControllerLabel(panel.devices, options.controller_id);
                value = options.controller_id.empty() ? I18n::Format(T::AutomaticValue, {label}) : label;
            } else if (type) {
                value = Tr(ControllerStyleText(options.style));
            } else if (face) {
                value = Tr(mapped ? T::FaceButtonsMapped : nintendo ? T::NintendoFaceButtons :
                           options.swap_face_buttons ? T::ByPosition : T::ByLetter);
            } else {
                value = std::to_wstring(static_cast<int>(options.deadzone * 100)) + L"%";
            }
            Text(value, 669, y + 28, 18, Palette::Accent, 460, 26);
        }
        Round(648, 510, 260, 34, 10, view.controller_row == 4 ? Palette::RowActive : Palette::Row);
        Text(std::wstring{Tr(T::SetUpKeyboard)} + L"   >", 662, 512, 17, Palette::Accent, 240, 30, true);
        Round(918, 510, 260, 34, 10, view.controller_row == 5 ? Palette::RowActive : Palette::Row);
        Text(std::wstring{Tr(T::SetUpPadMap)} + L"   >", 932, 512, 17, Palette::Accent, 240, 30, true);
        ControlPrompt(Navigation::Play, Tr(T::Change), 658, 551);
        ControlPrompt(Navigation::Back, Tr(T::Back), 1018, 551);
        if (!panel.notice.empty()) Text(panel.notice, 658, 594, 16, Palette::Accent, 515, 25);
        if (panel.expanded) DrawControllerChoices(view, false);
    }
    /// The controllers to choose from; `dim` darkens what is under it.
    void DrawControllerChoices(const LibraryView& view, bool dim) {
        const auto& panel = view.panel;
        if (dim) Round(0, 0, 1280, 720, 0, Palette::Canvas, 0.6f);
        {
            const size_t first = ControllerChoiceFirst(panel);
            const size_t count = panel.devices.size() + 2;
            const size_t end = std::min(count, first + ControllerVisibleChoices);
            Round(648, ControllerChoiceTop - 4, 530,
                  (end - first) * ControllerChoiceHeight + 8, 12, Palette::RowActive);
            for (size_t i = first; i < end; ++i) {
                const float y = ControllerChoiceTop + (i - first) * ControllerChoiceHeight;
                Round(652, y, 522, 40, 8, i == panel.choice ? Palette::RowActive : Palette::Row);
                const bool session = i >= 2 && panel.devices[i - 2].id.starts_with(L"session:");
                const bool supported = i < 2 || (bool(panel.devices[i - 2]) && !session);
                std::wstring label;
                if (i == 0) label = Tr(T::AutoFirstController);
                else if (i == 1) label = Tr(T::Keyboard);
                else label = panel.devices[i - 2].name + L" · " +
                    std::wstring{Tr(supported ? (panel.devices[i - 2].wireless ? T::Wireless : T::Usb) :
                                    session ? T::AutomaticOnly : T::NoCompatibleMapping)};
                Text(label, 665, y + 6, 18, supported ? Palette::Text : Palette::TextSecondary, 480, 30);
            }
            ScrollIndicator(1187, ControllerChoiceTop, ControllerVisibleChoices * ControllerChoiceHeight,
                            first, ControllerVisibleChoices, count);
        }
    }
    /// Built once: the editor draws it big, the picker's cards small.
    void BuildControllerShapes() {
        if (controller_outline) return;
        // One outline: the right half in curves from the top center, then the same way back mirrored.
        static constexpr std::array<D2D1_POINT_2F, 28> Half{{
            {0, 6}, {30, 6}, {55, 3}, {85, 3}, {115, 3}, {140, 10}, {155, 26}, {170, 42}, {176, 70}, {180, 100},
            {184, 135}, {192, 180}, {192, 222}, {192, 250}, {180, 272}, {160, 272}, {143, 272}, {132, 258},
            {122, 240}, {110, 218}, {98, 192}, {80, 180}, {68, 172}, {50, 170}, {35, 170}, {20, 170}, {10, 170},
            {0, 170}}};
        // The right side's: what the body doesn't cover shows above the shoulder.
        static constexpr std::array<D2D1_POINT_2F, 7> Bumper{{
            {50, 20}, {65, -6}, {100, -13}, {125, -10}, {145, -8}, {158, 8}, {158, 32}}};
        static constexpr std::array<D2D1_POINT_2F, 7> Trigger{{
            {62, 10}, {66, -12}, {85, -23}, {100, -23}, {115, -23}, {128, -14}, {132, 10}}};
        const auto at = [](D2D1_POINT_2F point, float side) {
            return D2D1::Point2F(360 + side * point.x, 272 + point.y);
        };
        ComPtr<ID2D1Factory> factory; target->GetFactory(&factory);
        const auto shoulder = [&](const auto& curve, float side, ComPtr<ID2D1PathGeometry>& geometry) {
            winrt::check_hresult(factory->CreatePathGeometry(&geometry));
            ComPtr<ID2D1GeometrySink> sink;
            winrt::check_hresult(geometry->Open(&sink));
            sink->BeginFigure(at(curve[0], side), D2D1_FIGURE_BEGIN_FILLED);
            for (size_t i = 1; i < curve.size(); i += 3)
                sink->AddBezier(D2D1::BezierSegment(at(curve[i], side), at(curve[i + 1], side), at(curve[i + 2], side)));
            sink->EndFigure(D2D1_FIGURE_END_CLOSED);
            winrt::check_hresult(sink->Close());
        };
        shoulder(Bumper, -1, controller_shoulders[0]); shoulder(Bumper, 1, controller_shoulders[1]);
        shoulder(Trigger, -1, controller_shoulders[2]); shoulder(Trigger, 1, controller_shoulders[3]);
        winrt::check_hresult(factory->CreatePathGeometry(&controller_outline));
        ComPtr<ID2D1GeometrySink> sink;
        winrt::check_hresult(controller_outline->Open(&sink));
        sink->BeginFigure(at(Half[0], 1), D2D1_FIGURE_BEGIN_FILLED);
        for (size_t i = 1; i < Half.size(); i += 3)
            sink->AddBezier(D2D1::BezierSegment(at(Half[i], 1), at(Half[i + 1], 1), at(Half[i + 2], 1)));
        for (size_t i = Half.size() - 1; i >= 3; i -= 3)
            sink->AddBezier(D2D1::BezierSegment(at(Half[i - 1], -1), at(Half[i - 2], -1), at(Half[i - 3], -1)));
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        winrt::check_hresult(sink->Close());
    }
    void DrawBindingClose() {
        const auto& close = BindingCloseButton;
        Round(close.x, close.y, close.w, close.h, 10, Palette::Graphite);
        brush->SetColor(D2D1::ColorF(Palette::TextHint));
        const float x = close.x + close.w / 2, y = close.y + close.h / 2;
        target->DrawLine(D2D1::Point2F(x - 7, y - 7), D2D1::Point2F(x + 7, y + 7), brush.Get(), 2);
        target->DrawLine(D2D1::Point2F(x + 7, y - 7), D2D1::Point2F(x - 7, y + 7), brush.Get(), 2);
    }
    /// The filled number that says which controller a screen is about.
    void DrawPadNumber(size_t number, float x, float y, float size, bool active) {
        Round(x, y, size, size, size / 2, active ? Palette::Accent : Palette::Graphite);
        Text(std::to_wstring(number), x, y, size * 0.5f, active ? Palette::OnAccent : Palette::Text, size, size, true, false, true);
    }
    /// A label in a pill, its right edge at `right`.
    void DrawCardChip(std::wstring_view label, float right, float y, unsigned fill, unsigned color) {
        const float width = MeasureText(label, 12, true) + 18;
        Round(right - width, y, width, 22, 11, fill);
        Text(label, right - width, y, 12, color, width, 22, true, false, true);
    }
    /// The same silhouette as the editor's, small; lit while its controller has an input held.
    void DrawCardSilhouette(float center_x, float center_y, float scale, bool lit) {
        BuildControllerShapes();
        D2D1_MATRIX_3X2_F base;
        target->GetTransform(&base);
        const auto place = D2D1::Matrix3x2F::Translation(-360, -396) * D2D1::Matrix3x2F::Scale(scale, scale) *
                           D2D1::Matrix3x2F::Translation(center_x, center_y);
        target->SetTransform(place * *D2D1::Matrix3x2F::ReinterpretBaseType(&base));
        const float edge = 1.5f / scale;
        const unsigned body = lit ? Palette::Accent : 0x2a2d32, part = lit ? Palette::OnAccent : 0x4d5157;
        brush->SetColor(D2D1::ColorF(lit ? Palette::TextHint : 0x3d4046));
        for (const auto& shape : controller_shoulders) target->FillGeometry(shape.Get(), brush.Get());
        brush->SetColor(D2D1::ColorF(body));
        target->FillGeometry(controller_outline.Get(), brush.Get());
        brush->SetColor(D2D1::ColorF(lit ? Palette::Accent : 0x4d5157));
        target->DrawGeometry(controller_outline.Get(), brush.Get(), edge);
        brush->SetColor(D2D1::ColorF(part));
        for (size_t i = 0; i < 6; ++i) {
            const auto tile = KeyboardDiagramTile(i);
            const float radius = i >= 4 ? tile.w / 2 - 6 : tile.w / 2 - 2;
            target->FillEllipse(D2D1::Ellipse(D2D1::Point2F(tile.x + tile.w / 2, tile.y + tile.h / 2), radius, radius), brush.Get());
        }
        target->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(291, 372, 311, 432), 4, 4), brush.Get());
        target->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(271, 392, 331, 412), 4, 4), brush.Get());
        target->SetTransform(base);
    }
    /// One card per controller; press something on any of them to see which card it is.
    void DrawPadPicker(const PadPicker& picker, std::wstring_view notice) {
        brush->SetColor(D2D1::ColorF(0, 0, 0, 0.86f));
        target->FillRectangle(D2D1::RectF(0, 0, 1280, 720), brush.Get());
        Round(80, 72, 1120, 616, 22, Palette::Surface);
        Text(Tr(T::PadPickerTitle), 120, 88, 28, Palette::Text, 960, 44, true);
        Text(Tr(T::PadPickerHint), 120, 132, 16, Palette::TextSecondary, 980, 28);
        DrawBindingClose();
        const size_t count = picker.cards.size();
        for (size_t i = 0; i < count; ++i) {
            const auto card = PadPickerCardFor(i, count);
            const auto& device = picker.cards[i];
            const bool focused = i == picker.selected, lit = picker.lit[i];
            Round(card.x, card.y, card.w, card.h, 16, focused ? Palette::RowActive : Palette::Row);
            if (focused) Outline(card.x + 1, card.y + 1, card.w - 2, card.h - 2, 15, Palette::Accent, 1, 2);
            const float badge = card.h > 250 ? 44.0f : 34.0f;
            DrawPadNumber(i + 1, card.x + 14, card.y + 14, badge, focused);
            if (device.id == picker.primary_id)
                DrawCardChip(Tr(T::PadPrimary), card.x + card.w - 14, card.y + 20, Palette::Graphite, Palette::TextHint);
            // Below the number's row, so the silhouette never covers it.
            const float top = card.y + 20 + badge, bottom = card.y + card.h - 72;
            const float scale = std::min((bottom - top) / 300.0f, (card.w - 80) / 390.0f);
            DrawCardSilhouette(card.x + card.w / 2, (top + bottom) / 2, scale, lit);
            Text(device.name, card.x + 16, card.y + card.h - 64, 16, Palette::Text, card.w - 32, 26, true);
            Text(Tr(device.wireless ? T::Wireless : T::Usb), card.x + 16, card.y + card.h - 34, 13, Palette::TextSecondary, card.w - 130, 22);
            DrawCardChip(Tr(device.custom_mapping ? T::PadCustomMapping : T::PadDefaultMapping),
                         card.x + card.w - 14, card.y + card.h - 34,
                         device.custom_mapping ? Palette::Accent : Palette::Graphite,
                         device.custom_mapping ? Palette::OnAccent : Palette::TextSecondary);
        }
        if (!notice.empty()) Text(notice, 120, 614, 14, Palette::Text, 1040, 24, true);
        Round(120, 644, 1040, 1, 0, Palette::Graphite);
        if (prompt_family == PromptFamily::Keyboard) {
            Text(Tr(T::KeyboardPickerHelp), 120, 654, 14, Palette::TextSecondary, 1040, 24);
            return;
        }
        ControlPrompt(Navigation::Play, Tr(T::PromptConfigure), 120, 650);
        const auto back = Tr(T::Back);
        ControlPrompt(Navigation::Back, back, 1160 - PromptWidth(Navigation::Back, back) + 28, 650);
    }
    /// The keyboard's and the controller's: `number` is the card it came from (0: none), `bound` names
    /// what drives an action and `missing` marks what leaving would stop at.
    void DrawBindingEditor(const BindingEditor& editor, size_t number, std::wstring_view title, std::wstring_view subtitle,
                           T press, T waiting, T back, const auto& bound, const auto& missing) {
        BuildControllerShapes();
        brush->SetColor(D2D1::ColorF(0, 0, 0, 0.86f));
        target->FillRectangle(D2D1::RectF(0, 0, 1280, 720), brush.Get());
        Round(80, 72, 1120, 616, 22, Palette::Surface);
        const float title_x = number ? 190.0f : 120.0f;
        if (number) DrawPadNumber(number, 120, 92, 56, true);
        Text(title, title_x, 86, 28, Palette::Text, 900, 44, true);
        Text(subtitle, title_x, 130, 16, Palette::TextSecondary, 900, 28);
        DrawBindingClose();
        Round(120, 196, 480, 360, 16, Palette::Row);
        const size_t action = editor.selected;
        const auto* pad_editor=number?static_cast<const PadMapEditor*>(&editor):nullptr;
        const bool guided=pad_editor&&pad_editor->guided;
        const auto diagram_action=guided&&!pad_editor->blink&&!pad_editor->release_gate?SIZE_MAX:action;
        if(pad_editor){
            const bool pt=I18n::CurrentUiLanguage().tag.starts_with(L"pt");
            const auto label=guided?std::to_wstring(std::min(pad_editor->guided_step+1,GuidedPadActions.size()))+L" / "+std::to_wstring(GuidedPadActions.size()):
                std::wstring{pt?L"Menu  ·  Mapear todos":Spanish()?L"Menu  ·  Asignar todos":L"Menu  ·  Map all inputs"};
            Round(GuidedPadButton.x,GuidedPadButton.y,GuidedPadButton.w,GuidedPadButton.h,8,Palette::RowActive);
            Text(label,GuidedPadButton.x,GuidedPadButton.y,15,Palette::Text,GuidedPadButton.w,GuidedPadButton.h,true,false,true);
        }
        constexpr unsigned BodyFill = 0x2a2d32, BodyEdge = 0x4d5157, PartFill = 0x3d4046;
        // Behind the body, so only their tops show: the triggers, then the bumpers over them.
        for (const size_t i : {size_t{8}, size_t{9}, size_t{6}, size_t{7}}) {
            const auto& shape = controller_shoulders[i - 6];
            brush->SetColor(D2D1::ColorF(diagram_action == i ? Palette::Accent : i < 8 ? PartFill : BodyFill));
            target->FillGeometry(shape.Get(), brush.Get());
            brush->SetColor(D2D1::ColorF(BodyEdge)); target->DrawGeometry(shape.Get(), brush.Get(), 1.2f);
        }
        brush->SetColor(D2D1::ColorF(BodyFill)); target->FillGeometry(controller_outline.Get(), brush.Get());
        brush->SetColor(D2D1::ColorF(BodyEdge)); target->DrawGeometry(controller_outline.Get(), brush.Get(), 1.5f);
        for (const size_t i : {size_t{8}, size_t{9}}) {
            const auto tile = KeyboardDiagramTile(i);
            Text(i == 8 ? L"ZL" : L"ZR", tile.x, tile.y, 11, diagram_action == i ? Palette::OnAccent : Palette::TextHint,
                 tile.w, tile.h, true, false, true);
        }
        for (const size_t i : {size_t{6}, size_t{7}}) {
            const auto tile = KeyboardDiagramTile(i);
            Text(i == 6 ? L"L" : L"R", tile.x, tile.y, 12, diagram_action == i ? Palette::OnAccent : Palette::TextHint,
                 tile.w, tile.h, true, false, true);
        }
        auto circle = [&](float x, float y, float radius, const wchar_t* label, bool active, float font, unsigned fill) {
            const auto shape = D2D1::Ellipse(D2D1::Point2F(x, y), radius, radius);
            brush->SetColor(D2D1::ColorF(active ? Palette::Accent : fill)); target->FillEllipse(shape, brush.Get());
            brush->SetColor(D2D1::ColorF(active ? Palette::Text : BodyEdge)); target->DrawEllipse(shape, brush.Get(), 1.2f);
            Text(label, x - radius, y - radius, font, active ? Palette::OnAccent : Palette::TextHint,
                 radius * 2, radius * 2, true, false, true);
        };
        // The diagram's tiles are its hit areas: each part is drawn on its own.
        auto button = [&](size_t i, const wchar_t* label, float font) {
            const auto tile = KeyboardDiagramTile(i);
            circle(tile.x + tile.w / 2, tile.y + tile.h / 2, tile.w / 2, label, diagram_action == i, font, Palette::Row);
        };
        auto stick = [&](size_t i, const wchar_t* label, bool active) {
            const auto tile = KeyboardDiagramTile(i);
            const float x = tile.x + tile.w / 2, y = tile.y + tile.h / 2;
            circle(x, y, tile.w / 2, L"", active, 12, Palette::Row);
            circle(x, y, tile.w / 2 - 9, label, false, 12, PartFill);
        };
        stick(4, L"L3", diagram_action == 4 || (diagram_action >= 20 && diagram_action < 24));
        stick(5, L"R3", diagram_action == 5 || (diagram_action >= 24 && diagram_action < KeyboardActionCount));
        button(0, L"A", 15); button(1, L"B", 15); button(2, L"X", 15); button(3, L"Y", 15);
        Round(291, 372, 20, 60, 4, Palette::Row); Round(271, 392, 60, 20, 4, Palette::Row);
        // Left, up, right, down: an arrowhead on each arm.
        static constexpr std::array<D2D1_POINT_2F, 4> Arms{{{-1, 0}, {0, -1}, {1, 0}, {0, 1}}};
        for (size_t i = 12; i <= 15; ++i) {
            const auto tile = KeyboardDiagramTile(i);
            if (diagram_action == i) Round(tile.x, tile.y, tile.w, tile.h, 4, Palette::Accent);
            const auto arm = Arms[i - 12];
            const float x = tile.x + tile.w / 2, y = tile.y + tile.h / 2;
            const auto tip = D2D1::Point2F(x + arm.x * 3, y + arm.y * 3);
            brush->SetColor(D2D1::ColorF(diagram_action == i ? Palette::OnAccent : Palette::TextSecondary));
            target->DrawLine(tip, D2D1::Point2F(x - arm.x + arm.y * 3, y - arm.y + arm.x * 3), brush.Get(), 1.4f);
            target->DrawLine(tip, D2D1::Point2F(x - arm.x - arm.y * 3, y - arm.y - arm.x * 3), brush.Get(), 1.4f);
        }
        button(11, L"-", 14); button(10, L"+", 14);
        button(18, L"", 12);
        const auto home = KeyboardDiagramTile(18);
        const float home_x = home.x + 9, home_y = home.y + 9;
        brush->SetColor(D2D1::ColorF(diagram_action == 18 ? Palette::OnAccent : Palette::TextHint));
        target->DrawLine(D2D1::Point2F(home_x - 5, home_y), D2D1::Point2F(home_x, home_y - 4), brush.Get(), 1.4f);
        target->DrawLine(D2D1::Point2F(home_x, home_y - 4), D2D1::Point2F(home_x + 5, home_y), brush.Get(), 1.4f);
        target->DrawRectangle(D2D1::RectF(home_x - 3, home_y, home_x + 3, home_y + 5), brush.Get(), 1.2f);
        const auto capture = KeyboardDiagramTile(19);
        Round(capture.x, capture.y, capture.w, capture.h, 3, diagram_action == 19 ? Palette::Accent : Palette::Row);
        brush->SetColor(D2D1::ColorF(diagram_action == 19 ? Palette::OnAccent : Palette::TextSecondary));
        target->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(capture.x + 8, capture.y + 8), 4, 4), brush.Get(), 1.2f);
        Round(120, 564, 480, 67, 12, editor.capturing ? Palette::Accent : Palette::RowActive);
        Text(Tr(T::SelectedBinding), 140, 574, 11, editor.capturing ? Palette::OnAccent : Palette::TextSecondary, 300, 19, true);
        Text(KeyboardActionName(action), 140, 594, 20, editor.capturing ? Palette::OnAccent : Palette::Text, 285, 30, true);
        Round(436, 579, 142, 38, 8, editor.capturing ? Palette::Canvas : Palette::Row);
        const std::wstring bound_now = editor.capturing ? std::wstring{Tr(press)} : bound(action);
        // A combination's name can be long for this box.
        Text(bound_now, 436, 579, bound_now.size() > 14 ? 11.0f : 16.0f, Palette::Accent, 142, 38, true, false, true);
        // The categories are one solid bar with the current one lit: nothing like the tiles below it.
        const std::array<std::wstring_view, 4> pages{Tr(T::KeyPageButtons), Tr(T::KeyPageSystem), Tr(T::KeyPageSticks), Tr(T::KeyPageHub)};
        const auto& bar = BindingTabBar;
        Round(bar.x, bar.y, bar.w, bar.h, bar.h / 2, Palette::Canvas);
        if (prompt_family != PromptFamily::Keyboard) {
            const bool xbox = prompt_family == PromptFamily::Xbox;
            Text(xbox ? L"LB" : L"L", bar.x, bar.y, 13, Palette::TextSecondary, 48, bar.h, true, false, true);
            Text(xbox ? L"RB" : L"R", bar.x + bar.w - 48, bar.y, 13, Palette::TextSecondary, 48, bar.h, true, false, true);
        }
        for (unsigned page = 0; page < editor.page_count; ++page) {
            const auto tab = BindingTabFor(editor, page);
            if (page == editor.page) Round(tab.x, tab.y, tab.w, tab.h, tab.h / 2, Palette::Accent);
            Text(pages[page], tab.x, tab.y, 14, page == editor.page ? Palette::OnAccent : Palette::TextSecondary,
                 tab.w, tab.h, true, false, true);
        }
        if (action == MenuShortcutAction) Text(Tr(T::MenuShortcutHelp), 649, 318, 15, Palette::TextSecondary, 486, 240, false, true);
        // The tile being edited is the brightest thing here; one the mapping can't do without shows it.
        const auto draw_tile = [&](size_t i) {
            const auto tile = KeyboardTileFor(i);
            const bool active = i == action;
            const float value_width = tile.w - 165;
            Round(tile.x, tile.y, tile.w, tile.h, 9, active ? Palette::Accent : Palette::Row);
            Text(KeyboardActionName(i), tile.x + 14, tile.y, 15, active ? Palette::OnAccent : Palette::TextHint, 136, tile.h, active, false, true);
            Round(tile.x + 153, tile.y + 9, value_width, 27, 6, active ? Palette::Canvas : Palette::Graphite);
            Text(active && editor.capturing ? std::wstring{L"..."} : bound(i), tile.x + 153, tile.y + 9, 14,
                 missing(i) ? Palette::Warning : active ? Palette::Accent : Palette::Text, value_width, 27, true, false, true);
        };
        for (const size_t i : KeyboardPageActions(editor.page)) {
            if (i != action) draw_tile(i);
        }
        // Waiting for an input: only the tile that gets it stays lit.
        if (editor.capturing) Round(635, 196, 514, 441, 12, Palette::Surface, 0.6f);
        if (KeyboardPageFor(action) == editor.page) draw_tile(action);
        const auto command = [&](const KeyboardTile& where, std::wstring_view label) {
            Round(where.x, where.y, where.w, where.h, 8, Palette::Graphite);
            Text(label, where.x, where.y, 15, Palette::TextHint, where.w, where.h, false, false, true);
        };
        command(BindingClearButton, Tr(T::ClearBinding));
        command(BindingRestoreButton, Tr(T::RestoreDefaults));
        if (!editor.notice.empty()) Text(editor.notice, 984, 592, 13, Palette::Text, 176, 44, true, true);
        Round(120, 644, 1040, 1, 0, Palette::Graphite);
        if (editor.capturing) {
            const bool pt=I18n::CurrentUiLanguage().tag.starts_with(L"pt");
            const auto hint=pad_editor&&(pad_editor->await_neutral||pad_editor->release_gate)?
                std::wstring{pt?L"Solte os botões":Spanish()?L"Suelta los botones":L"Release the inputs"}:std::wstring{Tr(waiting)};
            Text(hint,120,654,15,Palette::Text,700,24,true);
            if(guided)Text(pt?L"Menu + View · Cancelar":Spanish()?L"Menu + View · Cancelar":L"Menu + View · Cancel",850,654,14,Palette::TextSecondary,300,24);
        } else if (prompt_family == PromptFamily::Keyboard) {
            Text(Tr(T::KeyboardHelp), 120, 654, 14, Palette::TextSecondary, 1040, 24);
        } else {
            float x = 120;
            x += ControlPrompt(Navigation::Play, Tr(T::PromptAssign), x, 650);
            x += ControlPrompt(Navigation::Tabs, Tr(T::PromptCategory), x, 650);
            x += ControlPrompt(Navigation::AddFolder, Tr(T::PromptClear), x, 650);
            ControlPrompt(Navigation::Refresh, Tr(T::PromptRestore), x, 650);
            const auto leave = Tr(back);
            ControlPrompt(Navigation::Back, leave, 1160 - PromptWidth(Navigation::Back, leave) + 28, 650);
        }
    }
    ComPtr<ID2D1Bitmap1> LoadAssetBitmap(const std::filesystem::path& relative) {
        ComPtr<ID2D1Bitmap1> bitmap;
        if (asset_root.empty()) return bitmap;
        try {
            ComPtr<IWICBitmapDecoder> decoder;
            const auto path = asset_root / relative;
            winrt::check_hresult(wic->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ,
                WICDecodeMetadataCacheOnDemand, &decoder));
            ComPtr<IWICBitmapFrameDecode> frame;
            winrt::check_hresult(decoder->GetFrame(0, &frame));
            ComPtr<IWICFormatConverter> converter;
            winrt::check_hresult(wic->CreateFormatConverter(&converter));
            winrt::check_hresult(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppPBGRA,
                WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom));
            winrt::check_hresult(target->CreateBitmapFromWicBitmap(converter.Get(), nullptr, &bitmap));
        } catch (const winrt::hresult_error&) {}
        return bitmap;
    }
    enum class PromptFamily : unsigned { Keyboard, Xbox, Nintendo };
    /// Space is Y on a pad; it has no packaged glyph and is drawn natively like AddFolder (X).
    /// The first five have packaged glyphs; the others are drawn natively (UiPainter::ButtonGlyph).
    /// Pin and Rescan are the library's Y and X (Refresh and AddFolder elsewhere).
    enum class Navigation : unsigned { Play, Explore, Settings, Options, Back, AddFolder, Space, Refresh, Tabs, Pin, Rescan,
                                       Triggers }; ///< Triggers: LT/RT (PgUp/PgDn), a page's own views.
    /// Day and time as the player reads them, from Unix seconds.
    static std::wstring Moment(std::int64_t unix_seconds) {
        if (unix_seconds <= 0) return L"—";
        ULARGE_INTEGER ticks{};
        ticks.QuadPart = static_cast<ULONGLONG>(unix_seconds) * 10'000'000ull + 116'444'736'000'000'000ull;
        const FILETIME file{ticks.LowPart, ticks.HighPart};
        SYSTEMTIME utc{}, local{};
        if (!FileTimeToSystemTime(&file, &utc) || !SystemTimeToTzSpecificLocalTime(nullptr, &utc, &local)) return L"—";
        const auto two = [](unsigned value) { return (value < 10 ? L"0" : L"") + std::to_wstring(value); };
        const auto year = std::to_wstring(local.wYear);
        return (I18n::CurrentUiLanguage().tag.starts_with(L"en") ? year + L"-" + two(local.wMonth) + L"-" + two(local.wDay) :
                                                                   two(local.wDay) + L"/" + two(local.wMonth) + L"/" + year) +
               L" · " + two(local.wHour) + L":" + two(local.wMinute);
    }
    /// A game's drive holds a save that is not this console's: the player says which one goes on.
    void DrawDriveQuestion(const DriveSaves::Question& question) {
        const auto tag = I18n::CurrentUiLanguage().tag;
        const bool pt = tag.starts_with(L"pt"), es = tag.starts_with(L"es");
        const auto tr = [&](const wchar_t* br, const wchar_t* en, const wchar_t* sp) { return pt ? br : es ? sp : en; };
        hits.clear();
        Round(0, 0, 1280, 720, 0, Palette::Canvas, 0.88f);
        Card(160, 104, 960, 496, 24);
        Type(question.title, TypeRole::LabelLarge, 208, 140, 864, Palette::TextSecondary);
        Type(tr(L"De qual save você quer continuar?", L"Which save do you want to go on from?", L"¿Desde qué partida quieres continuar?"),
             TypeRole::HeadlineMedium, 208, 166, 864, Palette::Text);
        Type(question.shared ?
                 tr(L"O pendrive traz memory cards diferentes dos deste console. Eles guardam os saves de todos os seus jogos de PS2.",
                    L"The drive has memory cards that differ from this console's. They hold the saves of all your PS2 games.",
                    L"El USB trae tarjetas de memoria distintas de las de esta consola. Guardan las partidas de todos tus juegos de PS2.") :
                 tr(L"O pendrive traz um save diferente do que está neste console.",
                    L"The drive has a save that differs from the one on this console.",
                    L"El USB trae una partida distinta de la que está en esta consola."),
             TypeRole::Body, 208, 212, 864, Palette::TextHint, 1, TextAlign::Leading, 2);
        const auto& found = question.comparison;
        for (unsigned i = 0; i < 2; ++i) {
            const float x = 208 + static_cast<float>(i) * 440, y = 280, w = 424, h = 176;
            const bool focused = question.choice == i;
            if (focused) FocusGlow(x, y, w, h, 18, 1);
            Round(x, y, w, h, 18, focused ? Palette::RowActive : Palette::Canvas, 0.95f);
            Outline(x + 0.5f, y + 0.5f, w - 1, h - 1, 17.5f, focused ? Palette::Accent : 0xffffff, focused ? 0.9f : 0.08f);
            Icon(i == 0 ? UiIcon::Archive : UiIcon::Game, x + 24, y + 26, focused ? Palette::Text : Palette::TextSecondary, 28);
            Type(i == 0 ? tr(L"Do pendrive", L"From the drive", L"Desde el USB") : tr(L"Deste console", L"From this console", L"Desde esta consola"),
                 TypeRole::HeadlineSmall, x + 68, y + 26, w - 92, Palette::Text);
            const bool none = i == 1 && !found.console_save;
            Type(none ? tr(L"Nenhum save aqui: o jogo começa do zero", L"No save here: the game starts over", L"Sin partida aquí: el juego empieza de cero") :
                        Moment(i == 0 ? found.drive.saved : found.console_saved),
                 TypeRole::BodyLarge, x + 24, y + 78, w - 48, focused ? Palette::Text : Palette::TextHint, 1, TextAlign::Leading, 2);
            if (!none)
                Type(i == 0 ? tr(L"Copiado para o pendrive nesse dia", L"Copied to the drive on that day", L"Copiada al USB ese día") :
                              tr(L"Gravado pela última vez nesse dia", L"Last written on that day", L"Guardada por última vez ese día"),
                     TypeRole::Label, x + 24, y + 112, w - 48, Palette::TextSecondary);
            AddHit(x, y, w, h, LibraryHit::DriveSaveChoice, i);
        }
        Type(tr(L"O save que você não escolher fica guardado como cópia.", L"The save you do not choose is kept as a copy.",
                L"La partida que no elijas se guarda como copia."), TypeRole::Body, 208, 474, 864, Palette::TextSecondary);
        if (question.pulse)
            Type(tr(L"Escolher o pendrive descarta a sessão Pulse deste console, que é do save atual.",
                    L"Choosing the drive discards this console's Pulse session, which belongs to its current save.",
                    L"Elegir el USB descarta la sesión Pulse de esta consola, que es de su partida actual."),
                 TypeRole::Body, 208, 500, 864, Palette::Warning);
        float x = 208;
        x += ControlPrompt(Navigation::Play, Tr(T::Select), x, 540);
        ControlPrompt(Navigation::Back, Tr(T::Cancel), x, 540);
    }
    /// A disc whose file does not say its console: one card for each console it can be.
    void DrawConsoleQuestion(const ConsoleQuestion& question) {
        const auto tag = I18n::CurrentUiLanguage().tag;
        const bool pt = tag.starts_with(L"pt"), es = tag.starts_with(L"es");
        const auto tr = [&](const wchar_t* br, const wchar_t* en, const wchar_t* sp) { return pt ? br : es ? sp : en; };
        hits.clear();
        Round(0, 0, 1280, 720, 0, Palette::Canvas, 0.88f);
        Card(160, 132, 960, 440, 24);
        Type(question.title, TypeRole::LabelLarge, 208, 168, 864, Palette::TextSecondary);
        Type(tr(L"De qual console é este jogo?", L"Which console is this game for?", L"¿De qué consola es este juego?"),
             TypeRole::HeadlineMedium, 208, 194, 864, Palette::Text);
        Type(tr(L"O arquivo não diz. O Arara põe o console no nome do arquivo, no pendrive ou no console, e não pergunta de novo.",
                L"The file does not say. Arara puts the console in the file's name, on the drive or the console, and does not ask again.",
                L"El archivo no lo dice. Arara pone la consola en el nombre del archivo, en el USB o en la consola, y no vuelve a preguntar."),
             TypeRole::Body, 208, 240, 864, Palette::TextHint, 1, TextAlign::Leading, 2);
        const float gap = 16, w = (864 - gap * (DiscConsoles.size() - 1)) / DiscConsoles.size(), h = 132, y = 316;
        for (std::size_t i = 0; i < DiscConsoles.size(); ++i) {
            const float x = 208 + static_cast<float>(i) * (w + gap);
            const bool focused = question.choice == i;
            if (focused) FocusGlow(x, y, w, h, 18, 1);
            Round(x, y, w, h, 18, focused ? Palette::RowActive : Palette::Canvas, 0.95f);
            Outline(x + 0.5f, y + 0.5f, w - 1, h - 1, 17.5f, focused ? Palette::Accent : 0xffffff, focused ? 0.9f : 0.08f);
            Type(DiscConsoles[i].name, TypeRole::HeadlineSmall, x + 18, y + 30, w - 36, Palette::Text);
            Type(L"." + Utf8ToUtf16(DiscConsoles[i].tag) + L".iso", TypeRole::Label, x + 18, y + 82, w - 36,
                 focused ? Palette::TextHint : Palette::TextSecondary);
            AddHit(x, y, w, h, LibraryHit::ConsoleChoice, i);
        }
        float x = 208;
        x += ControlPrompt(Navigation::Play, Tr(T::Select), x, 508);
        ControlPrompt(Navigation::Back, Tr(T::Cancel), x, 508);
    }
    /// B on the Home: whether to close Arara, with the focus on staying.
    void DrawQuitQuestion(unsigned choice) {
        const auto tag = I18n::CurrentUiLanguage().tag;
        const bool pt = tag.starts_with(L"pt"), es = tag.starts_with(L"es");
        const auto tr = [&](const wchar_t* br, const wchar_t* en, const wchar_t* sp) { return pt ? br : es ? sp : en; };
        hits.clear();
        Round(0, 0, 1280, 720, 0, Palette::Canvas, 0.88f);
        Card(340, 220, 600, 280, 24);
        Type(tr(L"Sair do Arara?", L"Leave Arara?", L"¿Salir de Arara?"), TypeRole::HeadlineMedium, 380, 258, 520, Palette::Text, 1, TextAlign::Center);
        Type(tr(L"Os jogos e os saves continuam no console.", L"Your games and saves stay on the console.", L"Los juegos y las partidas siguen en la consola."),
             TypeRole::BodyLarge, 380, 312, 520, Palette::TextHint, 1, TextAlign::Center, 2);
        const float w = 220, h = 64, y = 380, gap = 24, left = 640 - w - gap / 2;
        for (unsigned i = 0; i < 2; ++i) {
            const float x = left + static_cast<float>(i) * (w + gap);
            const bool focused = choice == i;
            if (focused) FocusGlow(x, y, w, h, 18, 1);
            Round(x, y, w, h, 18, focused ? Palette::RowActive : Palette::Canvas, 0.95f);
            Outline(x + 0.5f, y + 0.5f, w - 1, h - 1, 17.5f, focused ? Palette::Accent : 0xffffff, focused ? 0.9f : 0.08f);
            Type(i == 0 ? std::wstring_view{Tr(T::Cancel)} : std::wstring_view{tr(L"Sair", L"Leave", L"Salir")}, TypeRole::HeadlineSmall,
                 x, y + 18, w, Palette::Text, 1, TextAlign::Center);
            AddHit(x, y, w, h, LibraryHit::QuitChoice, i);
        }
    }
    /// Before the first game: how to come back. Every engine answers the same buttons.
    void DrawMenuHint() {
        const auto tag = I18n::CurrentUiLanguage().tag;
        const bool pt = tag.starts_with(L"pt"), es = tag.starts_with(L"es");
        const auto tr = [&](const wchar_t* br, const wchar_t* en, const wchar_t* sp) { return pt ? br : es ? sp : en; };
        hits.clear();
        Round(0, 0, 1280, 720, 0, Palette::Canvas, 0.88f);
        Card(280, 150, 720, 420, 24);
        Type(tr(L"Antes de jogar", L"Before you play", L"Antes de jugar"), TypeRole::LabelLarge, 320, 186, 640, Palette::TextSecondary, 1, TextAlign::Center);
        Type(tr(L"Como voltar para o Arara", L"How to come back to Arara", L"Cómo volver a Arara"), TypeRole::HeadlineMedium, 320, 212, 640, Palette::Text, 1, TextAlign::Center);
        const auto key = [&](float x, std::wstring_view name, bool menu) {
            Round(x, 282, 150, 72, 18, Palette::RowActive);
            Outline(x + 0.5f, 282.5f, 149, 71, 17.5f, 0xffffff, 0.14f);
            // The marks on the controller: three lines, and two overlapping windows.
            if (menu) for (int i = 0; i < 3; ++i) Round(x + 26, 308 + static_cast<float>(i) * 8, 20, 2.5f, 1, Palette::Text);
            else { Outline(x + 25, 306, 14, 14, 2, Palette::Text, 1, 2); Outline(x + 32, 313, 14, 14, 2, Palette::Text, 1, 2); }
            Type(name, TypeRole::BodyLarge, x + 60, 306, 84, Palette::Text);
        };
        key(466, L"Menu", true);
        Type(L"+", TypeRole::HeadlineSmall, 616, 302, 48, Palette::TextHint, 1, TextAlign::Center);
        key(664, L"View", false);
        Type(tr(L"Durante qualquer jogo, segure os dois botões por 1 segundo.", L"In any game, hold both buttons for 1 second.",
                L"En cualquier juego, mantén los dos botones durante 1 segundo."), TypeRole::BodyLarge, 320, 386, 640, Palette::Text, 1, TextAlign::Center, 2);
        Type(tr(L"O menu do Arara abre por cima do jogo. É por ele que você sai e volta para a biblioteca.",
                L"Arara's menu opens over the game. From there you leave it and return to the library.",
                L"El menú de Arara se abre sobre el juego. Desde ahí sales y vuelves a la biblioteca."),
             TypeRole::Body, 340, 424, 600, Palette::TextHint, 1, TextAlign::Center, 2);
        ControlPrompt(Navigation::Play, tr(L"Entendi, jogar", L"Got it, play", L"Entendido, jugar"), 560, 508);
    }
    void DrawFirstUse(const LibraryView& view){
        const auto& w=view.configuration.first_use;
        const auto tag=I18n::CurrentUiLanguage().tag;
        const bool pt=tag.starts_with(L"pt"),es=tag.starts_with(L"es");
        const auto tr=[&](const wchar_t* br,const wchar_t* en,const wchar_t* sp){return pt?br:es?sp:en;};
        constexpr unsigned steps=FirstUsePage::Steps;
        const unsigned step=std::min(w.step,steps-1);
        Type(L"ARARA",TypeRole::Caps,88,60,900,Palette::Accent);
        Type(std::to_wstring(step+1)+L" / "+std::to_wstring(steps),TypeRole::LabelLarge,1030,60,162,Palette::TextSecondary,1,TextAlign::Trailing);
        const float bar=(1104.f-13*(steps-1))/steps;
        for(unsigned i=0;i<steps;++i)Round(88+i*(bar+13),100,bar,5,2,i<=step?Palette::Accent:Palette::Surface);
        const wchar_t* titles[]{tr(L"Bem-vindo ao Arara",L"Welcome to Arara",L"Bienvenido a Arara"),
            tr(L"O que já está pronto",L"What is ready",L"Lo que ya está listo"),
            tr(L"Adicione seus jogos",L"Add your games",L"Añade tus juegos")};
        const wchar_t* body[]{
            tr(L"Uma biblioteca para todos os seus jogos: Switch, PS2, Xbox 360 e os clássicos, do NES e Mega Drive ao PlayStation, Dreamcast, PSP, GameCube e Wii. Em dois passos você deixa os emuladores prontos e traz seus jogos.",
               L"One library for all your games: Switch, PS2, Xbox 360 and the classics, from NES and Mega Drive to PlayStation, Dreamcast, PSP, GameCube and Wii. In two steps you get the emulators ready and bring your games.",
               L"Una biblioteca para todos tus juegos: Switch, PS2, Xbox 360 y las clásicas, de NES y Mega Drive a PlayStation, Dreamcast, PSP, GameCube y Wii. En dos pasos dejas listos los emuladores y traes tus juegos."),
            tr(L"Alguns emuladores precisam de arquivos do seu próprio console. Envie pelo Portal Arara, no celular ou no computador, ou indique um pendrive: o Arara procura tudo de uma vez.",
               L"Some emulators need files from your own console. Send them through Arara Portal, on a phone or computer, or point to a USB drive: Arara looks for everything at once.",
               L"Algunos emuladores necesitan archivos de tu propia consola. Envíalos por el Portal Arara, en el móvil o el PC, o indica un USB: Arara lo busca todo a la vez."),
            tr(L"Envie jogos pelo Portal Arara ou indique a pasta de jogos de um pendrive. Se o Arara não souber de qual console é um jogo, ele pergunta. Este assistente fica em Configurações › Controles.",
               L"Send games through Arara Portal or point to a USB drive's games folder. If Arara cannot tell a game's console, it asks. This assistant is in Settings › Controls.",
               L"Envía juegos por el Portal Arara o indica la carpeta de juegos de un USB. Si Arara no sabe de qué consola es un juego, pregunta. Este asistente está en Ajustes › Mandos.")};
        Type(titles[step],TypeRole::HeadlineLarge,88,148,1104,Palette::Text);
        Type(body[step],TypeRole::BodyLarge,88,212,1104,Palette::TextSecondary,1,TextAlign::Leading,3);
        float rows=330;
        if(step==1){
            // One card for each emulator that needs the player's files, and one for all the others.
            struct Item{UiIcon icon;const wchar_t* name;const wchar_t* need;bool ready;};
            const Item items[]{
                {UiIcon::Key,L"Nintendo Switch",tr(L"Chaves e firmware",L"Keys and firmware",L"Claves y firmware"),w.ready.switch_files},
                {UiIcon::Firmware,L"PlayStation 2",tr(L"BIOS do PS2",L"PS2 BIOS",L"BIOS de PS2"),w.ready.ps2_bios},
                {UiIcon::Firmware,L"PlayStation",tr(L"BIOS do PS1",L"PS1 BIOS",L"BIOS de PS1"),w.ready.psx_bios},
                {UiIcon::Game,tr(L"Outros consoles",L"Other consoles",L"Otras consolas"),tr(L"Nada a enviar",L"Nothing to send",L"Nada que enviar"),true}};
            const float gap=16,cw=(1104-gap*3)/4,ch=88,cy=298;
            for(unsigned i=0;i<4;++i){
                const float x=88+i*(cw+gap);const auto& it=items[i];
                Round(x,cy,cw,ch,16,Palette::Surface);
                Outline(x+0.5f,cy+0.5f,cw-1,ch-1,15.5f,it.ready?0xffffff:Palette::Warning,it.ready?0.08f:0.45f);
                Icon(it.icon,x+18,cy+18,it.ready?Palette::Text:Palette::Warning,22);
                Type(it.name,TypeRole::LabelLarge,x+52,cy+18,cw-70,Palette::Text);
                Type(w.checking?tr(L"Verificando…",L"Checking…",L"Comprobando…"):
                     it.ready?tr(L"Pronto",L"Ready",L"Listo"):it.need,
                     TypeRole::Label,x+52,cy+46,cw-70,it.ready?Palette::TextSecondary:Palette::Warning);
                if(it.ready)Round(x+cw-28,cy+20,10,10,5,Palette::Accent);
            }
            rows=410;
        }
        const bool all=w.ready.AllReady();
        for(unsigned i=0;i<w.Count();++i){
            const bool last=i==w.Count()-1;
            const wchar_t* label=
                step==0?(last?tr(L"Configurar depois",L"Set up later",L"Configurar después"):tr(L"Começar",L"Get started",L"Comenzar")):
                step==1?(i==0?tr(L"Configurar pelo Portal (celular ou computador)",L"Set up through the Portal (phone or computer)",L"Configurar por el Portal (móvil o PC)"):
                         i==1?tr(L"Configurar pelo pendrive",L"Set up from a USB drive",L"Configurar desde un USB"):
                         all?tr(L"Continuar",L"Continue",L"Continuar"):tr(L"Configurar depois",L"Set up later",L"Configurar después")):
                         (i==0?tr(L"Adicionar pelo Portal (celular ou computador)",L"Add through the Portal (phone or computer)",L"Añadir por el Portal (móvil o PC)"):
                         i==1?tr(L"Adicionar pelo pendrive",L"Add from a USB drive",L"Añadir desde un USB"):
                         w.has_games?tr(L"Concluir",L"Finish",L"Finalizar"):tr(L"Adicionar depois",L"Add later",L"Añadir después"));
            if(w.persist_failed&&last)label=tr(L"Sair sem salvar",L"Exit without saving",L"Salir sin guardar");
            const float stride=step==1?62:70,height=stride-10,y=rows+i*stride;const bool focus=i==w.choice;
            Round(88,y,1104,height,14,focus?Palette::RowActive:Palette::Surface);
            if(focus)FocusGlow(88,y,1104,height,14,1);
            Type(label,TypeRole::LabelLarge,110,y+height/2-11,1050,Palette::Text);
            AddHit(88,y,1104,height,LibraryHit::FirstUseChoice,i);
        }
        if(w.persist_failed)Type(tr(L"Não foi possível salvar a conclusão.",L"Could not save completion.",L"No se pudo guardar."),TypeRole::Label,88,616,1104,Palette::Warning);
        else if(!view.configuration.notice.empty())Type(view.configuration.notice,TypeRole::LabelLarge,88,626,1104,Palette::Warning);
        float footer=88;
        footer+=ControlPrompt(Navigation::Play,Tr(T::Select),footer,656);
        ControlPrompt(Navigation::Back,Tr(T::Back),footer,656);
    }
    /// With profiles, the name lives in the profile: System's name row shows the profile and opens its
    /// editor, so there is one name, not two that disagree.
    static void ProfileRow([[maybe_unused]] const LibraryView& view, [[maybe_unused]] std::wstring& title,
                           [[maybe_unused]] std::wstring& hint, [[maybe_unused]] std::wstring& value) {
#ifdef ARARA_ACHIEVEMENTS_ENABLED
        if (!view.profile_navigation) return;
        const auto tag = I18n::CurrentUiLanguage().tag;
        const bool pt = tag.starts_with(L"pt"), es = tag.starts_with(L"es");
        title = pt ? L"Perfil" : es ? L"Perfil" : L"Profile";
        hint = pt ? L"Nome, foto e conquistas ficam em Editar perfil." : es ? L"Nombre, foto y logros están en Editar perfil." :
                    L"Name, picture and achievements are in Edit profile.";
        if (const auto name = Utf8ToUtf16(view.profile_navigation->active.name); !name.empty()) value = name;
#endif
    }
    using ConfigurationIcon = UiIcon;
    /// One row of a settings category, as the right side of the Settings tab shows it.
    struct SettingsRow {
        enum class Kind { Open, Choice, Toggle, Segments, Value } kind{};
        std::wstring title, hint, value;
        bool on{};                          ///< Toggle.
        std::vector<std::wstring> segments; ///< Segments, with `on_segment` the chosen one.
        std::size_t on_segment{};
        bool warning{};                     ///< The value needs the player's attention.
    };
    /// The category the Settings tab shows: the open one, or the focused one in the list.
    static std::size_t SettingsCategory(const LibraryView& view) {
        if (view.system.open) return HomeSystem;
        if (view.graphics.open) return HomeGraphics;
        if (view.configuration.files) return HomeFiles;
        if (view.controller_panel) return HomeControllers;
        // Settings > Controls' own list; a page it opens is the Emulators one, drawn as there.
        if (view.configuration.engines.pane == EngineSettingsPane::Controls) return HomeControllers;
        if (view.configuration.engines.pane != EngineSettingsPane::Closed) return HomeGraphics;
        return std::min<std::size_t>(view.configuration.selected, HomeRowCount - 1);
    }
    std::vector<SettingsRow> SettingsRows(const LibraryView& view, std::size_t category) {
        using Kind = SettingsRow::Kind;
        std::vector<SettingsRow> rows;
        if (category == HomeSystem && view.system.stats_open) {
            // Performance statistics' own rows (system_page.h).
            const auto& settings = view.system.settings;
            for (const StatsRow row : StatsRows(settings.stats)) {
                SettingsRow item{Kind::Toggle, std::wstring{Tr(StatsRowTitle(row))}, StatsRowHint(settings, row),
                                 StatsRowValue(settings, row)};
                if (row == StatsRow::Profile || row == StatsRow::TextSize) item.kind = Kind::Choice;
                else item.on = StatsRowOn(settings, row);
                rows.push_back(std::move(item));
            }
        } else if (category == HomeSystem) {
            const auto scope=view.system.open?view.system.scope:SystemScope::General;
            for(const auto row:SystemRows(scope)){
                const auto& settings = view.system.settings;
                SettingsRow item{Kind::Choice, std::wstring{Tr(SystemRowTitle(row))},
                                 std::wstring{Tr(SystemRowHint(row))}, SystemRowValue(view.system, row)};
                switch (row) {
                case SystemPage::UserName: item.kind = Kind::Open; ProfileRow(view, item.title, item.hint, item.value); break;
                case SystemPage::Updates: item.kind = Kind::Open; break;
                case SystemPage::ClearCache: item.kind = Kind::Open; break;
                case SystemPage::MiiEditor: item.kind = Kind::Open; break;
                case SystemPage::SurroundSound: item.kind = Kind::Toggle; item.on = settings.surround_sound; break;
                case SystemPage::AdultMods: item.kind = Kind::Toggle; item.on = settings.show_adult_mods; break;
                case SystemPage::PerformanceStats: item.kind = Kind::Open; break;
                case SystemPage::PulseSessions: item.kind = Kind::Toggle; item.on = settings.pulse_sessions; break;
                case SystemPage::PlayTime: item.kind = Kind::Toggle; item.on = settings.track_play_time; break;
                case SystemPage::OfflineMode: item.kind = Kind::Toggle; item.on = settings.offline_mode; break;
                default: break;
                }
                rows.push_back(std::move(item));
            }
        } else if(category==HomeGraphics && !view.graphics.open){
            const auto& e=view.configuration.engines;
            const auto tag=I18n::CurrentUiLanguage().tag;
            const bool pt=tag.starts_with(L"pt"),es=tag.starts_with(L"es");
            if(e.pane==EngineSettingsPane::Switch){
                rows.push_back({Kind::Open,pt?L"Gráficos":es?L"Gráficos":L"Graphics"});
                rows.push_back({Kind::Open,pt?L"Controles":es?L"Mandos":L"Controls"});
                rows.push_back({Kind::Open,pt?L"Arquivos do sistema":es?L"Archivos del sistema":L"System files",{},KeysValue(view.configuration.status)+L" · "+FirmwareValue(view.configuration.status)});
                rows.push_back({Kind::Open,pt?L"Sistema":es?L"Sistema":L"System"});
            }else if(e.pane==EngineSettingsPane::Ps2ManageCards){
                for(const auto& card:e.manage_cards){
                    std::wstring name;try{name=winrt::to_hstring(card).c_str();}catch(...){name=L"—";}
                    rows.push_back({Kind::Open,std::move(name),{},{}});
                }
                if(rows.empty())rows.push_back({Kind::Value,pt?L"Nenhum cartão compatível":es?L"Ninguna tarjeta compatible":L"No compatible cards",{},{}});
            }else if(e.pane==EngineSettingsPane::Ps2ManageSaves){
                for(const auto& save:e.managed_saves){
                    std::wstring id;for(unsigned char c:save.id)id+=c>=32&&c<127?static_cast<wchar_t>(c):L'?';
                    rows.push_back({Kind::Open,save.title,save.title==id?L"":id,std::to_wstring(save.bytes/1024)+L" KB"});
                }
                if(rows.empty())rows.push_back({Kind::Value,pt?L"Nenhum save":es?L"Ninguna partida":L"No saves",{},{}});
            }else if(e.pane==EngineSettingsPane::Ps2ConfirmDelete){
                const auto it=std::find_if(e.managed_saves.begin(),e.managed_saves.end(),[&](const auto& s){return s.id==e.confirm_save;});
                rows.push_back({Kind::Open,pt?L"Cancelar":es?L"Cancelar":L"Cancel",{},{}});
                SettingsRow remove{Kind::Open,pt?L"Excluir save":es?L"Eliminar partida":L"Delete save",
                    it==e.managed_saves.end()?L"":it->title,pt?L"Excluir":es?L"Eliminar":L"Delete"};
                remove.warning=true;rows.push_back(std::move(remove));
            }else if(e.pane==EngineSettingsPane::Ps2){
                const std::wstring_view names[]{pt?L"Gráficos":es?L"Gráficos":L"Graphics",
                    pt?L"Áudio":es?L"Audio":L"Audio",pt?L"Controles":es?L"Mandos":L"Controls",
                    pt?L"Sistema":es?L"Sistema":L"System",pt?L"Salvamentos":es?L"Guardados":L"Saves"};
                for(auto name:names)rows.push_back({Kind::Open,std::wstring{name}, {},{}});
            }else if(IsPs2Settings(e.pane)){
                if(e.pane==EngineSettingsPane::Ps2Controls){
                    rows.push_back({Kind::Open,pt?L"Mapear controle 1":es?L"Asignar mando 1":L"Map controller 1",{},L""});
                    rows.push_back({Kind::Open,pt?L"Mapear controle 2":es?L"Asignar mando 2":L"Map controller 2",{},L""});
                }
                const auto defs=EnginePs2Rows(e.pane);
                if(e.pane==EngineSettingsPane::Ps2Graphics){
                    rows.push_back({Kind::Choice,pt?L"Perfil de imagem":es?L"Perfil de imagen":L"Image profile",{},
                        e.loaded?std::wstring{Ps2ImageProfileLabel(DetectPs2ImageProfile(e.ps2),pt,es)}:L"—"});
                }
                for(std::size_t k=0;k<defs.size();++k){
                    const auto index=EnginePs2Index(e.pane,k);
                    const auto& def=Ps2Rows[index];
                    std::wstring value=e.loaded?Ps2SettingLabel(index,e.ps2.values[index],pt):L"—";
                    if(es&&e.loaded&&e.ps2.values[index]==-1)value=L"Predeterminado del motor";
                    else if(es&&e.loaded&&def.type==Ps2Value::Toggle)value=e.ps2.values[index]?L"Activado":L"Desactivado";
                    std::wstring name{pt?std::wstring_view{def.pt}:es?defs[k].es:std::wstring_view{def.en}};
                    if(e.pane==EngineSettingsPane::Ps2Controls && !es && k<8){
                        const bool second=k>=4;
                        const std::wstring_view br[]{L"Tipo de controle",L"Zona morta",L"Vibração forte",L"Vibração leve"};
                        const std::wstring_view english[]{L"Controller type",L"Deadzone",L"Large motor",L"Small motor"};
                        name=pt?L"Controle ":Spanish()?L"Mando ":L"Player ";
                        name+=second?L"2 · ":L"1 · ";
                        name+=(pt?br:english)[k%4];
                    }
                    if(def.type==Ps2Value::File){
                        if(e.pane==EngineSettingsPane::Ps2System)name=L"BIOS";
                        else name=std::wstring{pt?L"Arquivo do memory card ":es?L"Archivo de memory card ":L"Memory card file "}+
                            (std::string_view{def.key}=="Card1File"?L"1":L"2");
                        if(e.loaded){
                            value=pt?L"Automático":es?L"Automático":L"Automatic";
                            if(!e.ps2.files[index].empty()){
                                try{value=winrt::to_hstring(e.ps2.files[index]).c_str();}catch(...){value=L"—";}
                            }
                        }
                    }
                    rows.push_back({Kind::Choice,std::move(name), {},std::move(value)});
                }
                if(HasPs2ImportRow(e.pane)){
                    const auto label=e.pane==EngineSettingsPane::Ps2System?
                        (pt?L"Importar BIOS":es?L"Importar BIOS":L"Import BIOS"):
                        (pt?L"Importar memory card":es?L"Importar memory card":L"Import memory card");
                    rows.push_back({Kind::Open,label,{},std::wstring{L"Portal Arara"}});
                }
                if(e.pane==EngineSettingsPane::Ps2Saves){
                    std::wstring kind{Ps2CardKindLabels[e.card_kind%Ps2CardKindLabels.size()]};
                    if(e.card_kind==5)kind=pt?L"Pasta":es?L"Carpeta":L"Folder";
                    std::wstring card=e.card_files.empty()?(pt?L"Nenhum":es?L"Ninguno":L"None"):L"—";
                    if(e.backup_card<e.card_files.size()){
                        try{card=winrt::to_hstring(e.card_files[e.backup_card]).c_str();}catch(...){}
                    }
                    rows.push_back({Kind::Choice,pt?L"Criar memory card":es?L"Crear memory card":L"Create memory card",{},std::move(kind)});
                    rows.push_back({Kind::Choice,pt?L"Copiar memory card":es?L"Copiar memory card":L"Back up memory card",{},std::move(card)});
                    rows.push_back({Kind::Open,pt?L"Gerenciar saves":es?L"Gestionar partidas":L"Manage saves",{}, {}});
                }
            }else if(e.pane==EngineSettingsPane::Xenia){
                const auto& v=e.xenia;
                const std::wstring next_launch=pt?L"Vale a partir da próxima abertura do jogo":
                    es?L"Se aplica en el próximo inicio del juego":L"Applies the next time the game starts";
                for(std::size_t k=0;k<XeniaDisplayRows;++k)
                    {
                    auto [name,value]=XeniaRowText(v,k);
                    rows.push_back({Kind::Choice,std::move(name),k>=XeniaFirstLaunchRow?next_launch:std::wstring{},
                        e.loaded?std::move(value):std::wstring{L"—"}});
                }
            }else if(e.pane==EngineSettingsPane::Gow3){
                const auto& v=e.gow3.choices;
                const std::wstring_view names[]{pt?L"Resolução interna":es?L"Resolución interna":L"Internal resolution",
                    pt?L"Shaders assíncronos":es?L"Shaders asíncronos":L"Async shaders",
                    pt?L"Leitura adiada da GPU":es?L"Lectura diferida de GPU":L"Deferred readback",
                    pt?L"Reutilizar leitura da GPU":es?L"Reutilizar lectura de GPU":L"Stale readback",
                    pt?L"Preparar os efeitos antes do jogo":es?L"Preparar los efectos antes del juego":L"Prepare effects before the game"};
                for(std::size_t k=0;k<Gow3GraphicsKeys.size();++k)
                    rows.push_back({Kind::Choice,std::wstring{names[k]},
                        k==0?std::wstring{}:k==Gow3PreloadRow?std::wstring{pt?L"Abre mais devagar e trava menos durante a partida":es?L"Abre más despacio y da menos tirones al jugar":L"Opens more slowly and stutters less while playing"}:std::wstring{k==1?(pt?L"Evita engasgos quando um efeito novo aparece":es?L"Evita tirones cuando aparece un efecto nuevo":L"Avoids hitches when a new effect appears"):
                            (pt?L"Recomendado: Sim. Desligue se a imagem falhar":es?L"Recomendado: Sí. Apágalo si la imagen falla":L"Recommended: Yes. Turn off if the picture breaks")},
                        !e.loaded?std::wstring{L"—"}:
                        k==0?std::wstring{Gow3ResolutionLabels[v[0]]}:std::wstring{Tr(v[k]?T::Yes:T::No)}});
            }else if(e.pane==EngineSettingsPane::Classic&&e.classic<Classic::Systems.size()){
                const auto& info=Classic::Systems[e.classic];
                for(const auto& at:ClassicRows(e)){
                    switch(at.kind){
                    case ClassicRow::Buttons:
                        rows.push_back({Kind::Open,info.system==Classic::System::GameCube?(pt?L"Botões · GameCube":es?L"Botones · GameCube":L"Buttons · GameCube"):std::wstring{pt?L"Botões":es?L"Botones":L"Buttons"},
                            pt?L"Qual botão do Xbox faz cada botão do console":es?L"Qué botón del Xbox hace cada botón de la consola":L"Which Xbox button plays each of the console's",{}});
                        break;
                    case ClassicRow::WiiButtons:
                        rows.push_back({Kind::Open,pt?L"Botões · Wii":es?L"Botones · Wii":L"Buttons · Wii",
                            pt?L"Os jogos de Wii guardam um mapa próprio":es?L"Los juegos de Wii tienen su propio mapa":L"Wii games keep a map of their own",{}});
                        break;
                    case ClassicRow::Bios:{
                        SettingsRow bios{Kind::Value,L"BIOS",
                            pt?L"Necessária para os jogos deste console":es?L"Necesaria para los juegos de esta consola":L"Needed for this console's games",
                            e.classic_bios.empty()?std::wstring{pt?L"Não encontrada":es?L"No encontrada":L"Not found"}:Utf8ToUtf16(e.classic_bios)};
                        bios.warning=e.classic_bios.empty();
                        rows.push_back(std::move(bios));
                        break;}
                    case ClassicRow::ImportBios:
                        rows.push_back({Kind::Open,pt?L"Importar BIOS":es?L"Importar BIOS":L"Import BIOS",{},std::wstring{L"Portal Arara"}});
                        break;
                    case ClassicRow::Group:{
                        // A group of the emulator's settings (classic_option_guide.h), with how many it holds.
                        const auto sections=Classic::Guide::Sections(e.classic_options);
                        if(at.option>=sections.size())break;
                        const auto& section=sections[at.option];
                        const auto name=Classic::Guide::GroupName(section.group),hint=Classic::Guide::GroupHint(section.group);
                        const std::size_t lang=pt?1:es?2:0;
                        std::size_t changed=0;
                        for(const auto i:section.options){
                            const auto& o=e.classic_options[i];
                            changed+=Classic::CurrentValue(o,e.classic_chosen)!=o.default_value;
                        }
                        std::wstring detail{hint[lang]};
                        if(changed)detail=std::to_wstring(changed)+(pt?L" alterada(s) · ":es?L" cambiada(s) · ":L" changed · ")+detail;
                        rows.push_back({Kind::Open,std::wstring{name[lang]},std::move(detail),std::to_wstring(section.options.size())});
                        break;}
                    case ClassicRow::RestoreOptions:
                        rows.push_back({Kind::Open,pt?L"Voltar ao padrão":es?L"Volver a los de siempre":L"Back to default",
                            pt?L"Todas as opções do emulador como eram no início":es?L"Todas las opciones como al principio":L"Every emulator setting as it first was",{}});
                        break;
                    case ClassicRow::NoOptions:
                        rows.push_back({Kind::Value,pt?L"Opções do emulador":es?L"Opciones del emulador":L"Emulator options",
                            pt?L"Abra um jogo deste console uma vez para ver as opções aqui":es?L"Abre un juego de esta consola una vez para verlas aquí":L"Open a game of this console once to see them here",{}});
                        break;
                    }
                }
            }else if(e.pane==EngineSettingsPane::ClassicOptions){
                // One group's settings, in Arara's words where it names them (classic_option_guide.h).
                const auto sections=Classic::Guide::Sections(e.classic_options);
                const std::size_t lang=pt?1:es?2:0;
                if(e.classic_section<sections.size())
                    for(const auto i:sections[e.classic_section].options){
                        const auto& option=e.classic_options[i];
                        const auto& value=Classic::CurrentValue(option,e.classic_chosen);
                        std::wstring label;
                        for(const auto& [v,text]:option.values)
                            if(v==value){label=Classic::Guide::ValueLabel(Utf8ToUtf16(text.empty()?v:text),static_cast<int>(lang));break;}
                        std::wstring title=Utf8ToUtf16(option.label.empty()?option.key:option.label),hint=Utf8ToUtf16(option.info);
                        if(const auto* entry=Classic::Guide::Find(option.key)){
                            const std::array<std::wstring_view,3> names{entry->en,entry->pt,entry->es},hints{entry->hint_en,entry->hint_pt,entry->hint_es};
                            title=names[lang];
                            if(!hints[lang].empty())hint=hints[lang];
                        }
                        rows.push_back({Kind::Choice,std::move(title),value==option.default_value?std::move(hint):std::wstring{pt?L"Alterado":es?L"Cambiado":L"Changed"},std::move(label)});
                    }
                if(rows.empty())rows.push_back({Kind::Value,pt?L"Nada neste grupo":es?L"Nada en este grupo":L"Nothing in this group",{},{}});
            }else if(e.pane==EngineSettingsPane::ClassicButtons&&e.classic<Classic::Systems.size()){
                const auto& info=Classic::Systems[e.classic];
                const auto names=Classic::ButtonNames(info.system,e.classic_wii);
                const auto base=ClassicDefaultButtons(e);
                for(std::size_t i=0;i<Classic::MappedButtons.size();++i)
                    rows.push_back({Kind::Choice,std::wstring{names[i]},
                        e.classic_buttons.xbox[i]==base.xbox[i]?std::wstring{}:std::wstring{pt?L"Alterado":es?L"Cambiado":L"Changed"},
                        std::wstring{Classic::XboxName(e.classic_buttons.xbox[i])}});
                rows.push_back({Kind::Choice,pt?L"Acelerar":es?L"Acelerar":L"Faster",
                    pt?L"Cada toque acelera mais, até 4x, e depois volta ao normal":es?L"Cada toque acelera más, hasta 4x, y luego vuelve a la normal":
                       L"Each press faster, up to 4x, then back to normal",std::wstring{Classic::XboxName(e.classic_buttons.faster)}});
                const bool rewind=Classic::RewindSupported(info.system);
                rows.push_back({Kind::Choice,pt?L"Voltar no tempo":es?L"Retroceder":L"Rewind",
                    rewind?(pt?L"Segure para voltar alguns segundos":es?L"Mantén para volver unos segundos":L"Hold to go back a few seconds"):
                           (pt?L"Não neste console: o momento do jogo é grande demais":es?L"No en esta consola: el momento del juego es demasiado grande":
                               L"Not on this console: its moments are too big"),
                    rewind?std::wstring{Classic::XboxName(e.classic_buttons.rewind)}:std::wstring{L"—"}});
                rows.push_back({Kind::Open,pt?L"Voltar ao padrão":es?L"Volver a los de siempre":L"Back to default",
                    pt?L"Todos os botões como eram no início":es?L"Todos los botones como al principio":L"Every button as it first was",{}});
            }else{
                rows.push_back({Kind::Open,L"Nintendo Switch",{},L"Eden"});
                rows.push_back({Kind::Open,L"PlayStation 2",{},L"XBSX2"});
                rows.push_back({Kind::Open,L"Xbox 360",{},L"Xenia"});
                rows.push_back({Kind::Open,L"God of War III",{},L""});
                // The classic consoles, each with the emulator that plays it (classic_systems.h).
                for(const auto& info:Classic::Systems)
                    rows.push_back({Kind::Open,std::wstring{info.name},{},Utf8ToUtf16(info.core_name)});
                // The player's own account, for the classic consoles' achievements (classic_achievements.h).
                rows.push_back({Kind::Open,L"RetroAchievements",
                                e.ra_user.empty()?(pt?L"Opcional: conquistas dos consoles clássicos com sua conta grátis":es?L"Opcional: logros de las consolas clásicas con tu cuenta gratuita":L"Optional: classic consoles' achievements with your free account"):
                                                  (pt?L"Conquistas dos clássicos no seu perfil. Direita: hardcore. A: sair da conta":es?L"Logros de las clásicas en tu perfil. Derecha: hardcore. A: cerrar sesión":L"Classic achievements on your profile. Right: hardcore. A: sign out"),
                                e.ra_busy?(pt?L"Entrando…":es?L"Entrando…":L"Signing in…"):e.ra_user.empty()?(pt?L"Sem conta":es?L"Sin cuenta":L"Not signed in"):
                                    Utf8ToUtf16(e.ra_user)+(e.ra_hardcore?L" · Hardcore":L"")});
            }
        } else if (category == HomeGraphics) {
            // The sections, or the open one's rows (graphics_page.h).
            const auto section = view.graphics.open ? view.graphics.cursor.section : std::nullopt;
            if (!section) {
                for (const GraphicsSection entry : GraphicsSections(false))
                    rows.push_back({Kind::Open, std::wstring{Tr(GraphicsSectionTitle(entry))},
                                    std::wstring{Tr(GraphicsSectionHint(entry))}, {}});
                return rows;
            }
            for (const GraphicsRow row : GraphicsSectionRows(*section, false)) {
                const auto& settings = view.graphics.settings;
                SettingsRow item{Kind::Choice, std::wstring{Tr(GraphicsRowTitle(row))}, GraphicsRowHint(row),
                                 GraphicsRowValue(settings, row)};
                if (row == GraphicsRow::FrameGen) { item.kind = Kind::Toggle; item.on = settings.frame_gen; }
                if (row == GraphicsRow::AsyncRecord) { item.kind = Kind::Toggle; item.on = settings.async_record; }
                if (row == GraphicsRow::CpuWriteQueue) { item.kind = Kind::Toggle; item.on = settings.cpu_write_queue; }
                if (row == GraphicsRow::GpuFastPaths) { item.kind = Kind::Toggle; item.on = settings.gpu_fast_paths; }
                if (row == GraphicsRow::FixedCoreMap) { item.kind = Kind::Toggle; item.on = settings.fixed_core_map; }
                rows.push_back(std::move(item));
            }
        } else if (category == HomeControllers && !view.controller_panel) {
            // Settings > Controls (engine_settings.h, ControlsRows): the assistant, then each platform's buttons.
            const auto tag=I18n::CurrentUiLanguage().tag;
            const bool pt=tag.starts_with(L"pt"),es=tag.starts_with(L"es");
            const std::wstring buttons=pt?L"Botões":es?L"Botones":L"Buttons";
            for(const auto& at:ControlsRows()){
                switch(at.kind){
                case ControlsRow::Switch:
                    rows.push_back({Kind::Open,L"Nintendo Switch",pt?L"Controle, teclado, giroscópio e mais":es?L"Mando, teclado, giroscopio y más":L"Controller, keyboard, gyro and more",L"Eden"});
                    break;
                case ControlsRow::Ps2:
                    rows.push_back({Kind::Open,L"PlayStation 2",pt?L"Botões dos controles 1 e 2":es?L"Botones de los mandos 1 y 2":L"Buttons of controllers 1 and 2",L"XBSX2"});
                    break;
                case ControlsRow::Classic:{
                    const auto& info=Classic::Systems[at.console];
                    const std::wstring name=info.system==Classic::System::GameCube?std::wstring{at.wii?L"Wii":L"GameCube"}:std::wstring{info.name};
                    rows.push_back({Kind::Open,name,buttons,Utf8ToUtf16(info.core_name)});
                    break;
                }
                case ControlsRow::Assistant:
                    rows.push_back({Kind::Open,pt?L"Assistente de configuração":es?L"Asistente de configuración":L"Setup assistant",
                                    pt?L"Arquivos, BIOS e jogos, passo a passo":es?L"Archivos, BIOS y juegos, paso a paso":L"Files, BIOS and games, step by step",{}});
                    break;
                }
            }
        } else if (category == HomeControllers) {
            if (view.controller_section == 0) {
                // As the controller panel: device, type, A/B/X/Y, dead zone, keyboard, controller mapping,
                // then the entries of the sections.
                const auto& options = view.options;
                const auto& panel = view.panel;
                const auto label = ControllerLabel(panel.devices, options.controller_id);
                rows.push_back({Kind::Open, std::wstring{Tr(T::ControllerDevice)}, {},
                                options.controller_id.empty() ? I18n::Format(T::AutomaticValue, {label}) : label});
                rows.push_back({Kind::Choice, std::wstring{Tr(T::ControllerSeenAs)}, {},
                                std::wstring{Tr(ControllerStyleText(options.style))}});
                const auto active = SelectController(panel.devices, options.controller_id);
                if (active && panel.devices[*active].bindings) {
                    rows.push_back({Kind::Value, std::wstring{Tr(T::FaceButtons)}, {},
                                    std::wstring{Tr(T::FaceButtonsMapped)}});
                } else if (active && panel.devices[*active].nintendo) {
                    rows.push_back({Kind::Value, std::wstring{Tr(T::FaceButtons)}, {},
                                    std::wstring{Tr(T::NintendoFaceButtons)}});
                } else {
                    SettingsRow face{Kind::Segments, std::wstring{Tr(T::FaceButtons)}};
                    face.segments = {std::wstring{Tr(T::ByLetter)}, std::wstring{Tr(T::ByPosition)}};
                    face.on_segment = options.swap_face_buttons ? 1 : 0;
                    rows.push_back(std::move(face));
                }
                // The dead zone's three steps (library_session_pages.cpp, Zone).
                SettingsRow zone{Kind::Segments, std::wstring{Tr(T::DeadZone)}};
                zone.segments = {L"8%", L"12%", L"18%"};
                zone.on_segment = options.deadzone < 0.10f ? 0 : options.deadzone < 0.15f ? 1 : 2;
                rows.push_back(std::move(zone));
                rows.push_back({Kind::Open, std::wstring{Tr(T::SetUpKeyboard)}});
                rows.push_back({Kind::Open, std::wstring{Tr(T::SetUpPadMap)}});
            }
            // The sections' entries on the main page, or one section's rows (controller_sections.h);
            // every section but the gyro's can also be a game's own from its in-game menu.
            const auto& options = view.options;
            const auto& stick = options.right_stick;
            const bool mouse = MousePresent();
            const auto mouse_use = MouseUseOf(options.motion_source, stick.mouse);
            const auto percent = [](int value) { return std::to_wstring(value) + L"%"; };
            const auto toggle = [&](T title, bool on) {
                SettingsRow row{Kind::Toggle, std::wstring{Tr(title)}};
                row.on = on;
                row.value = std::wstring{Tr(on ? T::Yes : T::No)};
                rows.push_back(std::move(row));
            };
            const auto choice = [&](T title, std::wstring value) {
                rows.push_back({Kind::Choice, std::wstring{Tr(title)}, {}, std::move(value)});
            };
            switch (view.controller_section) {
            case 0: {
                // The sections' entries, each with what it holds now.
                std::wstring right = percent(stick.stick_sensitivity);
                if (stick.invert_x) right += L" · " + std::wstring{Tr(T::InvertedXShort)};
                if (stick.invert_y) right += L" · " + std::wstring{Tr(T::InvertedYShort)};
                rows.push_back({Kind::Open, std::wstring{Tr(T::RightStickPage)}, {}, std::move(right)});
                rows.push_back({Kind::Open, std::wstring{Tr(T::MousePage)},
                                mouse ? std::wstring{} : std::wstring{Tr(T::MouseNotConnected)},
                                std::wstring{Tr(MouseUseName(mouse_use))}});
                rows.push_back({Kind::Open, std::wstring{Tr(T::RumbleRow)}, {},
                                options.rumble.on ? percent(options.rumble.strength) : std::wstring{Tr(T::No)}});
                rows.push_back({Kind::Open, std::wstring{Tr(T::GyroPage)}, std::wstring{Tr(T::GyroTurnOnInGame)},
                                GyroSourceName(options.motion_source)});
                rows.push_back({Kind::Open, std::wstring{Tr(T::DsuPage)}, {}, DsuSummaryText(DsuClient::Status())});
                break;
            }
            case SectionDsu: {
                // Search and Add, then each server with its pads under it (controller_sections.h).
                const DsuStatus dsu = DsuClient::Status();
                rows.push_back({Kind::Open, std::wstring{Tr(T::DsuSearchRow)}, DsuSearchHint(dsu), DsuSearchValue(dsu)});
                rows.push_back({Kind::Open, std::wstring{Tr(T::DsuAddRow)}, std::wstring{Tr(T::DsuAddHint)}});
                for (const DsuRowRef& ref : DsuRows(dsu)) {
                    const DsuServerStatus& server = dsu.servers[ref.server];
                    if (!ref.pad) {
                        SettingsRow row{Kind::Value, server.address, DsuServerHint(server), DsuServerStateText(server)};
                        row.warning = server.state == DsuServerState::Lost;
                        rows.push_back(std::move(row));
                        continue;
                    }
                    const DsuPadStatus& pad = server.pads[*ref.pad];
                    rows.push_back({Kind::Choice, L"    " + DsuPadName(pad), DsuPadHint(pad), DsuAssignText(pad)});
                }
                break;
            }
            case SectionRightStick:
                toggle(T::RightStickInvertX, stick.invert_x);
                toggle(T::RightStickInvertY, stick.invert_y);
                choice(T::RightStickSensitivity, percent(stick.stick_sensitivity));
                break;
            case SectionMouse: {
                SettingsRow use{Kind::Segments, std::wstring{Tr(T::MouseUseTitle)},
                                std::wstring{!mouse ? Tr(T::MouseNotConnected) :
                                             mouse_use == MouseUse::Gyro ? Tr(T::MouseUseGyroHint) : std::wstring_view{}}};
                use.segments = {std::wstring{Tr(T::MouseUseOff)}, std::wstring{Tr(T::GyroStickRight)},
                                std::wstring{Tr(T::GyroPage)}};
                use.on_segment = static_cast<std::size_t>(mouse_use);
                rows.push_back(std::move(use));
                choice(T::MouseSensitivity, percent(stick.mouse_sensitivity));
                break;
            }
            case SectionRumble:
                toggle(T::RumbleRow, options.rumble.on);
                rows.back().hint = std::wstring{Tr(T::RumbleHint)};
                choice(T::RumbleStrengthRow, percent(options.rumble.strength));
                break;
            default: {
                const bool mouse_gyro = options.motion_source == MotionSource::Mouse;
                const bool phone_gyro = options.motion_source == MotionSource::Phone;
                SettingsRow source{Kind::Segments, std::wstring{Tr(T::GyroStickRow)},
                                   std::wstring{Tr(phone_gyro  ? T::GyroSourcePhoneHint :
                                                   !mouse_gyro ? T::GyroStickHint :
                                                   mouse ? T::GyroSourceMouseHint : T::MouseNotConnected)}};
                source.segments = {std::wstring{Tr(T::GyroStickRight)}, std::wstring{Tr(T::GyroStickLeft)},
                                   std::wstring{Tr(T::MousePage)}, std::wstring{Tr(T::GyroPhone)}};
                source.on_segment = static_cast<std::size_t>(options.motion_source);
                rows.push_back(std::move(source));
                if (phone_gyro) {
                    // Which DSU pad moves it, live.
                    const DsuStatus dsu = DsuClient::Status();
                    rows.push_back({Kind::Choice, std::wstring{Tr(T::GyroDsuPadRow)}, GyroDsuPadHint(dsu),
                                    GyroDsuPadText(dsu)});
                    break;
                }
                rows.push_back({Kind::Choice, std::wstring{Tr(T::GyroShakeRow)}, std::wstring{Tr(T::GyroShakeHint)},
                                ShakeButtonName(options.motion_shake, options.motion_source)});
                if (mouse_gyro) choice(T::MouseSensitivity, percent(stick.mouse_sensitivity));
                break;
            }
            }
        } else {
            const auto& status = view.configuration.status;
            rows.push_back({Kind::Open, std::wstring{Tr(T::AddGamesFolder)}});
            if(SwitchFiles(view.configuration)){
                SettingsRow keys{Kind::Open, std::wstring{Tr(T::ImportKeys)}, {}, KeysValue(status)};
                keys.warning = !status.keys_ready;
                rows.push_back(std::move(keys));
                rows.push_back({Kind::Open, std::wstring{Tr(T::ImportFirmware)}, {}, FirmwareValue(status)});
                rows.push_back({Kind::Open, std::wstring{Tr(T::ContentUpdates)}});
                rows.push_back({Kind::Open, std::wstring{Tr(T::ContentDlc)}});
            }
            const auto& network = view.configuration.network;
            rows.push_back({Kind::Open, std::wstring{Tr(T::NetworkConnection)},
                network.running ? std::wstring{winrt::to_hstring(network.url)} : std::wstring{Tr(T::NetworkStopped)},
                std::wstring{Tr(network.running ? T::Open : T::NetworkStart)}});
            const auto& addresses = view.configuration.network_addresses;
            const auto adapter = view.configuration.network_selected;
            // A 169.254 address means the router gave none: phones cannot reach it, so it warns.
            const bool link_local = !addresses.empty() && addresses[adapter].link_local;
            SettingsRow address{Kind::Open, std::wstring{Tr(T::NetworkAdapter)},
                addresses.empty() ? std::wstring{Tr(T::NetworkUnavailable)} :
                    std::wstring{winrt::to_hstring(addresses[adapter].name)} +
                    (link_local ? L" · " + std::wstring{Tr(T::NetworkLinkLocal)} : std::wstring{}),
                addresses.empty() ? std::wstring{} : std::wstring{winrt::to_hstring(addresses[adapter].ipv4)}};
            address.warning = addresses.empty() || link_local;
            rows.push_back(std::move(address));
            rows.push_back({Kind::Open, std::wstring{Tr(T::NetworkCode)},
                std::wstring{Tr(!network.running ? T::NetworkStopped : network.paired ? T::NetworkPaired :
                    network.code_expired ? T::NetworkCodeExpired : T::NetworkCodeHint)},
                network.running && !network.code_expired ? std::wstring{winrt::to_hstring(network.code)} : std::wstring{L"—"}});
            for (const auto& source : status.sources)
                rows.push_back({Kind::Open, I18n::Format(T::RemoveFolder, {source.name})});
        }
        return rows;
    }
    static constexpr float SettingsListX = LibraryLayout::Margin, SettingsListWidth = 360;
    static constexpr float SettingsListTop = 132, SettingsListStride = 66, SettingsListHeight = 58;
    static constexpr float SettingsPaneX = SettingsListX + SettingsListWidth + 40;
    static constexpr float SettingsPaneWidth = 1280 - LibraryLayout::Margin - SettingsPaneX;
    static constexpr float SettingsRowsTop = 226, SettingsRowStride = 58, SettingsRowHeight = 52;
    static constexpr std::size_t SettingsVisibleRows = 7;
    /// The code spaced out so it reads at a distance, as the browser asks for it.
    static std::wstring PortalDigits(const std::string& code) {
        std::wstring digits;
        for (const char c : code) { if (!digits.empty()) digits += L"  "; digits += static_cast<wchar_t>(c); }
        return digits;
    }
    /// The portal screen, laid out like the update page: the address and the code in the card at
    /// the left, the two actions as rows at the right with the focused one explained underneath.
    void DrawNetworkConnection(const ConfigurationPanel& configuration) {
        using namespace LibraryLayout;
        const auto& network = configuration.network;
        Type(Tr(T::NetworkConnection), TypeRole::HeadlineLarge, Margin, 40, 800, Palette::Text);
        Round(Margin, 92, 1280 - 2 * Margin, 1, 0, 0xffffff, 0.09f);
        constexpr float card_x = Margin, card_y = 112, card_w = 660, card_h = 330, inner = card_x + 28, inner_w = card_w - 56;
        Card(card_x, card_y, card_w, card_h);
        Type(Upper(Tr(T::UpdateGuideAddress)), TypeRole::Caps, inner, card_y + 24, inner_w, Palette::TextSecondary);
        Type(winrt::to_hstring(network.url).c_str(), TypeRole::HeadlineMedium, inner, card_y + 50, inner_w, Palette::Text);
        Round(inner, card_y + 106, inner_w, 1, 0.5f, Palette::Graphite);
        Type(Upper(Tr(T::NetworkCodeLabel)), TypeRole::Caps, inner, card_y + 128, inner_w, Palette::TextSecondary);
        if (network.running && !network.code_expired && network.code.size() == 4) {
            D2D1_MATRIX_3X2_F transform;
            target->GetTransform(&transform);
            // Hero is 56px at the reference resolution: 84px here, centred in the card.
            const float center = card_x + card_w / 2, top = card_y + 156;
            target->SetTransform(D2D1::Matrix3x2F::Scale(1.5f, 1.5f, D2D1::Point2F(center, top)) * transform);
            Type(PortalDigits(network.code), TypeRole::Hero, inner, top, inner_w, Palette::Text, 1, TextAlign::Center);
            target->SetTransform(transform);
        } else {
            Type(Tr(network.paired ? T::NetworkPaired : T::NetworkCodeExpired), TypeRole::HeadlineMedium, inner,
                 card_y + 180, inner_w, Palette::Text, 1, TextAlign::Center);
        }
        const bool problem = !configuration.notice.empty();
        Type(problem ? std::wstring_view{configuration.notice} : Tr(T::NetworkCodeHint), TypeRole::Body, inner,
             card_y + 270, inner_w, problem ? Palette::Warning : Palette::TextSecondary, 1, TextAlign::Center, 2);
        // Under the card: what the browser is sending, with its bar.
        std::wstring progress;
        float fraction = 0;
        const auto& transfer = network.transfer;
        const auto& system = network.system;
        if (system.busy) {
            const auto& file = system.file;
            // Keys and firmware have their own phases; the NSP wording does not apply here.
            progress = system.phase == "receiving" && file.busy ? I18n::Format(T::NetworkUploading,
                {winrt::to_hstring(file.name).c_str(), std::to_wstring(file.received >> 20), std::to_wstring(file.length >> 20)}) :
                std::wstring{Tr(system.phase == "receiving" ? T::SystemWaiting :
                                system.phase == "review" ? T::SystemReviewReady :
                                system.phase == "failed" ? T::ImportFailedKept :
                                system.phase == "commit_pending" || system.phase == "publishing" ? T::SystemInstalling :
                                T::SystemValidating)};
            progress += L" · " + std::to_wstring(system.completed) + L" / " + std::to_wstring(system.count);
            fraction = file.length ? static_cast<float>(static_cast<double>(file.received) / file.length) : 0;
        } else if (transfer.busy) {
            progress = transfer.phase == "receiving" ? I18n::Format(T::NetworkUploading,
                {winrt::to_hstring(transfer.name).c_str(), std::to_wstring(transfer.received >> 20), std::to_wstring(transfer.length >> 20)}) :
                std::wstring{Tr(T::NetworkValidating)};
            fraction = transfer.length ? static_cast<float>(static_cast<double>(transfer.received) / transfer.length) : 0;
        }
        if (!progress.empty()) {
            const float y = card_y + card_h + 32;
            Round(card_x, y, card_w, 10, 5, Palette::Graphite);
            if (fraction > 0) Round(card_x, y, card_w * std::clamp(fraction, 0.0f, 1.0f), 10, 5, Palette::Accent);
            Type(progress, TypeRole::Body, card_x, y + 20, card_w, Palette::TextSecondary, 1, TextAlign::Leading, 2);
        } else {
            Type(Tr(T::NetworkOpenHint), TypeRole::Body, card_x, card_y + card_h + 28, card_w, Palette::TextHint, 1,
                 TextAlign::Leading, 2);
        }
        if (network.paired) {
            const auto paired = Tr(T::NetworkPaired);
            const float width = MeasureType(paired, TypeRole::Label);
            Round(1280 - Margin - width - 18, FooterTop + 26, 8, 8, 4, Palette::Accent);
            Type(paired, TypeRole::Label, 1280 - Margin - 400, FooterTop + 20, 400, Palette::TextSecondary, 1,
                 TextAlign::Trailing);
        }
        // The rows (network_action 1 and 2; 0 is going back).
        const std::array<std::pair<T, T>, 2> rows{{{T::NetworkCode, T::NetworkCodeRowHint}, {T::NetworkStop, T::NetworkStopRowHint}}};
        constexpr float rows_x = 780, rows_w = 1280 - Margin - rows_x;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            const bool focused = configuration.network_action == i + 1;
            const float y = card_y + static_cast<float>(i) * 64;
            if (focused) FocusGlow(rows_x, y, rows_w, 54, 14, 1);
            Round(rows_x, y, rows_w, 54, 14, focused ? Palette::RowActive : Palette::Surface);
            Outline(rows_x + 0.5f, y + 0.5f, rows_w - 1, 53, 13.5f, 0xffffff,
                    focused ? 0.18f : 0.06f);
            if (focused) Round(rows_x + 4, y + 10, 3, 34, 1.5f, Palette::Accent);
            Type(Tr(rows[i].first), TypeRole::LabelLarge, rows_x + 20, y + 17, rows_w - 58, Palette::Text);
            Chevron(rows_x + rows_w - 21, y + 27, focused ? Palette::Text : Palette::TextSecondary);
            AddHit(rows_x, y, rows_w, 54, LibraryHit::NetworkAction, i + 1);
        }
        if (configuration.network_action >= 1 && configuration.network_action <= rows.size())
            Type(Tr(rows[configuration.network_action - 1].second), TypeRole::Body, rows_x + 4,
                 card_y + static_cast<float>(rows.size()) * 64 + 8, rows_w - 8, Palette::TextSecondary, 1, TextAlign::Leading, 5);
        const float y = FooterTop + 12;
        float x = Margin;
        x += ControlPrompt(Navigation::Play, Tr(T::Select), x, y);
        const auto back = Tr(T::UpdaterBack);
        AddHit(x - 4, y - 6, PromptWidth(Navigation::Back, back) - 20, 44, LibraryHit::NetworkAction, 0);
        ControlPrompt(Navigation::Back, back, x, y);
    }
    /// The guided app update: where to point a browser and its code at the left, the three steps
    /// at the right over the warning that keeps the user's data. Laid out like the portal screen.
    void DrawUpdateGuide(const ConfigurationPanel& configuration, const Updates::Snapshot& update) {
        const auto& network = configuration.network;
        const bool code = network.running && !network.code_expired && network.code.size() == 4;
        Type(L"J A D Y X", TypeRole::HeadlineSmall, 80, 44, 400, Palette::Text);
        const std::wstring installed{winrt::to_hstring(Updates::FormatVersion(update.installed))};
        const std::wstring incoming = update.release ?
            std::wstring{winrt::to_hstring(Updates::FormatVersion(update.release->version))} : installed;
        if (network.paired) {
            const float width = MeasureType(Tr(T::NetworkPaired), TypeRole::LabelLarge);
            Round(1200 - width - 18, 58, 8, 8, 4, Palette::Accent);
            Type(Tr(T::NetworkPaired), TypeRole::LabelLarge, 720, 52, 480, Palette::TextHint, 1, TextAlign::Trailing);
        } else {
            Type(installed + L"  \u2192  " + incoming, TypeRole::LabelLarge, 720, 52, 480, Palette::TextHint, 1,
                 TextAlign::Trailing);
        }
        Type(I18n::Format(T::UpdateGuideTitle, {incoming}), TypeRole::HeadlineLarge, 80, 96, 1120, Palette::Text);
        Type(Tr(T::UpdateGuideIntro), TypeRole::BodyLarge, 80, 150, 1120, Palette::TextSecondary);
        // The address and the code, drawn as large as the portal screen draws them.
        constexpr float card_x = 80, card_y = 200, card_w = 560, card_h = 330, inner = card_x + 28, inner_w = card_w - 56;
        Card(card_x, card_y, card_w, card_h, 20);
        Type(Upper(Tr(T::UpdateGuideAddress)), TypeRole::Caps, inner, card_y + 24, inner_w, Palette::TextSecondary);
        const std::wstring url = network.running ? std::wstring{winrt::to_hstring(network.url)} : std::wstring{L"\u2014"};
        Type(url, TypeRole::HeadlineMedium, inner, card_y + 50, inner_w, Palette::Text);
        Round(inner, card_y + 106, inner_w, 1, 0.5f, Palette::Graphite);
        Type(Upper(Tr(T::NetworkCodeLabel)), TypeRole::Caps, inner, card_y + 128, inner_w, Palette::TextSecondary);
        if (code) {
            D2D1_MATRIX_3X2_F transform;
            target->GetTransform(&transform);
            // Hero is 56px at the reference resolution: 84px here, centred in the card.
            const float center = card_x + card_w / 2, top = card_y + 156;
            target->SetTransform(D2D1::Matrix3x2F::Scale(1.5f, 1.5f, D2D1::Point2F(center, top)) * transform);
            Type(PortalDigits(network.code), TypeRole::Hero, inner, top, inner_w, Palette::Text, 1, TextAlign::Center);
            target->SetTransform(transform);
        } else {
            Type(Tr(network.paired ? T::NetworkPaired : network.running ? T::NetworkCodeExpired : T::NetworkStopped),
                 TypeRole::HeadlineMedium, inner, card_y + 180, inner_w, Palette::Text, 1, TextAlign::Center);
        }
        const bool problem = !configuration.notice.empty();
        Type(problem ? std::wstring_view{configuration.notice} : Tr(T::NetworkCodeHint), TypeRole::Body, inner,
             card_y + 270, inner_w, problem ? Palette::Warning : Palette::TextSecondary, 1, TextAlign::Center, 2);
        // The steps: the done and current ones lit, the rest waiting.
        constexpr float steps_x = 680, steps_w = 520;
        const std::array<std::pair<T, T>, 3> steps{{{T::UpdateGuideConnect, T::UpdateGuideConnectBody},
            {T::UpdateGuideDownload, T::UpdateGuideDownloadBody}, {T::UpdateGuidePortal, T::UpdateGuidePortalBody}}};
        const std::size_t current = network.paired ? 1 : 0;
        for (std::size_t i = 0; i < steps.size(); ++i) {
            const float y = card_y + 8 + static_cast<float>(i) * 84;
            const bool lit = i <= current;
            if (i + 1 < steps.size())
                Round(steps_x + 17, y + 44, 2, 36, 1, i < current ? Palette::Accent : Palette::Graphite);
            if (i == current) FocusGlow(steps_x, y, 36, 36, 18, 1);
            Round(steps_x, y, 36, 36, 18, lit ? Palette::Accent : Palette::Surface);
            Type(std::to_wstring(i + 1), TypeRole::LabelLarge, steps_x, y + 8, 36,
                 lit ? Palette::OnAccent : Palette::TextSecondary, 1, TextAlign::Center);
            Type(Tr(steps[i].first), TypeRole::LabelLarge, steps_x + 56, y + 2, steps_w - 56,
                 lit ? Palette::Text : Palette::TextHint);
            Type(Tr(steps[i].second), TypeRole::Body, steps_x + 56, y + 28, steps_w - 56, Palette::TextSecondary, 1,
                 TextAlign::Leading, 2);
        }
        Round(steps_x, card_y + card_h - 66, steps_w, 66, 14, Palette::Warning, 0.12f);
        Type(Tr(T::UpdateGuideWarning), TypeRole::Body, steps_x + 20, card_y + card_h - 56, steps_w - 40,
             Palette::Warning, 1, TextAlign::Leading, 2);
        const std::array<T, 3> labels{T::UpdaterBack, T::NetworkCode, T::NetworkStop};
        for (size_t i = 0; i < labels.size(); ++i) {
            const float x = 80 + static_cast<float>(i) * 380;
            const bool focused = configuration.network_action == i;
            if (focused) FocusGlow(x, 594, 360, 60, 14, 1);
            Round(x, 594, 360, 60, 14, focused ? Palette::Accent : Palette::Surface);
            Type(Tr(labels[i]), TypeRole::LabelLarge, x + 14, 614, 332,
                 focused ? Palette::OnAccent : Palette::Text, 1, TextAlign::Center);
            AddHit(x, 594, 360, 60, LibraryHit::NetworkAction, i);
        }
        ControlPrompt(Navigation::Play, Tr(T::Select), 80, 662);
        ControlPrompt(Navigation::Back, Tr(T::Back), 400, 662);
    }
    /// The Online tab, in two columns. At the left, what concerns this console: the connection
    /// (its state, the room's people and the nickname they see) over a card with two modes (Y, or a
    /// press on its switch): the direct join (address, port, password and the join/leave button) or
    /// the hosted room (name, players and port, password and the create/close button). At the
    /// right, the public rooms to pick from, or how friends reach the hosted room.
    static constexpr float OnlineLeftX = LibraryLayout::Margin, OnlineLeftWidth = 500;
    static constexpr float OnlineRightX = OnlineLeftX + OnlineLeftWidth + 28;
    static constexpr float OnlineRightWidth = 1280 - LibraryLayout::Margin - OnlineRightX;
    static constexpr float OnlineTop = 104, OnlineBottom = 644;
    static constexpr float OnlineListTop = 168, OnlineRoomStride = 66, OnlineRoomHeight = 60;
    static constexpr std::size_t OnlineVisibleRooms = 7;
    void DrawOnline(const LibraryView& view, Tween::Clock::time_point now) {
        (void)now;
        const auto& page = view.online;
        if (page.nextendo) {
            DrawNextendo(view);
            return;
        }
        const auto& status = page.status;
        const bool in_rooms = OnlineInRooms(page);
        const auto user = view.system.settings.user_name.empty() ? std::wstring_view{DefaultUserName}
                                                                  : std::wstring_view{view.system.settings.user_name};
        // A row of the left column, and the card's main button (OnlineField, OnlineButton).
        const auto field = [&](std::size_t row, UiIcon icon, T label, const std::wstring& value, bool placeholder,
                               float x, float y, float w) {
            const bool focused = page.host ? page.host_selected == row : !in_rooms && page.selected == row;
            OnlineField(focused, icon, Tr(label), value, placeholder, x, y, w,
                        page.host ? LibraryHit::OnlineHostRow : LibraryHit::OnlineRow, row);
        };
        const auto button = [&](bool focused, T label, float bx, float by, float bw, LibraryHit hit, std::size_t row) {
            OnlineButton(focused, Tr(label), bx, by, bw, hit, row);
        };
        const bool hosting = OnlineHosting(status);
        const float lx = OnlineLeftX, lw = OnlineLeftWidth;
        // The connection.
        {
            const float y = OnlineTop, h = 212;
            Round(lx, y, lw, h, 18, Palette::Surface, 0.86f);
            Outline(lx + 0.5f, y + 0.5f, lw - 1, h - 1, 18, 0xffffff, 0.06f);
            DrawNetworkSwitch(page, lx + 16, y + 14);
            // The state as a lit dot and a word, top right: white inside a room, amber when the
            // last attempt failed, grey otherwise.
            const bool joined = status.phase == Online::Phase::Joined;
            const bool failed = status.phase == Online::Phase::Idle && status.failure != Online::Failure::None;
            const bool busy = status.phase == Online::Phase::Joining || status.phase == Online::Phase::Leaving;
            const unsigned state_color = joined ? Palette::Text : failed ? Palette::Warning : Palette::TextSecondary;
            const std::wstring state{Tr(joined ? (hosting ? T::OnlineHosting : T::OnlineConnected) : busy ? (status.phase == Online::Phase::Joining
                                                                                  ? T::OnlineConnecting : T::OnlineLeaving)
                                                                    : T::OnlineNotConnected)};
            const float state_w = MeasureType(state, TypeRole::Label) + 2;
            const float state_x = lx + lw - 24 - state_w;
            Type(state, TypeRole::Label, state_x, y + 22, state_w, state_color);
            Round(state_x - 16, y + 26, 8, 8, 4, state_color, joined || failed ? 1.0f : 0.6f);
            // The headline: where the console is, or is going.
            std::wstring headline;
            if (joined || status.phase == Online::Phase::Leaving)
                headline = OnlineWiden(status.room_name.empty() ? status.address : status.room_name);
            else if (status.phase == Online::Phase::Joining && hosting)
                headline = OnlineWiden(OnlineRoomName(page, user));
            else if (status.phase == Online::Phase::Joining)
                headline = OnlineWiden(status.address) + L":" + std::to_wstring(status.port);
            else
                headline = std::wstring{Tr(T::OnlineNotConnected)};
            Type(headline, TypeRole::HeadlineMedium, lx + 24, y + 46, lw - 48, Palette::Text);
            // Under it, who is there; or why the last attempt failed; or what this tab is for.
            if (joined) {
                std::wstring people = I18n::Format(T::OnlinePlayers, {std::to_wstring(status.members.size()),
                                                                      status.slots ? std::to_wstring(status.slots)
                                                                                   : std::wstring{L"—"}});
                std::wstring names;
                for (const auto& member : status.members) {
                    if (!names.empty()) names += L", ";
                    names += OnlineWiden(member.nickname);
                }
                if (!names.empty()) people += L"  ·  " + names;
                Type(people, TypeRole::Body, lx + 24, y + 88, lw - 48, Palette::TextHint, 1, TextAlign::Leading, 2);
            } else if (failed) {
                Type(Tr(OnlineFailureText(status.failure)), TypeRole::Body, lx + 24, y + 88, lw - 48, Palette::Warning,
                     1, TextAlign::Leading, 2);
            } else if (page.nx.preferences.use_nextendo) {
                // Nextendo is the network in use: say why joining and hosting are refused.
                Type(Tr(T::NxRoomsPaused), TypeRole::Body, lx + 24, y + 88, lw - 48, Palette::Warning, 1,
                     TextAlign::Leading, 2);
            } else {
                Type(Tr(T::OnlineSubtitle), TypeRole::Body, lx + 24, y + 88, lw - 48, Palette::TextSecondary, 1,
                     TextAlign::Leading, 2);
            }
            const bool own = !page.fields.nickname.empty();
            field(page.host ? OnlinePage::HostNickname : OnlinePage::Nickname, UiIcon::User, T::OnlineNickname,
                  OnlineWiden(OnlineNickname(page, user)), !own, lx + 12, y + h - 64, lw - 24);
        }
        // The second card: its caption, and at its right the switch between joining and hosting.
        const float card_y = OnlineTop + 212 + 16;
        {
            const float y = card_y, h = OnlineBottom - y;
            Round(lx, y, lw, h, 18, Palette::Surface, 0.86f);
            Outline(lx + 0.5f, y + 0.5f, lw - 1, h - 1, 18, 0xffffff, 0.06f);
            Type(Upper(Tr(page.host ? T::OnlineHostCaption : T::OnlineDirect)), TypeRole::Caps, lx + 24, y + 22, 260,
                 Palette::TextSecondary);
            const auto join_label = Tr(T::OnlineModeJoin), host_label = Tr(T::OnlineModeHost);
            const float join_w = MeasureType(join_label, TypeRole::Label) + 24;
            const float host_w = MeasureType(host_label, TypeRole::Label) + 24;
            const float sh = 30, sy = y + 14, sx = lx + lw - 16 - join_w - host_w - 8;
            Round(sx, sy, join_w + host_w + 8, sh, sh / 2, Palette::Canvas, 0.7f);
            const auto segment = [&](std::wstring_view label, float x, float w, bool active, std::size_t index) {
                if (active) Round(x, sy + 3, w, sh - 6, (sh - 6) / 2, 0xffffff, 0.16f);
                Type(std::wstring{label}, TypeRole::Label, x, sy + 6, w, active ? Palette::Text : Palette::TextSecondary,
                     1, TextAlign::Center);
                AddHit(x, sy, w, sh, LibraryHit::OnlineMode, index);
            };
            segment(join_label, sx + 4, join_w, !page.host, 0);
            segment(host_label, sx + 4 + join_w, host_w, page.host, 1);
        }
        if (page.host) {
            // The hosted room: its name, the players and the port side by side, the password.
            const float y = card_y;
            const auto& fields = page.fields;
            field(OnlinePage::HostName, UiIcon::Game, T::OnlineRoomName, OnlineWiden(OnlineRoomName(page, user)),
                  fields.room_name.empty(), lx + 12, y + 50, lw - 24);
            const float half = (lw - 24 - 8) / 2;
            field(OnlinePage::HostSlots, UiIcon::User, T::OnlineSlots, std::to_wstring(fields.slots), false, lx + 12,
                  y + 108, half);
            field(OnlinePage::HostPort, UiIcon::Settings, T::OnlinePort, std::to_wstring(fields.host_port), false,
                  lx + 12 + half + 8, y + 108, half);
            const bool no_password = page.host_password.empty();
            field(OnlinePage::HostPassword, UiIcon::Key, T::OnlinePassword,
                  no_password ? std::wstring{Tr(T::OnlinePasswordNone)} : std::wstring(page.host_password.size(), L'•'),
                  no_password, lx + 12, y + 166, lw - 24);
            button(page.host_selected == OnlinePage::HostCreate, hosting ? T::OnlineClose : T::OnlineCreate, lx + 12,
                   y + 232, lw - 24, LibraryHit::OnlineHostRow, OnlinePage::HostCreate);
            DrawOnlineShare(view, user);
            return;
        }
        // The direct join.
        {
            const float y = card_y;
            const auto& fields = page.fields;
            const bool no_address = fields.address.empty();
            field(OnlinePage::Address, UiIcon::Globe, T::OnlineAddress,
                  no_address ? std::wstring{Tr(T::OnlineAddressNone)} : fields.address, no_address, lx + 12, y + 50, lw - 24);
            // The port and the password side by side would ask for left and right; they stack.
            field(OnlinePage::Port, UiIcon::Settings, T::OnlinePort, std::to_wstring(fields.port), false, lx + 12,
                  y + 108, lw - 24);
            const bool no_password = page.password.empty();
            field(OnlinePage::Password, UiIcon::Key, T::OnlinePassword,
                  no_password ? std::wstring{Tr(T::OnlinePasswordNone)} : std::wstring(page.password.size(), L'•'),
                  no_password, lx + 12, y + 166, lw - 24);
            const bool leave = status.phase == Online::Phase::Joined || status.phase == Online::Phase::Joining;
            button(!in_rooms && page.selected == OnlinePage::Connect, leave ? T::OnlineLeave : T::OnlineJoin, lx + 12,
                   y + 232, lw - 24, LibraryHit::OnlineRow, OnlinePage::Connect);
        }
        if (OnlineChatShows(page)) {
            DrawOnlineChat(view);
            return;
        }
        // The public rooms.
        const float rx = OnlineRightX, rw = OnlineRightWidth;
        const auto& lobby = page.lobby;
        Type(Tr(T::OnlinePublicRooms), TypeRole::HeadlineMedium, rx, OnlineTop - 2, rw - 260, Palette::Text);
        std::wstring count;
        if (lobby.state == Online::LobbyState::Loading) count = Tr(T::OnlineLoading);
        else if (lobby.state == Online::LobbyState::Failed) count = Tr(T::OnlineListFailed);
        else if (lobby.state == Online::LobbyState::Ready) count = I18n::Format(T::OnlineRoomCount, {std::to_wstring(lobby.rooms.size())});
        if (lobby.state != Online::LobbyState::Loading && lobby.other_versions)
            count += (count.empty() ? L"" : L"  ·  ") +
                     I18n::Format(T::OnlineOtherVersions, {std::to_wstring(lobby.other_versions)});
        Type(count, TypeRole::Label, rx, OnlineTop + 36, rw - 260,
             lobby.state == Online::LobbyState::Failed ? Palette::Warning : Palette::TextSecondary);
        {
            // The refresh button, with the button that presses it.
            const auto label = Tr(T::OnlineRefresh);
            const auto key = PromptKey(Navigation::Rescan);
            const float bw = PillWidth(label, key.letters), bh = 40;
            const float bx = rx + rw - bw, by = OnlineTop + 2;
            PillButton(label, key.letters, key.color, bx, by, false, bh);
            AddHit(bx, by, bw, bh, LibraryHit::OnlineRefresh);
        }
        const float top = OnlineListTop, card_h = OnlineBottom - top;
        Round(rx, top, rw, card_h, 18, Palette::Surface, 0.86f);
        Outline(rx + 0.5f, top + 0.5f, rw - 1, card_h - 1, 18, 0xffffff, 0.06f);
        if (lobby.rooms.empty()) {
            // Nothing to list: one centered message, amber when the download failed.
            const bool loading = lobby.state == Online::LobbyState::Loading || lobby.state == Online::LobbyState::Empty;
            const bool failed = lobby.state == Online::LobbyState::Failed;
            const float middle = top + card_h / 2;
            Icon(UiIcon::Globe, rx + rw / 2 - 20, middle - 72, failed ? Palette::Warning : Palette::TextSecondary, 40);
            Type(Tr(loading ? T::OnlineLoading : failed ? T::OnlineListFailed : T::OnlineNoRooms), TypeRole::BodyLarge,
                 rx + 40, middle - 16, rw - 80, failed ? Palette::Warning : Palette::Text, 1, TextAlign::Center);
            if (failed)
                Type(Tr(T::OnlineRetry), TypeRole::Body, rx + 40, middle + 16, rw - 80, Palette::TextSecondary, 1,
                     TextAlign::Center, 2);
            return;
        }
        const std::size_t rooms = lobby.rooms.size();
        const std::size_t visible = std::min(rooms, OnlineVisibleRooms);
        // The list scrolls only when the focus would leave it.
        const std::size_t focus = in_rooms ? page.selected - OnlinePage::FixedRows : page.last_room;
        if (focus < online_first) online_first = focus;
        if (focus >= online_first + visible) online_first = focus - visible + 1;
        online_first = std::min(online_first, rooms - visible);
        for (std::size_t i = online_first; i < online_first + visible; ++i) {
            const auto& room = lobby.rooms[i];
            const float x = rx + 12, y = top + 12 + static_cast<float>(i - online_first) * OnlineRoomStride;
            const float w = rw - 24, h = OnlineRoomHeight;
            const bool focused = in_rooms && i == focus;
            const bool here = OnlineIsCurrentRoom(status, room);
            const bool full = room.max_players && room.players >= room.max_players;
            if (focused) {
                FocusGlow(x, y, w, h, 12, 1);
                Round(x, y, w, h, 12, 0x333537);
            } else {
                Round(x, y, w, h, 12, Palette::Canvas, here ? 0.85f : 0.55f);
            }
            if (here) Round(x, y + 14, 3, h - 28, 1.5f, Palette::Accent);
            const float alpha = in_rooms || here ? 1.0f : 0.8f;
            // The right side first: how full the room is, or that the console is in it.
            float right = x + w - 16;
            const std::wstring players = std::to_wstring(room.players) + L"/" + std::to_wstring(room.max_players);
            const std::wstring badge = here ? std::wstring{Tr(T::OnlineHere)}
                                     : full ? std::wstring{Tr(T::OnlineFull)} + L"  " + players
                                            : players;
            const float chip = MeasureType(badge, TypeRole::Label) + 24;
            right -= chip;
            Chip(badge, right, y + (h - 26) / 2, here ? Palette::Text : full ? Palette::Warning : Palette::TextHint, alpha);
            Icon(UiIcon::User, right - 26, y + (h - 18) / 2, Palette::TextSecondary, 18);
            right -= 40;
            // The ping to the room's host, coloured by how well it plays; a dash when it ignores pings.
            if (const auto ping = Online::PingLabel(room); !ping.empty()) {
                const unsigned tone = !room.ping_ms ? Palette::TextSecondary
                                    : Online::PingToneFor(*room.ping_ms) == Online::PingTone::Good ? PingGood
                                    : Online::PingToneFor(*room.ping_ms) == Online::PingTone::Fair ? Palette::Warning
                                                                                                    : PingPoor;
                const float pw = MeasureType(ping, TypeRole::Label) + 4;
                right -= pw;
                Type(ping, TypeRole::Label, right, y + (h - 16) / 2, pw, tone, alpha);
                right -= 14;
            }
            Icon(room.password ? UiIcon::Key : UiIcon::Game, x + 16, y + (h - 22) / 2,
                 focused ? Palette::Text : Palette::TextSecondary, 22);
            const float text_x = x + 54, text_w = right - text_x - 8;
            std::wstring name = OnlineWiden(room.name);
            Type(name, TypeRole::LabelLarge, text_x, y + 10, text_w, Palette::Text, alpha);
            std::wstring detail = OnlineWiden(room.game.empty() ? room.description : room.game);
            if (!room.owner.empty()) detail += (detail.empty() ? L"" : L"  ·  ") + OnlineWiden(room.owner);
            if (room.password) detail = std::wstring{Tr(T::OnlineRoomLocked)} + (detail.empty() ? L"" : L"  ·  ") + detail;
            Type(detail, TypeRole::Label, text_x, y + 33, text_w, focused ? Palette::TextHint : Palette::TextSecondary,
                 alpha);
            AddHit(x, y, w, h, LibraryHit::OnlineRow, OnlinePage::FixedRows + i);
        }
        ScrollIndicator(rx + rw + 8, top + 12, card_h - 24, online_first, visible, rooms);
    }
    /// The first card's switch between the two networks the tab shows. The view follows the
    /// switch; a green dot marks the network play actually uses (the Nextendo view's first row).
    void DrawNetworkSwitch(const OnlinePage& page, float x, float y) {
        constexpr float sh = 30, dot = 7, dot_gap = 8;
        const bool live_nextendo = page.nx.preferences.use_nextendo;
        const std::array<std::wstring_view, 2> labels{Tr(T::NetRooms), Tr(T::NetNextendo)};
        std::array<float, 2> widths{};
        for (std::size_t i = 0; i < labels.size(); ++i)
            widths[i] = MeasureType(labels[i], TypeRole::Label) + 28 + dot + dot_gap;
        Round(x, y, widths[0] + widths[1] + 8, sh, sh / 2, Palette::Canvas, 0.7f);
        float sx = x + 4;
        for (std::size_t i = 0; i < labels.size(); ++i) {
            const bool shown = page.nextendo == (i == 1);
            const bool live = live_nextendo == (i == 1);
            if (shown) Round(sx, y + 3, widths[i], sh - 6, (sh - 6) / 2, 0xffffff, 0.16f);
            const float text_w = widths[i] - 28 - dot - dot_gap;
            const float dot_x = sx + 14;
            Round(dot_x, y + (sh - dot) / 2, dot, dot, dot / 2, live ? NextendoLive : Palette::TextSecondary,
                  live ? 1.0f : 0.35f);
            Type(std::wstring{labels[i]}, TypeRole::Label, dot_x + dot + dot_gap, y + 6, text_w + 2,
                 shown ? Palette::Text : Palette::TextSecondary);
            AddHit(sx, y, widths[i], sh, LibraryHit::OnlineNetwork, i);
            sx += widths[i];
        }
    }
    static constexpr unsigned NextendoLive = 0x5ad08a;
    static constexpr unsigned PingGood = 0x5ad08a, PingPoor = 0xe8746b;
    /// The Nextendo account card: the profile, its chips, then the button (52) under them.
    static constexpr float NextendoAccountHeight = 220;
    /// A row of the Online tab's left column: its icon, a small label over the value, and at the
    /// right the chevron that says A edits it, or the switch it flips.
    void OnlineField(bool focused, UiIcon icon, std::wstring_view label, const std::wstring& value, bool placeholder,
                     float x, float y, float w, LibraryHit hit, std::size_t row, std::optional<bool> toggle = {}) {
        constexpr float h = 52;
        if (focused) {
            FocusGlow(x, y, w, h, 12, 1);
            Round(x, y, w, h, 12, 0x333537);
        } else {
            Round(x, y, w, h, 12, Palette::Canvas, 0.55f);
        }
        Icon(icon, x + 16, y + 15, focused ? Palette::Text : Palette::TextSecondary, 22);
        const float text_w = w - (toggle ? 140.0f : 100.0f);
        Type(label, TypeRole::Label, x + 54, y + 8, text_w, Palette::TextSecondary);
        Type(value, TypeRole::LabelLarge, x + 54, y + 25, text_w, placeholder ? Palette::TextSecondary : Palette::Text,
             placeholder ? 0.8f : 1.0f);
        if (toggle) Switch(x + w - 52 - 14, y + (h - 28) / 2, *toggle, focused);
        else Chevron(x + w - 22, y + h / 2, focused ? Palette::Text : Palette::TextSecondary);
        AddHit(x, y, w, h, hit, row);
    }
    /// A card's main button: white when focused, as the primary action of the column.
    void OnlineButton(bool focused, std::wstring_view label, float bx, float by, float bw, LibraryHit hit,
                      std::size_t row) {
        constexpr float bh = 52;
        if (focused) {
            FocusGlow(bx, by, bw, bh, bh / 2, 1);
            Round(bx, by, bw, bh, bh / 2, Palette::Accent);
        } else {
            Round(bx, by, bw, bh, bh / 2, 0xffffff, 0.10f);
            Outline(bx + 0.5f, by + 0.5f, bw - 1, bh - 1, bh / 2 - 0.5f, 0xffffff, 0.08f);
        }
        Type(label, TypeRole::BodyLarge, bx, by + 13, bw, focused ? Palette::OnAccent : Palette::Text, 1,
             TextAlign::Center);
        AddHit(bx, by, bw, bh, hit, row);
    }
    /// The Online tab's Nextendo view, laid out as the rooms view. At the left the account (the
    /// welcome and the sign-in button, or the profile with its state) over the card that sets up
    /// play; at the right the games Nextendo serves, crossed with this library.
    void DrawNextendo(const LibraryView& view) {
        using Network::Nextendo::Phase;
        const auto& online = view.online;
        const auto& page = online.nx;
        const auto& session = page.view;
        const auto& prefs = page.preferences;
        const float lx = OnlineLeftX, lw = OnlineLeftWidth;
        const bool signed_in = NextendoSignedIn(page);
        const auto focused_row = [&](std::size_t row) { return !page.in_games && page.selected == row; };
        // The account.
        {
            const float y = OnlineTop, h = NextendoAccountHeight;
            Round(lx, y, lw, h, 18, Palette::Surface, 0.86f);
            Outline(lx + 0.5f, y + 0.5f, lw - 1, h - 1, 18, 0xffffff, 0.06f);
            DrawNetworkSwitch(online, lx + 16, y + 14);
            // The state, top right: green once the game pass is in hand, amber on a problem.
            const bool problem = session.problem != Network::Nextendo::Problem::None;
            T state_text = T::NxSignedOut;
            unsigned state_color = Palette::TextSecondary;
            switch (session.phase) {
            case Phase::SignedOut: break;
            case Phase::SigningIn: state_text = T::NxSigningIn; state_color = Palette::Text; break;
            case Phase::Connecting: state_text = T::NxConnecting; state_color = Palette::Text; break;
            case Phase::Ready: state_text = T::NxReady; state_color = NextendoLive; break;
            }
            if (problem && session.phase != Phase::Ready) state_color = Palette::Warning;
            const std::wstring state{Tr(state_text)};
            const float state_w = MeasureType(state, TypeRole::Label) + 2;
            const float state_x = lx + lw - 24 - state_w;
            Type(state, TypeRole::Label, state_x, y + 22, state_w, state_color);
            Round(state_x - 16, y + 26, 8, 8, 4, state_color, session.phase == Phase::SignedOut ? 0.6f : 1.0f);
            const float body_x = lx + 24, body_w = lw - 48;
            if (signed_in) {
                // The profile: an avatar with the initial, the name, the handle and friend code.
                const std::wstring display = OnlineWiden(!session.display_name.empty() ? session.display_name
                                                                                      : session.username);
                constexpr float avatar = 56;
                const float ay = y + 52;
                auto* picture = AvatarBitmap(page.avatar);
                if (picture) RoundPicture(picture, body_x, ay, avatar);
                else Round(body_x, ay, avatar, avatar, avatar / 2, 0xffffff, 0.12f);
                Outline(body_x + 0.5f, ay + 0.5f, avatar - 1, avatar - 1, avatar / 2 - 0.5f,
                        session.phase == Phase::Ready ? NextendoLive : 0xffffff,
                        session.phase == Phase::Ready ? 0.9f : 0.2f, 2);
                if (picture) {
                    // The picture says who it is.
                } else if (display.empty()) {
                    Icon(UiIcon::User, body_x + 16, ay + 16, Palette::Text, 24);
                } else {
                    Type(display.substr(0, 1), TypeRole::HeadlineSmall, body_x, ay + 13, avatar, Palette::Text, 1,
                         TextAlign::Center);
                }
                const float tx = body_x + avatar + 16, tw = body_w - avatar - 16;
                Type(display.empty() ? std::wstring{Tr(T::NxConnecting)} : display, TypeRole::HeadlineSmall, tx,
                     ay + 2, tw, Palette::Text);
                std::wstring handle = session.username.empty() ? std::wstring{} : L"@" + OnlineWiden(session.username);
                if (!session.friend_code.empty())
                    handle += (handle.empty() ? L"" : L"  ·  ") +
                              I18n::Format(T::NxFriendCode, {OnlineWiden(session.friend_code)});
                Type(handle.empty() ? std::wstring{Tr(T::NxConnectingBody)} : handle, TypeRole::Label, tx, ay + 34, tw,
                     Palette::TextSecondary);
                // Under it the problem, or what the account may do, clear of the button.
                const float cy = y + 118;
                if (problem) {
                    Type(I18n::Format(NextendoProblemText(session.problem), {std::to_wstring(session.retry_after)}),
                         TypeRole::Body, body_x, cy, body_w, Palette::Warning, 1, TextAlign::Leading, 1);
                } else if (!session.username.empty()) {
                    float cx = body_x;
                    cx += Chip(Tr(session.email_verified ? T::NxEmailVerified : T::NxEmailUnverified), cx, cy,
                               session.email_verified ? Palette::TextHint : Palette::Warning) + 8;
                    if (session.status_known) {
                        const bool allowed = session.online_allowed;
                        Chip(Tr(allowed ? T::NxOnlineAllowed : NextendoBlockText(session.block)), cx, cy,
                             allowed ? NextendoLive : Palette::Warning);
                    }
                }
            } else {
                const bool waiting = session.phase == Phase::SigningIn;
                Type(Tr(waiting ? T::NxWaitingTitle : T::NxWelcomeTitle), TypeRole::HeadlineMedium, body_x, y + 46,
                     body_w, Palette::Text);
                const auto& portal = view.configuration.network;
                if (problem && !waiting) {
                    Type(Tr(NextendoProblemText(session.problem)), TypeRole::Body, body_x, y + 88, body_w,
                         Palette::Warning, 1, TextAlign::Leading, 2);
                } else if (waiting && !portal.running) {
                    Type(Tr(T::NxPhoneNoPortal), TypeRole::Body, body_x, y + 88, body_w, Palette::Warning, 1,
                         TextAlign::Leading, 2);
                } else {
                    Type(Tr(waiting ? T::NxWaitingBody : T::NxWelcomeBody), TypeRole::Body, body_x, y + 88, body_w,
                         Palette::TextSecondary, 1, TextAlign::Leading, 2);
                }
            }
            if (session.phase != Phase::SigningIn) {
                OnlineButton(focused_row(NextendoPage::Account), Tr(signed_in ? T::NxSignOut : T::NxSignIn), lx + 12,
                             y + h - 64, lw - 24, LibraryHit::NextendoRow, NextendoPage::Account);
            }
        }
        // Play: the switch that chooses Nextendo, the servers' addresses, the certificate check.
        {
            const float y = OnlineTop + NextendoAccountHeight + 16, h = OnlineBottom - y;
            Round(lx, y, lw, h, 18, Palette::Surface, 0.86f);
            Outline(lx + 0.5f, y + 0.5f, lw - 1, h - 1, 18, 0xffffff, 0.06f);
            Type(Upper(Tr(T::NxPlayCaption)), TypeRole::Caps, lx + 24, y + 22, lw - 48, Palette::TextSecondary);
            const float x = lx + 12, w = lw - 24;
            OnlineField(focused_row(NextendoPage::UseNextendo), UiIcon::Globe, Tr(T::NxUse),
                        std::wstring{Tr(prefs.use_nextendo ? T::NxUseOn : T::NxUseOff)}, false, x, y + 50, w,
                        LibraryHit::NextendoRow, NextendoPage::UseNextendo, prefs.use_nextendo);
            // The addresses as dots until Y shows them (a stream or a screenshot must not leak a
            // private server), with whether they are the project's own.
            const auto address = [&](const std::string& value, std::size_t row) {
                const T kind = value == DefaultAddress(row) ? T::NxAddressDefault : T::NxAddressCustom;
                return ShownAddress(value, page.show_addresses) + L"  \u00b7  " + std::wstring{Tr(kind)};
            };
            const bool no_server = prefs.server_ip.empty();
            OnlineField(focused_row(NextendoPage::ServerIp), UiIcon::Settings, Tr(T::NxServer),
                        no_server ? std::wstring{Tr(T::NxAddressPending)} : address(prefs.server_ip, NextendoPage::ServerIp),
                        no_server, x, y + 108, w, LibraryHit::NextendoRow, NextendoPage::ServerIp);
            const bool no_nat = prefs.nat_ip.empty();
            OnlineField(focused_row(NextendoPage::NatIp), UiIcon::Settings, Tr(T::NxNat),
                        no_nat ? std::wstring{Tr(T::NxNatSame)} : address(prefs.nat_ip, NextendoPage::NatIp), no_nat,
                        x, y + 166, w, LibraryHit::NextendoRow, NextendoPage::NatIp);
            OnlineField(focused_row(NextendoPage::TlsMode), UiIcon::Key, Tr(T::NxTls),
                        std::wstring{Tr(TlsModeText(prefs.tls_mode))}, false, x, y + 224, w, LibraryHit::NextendoRow,
                        NextendoPage::TlsMode);
        }
        DrawNextendoGames(view);
    }
    /// The Nextendo view's right column while a sign-in waits: the phone's way in. A QR code that
    /// opens the portal already paired on its Nextendo tab, the steps, and the address and code
    /// for a device without a camera.
    void DrawNextendoPhone(const LibraryView& view) {
        const auto& portal = view.configuration.network;
        const float rx = OnlineRightX, rw = OnlineRightWidth;
        Type(Tr(T::NxPhoneTitle), TypeRole::HeadlineMedium, rx, OnlineTop - 2, rw, Palette::Text);
        Type(Tr(T::NxPhoneSubtitle), TypeRole::Label, rx, OnlineTop + 36, rw, Palette::TextSecondary);
        const float top = OnlineListTop, card_h = OnlineBottom - top;
        Round(rx, top, rw, card_h, 18, Palette::Surface, 0.86f);
        Outline(rx + 0.5f, top + 0.5f, rw - 1, card_h - 1, 18, 0xffffff, 0.06f);
        if (!portal.running) {
            const float middle = top + card_h / 2;
            Icon(UiIcon::Globe, rx + rw / 2 - 20, middle - 72, Palette::Warning, 40);
            Type(Tr(T::NxPhoneNoPortal), TypeRole::BodyLarge, rx + 48, middle - 16, rw - 96, Palette::Warning, 1,
                 TextAlign::Center, 3);
            return;
        }
        // The code is made again only when the link changes (a new pairing code).
        const std::string link = PortalPairingLink(portal, "nextendo");
        if (link != nextendo_qr_link) {
            nextendo_qr_link = link;
            // Level H: the Jadyx logo over the centre still leaves it readable.
            nextendo_qr = link.empty() ? std::nullopt : Ui::EncodeQr(link, Ui::QrLevel::H);
        }
        constexpr float side = 264;
        const float qx = rx + 28, qy = top + 28;
        if (nextendo_qr) {
            const auto hole = Qr(*nextendo_qr, qx, qy, side, true);
            if (!jadyx_logo_tried) {
                jadyx_logo_tried = true;
                jadyx_logo = LoadAssetBitmap(L"JadyxLogo.png");
            }
            if (jadyx_logo && hole.right > hole.left) {
                const float inset = (hole.right - hole.left) * 0.04f;
                target->DrawBitmap(jadyx_logo.Get(),
                                   D2D1::RectF(hole.left + inset, hole.top + inset, hole.right - inset,
                                               hole.bottom - inset),
                                   1, D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC);
            }
        } else {
            // A browser holds the portal while an upload runs: no new code until it ends.
            Round(qx, qy, side, side, 14, Palette::Canvas, 0.6f);
            Icon(UiIcon::Globe, qx + side / 2 - 20, qy + side / 2 - 40, Palette::TextSecondary, 40);
        }
        // The steps beside the code.
        const float sx = qx + side + 28, sw = rx + rw - 28 - sx;
        float sy = qy + 2;
        const std::array steps{T::NxPhoneStep1, T::NxPhoneStep2, T::NxPhoneStep3};
        for (std::size_t i = 0; i < steps.size(); ++i) {
            constexpr float dot = 28;
            Round(sx, sy, dot, dot, dot / 2, 0xffffff, 0.12f);
            Type(std::to_wstring(i + 1), TypeRole::Label, sx, sy + 5, dot, Palette::Text, 1, TextAlign::Center);
            const float used = Type(Tr(steps[i]), TypeRole::Body, sx + dot + 12, sy + 3, sw - dot - 12,
                                    Palette::TextSecondary, 1, TextAlign::Leading, 4);
            sy += std::max(dot, used + 3) + 20;
        }
        // Without a camera: the address and the code, or who holds the portal.
        const float my = qy + side + 24, mw = rw - 56;
        Type(Tr(T::NxPhoneManual), TypeRole::Label, qx, my, mw, Palette::TextSecondary);
        Type(winrt::to_hstring(portal.url).c_str(), TypeRole::HeadlineSmall, qx, my + 24, mw, Palette::Text);
        const bool has_code = !portal.code_expired && !portal.code.empty();
        const std::wstring code =
            has_code ? I18n::Format(T::NxPhoneCode, {std::wstring{winrt::to_hstring(portal.code)}})
                     : std::wstring{Tr(portal.paired ? T::NxPhonePaired : T::NetworkCodeExpired)};
        Type(code, TypeRole::BodyLarge, qx, my + 62, mw, has_code ? Palette::Text : Palette::TextSecondary);
        if (has_code && portal.paired) {
            Type(Tr(T::NxPhonePaired), TypeRole::Label, qx, my + 92, mw, Palette::TextSecondary);
        }
    }
    /// The Nextendo view's right column: the catalog's games, installed and playable first.
    void DrawNextendoGames(const LibraryView& view) {
        using Network::Nextendo::CatalogState;
        using Network::Nextendo::RowVerdict;
        const auto& page = view.online.nx;
        const auto& session = page.view;
        if (session.phase == Network::Nextendo::Phase::SigningIn) {
            DrawNextendoPhone(view);
            return;
        }
        const float rx = OnlineRightX, rw = OnlineRightWidth;
        Type(Tr(T::NxGamesTitle), TypeRole::HeadlineMedium, rx, OnlineTop - 2, rw - 260, Palette::Text);
        std::wstring count;
        const bool failed = session.catalog_state == CatalogState::Failed;
        if (session.catalog_state == CatalogState::Loading) count = Tr(T::NxCatalogLoading);
        else if (failed) count = Tr(T::NxCatalogFailed);
        if (!page.games.empty()) {
            const std::wstring listed = I18n::Format(T::NxCatalogCount, {std::to_wstring(session.catalog_revision),
                                                                         std::to_wstring(page.games.size())});
            count = count.empty() ? listed : listed + L"  ·  " + count;
        }
        Type(count, TypeRole::Label, rx, OnlineTop + 36, rw - 260, failed ? Palette::Warning : Palette::TextSecondary);
        {
            const auto label = Tr(T::NxCatalogRefresh);
            const auto key = PromptKey(Navigation::Rescan);
            const float bw = PillWidth(label, key.letters), bh = 40;
            const float bx = rx + rw - bw, by = OnlineTop + 2;
            PillButton(label, key.letters, key.color, bx, by, false, bh);
            AddHit(bx, by, bw, bh, LibraryHit::OnlineRefresh);
        }
        const float top = OnlineListTop, card_h = OnlineBottom - top;
        Round(rx, top, rw, card_h, 18, Palette::Surface, 0.86f);
        Outline(rx + 0.5f, top + 0.5f, rw - 1, card_h - 1, 18, 0xffffff, page.in_games ? 0.5f : 0.06f);
        const auto& games = page.games;
        if (games.empty()) {
            const float middle = top + card_h / 2;
            Icon(UiIcon::Game, rx + rw / 2 - 20, middle - 72, failed ? Palette::Warning : Palette::TextSecondary, 40);
            const T message = session.catalog_state == CatalogState::Loading ? T::NxCatalogLoading
                              : failed                                       ? T::NxCatalogFailed
                                                                             : T::NxCatalogEmpty;
            Type(Tr(message), TypeRole::BodyLarge, rx + 48, middle - 16, rw - 96,
                 failed ? Palette::Warning : Palette::Text, 1, TextAlign::Center, 3);
            return;
        }
        const std::size_t visible = std::min(games.size(), OnlineVisibleRooms);
        const std::size_t focus = std::min(page.game, games.size() - 1);
        if (focus < nextendo_first) nextendo_first = focus;
        if (focus >= nextendo_first + visible) nextendo_first = focus - visible + 1;
        nextendo_first = std::min(nextendo_first, games.size() - visible);
        for (std::size_t i = nextendo_first; i < nextendo_first + visible; ++i) {
            const auto& game = games[i];
            const float x = rx + 12, y = top + 12 + static_cast<float>(i - nextendo_first) * OnlineRoomStride;
            const float w = rw - 24, h = OnlineRoomHeight;
            const bool focused = page.in_games && i == focus;
            const bool ready = game.verdict == RowVerdict::Ready;
            if (focused) {
                FocusGlow(x, y, w, h, 12, 1);
                Round(x, y, w, h, 12, 0x333537);
            } else {
                Round(x, y, w, h, 12, Palette::Canvas, game.installed ? 0.85f : 0.55f);
            }
            if (ready) Round(x, y + 14, 3, h - 28, 1.5f, NextendoLive);
            const float alpha = game.installed || focused ? 1.0f : 0.75f;
            // The verdict, at the right.
            unsigned color = Palette::TextHint;
            if (ready) color = NextendoLive;
            else if (game.verdict == RowVerdict::WrongVersion || game.verdict == RowVerdict::NeedsUpdate)
                color = Palette::Warning;
            const std::wstring verdict{Tr(NextendoVerdictText(game.verdict))};
            const float chip = MeasureType(verdict, TypeRole::Label) + 24;
            const float right = x + w - 16 - chip;
            Chip(verdict, right, y + (h - 26) / 2, color, alpha);
            // The library's cover when the game is here; the game glyph otherwise.
            const auto entry = NextendoRowEntry(page, i, view.scan.entries);
            float text_x = x + 54;
            if (entry != NextendoPage::NoEntry) {
                constexpr float cover = 44;
                Cover(view.scan.entries[entry], x + 12, y + (h - cover) / 2, cover);
                text_x = x + 12 + cover + 14;
            } else {
                Icon(UiIcon::Game, x + 16, y + (h - 22) / 2, focused ? Palette::Text : Palette::TextSecondary, 22);
            }
            const float text_w = right - text_x - 12;
            Type(OnlineWiden(game.name), TypeRole::LabelLarge, text_x, y + 10, text_w, Palette::Text, alpha);
            // Under the name: the version here and the one the catalog recommends.
            std::wstring detail;
            if (game.installed)
                detail = I18n::Format(T::NxGameInstalled, {OnlineWiden(game.installed_version)});
            if (!game.recommended_version.empty() &&
                (!game.installed || game.recommended_version != game.installed_version))
                detail += (detail.empty() ? L"" : L"  ·  ") +
                          I18n::Format(T::NxGameRecommended, {OnlineWiden(game.recommended_version)});
            if (detail.empty()) detail = OnlineWiden(Network::Nextendo::TitleIdText(game.title_id));
            Type(detail, TypeRole::Label, text_x, y + 33, text_w, focused ? Palette::TextHint : Palette::TextSecondary,
                 alpha);
            AddHit(x, y, w, h, LibraryHit::NextendoGame, i);
        }
        ScrollIndicator(rx + rw + 8, top + 12, card_h - 24, nextendo_first, visible, games.size());
    }
    /// Host mode's right column: before the room opens, what hosting means; once open, the
    /// addresses friends type (on the same network and over the internet) and who is in it.
    /// In a room, Join mode's right column: the room's chat, its history or the quick phrases.
    void DrawOnlineChat(const LibraryView& view) {
        const auto& page = view.online;
        const auto& status = page.status;
        const float rx = OnlineRightX, rw = OnlineRightWidth;
        Type(Tr(T::ChatTitle), TypeRole::HeadlineMedium, rx, OnlineTop - 2, rw, Palette::Text);
        Type(I18n::Format(T::OnlinePlayers, {std::to_wstring(status.members.size()), std::to_wstring(status.slots)}),
             TypeRole::Label, rx, OnlineTop + 36, rw, Palette::TextSecondary);
        const float top = OnlineListTop, card_h = OnlineBottom - top;
        Round(rx, top, rw, card_h, 18, Palette::Surface, 0.86f);
        Outline(rx + 0.5f, top + 0.5f, rw - 1, card_h - 1, 18, 0xffffff, page.in_chat ? 0.5f : 0.06f);
        const float x = rx + 20, w = rw - 40;
        if (page.chat.picking) {
            Type(Upper(Tr(T::ChatQuick)), TypeRole::Caps, x, top + 18, w, Palette::TextSecondary);
            for (std::size_t i = 0; i < Online::QuickPhrases.size(); ++i) {
                const float y = top + 46 + static_cast<float>(i) * 50;
                const bool active = i == page.chat.phrase;
                if (active) FocusGlow(x, y, w, 44, 12, 1);
                Round(x, y, w, 44, 12, active ? 0x333537 : Palette::Canvas, active ? 1.0f : 0.55f);
                Type(Tr(QuickPhraseText(Online::QuickPhrases[i])), TypeRole::Body, x + 18, y + 11, w - 36,
                     Palette::Text);
            }
            return;
        }
        const float bottom = OnlineBottom - (page.chat_notice.empty() ? 24.0f : 52.0f);
        if (page.chat_lines.empty()) {
            const float middle = top + card_h / 2;
            Icon(UiIcon::Globe, rx + rw / 2 - 20, middle - 72, Palette::TextSecondary, 40);
            Type(Tr(T::ChatEmpty), TypeRole::BodyLarge, rx + 48, middle - 16, rw - 96, Palette::Text, 1,
                 TextAlign::Center, 3);
        } else {
            ChatHistory(page.chat_lines, page.chat.scroll, x, top + 16, w, bottom);
        }
        if (!page.chat_notice.empty())
            Type(page.chat_notice, TypeRole::Label, x, bottom + 14, w, Palette::Warning, 1, TextAlign::Center);
    }
    void DrawOnlineShare(const LibraryView& view, std::wstring_view user) {
        const auto& page = view.online;
        const auto& status = page.status;
        const float rx = OnlineRightX, rw = OnlineRightWidth;
        Type(Tr(T::OnlineShareTitle), TypeRole::HeadlineMedium, rx, OnlineTop - 2, rw, Palette::Text);
        Type(Tr(T::OnlineNotListed), TypeRole::Label, rx, OnlineTop + 36, rw, Palette::TextSecondary);
        const float top = OnlineListTop, card_h = OnlineBottom - top;
        Round(rx, top, rw, card_h, 18, Palette::Surface, 0.86f);
        Outline(rx + 0.5f, top + 0.5f, rw - 1, card_h - 1, 18, 0xffffff, 0.06f);
        if (!OnlineHosting(status)) {
            const float middle = top + card_h / 2;
            Icon(UiIcon::Globe, rx + rw / 2 - 20, middle - 72, Palette::TextSecondary, 40);
            Type(Tr(T::OnlineHostIntro), TypeRole::BodyLarge, rx + 48, middle - 16, rw - 96, Palette::Text, 1,
                 TextAlign::Center, 3);
            return;
        }
        const float x = rx + 28, w = rw - 56;
        const std::wstring port = std::to_wstring(status.port);
        const std::wstring local = status.local_address.empty() ? std::wstring{} : OnlineWiden(status.local_address);
        float y = top + 24;
        // On the same network: the console's own address.
        Type(Upper(Tr(T::OnlineShareLocal)), TypeRole::Caps, x, y, w, Palette::TextSecondary);
        Type(local.empty() ? std::wstring{Tr(T::OnlineThisConsole)} + L" : " + port : local + L" : " + port,
             TypeRole::HeadlineMedium, x, y + 22, w, Palette::Text);
        Type(Tr(T::OnlineShareLocalHow), TypeRole::Body, x, y + 62, w, Palette::TextHint);
        // Over the internet: the router has to send the port to this console.
        y += 112;
        Type(Upper(Tr(T::OnlineShareInternet)), TypeRole::Caps, x, y, w, Palette::TextSecondary);
        Type(I18n::Format(T::OnlineShareInternetHow,
                          {port, local.empty() ? std::wstring{Tr(T::OnlineThisConsole)} : local}),
             TypeRole::Body, x, y + 24, w, Palette::TextHint, 1, TextAlign::Leading, 3);
        // Who is in the room.
        y += 120;
        Round(x, y - 12, w, 1, 0.5f, 0xffffff, 0.08f);
        Type(Upper(I18n::Format(T::OnlinePlayers, {std::to_wstring(status.members.size()),
                                                    std::to_wstring(status.slots ? status.slots : page.fields.slots)})),
             TypeRole::Caps, x, y + 4, w, Palette::TextSecondary);
        const std::string own = OnlineNickname(page, user);
        y += 30;
        for (const auto& member : status.members) {
            if (y + 28 > OnlineBottom - 12) break;
            std::wstring name = OnlineWiden(member.nickname);
            if (member.nickname == own) name += L"  (" + std::wstring{Tr(T::OnlineYouHost)} + L")";
            Icon(UiIcon::User, x, y + 3, Palette::TextSecondary, 18);
            Type(name, TypeRole::LabelLarge, x + 28, y, w - 28, Palette::Text);
            y += 30;
        }
    }
    /// The Online tab's prompts: what A does on the focused row, the mode switch, the list's
    /// refresh and Back; the page's notice at the right.
    void DrawOnlineFooter(const LibraryView& view, float x, float y) {
        const auto& page = view.online;
        const auto phase = page.status.phase;
        if (page.nextendo) {
            DrawNextendoFooter(view, x, y);
            return;
        }
        if (page.in_chat) {
            const bool picking = page.chat.picking;
            x += ControlPrompt(Navigation::Play, Tr(picking ? T::ChatSend : T::ChatWrite), x, y);
            if (!picking) x += ControlPrompt(Navigation::Rescan, Tr(T::ChatQuick), x, y);
            ControlPrompt(Navigation::Back, Tr(T::Back), x, y);
            return;
        }
        T play = T::Change;
        if (page.host) {
            if (page.host_selected == OnlinePage::HostCreate)
                play = OnlineHosting(page.status) ? T::OnlineClose : T::OnlineCreate;
        } else if (OnlineInRooms(page)) {
            play = T::OnlineJoin;
        } else if (page.selected == OnlinePage::Connect) {
            play = phase == Online::Phase::Joined || phase == Online::Phase::Joining ? T::OnlineLeave : T::OnlineJoin;
        }
        x += ControlPrompt(Navigation::Play, Tr(play), x, y);
        x += ControlPrompt(Navigation::Pin, Tr(page.host ? T::OnlineModeJoin : T::OnlineModeHost), x, y);
        if (!page.host) x += ControlPrompt(Navigation::Rescan, Tr(T::OnlineRefresh), x, y);
        x += ControlPrompt(Navigation::Triggers, Tr(T::NetNextendo), x, y);
        x += ControlPrompt(Navigation::Back, Tr(T::Back), x, y);
        OnlineFooterNotice(view, x, y);
    }
    /// The page's notice, at the right of the prompts.
    void OnlineFooterNotice(const LibraryView& view, float x, float y) {
        const float right = 1280 - LibraryLayout::Margin;
        if (view.system.notice.empty() || x + 120 > right) return;
        Type(view.system.notice, TypeRole::Label, x, y + 8, right - x, Palette::TextHint, 1, TextAlign::Trailing);
    }
    void DrawNextendoFooter(const LibraryView& view, float x, float y) {
        using Network::Nextendo::Phase;
        const auto& page = view.online.nx;
        std::optional<T> play;
        if (page.in_games) {
            if (NextendoRowEntry(page, page.game, view.scan.entries) != NextendoPage::NoEntry) play = T::Play;
        } else {
            switch (page.selected) {
            case NextendoPage::Account:
                if (page.view.phase != Phase::SigningIn) play = NextendoSignedIn(page) ? T::NxSignOut : T::NxSignIn;
                break;
            default: play = T::Change; break;
            }
        }
        if (play) x += ControlPrompt(Navigation::Play, Tr(*play), x, y);
        if (!page.in_games && !DefaultAddress(page.selected).empty()) {
            x += ControlPrompt(Navigation::Pin, Tr(page.show_addresses ? T::NxAddressHide : T::NxAddressShow), x, y);
            x += ControlPrompt(Navigation::Options, Tr(T::NxAddressRestore), x, y);
        }
        x += ControlPrompt(Navigation::Rescan, Tr(T::NxCatalogRefresh), x, y);
        x += ControlPrompt(Navigation::Triggers, Tr(T::NetRooms), x, y);
        x += ControlPrompt(Navigation::Back, Tr(page.view.phase == Phase::SigningIn ? T::NxCancelSignIn : T::Back), x, y);
        OnlineFooterNotice(view, x, y);
    }
    /// The Settings tab: the categories at the left with the emulator's data under them, and the
    /// rows of the focused category at the right, live while the list has the focus.
    std::string ps2_icon_revision;
    std::unordered_map<std::string,ComPtr<ID2D1Bitmap1>> ps2_save_bitmaps;
    bool ps2_preview_active{};
    std::string ps2_preview_key,ps2_worker_key;
    std::shared_ptr<std::atomic<bool>> ps2_worker_cancel;
    std::future<Ps2IconAnimation> ps2_worker;
    Ps2IconAnimation ps2_clip;
    Tween::Clock::time_point ps2_clip_start{};
    std::size_t ps2_clip_frame=SIZE_MAX;
    ComPtr<ID2D1Bitmap1> ps2_clip_bitmap;
    void StopPs2IconPreview(){
        ps2_preview_active=false;ps2_preview_key.clear();ps2_clip={};ps2_clip_bitmap.Reset();ps2_clip_frame=SIZE_MAX;
        if(ps2_worker_cancel)ps2_worker_cancel->store(true,std::memory_order_relaxed);
        if(ps2_worker.valid()&&ps2_worker.wait_for(std::chrono::milliseconds{0})==std::future_status::ready){
            try{(void)ps2_worker.get();}catch(...){}
            ps2_worker_cancel.reset();ps2_worker_key.clear();
        }
        if(!ps2_worker.valid())ps2_worker_key.clear();
    }
    bool DrawPs2AnimatedPreview(const Ps2ManagedSave& save,const std::string& revision,float x,float y,float side,unsigned operation=0){
        const auto key=revision+":"+save.id+":"+std::to_string(operation);
        const auto& special=operation==1?save.delete_model:save.copy_model;
        const auto& model=operation&&!special.empty()?special:save.icon_model;
        if(key!=ps2_preview_key){
            StopPs2IconPreview();ps2_preview_key=key;
        }
        if(model.empty())return false;
        if(ps2_worker.valid()&&ps2_worker.wait_for(std::chrono::milliseconds{0})==std::future_status::ready){
            try{
                auto clip=ps2_worker.get();
                if(ps2_worker_key==key&&ps2_worker_cancel&&!ps2_worker_cancel->load(std::memory_order_relaxed)){
                    ps2_clip=std::move(clip);ps2_clip_start=Tween::Clock::now();
                    ps2_clip_frame=SIZE_MAX;ps2_clip_bitmap.Reset();
                }else ps2_worker_key.clear();
            }catch(...){}
            ps2_worker_cancel.reset();
        }
        if(!ps2_worker.valid()&&ps2_worker_key!=key&&ps2_clip.frames.empty()){
            try{
                ps2_worker_cancel=std::make_shared<std::atomic<bool>>(false);
                const auto cancel=ps2_worker_cancel;
                ps2_worker_key=key;
                ps2_worker=std::async(std::launch::async,[data=model,cancel]{
                    auto clip=BuildPs2IconAnimation(data,cancel.get());
                    if(clip.frames.empty()&&!cancel->load(std::memory_order_relaxed)){
                        auto frame=RenderPs2SaveIcon(data);
                        if(!frame.empty()){clip.seconds=1;clip.frames.push_back(std::move(frame));}
                    }
                    return clip;
                });
            }catch(...){ps2_worker_key=key;ps2_worker_cancel.reset();}
        }
        ps2_preview_active=ps2_worker.valid()||ps2_clip.frames.size()>1;
        if(ps2_clip.frames.empty()||ps2_clip.seconds<=0)return false;
        const float elapsed=std::chrono::duration<float>(Tween::Clock::now()-ps2_clip_start).count();
        const auto index=std::min(ps2_clip.frames.size()-1,std::size_t(std::fmod(elapsed,ps2_clip.seconds)/ps2_clip.seconds*ps2_clip.frames.size()));
        constexpr unsigned N=Ps2SaveIconSide;
        if(index!=ps2_clip_frame||!ps2_clip_bitmap){
            const auto& pixels=ps2_clip.frames[index];
            if(pixels.size()!=N*N)return false;
            if(!ps2_clip_bitmap){
                const auto props=D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_NONE,D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
                if(FAILED(target->CreateBitmap(D2D1::SizeU(N,N),pixels.data(),N*4,&props,&ps2_clip_bitmap)))return false;
            }else if(FAILED(ps2_clip_bitmap->CopyFromMemory(nullptr,pixels.data(),N*4)))return false;
            ps2_clip_frame=index;
        }
        target->DrawBitmap(ps2_clip_bitmap.Get(),D2D1::RectF(x,y,x+side,y+side),1,D2D1_INTERPOLATION_MODE_LINEAR);
        return true;
    }
    void DrawPs2SaveIcon(const Ps2ManagedSave& save,float x,float y,float side){
        constexpr unsigned N=Ps2SaveIconSide;
        if(save.icon.size()==N*N){
            auto& bitmap=ps2_save_bitmaps[save.id];
            if(!bitmap){
                const auto props=D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_NONE,
                    D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
                if(FAILED(target->CreateBitmap(D2D1::SizeU(N,N),save.icon.data(),N*4,&props,&bitmap)))bitmap.Reset();
            }
            if(bitmap){target->DrawBitmap(bitmap.Get(),D2D1::RectF(x,y,x+side,y+side),1,D2D1_INTERPOLATION_MODE_LINEAR);return;}
        }
        // A readable fallback, never a fabricated game-specific picture.
        Round(x+side*0.16f,y+side*0.16f,side*0.68f,side*0.68f,12,Palette::Graphite);
        Icon(UiIcon::Game,x+side*0.29f,y+side*0.29f,Palette::TextSecondary,side*0.42f);
    }
    void DrawPs2SaveGrid(const LibraryView& view){
        const auto& e=view.configuration.engines;
        const auto locale=I18n::CurrentUiLanguage().tag;
        const bool pt=locale.starts_with(L"pt"),es=locale.starts_with(L"es");
        if(ps2_icon_revision!=e.card_revision){StopPs2IconPreview();ps2_save_bitmaps.clear();ps2_icon_revision=e.card_revision;}
        Type(L"PLAYSTATION 2",TypeRole::Caps,48,94,700,0x9bbdff);
        Type(pt?L"Memory card":es?L"Tarjeta de memoria":L"Memory card",TypeRole::HeadlineLarge,48,120,710,Palette::Text);
        std::wstring card;try{card=winrt::to_hstring(e.manage_card).c_str();}catch(...){}
        Type(card,TypeRole::Body,48,170,710,Palette::TextSecondary);
        const auto count=e.managed_saves.size();
        constexpr float gx=48,gy=218,stepX=156,stepY=134,w=144,h=122;
        constexpr auto columns=Ps2SaveGridColumns,visible=columns*Ps2SaveGridRows;
        if(!count){
            StopPs2IconPreview();
            Type(pt?L"Nenhum save":es?L"Ninguna partida":L"No saves",TypeRole::HeadlineSmall,gx,gy+80,780,Palette::TextSecondary,1,TextAlign::Center);
            return;
        }
        const auto focus=std::min(e.row,count-1),first=(focus/visible)*visible;
        for(std::size_t k=first;k<std::min(count,first+visible);++k){
            const auto& save=e.managed_saves[k];const auto pos=k-first;
            const float x=gx+float(pos%columns)*stepX,y=gy+float(pos/columns)*stepY;
            const bool chosen=k==focus;
            if(chosen)FocusGlow(x,y,w,h,12,1);
            Round(x,y,w,h,12,chosen?0x203a68:Palette::Surface,chosen?0.98f:0.72f);
            Outline(x+0.5f,y+0.5f,w-1,h-1,11.5f,chosen?0x91b9ff:0xffffff,chosen?0.9f:0.08f);
            DrawPs2SaveIcon(save,x+(w-82)/2,y+4,82);
            Type(save.title,TypeRole::Label,x+6,y+91,w-12,Palette::Text,1,TextAlign::Center);
            AddHit(x,y,w,h,LibraryHit::SettingRow,k);
        }
        const auto& save=e.managed_saves[focus];
        constexpr float dx=854,dy=218,dw=378,dh=390;
        Round(dx,dy,dw,dh,18,Palette::Surface,0.92f);
        Outline(dx+0.5f,dy+0.5f,dw-1,dh-1,17.5f,0xffffff,0.08f);
        if(!DrawPs2AnimatedPreview(save,e.card_revision,dx+(dw-174)/2,dy+20,174))DrawPs2SaveIcon(save,dx+(dw-174)/2,dy+20,174);
        Type(save.title,TypeRole::HeadlineSmall,dx+20,dy+206,dw-40,Palette::Text,1,TextAlign::Center,2);
        std::wstring id;for(unsigned char c:save.id)id+=c>=32&&c<127?static_cast<wchar_t>(c):L'?';
        Type(id,TypeRole::Label,dx+20,dy+269,dw-40,Palette::TextSecondary,1,TextAlign::Center);
        Type(std::to_wstring(save.bytes/1024)+L" KB",TypeRole::BodyLarge,dx+20,dy+300,dw-40,0x9bbdff,1,TextAlign::Center);
        Type(std::to_wstring(focus+1)+L" / "+std::to_wstring(count),TypeRole::Label,dx+20,dy+345,dw-40,Palette::TextSecondary,1,TextAlign::Center);
    }
    void DrawPs2SaveOperation(const LibraryView& view){
        const auto& e=view.configuration.engines;const auto locale=I18n::CurrentUiLanguage().tag;
        const bool pt=locale.starts_with(L"pt"),es=locale.starts_with(L"es");
        const bool remove=e.pane==EngineSettingsPane::Ps2ConfirmDelete,copy=e.pane==EngineSettingsPane::Ps2CopyDestination;
        const auto found=std::find_if(e.managed_saves.begin(),e.managed_saves.end(),[&](const auto& v){return v.id==e.confirm_save;});
        if(found==e.managed_saves.end()){StopPs2IconPreview();return;}
        const auto& save=*found;
        Type(L"PLAYSTATION 2",TypeRole::Caps,48,94,700,0x9bbdff);
        Type(remove?(pt?L"Excluir save?":es?L"¿Eliminar partida?":L"Delete save?"):copy?(pt?L"Copiar para":es?L"Copiar a":L"Copy to"):(pt?L"Gerenciar save":es?L"Gestionar partida":L"Manage save"),TypeRole::HeadlineLarge,48,120,900,Palette::Text);
        Round(48,205,470,380,18,Palette::Surface,0.92f);
        Outline(48.5f,205.5f,469,379,17.5f,0xffffff,0.08f);
        if(!DrawPs2AnimatedPreview(save,e.card_revision,173,226,220,remove?1u:copy?2u:0u))DrawPs2SaveIcon(save,173,226,220);
        Type(save.title,TypeRole::HeadlineSmall,68,458,430,Palette::Text,1,TextAlign::Center,2);
        Type(std::to_wstring(save.bytes/1024)+L" KB",TypeRole::BodyLarge,68,524,430,0x9bbdff,1,TextAlign::Center);
        auto row=[&](std::size_t i,float y,std::wstring_view title,std::wstring_view sub,bool warning=false){
            const bool focused=e.row==i;
            if(focused)FocusGlow(550,y,680,64,12,1);
            Round(550,y,680,64,12,focused?Palette::RowActive:Palette::Surface,0.96f);
            Outline(550.5f,y+0.5f,679,63,11.5f,warning?Palette::Warning:0xffffff,focused?0.8f:0.1f);
            Type(title,TypeRole::BodyLarge,570,y+(sub.empty()?19:7),640,warning?Palette::Warning:Palette::Text);
            if(!sub.empty())Type(sub,TypeRole::Label,570,y+37,640,Palette::TextSecondary);
            if(!e.card_busy)AddHit(550,y,680,64,LibraryHit::SettingRow,i);
        };
        if(remove){
            Type(pt?L"O save será removido do cartão. Um backup completo será criado.":es?L"Se eliminará la partida. Se creará una copia de seguridad.":L"The save will be removed. A full backup will be created.",TypeRole::Body,550,205,680,Palette::TextSecondary,1,TextAlign::Leading,3);
            row(0,298,pt?L"Cancelar":es?L"Cancelar":L"Cancel",L"");
            row(1,376,pt?L"Excluir":es?L"Eliminar":L"Delete",L"",true);
        }else if(copy){
            Type(pt?L"Escolha o cartão de destino. O original será preservado.":es?L"Elige la tarjeta de destino. Se conservará el original.":L"Choose a destination card. The original will be preserved.",TypeRole::Body,550,205,680,Palette::TextSecondary,1,TextAlign::Leading,3);
            if(e.copy_cards.empty())Type(pt?L"Nenhum outro cartão compatível.":es?L"No hay otra tarjeta compatible.":L"No other compatible card.",TypeRole::BodyLarge,550,300,680,Palette::TextSecondary,1,TextAlign::Leading,3);
            else {
                const auto first=(e.row/4)*4;
                for(std::size_t i=first;i<std::min(first+4,e.copy_cards.size());++i){
                    std::wstring name;try{name=winrt::to_hstring(e.copy_cards[i]).c_str();}catch(...){name=L"—";}
                    row(i,280+76*float(i-first),name,L"");
                }
            }
        }else{
            row(0,245,pt?L"Voltar":es?L"Volver":L"Back",L"");
            row(1,323,pt?L"Copiar":es?L"Copiar":L"Copy",pt?L"Para outro memory card":es?L"A otra tarjeta":L"To another memory card");
            row(2,401,pt?L"Excluir":es?L"Eliminar":L"Delete",pt?L"Com backup automático":es?L"Con copia automática":L"With automatic backup",true);
        }
        if(e.card_busy)Type(pt?L"Processando…":es?L"Procesando…":L"Working…",TypeRole::BodyLarge,550,600,680,Palette::TextSecondary);
    }
    void DrawSettings(const LibraryView& view) {
        if(view.configuration.engines.pane==EngineSettingsPane::Ps2ManageSaves){DrawPs2SaveGrid(view);return;}
        if(view.configuration.engines.pane==EngineSettingsPane::Ps2SaveActions||view.configuration.engines.pane==EngineSettingsPane::Ps2ConfirmDelete||view.configuration.engines.pane==EngineSettingsPane::Ps2CopyDestination){DrawPs2SaveOperation(view);return;}
        using namespace LibraryLayout;
        const auto& configuration = view.configuration;
        const auto& status = configuration.status;
        const std::size_t category = SettingsCategory(view);
        const bool in_pane = view.system.open || view.graphics.open || configuration.files || view.controller_panel ||
                             configuration.engines.pane != EngineSettingsPane::Closed;
        // The page's kicker: what it is and which build is installed.
        Type(Upper(Tr(T::SettingsTitle)), TypeRole::Caps, Margin, 96, SettingsListWidth,
             Palette::TextSecondary);
        // The categories.
        static constexpr std::array<ConfigurationIcon, HomeRowCount> icons{
            ConfigurationIcon::Settings, ConfigurationIcon::Display, ConfigurationIcon::Controller,
            ConfigurationIcon::Folder};
        static constexpr std::array<T, HomeRowCount> titles{T::SettingsGeneral, T::SettingsEmulators, T::ControllersAndKeyboard,
                                                            T::FileManager};
        for (std::size_t i = 0; i < HomeRowCount; ++i) {
            const float x = SettingsListX, y = SettingsListTop + i * SettingsListStride;
            const float w = SettingsListWidth, h = SettingsListHeight;
            const bool chosen = i == (configuration.engines.from_controls?HomeControllers:
                (view.controller_panel||configuration.files||view.system.open)&&configuration.engines.pane==EngineSettingsPane::Switch?HomeGraphics:category);
            if (chosen && !in_pane) FocusGlow(x, y, w, h, 14, 1);
            Round(x, y, w, h, 14, chosen ? Palette::RowActive : Palette::Surface,
                  chosen ? 0.95f : 0.44f);
            Outline(x + 0.5f, y + 0.5f, w - 1, h - 1, 13.5f, 0xffffff,
                    chosen ? 0.16f : 0.05f);
            if (chosen) Round(x + 4, y + 12, 3, h - 24, 1.5f, Palette::Accent);
            std::wstring summary;
            if (i == HomeSystem) {
                std::wstring title, hint, name = SystemRowValue(view.system, SystemPage::UserName);
                ProfileRow(view, title, hint, name);
                summary = name + L" · " + SystemRowValue(view.system, SystemPage::InterfaceLanguage);
            } else if (i == HomeGraphics) {
                const auto tag=I18n::CurrentUiLanguage().tag;
                summary = tag.starts_with(L"pt")?L"Switch · PS2 · Xbox 360 · GoW III · clássicos":
                          tag.starts_with(L"es")?L"Switch · PS2 · Xbox 360 · GoW III · clásicas":L"Switch · PS2 · Xbox 360 · GoW III · classics";
            } else if (i == HomeControllers) {
                const auto tag=I18n::CurrentUiLanguage().tag;
                summary=tag.starts_with(L"pt")?L"Switch · PS2 · clássicos · assistente":tag.starts_with(L"es")?L"Switch · PS2 · clásicas · asistente":L"Switch · PS2 · classics · assistant";
            } else {
                summary=I18n::CurrentUiLanguage().tag.starts_with(L"pt")?L"Portal e pendrive":I18n::CurrentUiLanguage().tag.starts_with(L"es")?L"Portal y USB":L"Portal and USB drive";
            }
            const unsigned color = chosen ? Palette::Text : Palette::TextSecondary;
            Round(x + 12, y + (h - 36) / 2, 36, 36, 10, Palette::Graphite, 0.85f);
            Icon(icons[i], x + 19, y + (h - 22) / 2, color, 22);
            // Focus only brightens the entry: its text keeps its size and place.
            const auto ui=I18n::CurrentUiLanguage().tag;
            const std::wstring_view title=i==HomeControllers?(ui.starts_with(L"pt")?L"Controles":ui.starts_with(L"es")?L"Mandos":L"Controls"):std::wstring_view{Tr(titles[i])};
            Type(title, TypeRole::LabelLarge, x + 56, y + 10, w - 92, chosen ? Palette::Text : Palette::TextHint);
            Type(summary, TypeRole::Label, x + 56, y + 31, w - 92, chosen ? Palette::TextHint : Palette::TextSecondary,
                 chosen ? 1.0f : 0.9f);
            Chevron(x + w - 22, y + h / 2, color);
            AddHit(x, y, w, h, LibraryHit::Category, i);
        }
        // Platform-neutral library status; firmware information belongs to Switch.
        {
            const float x=SettingsListX,w=SettingsListWidth,y=SettingsListTop+HomeRowCount*SettingsListStride+18;
            Round(x,y,w,128,18,Palette::Surface,0.82f);
            Type(Tr(T::SettingsLibraryGames),TypeRole::LabelLarge,x+20,y+18,w-40,Palette::TextSecondary);
            Type(view.loading?L"…":std::to_wstring(view.scan.entries.size()),TypeRole::HeadlineLarge,x+20,y+48,w-40,Palette::Text);
            Type(Tr(T::SettingsGameFolders),TypeRole::Label,x+138,y+52,w-158,Palette::TextSecondary);
            Type(std::to_wstring(status.sources.size()),TypeRole::HeadlineSmall,x+138,y+77,w-158,Palette::Text);
        }
        // The category's page.
        static constexpr std::array<T, HomeRowCount> pages{T::SettingsGeneral, T::SettingsEmulators, T::ControllersAndKeyboard,
                                                           T::FileManager};
        static constexpr std::array<T, HomeRowCount> about{T::SystemSubtitle, T::SettingsEmulatorsHint, T::ControllerSubtitle,
                                                           T::FilesSubtitle};
        const float px = SettingsPaneX, pw = SettingsPaneWidth;
        // A controller section's own title replaces the page's (controller_sections.h).
        T page_title = pages[category], page_about = about[category];
        if (category == HomeControllers && view.controller_panel) {
            switch (view.controller_section) {
            case SectionRightStick: page_title = T::RightStickPage; page_about = T::ControllerSectionSubtitle; break;
            case SectionMouse: page_title = T::MousePage; page_about = T::ControllerSectionSubtitle; break;
            case SectionRumble: page_title = T::RumbleRow; page_about = T::ControllerSectionSubtitle; break;
            case SectionGyro: page_title = T::GyroPage; page_about = T::GyroTurnOnInGame; break;
            case SectionDsu: page_title = T::DsuPage; page_about = T::DsuPageSubtitle; break;
            default: break;
            }
        }
        // As a graphics section's (graphics_page.h).
        if(category==HomeGraphics && view.graphics.open){page_title=T::SettingsSwitchGraphics;page_about=T::SettingsSwitchGraphicsHint;}
        if (category == HomeGraphics && view.graphics.open && view.graphics.cursor.section) {
            page_title = GraphicsSectionTitle(*view.graphics.cursor.section);
            page_about = GraphicsSectionHint(*view.graphics.cursor.section);
        }
        if (category == HomeSystem && view.system.stats_open) {
            page_title = T::PerformanceStats;
            page_about = T::StatsPageHint;
        }
        const auto engine=configuration.engines.pane;
        const auto title=category==HomeGraphics && !view.graphics.open && engine==EngineSettingsPane::Switch?std::wstring_view{L"Nintendo Switch"}:
            category==HomeGraphics && !view.graphics.open && (engine==EngineSettingsPane::Ps2||IsPs2Settings(engine))?std::wstring_view{L"PlayStation 2"}:
            category==HomeGraphics && !view.graphics.open && engine==EngineSettingsPane::Xenia?std::wstring_view{L"Xbox 360"}:
            category==HomeGraphics && !view.graphics.open && engine==EngineSettingsPane::Gow3?std::wstring_view{L"God of War III"}:std::wstring_view{Tr(page_title)};
        std::wstring page_name{title};
        const auto ui=I18n::CurrentUiLanguage().tag;
        if(category==HomeControllers&&!view.controller_panel)page_name=ui.starts_with(L"pt")?L"Controles":ui.starts_with(L"es")?L"Mandos":L"Controls";
        if(engine==EngineSettingsPane::Controls&&view.controller_panel)page_name=L"Nintendo Switch · "+page_name;
        if(engine==EngineSettingsPane::Switch&&!view.graphics.open&&!view.controller_panel&&!configuration.files&&!view.system.open)page_name=L"Nintendo Switch";
        if(view.system.open&&view.system.scope==SystemScope::Switch)
            page_name=ui.starts_with(L"es")||ui.starts_with(L"pt")?L"Nintendo Switch · Sistema":L"Nintendo Switch · System";
        if(engine==EngineSettingsPane::Switch&&view.controller_panel)page_name=L"Nintendo Switch · "+page_name;
        if(engine==EngineSettingsPane::Switch&&configuration.files)page_name=ui.starts_with(L"pt")?L"Nintendo Switch · Arquivos":ui.starts_with(L"es")?L"Nintendo Switch · Archivos":L"Nintendo Switch · Files";
        if(category==HomeGraphics && !view.graphics.open && IsPs2Settings(engine)){
            const auto tag=I18n::CurrentUiLanguage().tag;
            const bool pt=tag.starts_with(L"pt"),es=tag.starts_with(L"es");
            const auto index=static_cast<std::size_t>(std::find(Ps2Panes.begin(),Ps2Panes.end(),engine)-Ps2Panes.begin());
            const std::wstring_view br[]{L"Gráficos",L"Áudio",L"Controles",L"Sistema",L"Salvamentos"};
            const std::wstring_view en[]{L"Graphics",L"Audio",L"Controls",L"System",L"Saves"};
            const std::wstring_view spanish[]{L"Gráficos",L"Audio",L"Mandos",L"Sistema",L"Guardados"};
            if(index<Ps2Panes.size()){
                page_name=L"PS2 · ";page_name+=(pt?br:es?spanish:en)[index];
            }
        }
        if(category==HomeGraphics&&IsPs2ManagerPane(engine)){
            const auto locale=I18n::CurrentUiLanguage().tag;
            const bool pt=locale.starts_with(L"pt"),es=locale.starts_with(L"es");
            if(engine==EngineSettingsPane::Ps2ManageCards)page_name=pt?L"Memory cards":es?L"Tarjetas de memoria":L"Memory cards";
            else if(engine==EngineSettingsPane::Ps2ManageSaves)page_name=pt?L"Salvamentos":es?L"Partidas":L"Saved games";
            else page_name=pt?L"Excluir save?":es?L"¿Eliminar partida?":L"Delete save?";
        }
        if(category==HomeGraphics&&!view.graphics.open&&(engine==EngineSettingsPane::Classic||engine==EngineSettingsPane::ClassicButtons||engine==EngineSettingsPane::ClassicOptions)&&
           configuration.engines.classic<Classic::Systems.size()){
            const auto& info=Classic::Systems[configuration.engines.classic];
            const bool buttons=engine==EngineSettingsPane::ClassicButtons;
            page_name=buttons&&info.system==Classic::System::GameCube?std::wstring{configuration.engines.classic_wii?L"Wii":L"GameCube"}:std::wstring{info.short_name};
            if(buttons)page_name+=ui.starts_with(L"pt")?L" · Botões":ui.starts_with(L"es")?L" · Botones":L" · Buttons";
            else if(engine==EngineSettingsPane::ClassicOptions){
                const auto sections=Classic::Guide::Sections(configuration.engines.classic_options);
                const std::size_t lang=ui.starts_with(L"pt")?1:ui.starts_with(L"es")?2:0;
                page_name=std::wstring{info.short_name};
                if(configuration.engines.classic_section<sections.size())
                    page_name+=L" · "+std::wstring{Classic::Guide::GroupName(sections[configuration.engines.classic_section].group)[lang]};
            }
            else page_name=std::wstring{info.name};
        }
        Type(page_name, TypeRole::HeadlineLarge, px, 122, pw, Palette::Text);
        const auto locale=I18n::CurrentUiLanguage().tag;
        const std::wstring_view busy_text=locale.starts_with(L"pt")?L"Salvando memory card…":locale.starts_with(L"es")?L"Guardando memory card…":L"Saving memory card…";
        const std::wstring_view page_hint=view.system.open&&view.system.scope==SystemScope::Switch?(ui.starts_with(L"pt")?L"Preferências do sistema emulado.":ui.starts_with(L"es")?L"Preferencias del sistema emulado.":L"Emulated system preferences."):category==HomeControllers&&!view.controller_panel?(ui.starts_with(L"pt")?L"Os botões de cada plataforma, e o assistente de configuração.":ui.starts_with(L"es")?L"Los botones de cada plataforma y el asistente de configuración.":L"Each platform's buttons, and the setup assistant."):std::wstring_view{Tr(page_about)};
        std::wstring manager_hint;
        // What the open platform's page covers, rather than the list's own subtitle again.
        if(category==HomeGraphics&&!view.graphics.open&&!IsPs2ManagerPane(engine)){
            const bool pt=ui.starts_with(L"pt"),es=ui.starts_with(L"es");
            if(engine==EngineSettingsPane::Switch)manager_hint=pt?L"Imagem, controles, chaves e firmware.":es?L"Imagen, mandos, claves y firmware.":L"Picture, controllers, keys and firmware.";
            else if(engine==EngineSettingsPane::Ps2||IsPs2Settings(engine))manager_hint=pt?L"Vale para os jogos de PS2 sem ajuste próprio.":es?L"Para los juegos de PS2 sin ajustes propios.":L"For the PS2 games without settings of their own.";
            if(const auto& e=view.configuration.engines;engine==EngineSettingsPane::Ps2Graphics&&e.row>=1&&e.row-1<EnginePs2Rows(engine).size())
                if(const auto hint=Ps2GraphicsHint(Ps2Rows[EnginePs2Index(engine,e.row-1)].key,pt,es);!hint.empty())manager_hint=hint;
            if((engine==EngineSettingsPane::Classic||engine==EngineSettingsPane::ClassicButtons||engine==EngineSettingsPane::ClassicOptions)&&view.configuration.engines.classic<Classic::Systems.size()){
                const auto core=Utf8ToUtf16(Classic::Systems[view.configuration.engines.classic].core_name);
                manager_hint=engine==EngineSettingsPane::ClassicButtons?
                    std::wstring{pt?L"Vale para todos os jogos. Menu + View juntos abrem o menu do jogo.":es?L"Para todos los juegos. Menu + View juntos abren el menú del juego.":L"For every game. Menu and View together open the game's menu."}:
                    (pt?L"Emulador "+core+L". Vale para todos os jogos deste console.":es?L"Emulador "+core+L". Para todos los juegos de esta consola.":L"Emulator "+core+L". For every game of this console.");
            }
            if(engine==EngineSettingsPane::Gow3)manager_hint=pt?L"Vale na próxima vez que o jogo abrir.":es?L"Se aplica la próxima vez que se abra el juego.":L"Applies the next time the game opens.";
        }
        if(IsPs2ManagerPane(engine)){
            const bool pt=locale.starts_with(L"pt"),es=locale.starts_with(L"es");
            if(engine==EngineSettingsPane::Ps2ManageCards)manager_hint=pt?L"Selecione um cartão PS2":es?L"Selecciona una tarjeta PS2":L"Select a PS2 card";
            else if(engine==EngineSettingsPane::Ps2ConfirmDelete)manager_hint=pt?L"Um backup será criado automaticamente.":es?L"Se creará una copia automáticamente.":L"A backup will be created automatically.";
            else try{manager_hint=winrt::to_hstring(configuration.engines.manage_card).c_str();}catch(...){}
        }
        Type(configuration.engines.card_busy?busy_text:manager_hint.empty()?page_hint:std::wstring_view{manager_hint}, TypeRole::Body, px, 176, pw, Palette::TextSecondary);
        const auto rows = SettingsRows(view, category);
        if (rows.empty()) return;
        std::size_t selected = !in_pane ? SIZE_MAX :
            category == HomeSystem ? (view.system.stats_open ? view.system.stats_selected : SystemVisibleRow(view.system.scope,view.system.selected)) :
            category == HomeGraphics ? (view.graphics.open?view.graphics.cursor.selected:configuration.engines.row) :
            category == HomeFiles ? VisibleFileRow(configuration,configuration.selected) :
            !view.controller_panel ? configuration.engines.row : view.controller_row;
        // A live list (the DSU page's) can shrink between the session's step and this draw.
        if (selected != SIZE_MAX && selected >= rows.size()) selected = rows.size() - 1;
        const std::size_t visible = std::min(rows.size(), SettingsVisibleRows);
        const std::size_t first = selected != SIZE_MAX && selected >= visible ? selected - visible + 1 : 0;
        const float card_h = visible * SettingsRowStride - (SettingsRowStride - SettingsRowHeight) + 24;
        Round(px, SettingsRowsTop - 12, pw, card_h, 18, Palette::Surface, 0.82f);
        Outline(px + 0.5f, SettingsRowsTop - 11.5f, pw - 1, card_h - 1, 18, 0xffffff, 0.06f);
        for (std::size_t i = first; i < first + visible; ++i) {
            const float y = SettingsRowsTop + (i - first) * SettingsRowStride;
            DrawSettingsRow(rows[i], px + 12, y, pw - 24, SettingsRowHeight, i == selected, in_pane ? 1.0f : 0.9f);
            AddHit(px + 12, y, pw - 24, SettingsRowHeight, LibraryHit::SettingRow, i);
        }
        ScrollIndicator(px + pw + 8, SettingsRowsTop, card_h - 24, first, visible, rows.size());
    }
    void DrawSettingsRow(const SettingsRow& row, float x, float y, float w, float h, bool focused, float alpha) {
        using Kind = SettingsRow::Kind;
        if (focused) FocusGlow(x, y, w, h, 12, 1);
        Round(x, y, w, h, 12, focused ? Palette::RowActive : Palette::Canvas,
              focused ? 0.95f : 0.48f);
        Outline(x + 0.5f, y + 0.5f, w - 1, h - 1, 11.5f, 0xffffff,
                focused ? 0.15f : 0.04f);
        if (focused) Round(x + 3, y + 10, 3, h - 20, 1.5f, Palette::Accent);
        const float middle = y + h / 2;
        float right = x + w - 16;
        // The control at the right, drawn first: the texts take the room it leaves.
        switch (row.kind) {
        case Kind::Toggle:
            right -= 52;
            Switch(right, middle - 14, row.on, focused);
            break;
        case Kind::Segments: {
            constexpr float pad = 14, inset = 3, height = 32;
            float natural = 0;
            for (const auto& label : row.segments) natural += MeasureType(label, TypeRole::LabelLarge) + 2 * pad;
            // Reserve at least 46% of each row for its title and description,
            // including translated labels and the narrower settings pane.
            const float scale = natural > 0 ? std::min(1.0f, (w * 0.50f - 2 * inset) / natural) : 1.0f;
            const float width = natural * scale + 2 * inset;
            right -= width;
            Round(right, middle - height / 2, width, height, 9, Palette::Graphite, 0.9f);
            float cursor = right + inset;
            for (std::size_t i = 0; i < row.segments.size(); ++i) {
                const float segment = (MeasureType(row.segments[i], TypeRole::LabelLarge) + 2 * pad) * scale;
                const bool on = i == row.on_segment;
                if (on) Round(cursor, middle - height / 2 + inset, segment, height - 2 * inset, 7, Palette::Accent);
                Type(row.segments[i], TypeRole::LabelLarge, cursor + 3, middle - 10, std::max(1.0f, segment - 6),
                     on ? Palette::OnAccent : Palette::TextSecondary, alpha, TextAlign::Center);
                cursor += segment;
            }
            break;
        }
        case Kind::Choice: {
            // A capsule with the value; the arrows say left and right change it.
            const float text = std::min(MeasureType(row.value, TypeRole::LabelLarge) + 4,
                                        std::max(1.0f, w * 0.50f - 60));
            const float width = text + 2 * 30;
            right -= width;
            Round(right, middle - 16, width, 32, 9, Palette::Graphite, 0.9f);
            Type(row.value, TypeRole::LabelLarge, right + 30, middle - 10, text, Palette::Text, alpha);
            const unsigned arrows = focused ? Palette::Text : Palette::TextSecondary;
            Chevron(right + 16, middle, arrows, true);
            Chevron(right + width - 14, middle, arrows);
            break;
        }
        case Kind::Open:
        case Kind::Value: {
            if (row.kind == Kind::Open) {
                Chevron(right - 4, middle, focused ? Palette::Text : Palette::TextSecondary);
                right -= 22;
            }
            if (!row.value.empty()) {
                const float text = std::min(MeasureType(row.value, TypeRole::LabelLarge) + 4, w * 0.5f);
                right -= text;
                Type(row.value, TypeRole::LabelLarge, right, middle - 10, text,
                     row.warning ? Palette::Warning : focused ? Palette::Text : Palette::TextHint, alpha);
            }
            break;
        }
        }
        const float text_w = std::max(1.0f, right - (x + 18) - 20);
        if (row.hint.empty()) {
            Type(row.title, TypeRole::LabelLarge, x + 18, middle - 10, text_w, Palette::Text, alpha);
        } else {
            Type(row.title, TypeRole::LabelLarge, x + 18, y + 7, text_w, Palette::Text, alpha);
            Type(row.hint, TypeRole::Label, x + 18, y + 28, text_w, focused ? Palette::TextHint : Palette::TextSecondary,
                 alpha);
        }
    }
    void DrawNameEditor(const SystemPage& page) {
        using L = SystemPageLayout;
        using K = TextEntryPanelLayout;
        brush->SetColor(D2D1::ColorF(0, 0, 0, 0.86f));
        target->FillRectangle(D2D1::RectF(0, 0, 1280, 720), brush.Get());
        Round(L::EditorX, L::EditorY, K::Width, K::Height, 22, Palette::Surface);
        T title = T::UserName, hint = T::NameEditorHint;
        switch (page.editor_purpose) {
        case EditorPurpose::OnlineNickname: title = T::OnlineNickname; hint = T::OnlineNicknameEditorHint; break;
        case EditorPurpose::OnlineAddress: title = T::OnlineAddress; hint = T::OnlineAddressEditorHint; break;
        case EditorPurpose::OnlinePort: title = T::OnlinePort; hint = T::OnlinePortEditorHint; break;
        case EditorPurpose::OnlinePassword: title = T::OnlinePassword; hint = T::OnlinePasswordEditorHint; break;
        case EditorPurpose::RoomPassword: title = T::OnlineRoomPassword; hint = T::OnlinePasswordEditorHint; break;
        case EditorPurpose::HostName: title = T::OnlineRoomName; hint = T::OnlineRoomNameEditorHint; break;
        case EditorPurpose::HostSlots: title = T::OnlineSlots; hint = T::OnlineSlotsEditorHint; break;
        case EditorPurpose::HostPort: title = T::OnlinePort; hint = T::OnlinePortEditorHint; break;
        case EditorPurpose::HostPassword: title = T::OnlinePassword; hint = T::OnlinePasswordEditorHint; break;
        case EditorPurpose::ChatMessage: title = T::ChatMessageTitle; hint = T::ChatEditorHint; break;
        case EditorPurpose::DsuAddress: title = T::DsuAddTitle; hint = T::DsuPageSubtitle; break;
        case EditorPurpose::NextendoServer: title = T::NxServer; hint = T::NxServerEditorHint; break;
        case EditorPurpose::NextendoNat: title = T::NxNat; hint = T::NxNatEditorHint; break;
        case EditorPurpose::LibrarySearch: title = T::ShelfSearchTitle; hint = T::ShelfSearchEditorHint; break;
        case EditorPurpose::UserName: break;
        case EditorPurpose::GameName: break;
        case EditorPurpose::RaUser: break;
        case EditorPurpose::RaPassword: break;
        }
        const auto lang = I18n::CurrentUiLanguage().tag;
        const auto say = [&](std::wstring_view en, std::wstring_view pt, std::wstring_view es) {
            return lang.starts_with(L"pt") ? pt : lang.starts_with(L"es") ? es : en;
        };
        const bool game_name = page.editor_purpose == EditorPurpose::GameName;
        const bool ra_user = page.editor_purpose == EditorPurpose::RaUser, ra_password = page.editor_purpose == EditorPurpose::RaPassword;
        std::wstring_view title_text = game_name ? say(L"Game name", L"Nome do jogo", L"Nombre del juego") : Tr(title);
        std::wstring_view hint_text = game_name ? say(L"As the library and the Portal show it. Empty brings back the original.",
                                                      L"Como ele aparece na biblioteca e no Portal. Vazio volta ao nome original.",
                                                      L"Cómo aparece en la biblioteca y el Portal. Vacío vuelve al original.") : Tr(hint);
        if (ra_user) {
            title_text = say(L"RetroAchievements user name", L"Usuário do RetroAchievements", L"Usuario de RetroAchievements");
            hint_text = say(L"A free account from retroachievements.org. The password comes next.",
                            L"Uma conta grátis do retroachievements.org. A senha vem em seguida.",
                            L"Una cuenta gratuita de retroachievements.org. La contraseña viene después.");
        } else if (ra_password) {
            title_text = say(L"RetroAchievements password", L"Senha do RetroAchievements", L"Contraseña de RetroAchievements");
            hint_text = say(L"Sent once to RetroAchievements and not kept: the console keeps only the sign-in.",
                            L"Vai uma vez para o RetroAchievements e não fica guardada: o console guarda só o acesso.",
                            L"Va una vez a RetroAchievements y no se guarda: la consola guarda solo el acceso.");
        }
        DrawTextEntryPanel(*this, {*page.name_editor, title_text, hint_text, page.editor_notice, ra_password},
                           L::EditorX, L::EditorY);
        const float left = L::EditorX + K::Left;
        const float footer = L::EditorY + K::Footer;
        if (prompt_family == PromptFamily::Keyboard) {
            Text(Tr(T::NameEditorKeyboardHelp), left, footer + 6, 15, Palette::TextSecondary, K::BoxWidth, 24);
        } else {
            ControlPrompt(Navigation::Play, Tr(T::TypeKey), left, footer);
            ControlPrompt(Navigation::AddFolder, Tr(T::DeleteKey), left + 190, footer);
            ControlPrompt(Navigation::Space, Tr(T::SpaceKey), left + 380, footer);
            ControlPrompt(Navigation::Options, Tr(T::DoneKey), left + 570, footer);
            ControlPrompt(Navigation::Back, Tr(T::Cancel), left + 760, footer);
        }
    }
    struct KeyFace {
        std::wstring_view letters;
        unsigned color;
    };
    /// The key or button that does `action` for the controller in use, and its letter's color.
    KeyFace PromptKey(Navigation action) const {
        if (prompt_family == PromptFamily::Keyboard) {
            switch (action) {
            case Navigation::Play: return {L"Enter", Palette::Text};
            case Navigation::Settings: return {L"F1", Palette::Text};
            case Navigation::Options: return {L"F2", Palette::Text};
            case Navigation::Back: return {L"Esc", Palette::Text};
            case Navigation::AddFolder: return {L"O", Palette::Text};
            case Navigation::Space: return {L"Y", Palette::Text};
            case Navigation::Refresh:
            case Navigation::Rescan: return {L"R", Palette::Text};
            case Navigation::Pin: return {L"F", Palette::Text};
            default: return {L"Q", Palette::Text};
            }
        }
        // Xbox letters keep their colors; Nintendo's are monochrome, and its A/B never swap.
        const bool xbox = prompt_family == PromptFamily::Xbox;
        const auto face = [&](std::wstring_view letter, unsigned color) {
            return KeyFace{letter, xbox ? color : ButtonColor::Neutral};
        };
        const bool swap = swap_prompt_faces;
        switch (action) {
        case Navigation::Play:
            return xbox && swap ? face(L"B", ButtonColor::B) : face(L"A", ButtonColor::A);
        case Navigation::Back:
            return xbox && swap ? face(L"A", ButtonColor::A) : face(L"B", ButtonColor::B);
        case Navigation::Settings: return {xbox ? L"View" : L"−", ButtonColor::Neutral};
        case Navigation::Options: return {xbox ? L"Menu" : L"+", ButtonColor::Neutral};
        case Navigation::AddFolder:
        case Navigation::Rescan: return swap ? face(L"Y", ButtonColor::Y) : face(L"X", ButtonColor::X);
        case Navigation::Space:
        case Navigation::Pin:
        case Navigation::Refresh: return swap ? face(L"X", ButtonColor::X) : face(L"Y", ButtonColor::Y);
        default: return {xbox ? L"LB" : L"L", ButtonColor::Neutral};
        }
    }
    Content::Keys ContentKeys() const {
        const auto key = [&](Navigation action) {
            const auto face = PromptKey(action);
            return Content::Key{face.letters, face.color};
        };
        return {key(Navigation::Play), key(Navigation::Back), key(Navigation::AddFolder), key(Navigation::Refresh)};
    }
    /// A prompt's label after its badges; returns the label's width.
    float PromptLabel(std::wstring_view label, float x, float y) {
        const float width = MeasureType(label, TypeRole::LabelLarge);
        Type(label, TypeRole::LabelLarge, x, y + 6, width + 4, Palette::TextSecondary);
        return width;
    }
    /// The badge of the button that does `action`, and its label, on a 32 px line; returns the
    /// width it took with the gap to the next prompt.
    float ControlPrompt(Navigation action, std::wstring_view label, float x, float y) {
        if (action == Navigation::Explore) {
            // The d-pad (the arrow keys on a keyboard): a cross in the badge.
            Round(x, y + 5, 22, 22, 11, Palette::Graphite);
            Outline(x + 0.5f, y + 5.5f, 21, 21, 10.5f, 0xffffff, 0.15f);
            Round(x + 9, y + 10, 4, 12, 1, Palette::Text);
            Round(x + 5, y + 14, 12, 4, 1, Palette::Text);
            return 30 + PromptLabel(label, x + 30, y) + 28;
        }
        if (action == Navigation::Tabs || action == Navigation::Triggers) {
            const bool keyboard = prompt_family == PromptFamily::Keyboard;
            const bool nintendo = prompt_family == PromptFamily::Nintendo;
            const bool triggers = action == Navigation::Triggers;
            const std::wstring_view previous = triggers ? (keyboard ? L"PgUp" : nintendo ? L"ZL" : L"LT")
                                                        : (keyboard ? L"Q" : nintendo ? L"L" : L"LB");
            const std::wstring_view next = triggers ? (keyboard ? L"PgDn" : nintendo ? L"ZR" : L"RT")
                                                    : (keyboard ? L"E" : nintendo ? L"R" : L"RB");
            const float first = BadgeWidth(previous), second = BadgeWidth(next);
            Badge(previous, x + first / 2, y + 16, Palette::Text);
            Badge(next, x + first + 6 + second / 2, y + 16, Palette::Text);
            const float badges = first + 6 + second + 8;
            return badges + PromptLabel(label, x + badges, y) + 28;
        }
        const auto key = PromptKey(action);
        return Prompt(key.letters, key.color, label, x, y);
    }
    /// The width ControlPrompt takes for a one-badge prompt, to lay it out before drawing it.
    float PromptWidth(Navigation action, std::wstring_view label) {
        return BadgeWidth(PromptKey(action).letters) + 8 + MeasureType(label, TypeRole::LabelLarge) + 28;
    }
    /// Eases `tween` toward the row `first`; a jump of more than a page (a new tab) lands at once.
    static float FollowRow(Tween& tween, std::size_t first, float page, Tween::Clock::time_point now) {
        const float target = static_cast<float>(first);
        if (std::abs(target - tween.Value(now)) > page) tween.Snap(target);
        else tween.Set(target, now);
        return tween.Value(now);
    }
    /// The game's options, and the option page open over them.
    void DrawPs2BindingDiagram(const Ps2Row* selected, std::wstring_view assigned, bool pt, bool highlight=true) {
        Round(80,300,500,274,16,Palette::Row);
        std::string_view key=selected ? selected->key : "";
        const auto prefix=key.find("Bind_");
        key=selected && selected->type==Ps2Value::Binding && prefix!=std::string_view::npos ?
            key.substr(prefix+5) : std::string_view{};
        Ps2Pad(key,highlight);
        Round(94,521,472,43,10,Palette::Canvas);
        if(!key.empty() && selected) {
            Type(pt?selected->pt:selected->en,TypeRole::LabelLarge,106,530,228,Palette::Text);
            Type(assigned,TypeRole::LabelLarge,342,530,210,Palette::Accent,1,TextAlign::Trailing);
        }
    }
    void DrawPs2Wizard(const Ps2BindingWizard& wizard) {
        using Phase=Ps2BindingWizard::Phase;
        const bool pt=I18n::CurrentUiLanguage().tag.starts_with(L"pt");
        hits.clear();
        Round(0,0,1280,720,0,Palette::Canvas,.97f);
        Type(L"PlayStation 2",TypeRole::LabelLarge,80,100,1120,Palette::TextSecondary);
        Type(pt?L"Mapear controle":Spanish()?L"Asignar mando":L"Map controller",TypeRole::HeadlineLarge,80,130,1120,Palette::Text);
        const auto progress=std::to_wstring(std::min(wizard.step+1,Ps2BindingCount))+L" / "+std::to_wstring(Ps2BindingCount);
        Type(progress,TypeRole::HeadlineMedium,850,140,350,Palette::Accent,1,TextAlign::Trailing);
        Round(80,196,1120,8,4,Palette::Row);
        Round(80,196,1120*static_cast<float>(wizard.step)/Ps2BindingCount,8,4,Palette::Accent);
        const auto rows=Ps2BindingRows(wizard.port);
        if(wizard.phase==Phase::Review||wizard.phase==Phase::ReviewRelease){
            Type(pt?L"Revise os comandos antes de salvar":Spanish()?L"Revisa los botones antes de guardar":L"Review bindings before saving",TypeRole::BodyLarge,80,216,1120,Palette::TextSecondary);
            for(std::size_t i=0;i<rows.size();++i){
                const auto index=rows[i];if(index>=Ps2Rows.size())continue;
                const float x=80+static_cast<float>(i/8)*376,y=260+static_cast<float>(i%8)*42;
                Round(x,y,360,36,8,Palette::Surface);
                Type(pt?Ps2Rows[index].pt:Ps2Rows[index].en,TypeRole::LabelLarge,x+10,y+8,220,Palette::Text);
                Type(Ps2SettingLabel(index,wizard.inputs[i],pt),TypeRole::LabelLarge,x+214,y+8,136,Palette::Accent,1,TextAlign::Trailing);
            }
            Type(wizard.phase==Phase::ReviewRelease?(pt?L"Solte o botão para continuar":Spanish()?L"Suelta el botón para continuar":L"Release the button to continue"):(pt?L"A · Salvar     X · Refazer último     B · Descartar":Spanish()?L"A · Guardar     X · Repetir el último     B · Descartar":L"A · Save     X · Redo last     B · Discard"),TypeRole::BodyLarge,80,644,1120,Palette::TextSecondary);
            return;
        }
        const auto idx=rows[std::min(wizard.step,Ps2BindingCount-1)];
        if(idx>=Ps2Rows.size())return;
        const auto& def=Ps2Rows[idx];
        const auto label=wizard.candidate>=0?Ps2SettingLabel(idx,wizard.candidate,pt):std::wstring{L"—"};
        DrawPs2BindingDiagram(&def,label,pt,wizard.blink||wizard.phase==Phase::Release);
        const bool release=wizard.phase==Phase::Neutral||wizard.phase==Phase::Release||wizard.phase==Phase::CancelRelease;
        Type(std::wstring{pt?L"Controle ":Spanish()?L"Mando ":L"Controller "}+std::to_wstring(wizard.port),TypeRole::LabelLarge,630,315,550,Palette::TextHint);
        Type(pt?def.pt:def.en,TypeRole::HeadlineMedium,630,356,550,Palette::Text);
        Type(wizard.ambiguous?(pt?L"Use uma entrada por vez.":Spanish()?L"Usa un botón a la vez.":L"Use one input at a time."):
             wizard.duplicate?(pt?L"Botão já usado. Tente outro.":Spanish()?L"Botón ya usado. Prueba otro.":L"Input already used. Try another."):
             release?(pt?L"Solte os botões":Spanish()?L"Suelta los botones":L"Release the inputs"):
             (pt?L"Pressione o botão correspondente":Spanish()?L"Pulsa el botón correspondiente":L"Press the matching input"),
             TypeRole::BodyLarge,630,405,550,Palette::Accent,1,TextAlign::Leading,2);
        if(wizard.device_id.empty())
            Type(pt?L"O controle que apertar primeiro é o que será mapeado.":Spanish()?L"El mando que pulse primero es el que se asigna.":L"The controller that presses first is the one being mapped.",
                 TypeRole::LabelLarge,630,480,550,Palette::TextHint,1,TextAlign::Leading,2);
        const auto next_label=wizard.candidate>=0?(pt?L"Registrado · solte para continuar":Spanish()?L"Registrado · suelta para continuar":L"Recorded · release to continue"):(pt?L"Menu + View  ·  Cancelar":Spanish()?L"Menu + View  ·  Cancelar":L"Menu + View  ·  Cancel");
        Type(next_label,TypeRole::LabelLarge,80,644,1120,Palette::TextSecondary);
    }
    void DrawGameOptionsOverview(const GameOptionsView& view) {
        hits.clear();
        const auto& game=*view.game;
        const bool pt=I18n::CurrentUiLanguage().tag.starts_with(L"pt");
        Round(0,94,1280,626,0,Palette::Canvas,.96f);
        Round(56,124,272,492,20,Palette::Surface,.85f);
        Cover(game,80,148,224);
        Type(LibraryDisplayTitle(game),TypeRole::HeadlineSmall,80,390,224,Palette::Text,1,TextAlign::Leading,3);
        Type(LibraryPlatformLabel(game),TypeRole::LabelLarge,80,510,224,Palette::TextSecondary);
        Type(pt?L"Opções do jogo":Spanish()?L"Opciones del juego":L"Game options",TypeRole::HeadlineLarge,360,128,864,Palette::Text);
        const auto options=GameOptions(view.page.foreign,view.page.ps2,view.page.gow3,view.page.classic);
        for(std::size_t i=0;i<options.size();++i){
            const float x=360+static_cast<float>(i%2)*432,y=192+static_cast<float>(i/2)*104;
            constexpr float w=416,h=88;
            const bool focused=i==view.page.selected;
            if(focused)FocusGlow(x,y,w,h,16,1);
            Round(x,y,w,h,16,focused?Palette::RowActive:Palette::Surface,.94f);
            Outline(x+.5f,y+.5f,w-1,h-1,15.5f,focused?Palette::Accent:0xffffff,focused?.95f:.06f,focused?2.f:1.f);
            Round(x+16,y+16,56,56,14,Palette::Canvas);
            Icon(GameOptionIcon(options[i]),x+28,y+28,focused?Palette::Accent:Palette::TextSecondary);
            auto label=Tr(GameOptionTitle(options[i]));
            if(const auto ps2=Ps2OptionPage(options[i])){
                constexpr std::array br{L"Gráficos",L"Áudio",L"Controles",L"Sistema",L"Salvamentos"};
                constexpr std::array en{L"Graphics",L"Audio",L"Controls",L"System",L"Saves"};
                constexpr std::array sp{L"Gráficos",L"Audio",L"Mandos",L"Sistema",L"Partidas"};
                label=(pt?br:Spanish()?sp:en)[static_cast<std::size_t>(*ps2)];
            }else if(options[i]==GameOption::Favorite)label=Tr(game.pinned?T::Unpin:T::Pin);
            else if(options[i]==GameOption::Edit)label=GameEditTitle();
            Type(label,TypeRole::BodyLarge,x+88,y+30,w-112,Palette::Text,1,TextAlign::Leading,2);
            AddHit(x,y,w,h,LibraryHit::GameOptionSelect,i);
        }
        Round(56,644,1168,1,0,Palette::Graphite);
        ControlPrompt(Navigation::Play,Tr(T::Open),56,646);
        const auto back=Tr(T::Back);
        ControlPrompt(Navigation::Back,back,1224-PromptWidth(Navigation::Back,back)+28,646);
    }
    void DrawGameOptions(const GameOptionsView& view) {
        hits.clear();
        if(view.page.overview&&view.game){DrawGameOptionsOverview(view);return;}
        manager_targets = (view.page.page == GameOption::Cheats && view.cheats) ||
            (view.page.page == GameOption::Mods && view.mods && view.mods_page &&
            view.mods_page->screen == Mods::ModsScreen::List && !view.mods->Busy());
        if (view.content && !view.game) {
            Content::DrawContentPanel(*this, *view.content, Tr(T::ContentOverview), ContentKeys());
            return;
        }
        const LibraryEntry& game = *view.game;
        const bool modal = view.page.page == GameOption::Mods && view.mods_page &&
                           view.mods_page->screen != Mods::ModsScreen::List;
        const bool expandable = view.page.page == GameOption::Mods || view.page.page == GameOption::Cheats;
        const float body_bottom = view.page.page == GameOption::Mods && view.mods_page &&
            view.mods_page->tab == Mods::ModsTab::Explore ? GameOptionsLayout::GridBottom : GameOptionsLayout::ListBottom;
        const auto now = Tween::Clock::now();
        management_collapse.Set(expandable && view.page.focus == GameOptionsFocus::Content ? GameOptionsLayout::HeroCollapse : 0.0f, now);
        const float offset = expandable && !modal ? management_collapse.Value(now) : 0;
        const bool keyboard = prompt_family == PromptFamily::Keyboard;
        const bool nintendo = prompt_family == PromptFamily::Nintendo;
        const std::wstring_view previous_tab = keyboard ? L"PgUp" : nintendo ? L"ZL" : L"LT";
        const std::wstring_view next_tab = keyboard ? L"PgDn" : nintendo ? L"ZR" : L"RT";
        constexpr float footer = GameOptionsLayout::Footer;
        // B, the way out, always ends the bar at the right margin.
        const auto back_prompt = [&](std::wstring_view label) {
            const float width = BadgeWidth(PromptKey(Navigation::Back).letters) + 8 +
                                MeasureType(label, TypeRole::LabelLarge);
            ControlPrompt(Navigation::Back, label, 1224 - width, footer);
        };
        D2D1_MATRIX_3X2_F base_transform;
        target->GetTransform(&base_transform);
        const auto begin_body = [&] {
            if (modal) return;
            target->PushAxisAlignedClip(D2D1::RectF(0, GameOptionsLayout::BodyTop - offset, 1280, body_bottom), D2D1_ANTIALIAS_MODE_ALIASED);
            target->SetTransform(D2D1::Matrix3x2F::Translation(0, -offset) * base_transform);
            manager_offset = offset;
            manager_bottom = body_bottom;
            manager_clip = true;
        };
        const auto end_body = [&] {
            if (modal) return;
            target->SetTransform(base_transform);
            target->PopAxisAlignedClip();
            manager_offset = 0;
            manager_clip = false;
        };
        // The triggers move between the page's own tabs; the bumpers between the game's options.
        const auto internal_prompt = [&](std::wstring_view label, float left) {
            const float first = BadgeWidth(previous_tab);
            Badge(previous_tab, left + first / 2, footer + 16, Palette::Text);
            return first + 6 + Prompt(next_tab, Palette::Text, label, left + first + 6, footer);
        };

        Round(0, 0, 1280, 720, 0, Palette::Canvas, 0.86f);
        if (view.page.page == GameOption::Cheats && view.cheats) {
            using L = Cheats::CheatsLayout;
            constexpr float x = (1280 - L::Width) / 2, y = (720 - L::Height) / 2;
            const Cheats::CheatsView manager{*view.cheats, view.cheats_page, game.name, view.notice, false,
                view.page.focus == GameOptionsFocus::Content, view.page.focus == GameOptionsFocus::ManagerTabs,
                previous_tab, next_tab, FollowRow(list_scroll, view.cheats_page.first, L::VisibleRows, now)};
            begin_body();
            Cheats::DrawCheatsPanel(*this, manager, x, y);
            end_body();
            Round(0, body_bottom, 1280, 720 - body_bottom, 0, Palette::Canvas);
            Round(40, GameOptionsLayout::FooterLine, 1200, 1, 0, Palette::Graphite);
            Cheats::DrawCheatsStatus(*this, manager, x, y);
            if (view.page.focus == GameOptionsFocus::Content) {
                float next = 56;
                next += ControlPrompt(Navigation::Play, Tr(T::ToggleCheat), next, footer);
                next += ControlPrompt(Navigation::AddFolder, Tr(T::AllCheats), next, footer);
                if (Cheats::CheatTabCount(view.cheats->Catalog()) > 1)
                    next += internal_prompt(Tr(T::Category), next);
                ControlPrompt(Navigation::Refresh, Tr(T::Refresh), next, footer);
                back_prompt(Tr(T::Back));
            }
        } else if (view.page.page == GameOption::Mods && view.mods && view.mods_page) {
            using L = Mods::ModsLayout;
            using Button = Mods::ModsPrompt::Button;
            constexpr float x = (1280 - L::Width) / 2, y = (720 - L::Height) / 2;
            const Mods::ModsView manager{*view.mods, *view.mods_page, game.name, view.notice,
                view.page.focus == GameOptionsFocus::Content, view.page.focus == GameOptionsFocus::ManagerTabs,
                previous_tab, next_tab, PromptKey(Navigation::Play).letters, PromptKey(Navigation::Play).color,
                FollowRow(list_scroll, view.mods_page->first, L::VisibleRows, now),
                FollowRow(grid_scroll, view.mods_page->card_first / L::Columns, 2, now), body_bottom + offset};
            begin_body();
            Mods::DrawModsPanel(*this, manager, x, y);
            end_body();
            if (!modal) {
                Round(0, body_bottom, 1280, 720 - body_bottom, 0, Palette::Canvas);
                Round(40, GameOptionsLayout::FooterLine, 1200, 1, 0, Palette::Graphite);
                Mods::DrawModsStatus(*this, manager, x, y);
            }
            float next = 56;
            for (const auto& prompt : Mods::ModsPrompts(*view.mods, *view.mods_page)) {
                // On the tab bars, the bars' own prompts below speak instead.
                if (!modal && view.page.focus != GameOptionsFocus::Content) break;
                const auto label = Tr(prompt.label);
                if (prompt.button == Button::B) {
                    back_prompt(label);
                    continue;
                }
                const Navigation action = prompt.button == Button::A      ? Navigation::Play
                                          : prompt.button == Button::X    ? Navigation::AddFolder
                                          : prompt.button == Button::Y    ? Navigation::Refresh
                                          : prompt.button == Button::Menu ? Navigation::Options
                                                                          : Navigation::Tabs;
                next += action == Navigation::Tabs ? internal_prompt(label, next) :
                    ControlPrompt(action, label, next, footer);
            }
        } else if (view.x360) {
            X360::DrawContentPage(*this, *view.x360, LibraryDisplayTitle(game), ContentKeys());
        } else if (view.content) {
            Content::DrawContentPanel(*this, *view.content, game.name, ContentKeys());
        } else {
            ManagementSurface(0, 0, 1280, 720, GameOptionsLayout::Footer);
            // The panes that act in place: what A does, explained, and A once more confirms it.
            const auto in_place = [&](GameOption option, std::wstring_view body, std::wstring_view action) {
                Card(56, 214, 1168, 264, 24);
                Icon(GameOptionIcon(option), 80, 240, Palette::Text);
                Type(Tr(GameOptionTitle(option)), TypeRole::HeadlineMedium, 132, 234, 1056, Palette::Text);
                Type(body, TypeRole::BodyLarge, 80, 298, 1120, Palette::TextHint, 1, TextAlign::Leading, 3);
                if (!action.empty()) Prompt(PromptKey(Navigation::Play).letters, Palette::Text, action, 80, 404);
            };
            const auto option = GameOptions(view.page.foreign, view.page.ps2, view.page.gow3, view.page.classic)[view.page.selected];
            if (option == GameOption::Gow3Graphics) {
                const bool pt = I18n::CurrentUiLanguage().tag.starts_with(L"pt");
                const auto& choices = view.page.gow3_graphics.choices;
                Card(56, 214, 1168, 420, 24);
                Icon(UiIcon::Display, 80, 240, Palette::Text);
                Type(L"God of War III", TypeRole::HeadlineMedium, 132, 234, 1056, Palette::Text);
                Type(pt ? L"Vale na próxima vez que o jogo abrir." : Spanish() ? L"Se aplica la próxima vez que se abra el juego." : L"Applies the next time the game opens.",
                     TypeRole::Label, 80, 278, 1120, Palette::TextHint);
                const auto row = [&](std::size_t index, std::wstring_view label, std::wstring_view value) {
                    const float y = 310 + static_cast<float>(index) * 54;
                    Round(80, y, 1120, 46, 12, index == view.page.gow3_graphics_row ? Palette::RowActive : Palette::Surface);
                    Type(label, TypeRole::BodyLarge, 100, y + 10, 720, Palette::Text);
                    Type(value, TypeRole::BodyLarge, 840, y + 10, 336, Palette::Text, 1, TextAlign::Center);
                    AddHit(80, y, 1120, 46, LibraryHit::ManagerRow, index);
                };
                const auto toggle = [&](std::size_t i) -> std::wstring_view {
                    return choices[i] ? (pt ? L"Ativado" : Spanish() ? L"Activado" : L"On") : (pt ? L"Desativado" : Spanish() ? L"Desactivado" : L"Off");
                };
                row(0, pt ? L"Resolução interna" : Spanish() ? L"Resolución interna" : L"Internal resolution", Gow3ResolutionLabels[choices[0] % Gow3Resolutions.size()]);
                row(1, pt ? L"Shaders assíncronos" : Spanish() ? L"Shaders asíncronos" : L"Async shaders", toggle(1));
                row(2, pt ? L"Leitura adiada da GPU" : Spanish() ? L"Lectura diferida de GPU" : L"Deferred readback", toggle(2));
                row(3, pt ? L"Reutilizar leitura da GPU" : Spanish() ? L"Reutilizar lectura de GPU" : L"Stale readback", toggle(3));
                row(4, pt ? L"Preparar os efeitos antes do jogo" : Spanish() ? L"Preparar los efectos antes del juego" : L"Prepare effects before the game", toggle(4));
                Prompt(PromptKey(Navigation::Play).letters, Palette::Text, Tr(T::Change), 80, 594);
            } else if (option == GameOption::X360Graphics) {
                const bool pt = I18n::CurrentUiLanguage().tag.starts_with(L"pt"), es = Spanish(), own = view.page.xenia_own;
                Card(56, 214, 1168, 420, 24);
                Type(Tr(GameOptionTitle(option)), TypeRole::HeadlineSmall, 80, 228, 300, Palette::Text);
                Type(own ? (pt ? L"Só este jogo usa estes ajustes. O menu durante o jogo também os muda." :
                            es ? L"Solo este juego usa estos ajustes. El menú durante el juego también los cambia." :
                                 L"Only this game uses these settings. The menu during the game changes them too.") :
                           (pt ? L"Iguais aos de todos os jogos de Xbox 360. Mude um e ele passa a ser só deste jogo." :
                            es ? L"Iguales a los de todos los juegos de Xbox 360. Cambia uno y será solo de este juego." :
                                 L"The same as for every Xbox 360 game. Change one and it becomes this game's own."),
                     TypeRole::Label, 390, 235, 810, Palette::TextHint, 1, TextAlign::Trailing);
                for (std::size_t k = 0; k <= XeniaDisplayRows; ++k) {
                    const float y = 268 + static_cast<float>(k) * 40;
                    auto [name, value] = k ? XeniaRowText(view.page.xenia, k - 1) :
                        std::pair<std::wstring, std::wstring>{pt ? L"Ajustes próprios deste jogo" : es ? L"Ajustes propios de este juego" : L"This game's own settings",
                                                              std::wstring{Tr(own ? T::Yes : T::No)}};
                    const bool active = k == view.page.xenia_row;
                    Round(80, y, 1120, 36, 10, active ? Palette::RowActive : Palette::Surface);
                    Type(name, TypeRole::Body, 100, y + 8, 720, Palette::Text);
                    Type(view.page.xenia_loaded ? std::wstring_view{value} : std::wstring_view{L"—"}, TypeRole::Body, 840, y + 8, 336,
                         own || !k ? Palette::Text : Palette::TextSecondary, 1, TextAlign::Center);
                    AddHit(80, y, 1120, 36, LibraryHit::ManagerRow, k);
                }
            } else if (const auto page = Ps2OptionPage(option)) {
                const bool pt = I18n::CurrentUiLanguage().tag.starts_with(L"pt");
                const auto& settings = view.page.ps2_graphics;
                Round(56,214,1168,414,18,Palette::Surface,.72f);
                Icon(GameOptionIcon(option), 80, 234, Palette::Text);
                constexpr std::array en_titles{L"Graphics", L"Audio", L"Controls", L"System", L"Saves"};
                constexpr std::array pt_titles{L"Gráficos", L"Áudio", L"Controles", L"Sistema", L"Saves"};
                const auto n = static_cast<std::size_t>(*page);
                constexpr std::array es_titles{L"Gráficos", L"Audio", L"Mandos", L"Sistema", L"Partidas"};
                Type(pt ? pt_titles[n] : Spanish() ? es_titles[n] : en_titles[n], TypeRole::HeadlineMedium, 132, 232, 1056, Palette::Text);
                const auto scope = view.page.ps2_per_game ? (pt ? L"Este jogo" : Spanish() ? L"Este juego" : L"This game") :
                    (pt ? L"Global" : L"Global");
                const auto count = Ps2RowCount(*page, view.page.ps2_pad_port, view.page.ps2_macro_bank, view.page.ps2_system_bank,&view.page.ps2_usb_bindings,view.page.ps2_graphics_bank);
                std::wstring scope_label = view.page.ps2_settings_loaded ?
                    std::wstring{scope} :
                    (pt ? L"Falha ao ler perfil" : Spanish() ? L"No se pudo leer el perfil" : L"Profile read failed");
                std::wstring subgroup;
                if (*page == Ps2Page::Graphics) {
                    constexpr std::array en{L"Display",L"Image quality",L"Performance",L"On-screen display",L"Textures and captures",L"Advanced"};
                    constexpr std::array br{L"Tela e resolução",L"Qualidade de imagem",L"Desempenho",L"Indicadores na tela",L"Texturas e capturas",L"Avançado"};
                    constexpr std::array sp{L"Pantalla y resolución",L"Calidad de imagen",L"Rendimiento",L"Indicadores en pantalla",L"Texturas y capturas",L"Avanzado"};
                    subgroup=(pt ? br : Spanish() ? sp : en)[view.page.ps2_graphics_bank];
                }
                if (*page == Ps2Page::Controls) {
                    constexpr std::array ports{L"1A",L"2A",L"1B",L"1C",L"1D",L"2B",L"2C",L"2D"};
                    subgroup=std::wstring(pt?L"Controle ":Spanish()?L"Mando ":L"Controller ")+ports[view.page.ps2_pad_port-1];
                    if(view.page.ps2_macro_bank) subgroup+=L" · Macro "+std::to_wstring(view.page.ps2_macro_bank);
                }
                if (*page == Ps2Page::System) {
                    constexpr std::array en{L"Emulation",L"Network and HDD",L"USB",L"Hotkeys",L"USB bindings"};
                    constexpr std::array br{L"Emulação",L"Rede e HDD",L"USB",L"Atalhos",L"Controles USB"};
                    constexpr std::array sp{L"Emulación",L"Red y HDD",L"USB",L"Atajos",L"Controles USB"};
                    subgroup=(pt ? br : Spanish() ? sp : en)[view.page.ps2_system_bank];
                }
                if (view.page.ps2_storage_busy) scope_label = pt ? L"Criando armazenamento..." : Spanish() ? L"Creando almacenamiento..." : L"Creating storage...";
                Type(scope_label,TypeRole::Label,80,272,260,Palette::TextHint);
                if(!subgroup.empty()) Type(subgroup,TypeRole::LabelLarge,350,268,600,Palette::Text,1,TextAlign::Center);
                const std::wstring position=std::to_wstring(count?std::min(view.page.ps2_graphics_row+1,count):0)+L" / "+std::to_wstring(count);
                Type(position,TypeRole::Label,960,272,240,Palette::TextHint,1,TextAlign::Trailing);
                if(count==0 && *page==Ps2Page::System && view.page.ps2_system_bank==4)
                    Type(pt?L"Selecione um periférico USB com controles configuráveis":Spanish()?L"Selecciona un periférico USB con controles configurables":L"Select a USB peripheral with configurable controls",TypeRole::BodyLarge,100,330,1080,Palette::TextHint);
                const bool diagram=*page==Ps2Page::Controls && view.page.ps2_macro_bank==0;
                if(diagram) {
                    const Ps2Row* selected=nullptr;
                    std::wstring binding;
                    if(view.page.ps2_graphics_row<count) {
                        const auto k=Ps2RowIndex(*page,view.page.ps2_graphics_row,view.page.ps2_pad_port,view.page.ps2_macro_bank,view.page.ps2_system_bank,&view.page.ps2_usb_bindings,view.page.ps2_graphics_bank);
                        if(k<Ps2Rows.size()) {
                            selected=&Ps2Rows[k];
                            const int v=settings.values[k]>=0?settings.values[k]:view.page.ps2_global_graphics.values[k];
                            binding=!view.page.ps2_settings_loaded?L"—":Ps2SettingLabel(k,v,pt);
                            if(view.page.ps2_settings_loaded&&view.page.ps2_per_game&&settings.values[k]<0&&v>=0)binding+=L" · global";
                        }
                    }
                    DrawPs2BindingDiagram(selected,binding,pt);
                    Round(94,580,472,36,10,Palette::RowActive);
                    Type(pt?L"X  ·  Mapear todos os botões":Spanish()?L"X  ·  Asignar todos los botones":L"X  ·  Map all inputs",TypeRole::LabelLarge,104,587,452,Palette::Text,1,TextAlign::Center);
                    AddHit(94,580,472,36,LibraryHit::ManagerRow,SIZE_MAX);
                }
                const float rx=diagram?600.0f:80.0f, rw=diagram?600.0f:1120.0f;
                const float label_width=diagram?330.0f:720.0f, value_x=diagram?958.0f:840.0f, value_width=diagram?220.0f:336.0f;
                constexpr std::size_t visible = 5;
                const auto focus=count?std::min(view.page.ps2_graphics_row,count-1):0;
                const auto first=std::min(focus>visible/2?focus-visible/2:0,count>visible?count-visible:0);
                if(count) {
                    const auto selected_key=Ps2RowIndex(*page,focus,view.page.ps2_pad_port,view.page.ps2_macro_bank,view.page.ps2_system_bank,&view.page.ps2_usb_bindings,view.page.ps2_graphics_bank);
                    if(selected_key!=ps2_focus_key) {
                        ps2_focus_key=selected_key;
                        ps2_focus_in.Snap(.65f);
                        ps2_focus_in.Set(1,now);
                    }
                }
                const float focus_alpha=ps2_focus_in.Value(now);
                for (std::size_t index = first; index < count && index < first+visible; ++index) {
                    const auto k = Ps2RowIndex(*page, index, view.page.ps2_pad_port, view.page.ps2_macro_bank, view.page.ps2_system_bank,&view.page.ps2_usb_bindings,view.page.ps2_graphics_bank);
                    if(k>=Ps2Rows.size()) continue;
                    const auto& row = Ps2Rows[k];
                    const float y = 300 + static_cast<float>(index-first) * 56;
                    const bool active = index == focus;
                    if(active) FocusGlow(rx,y,rw,48,12,focus_alpha);
                    Round(rx,y,rw,48,12,active?Palette::RowActive:Palette::Canvas,active?0.95f:0.48f);
                    Outline(rx+.5f,y+.5f,rw-1,47,11.5f,0xffffff,active?0.15f:0.04f);
                    if(active) Round(rx+3,y+10,3,28,1.5f,Palette::Accent);
                    if(row.type==Ps2Value::UsbBinding)
                        Type(view.page.ps2_usb_bindings.at(k).label,TypeRole::BodyLarge,rx+20,y+10,label_width,Palette::Text);
                    else Type(pt ? row.pt : row.en,TypeRole::BodyLarge,rx+20,y+10,label_width,Palette::Text);
                    const auto effective=settings.values[k]>=0?settings.values[k]:view.page.ps2_global_graphics.values[k];
                    auto value = Ps2SettingLabel(k,effective,pt);
                    if (view.page.ps2_per_game && settings.values[k] == -1 && row.type != Ps2Value::File && effective>=0)
                        value += L" · global";
                    if (row.type == Ps2Value::File) {
                        const std::string_view section = row.section;
                        const auto& files = section == "Network" ? view.page.ps2_hdd_files :
                            section == "USB" ? view.page.ps2_usb_files :
                            *page == Ps2Page::System ? view.page.ps2_bios_files : view.page.ps2_card_files;
                        const auto& actual=settings.files[k].empty()&&view.page.ps2_per_game?view.page.ps2_global_graphics.files[k]:settings.files[k];
                        if (!actual.empty()) {
                            try { value = winrt::to_hstring(actual).c_str(); } catch (...) {}
                            if(view.page.ps2_per_game&&settings.files[k].empty())value+=L" · global";
                        } else value = files.empty() ? (section == "Network" ? (pt ? L"Sem imagem .raw" : Spanish() ? L"Sin imagen .raw" : L"No .raw image") :
                            section == "USB" ? (pt ? L"Sem imagem USB" : Spanish() ? L"Sin imagen USB" : L"No USB image") :
                            (pt ? L"Importar pelo Portal" : Spanish() ? L"Importar por el Portal" : L"Import via Portal")) :
                            view.page.ps2_per_game ? (pt ? L"Seguir global" : Spanish() ? L"Seguir global" : L"Follow global") : (pt ? L"Automático" : Spanish() ? L"Automático" : L"Automatic");
                    }
                    if(row.type==Ps2Value::AudioEndpoint)
                        value=Ps2AudioEndpointLabel(settings,view.page.ps2_global_graphics,view.page.ps2_per_game,view.page.ps2_audio_catalogue,k,pt);
                    if(row.type==Ps2Value::UsbBinding)
                        value=Ps2UsbBindingLabel(settings,view.page.ps2_global_graphics,view.page.ps2_per_game,view.page.ps2_usb_bindings,k,pt);
                    if(row.type==Ps2Value::UsbEndpoint)
                        value=Ps2UsbEndpointLabel(settings,view.page.ps2_global_graphics,view.page.ps2_per_game,view.page.ps2_usb_endpoints,k,pt);
                    if (row.type == Ps2Value::UsbSubtype)
                        value = Ps2UsbSubtypeLabel(settings,view.page.ps2_global_graphics,view.page.ps2_per_game,view.page.ps2_usb_catalogue,k,pt);
                    if (row.type == Ps2Value::MacroBank) value = Ps2SettingLabel(k, static_cast<int>(view.page.ps2_macro_bank), pt);
                    else if (row.type == Ps2Value::CreateCard) value = Ps2SettingLabel(k, static_cast<int>(view.page.ps2_card_create_type), pt);
                    else if (row.type == Ps2Value::CreateHdd) value = Ps2SettingLabel(k, static_cast<int>(view.page.ps2_hdd_create_type), pt);
                    else if (row.type == Ps2Value::BackupCard) {
                        const auto& files = view.page.ps2_card_files;
                        value = pt ? L"Sem cartões" : Spanish() ? L"Sin tarjetas" : L"No cards";
                        if (!files.empty()) {
                            try { value = winrt::to_hstring(files[view.page.ps2_backup_card_index % files.size()]).c_str(); } catch (...) {}
                        }
                    }
                    else if (!view.page.ps2_settings_loaded) value = L"—";
                    if(row.type==Ps2Value::Toggle && view.page.ps2_settings_loaded && settings.values[k]>=0) {
                        Type(value,TypeRole::LabelLarge,value_x,y+13,value_width-74,Palette::TextSecondary,1,TextAlign::Trailing);
                        Switch(1124,y+10,settings.values[k]!=0,active);
                    } else Type(value,TypeRole::BodyLarge,value_x,y+10,value_width,
                         Palette::Text,1,TextAlign::Trailing);
                    AddHit(rx,y,rw,48,LibraryHit::ManagerRow,index);
                }
                if(count>visible) ScrollIndicator(1208,300,272,first,visible,count);
                if(*page==Ps2Page::Graphics && count) {
                    const auto selected_row=Ps2RowIndex(*page,focus,view.page.ps2_pad_port,view.page.ps2_macro_bank,view.page.ps2_system_bank,&view.page.ps2_usb_bindings,view.page.ps2_graphics_bank);
                    if(selected_row<Ps2Rows.size()) {
                        const auto hint=Ps2GraphicsHint(Ps2Rows[selected_row].key,pt,Spanish());
                        if(!hint.empty()) Type(hint,TypeRole::Label,100,580,1080,Palette::TextHint);
                    }
                }
                // Keep action hints in the shared footer, not inside the settings card.
            } else if (option == GameOption::Edit) {
                const auto tag = I18n::CurrentUiLanguage().tag;
                const bool pt = tag.starts_with(L"pt"), es = tag.starts_with(L"es");
                const auto tr = [&](const wchar_t* br, const wchar_t* en, const wchar_t* sp) { return pt ? br : es ? sp : en; };
                Card(56, 214, 1168, 300, 24);
                Icon(UiIcon::Camera, 80, 240, Palette::Text);
                Type(GameEditTitle(), TypeRole::HeadlineMedium, 132, 234, 1056, Palette::Text);
                Type(tr(L"O nome e a capa que a biblioteca e o Portal mostram. O arquivo do jogo não muda.",
                        L"The name and cover the library and the Portal show. The game's file does not change.",
                        L"El nombre y la portada que muestran la biblioteca y el Portal. El archivo del juego no cambia."),
                     TypeRole::BodyLarge, 80, 290, 1120, Palette::TextHint, 1, TextAlign::Leading, 2);
                float x = 80;
                x += ControlPrompt(Navigation::Play, tr(L"Renomear", L"Rename", L"Renombrar"), x, 380) + 24;
                x += ControlPrompt(Navigation::AddFolder, tr(L"Capa do pendrive (PNG ou JPEG)", L"Cover from a drive (PNG or JPEG)", L"Portada del USB (PNG o JPEG)"), x, 380) + 24;
                ControlPrompt(Navigation::Refresh, tr(L"Voltar ao original", L"Back to the original", L"Volver al original"), x, 380);
                Type(tr(L"No Portal, o lápis do jogo faz o mesmo pelo celular ou computador.",
                        L"In the Portal, the game's pencil does the same from a phone or computer.",
                        L"En el Portal, el lápiz del juego hace lo mismo desde el móvil o el PC."),
                     TypeRole::Label, 80, 440, 1120, Palette::TextSecondary);
            } else if (option == GameOption::Favorite) {
                const auto& source = game.source_name;
                const std::wstring body = game.developer + (source.empty() ? L"" : L" · " + source);
                in_place(option, body, Tr(game.pinned ? T::Unpin : T::Pin));
            } else if (option == GameOption::Pulse) {
                const auto pulse = game.pulse_saved.empty() ? std::wstring{Tr(T::PulseNone)} :
                    I18n::Format(game.pulse_current ? T::PulseSavedOn : T::PulseSavedOther, {game.pulse_saved});
                const auto discard = I18n::Format(T::PulseDiscardConfirm, {PromptKey(Navigation::Play).letters});
                in_place(option, pulse, game.pulse_saved.empty() ? std::wstring_view{} : std::wstring_view{discard});
            } else if (option == GameOption::Graphics && view.graphics && view.global_graphics) {
                // The graphics sections and the reset row, or the open section's rows: each one the
                // game's own or what it follows. They may not all fit: the window follows the focus.
                const auto& cursor = view.graphics_cursor;
                const auto focused_row = GraphicsCursorRow(cursor, true);
                const bool advanced = focused_row && IsAdvancedRow(*focused_row) && *focused_row != GraphicsRow::ResetAdvanced;
                std::wstring header{Tr(advanced ? T::GameGraphicsAdvancedHint : T::GameGraphicsHint)};
                if (cursor.section) header = std::wstring{Tr(GraphicsSectionTitle(*cursor.section))} + L" · " + header;
                Type(header, TypeRole::Body, 56, 222, 1168, Palette::TextSecondary);
                std::vector<SettingsRow> items;
                if (!cursor.section) {
                    for (const GraphicsSection section : GraphicsSections(true))
                        items.push_back({SettingsRow::Kind::Open, std::wstring{Tr(GraphicsSectionTitle(section))},
                                         std::wstring{Tr(GraphicsSectionHint(section))}, {}});
                    items.push_back({SettingsRow::Kind::Open, std::wstring{Tr(GraphicsRowTitle(GraphicsRow::ResetAdvanced))},
                                     GraphicsRowHint(GraphicsRow::ResetAdvanced), {}});
                } else {
                    for (const GraphicsRow row : GraphicsSectionRows(*cursor.section, true))
                        items.push_back({SettingsRow::Kind::Choice, std::wstring{Tr(GraphicsRowTitle(row))},
                                         GraphicsRowHint(row),
                                         GameGraphicsRowValue(*view.global_graphics, *view.graphics, row)});
                }
                const bool focused = view.page.focus == GameOptionsFocus::Content;
                static constexpr std::size_t Visible = 6;
                const std::size_t shown = std::min(items.size(), Visible);
                const std::size_t first = cursor.selected >= Visible ? cursor.selected - Visible + 1 : 0;
                for (std::size_t i = first; i < first + shown && i < items.size(); ++i) {
                    const float y = 262 + static_cast<float>(i - first) * SettingsRowStride;
                    DrawSettingsRow(items[i], 56, y, 1168, SettingsRowHeight, focused && i == cursor.selected, 1.0f);
                }
                ScrollIndicator(1232, 262, Visible * SettingsRowStride - (SettingsRowStride - SettingsRowHeight), first,
                                Visible, items.size());
                if (focused) {
                    float next = 56;
                    next += ControlPrompt(Navigation::Play, Tr(cursor.section ? T::Change : T::Open), next, footer);
                    ControlPrompt(Navigation::Refresh, Tr(T::GameGraphicsSync), next, footer);
                    back_prompt(Tr(T::Back));
                }
            } else if (option == GameOption::Remove) {
                const bool external = IsStoragePath(game.launch_path);
                in_place(option, Tr(external ? T::GameRemoveExternal :
                                    view.other_copies ? T::GameRemoveCopyWarning : T::GameRemoveWarning),
                         external ? std::wstring_view{} : Tr(T::GameRemove));
            } else {
                // No pane to show: the game's title is on its way, or this game cannot have one.
                const T waiting = game.title_loaded && !view.page.activate ? T::GameOptionUnavailable : T::CheatsUnavailable;
                Type(view.notice.empty() ? Tr(waiting) : view.notice, TypeRole::BodyLarge, 56, 230, 1168, Palette::TextHint,
                     1, TextAlign::Leading, 3);
            }
        }
        if (view.mods_page && view.page.page == GameOption::Mods &&
            view.mods_page->screen != Mods::ModsScreen::List) return; // A modal covers the game content.
        // The global header stays fixed; the game's line folds up behind it.
        using G = GameOptionsLayout;
        Round(0, G::GlobalHeaderBottom, 1280, G::BodyTop - G::GlobalHeaderBottom - offset, 0, Palette::Canvas);
        if (offset < G::HeroCollapse) {
            target->PushAxisAlignedClip(D2D1::RectF(0, G::GlobalHeaderBottom, 1280, G::HeroClipBottom - offset),
                                        D2D1_ANTIALIAS_MODE_ALIASED);
            const float top = G::HeroTop - offset;
            Cover(game, 56, top, G::HeroHeight);
            const float title_left = 56 + G::HeroHeight + 16;
            const float title_width = 1224 - title_left;
            Type(LibraryDisplayTitle(game), TypeRole::HeadlineSmall, title_left, top + 2, title_width, Palette::Text);
            // Keep secondary metadata below the title, not competing for its width.
            std::wstring about = game.developer;
            const auto add = [&](std::wstring_view part) {
                if (part.empty()) return;
                if (!about.empty()) about += L"  \u00b7  ";
                about += part;
            };
            add(game.display_version);
            if (game.play_seconds > 0) add(FormatPlayTime(game.play_seconds));
            Type(about, TypeRole::Label, title_left, top + 28, title_width, Palette::TextHint);
            target->PopAxisAlignedClip();
        }
        const auto options = GameOptions(view.page.foreign, view.page.ps2, view.page.gow3, view.page.classic);
        const float sections = G::SectionsTop - offset;
        Round(56, sections, 1168, G::SectionsHeight, G::SectionsHeight / 2, Palette::Surface);
        Outline(56.5f, sections + 0.5f, 1167, G::SectionsHeight - 1,
                G::SectionsHeight / 2 - 0.5f, 0xffffff, 0.09f);
        Badge(keyboard ? L"Q" : nintendo ? L"L" : L"LB", 80, sections + G::SectionsHeight / 2, Palette::Text);
        Badge(keyboard ? L"E" : nintendo ? L"R" : L"RB", 1200, sections + G::SectionsHeight / 2, Palette::Text);
        // The bar spans the bumpers' gap, shared by however many options there are.
        const float tab_width = 1080.0f / static_cast<float>(options.size());
        for (std::size_t i = 0; i < options.size(); ++i) {
            const float left = 100 + static_cast<float>(i) * tab_width;
            const bool active = i == view.page.selected;
            if (active) {
                Round(left,sections+4,tab_width-4,36,10,Palette::RowActive);
                Round(left+12,sections+37,tab_width-28,3,1.5f,Palette::Accent);
            }
            auto tab_label = options[i] == GameOption::Edit ? std::wstring_view{GameEditTitle()} : Tr(GameOptionTitle(options[i]));
            if (const auto page = Ps2OptionPage(options[i])) {
                constexpr std::array en{L"Graphics", L"Audio", L"Controls", L"System", L"Saves"};
                constexpr std::array pt{L"Gráficos", L"Áudio", L"Controles", L"Sistema", L"Saves"};
                tab_label = I18n::CurrentUiLanguage().tag.starts_with(L"pt") ? pt[static_cast<std::size_t>(*page)] : en[static_cast<std::size_t>(*page)];
            }
            Type(tab_label, TypeRole::LabelLarge, left + 6, sections + 12,
                tab_width - 16, active ? Palette::Text : Palette::TextSecondary, 1, TextAlign::Center);
            AddHit(left, sections + 4, tab_width - 4, 36, LibraryHit::GameOptionSelect, i);
        }
        // A confirmation names the key that confirms on this controller ("{0}").
        if (!view.notice.empty() && view.page.page != GameOption::Mods && view.page.page != GameOption::Cheats)
            Type(I18n::Format(view.notice, {PromptKey(Navigation::Play).letters}), TypeRole::Label, 56, G::Status,
                 1168, Palette::Warning);
        // The panes that act in place have no prompts of their own; on the manager's tabs (a
        // pointer put the focus there), the bar's prompts speak over the pane's.
        if(view.page.focus==GameOptionsFocus::Content && view.page.ps2 && Ps2OptionPage(options[view.page.selected])) {
            const bool pt=I18n::CurrentUiLanguage().tag.starts_with(L"pt");
            const auto current_page=*Ps2OptionPage(options[view.page.selected]);
            Round(0,G::FooterLine+1,1280,720-G::FooterLine-1,0,Palette::Canvas);
            float next=56;
            next+=ControlPrompt(Navigation::Play,Tr(T::Change),next,footer);
            next+=Prompt(L"←/→",Palette::Text,pt?L"Ajustar":Spanish()?L"Ajustar":L"Adjust",next,footer);
            if(current_page==Ps2Page::Graphics || current_page==Ps2Page::Controls || current_page==Ps2Page::System)
                next+=internal_prompt(pt?L"Seção":Spanish()?L"Sección":L"Section",next);
            ControlPrompt(Navigation::Refresh,view.page.ps2_settings_loaded?(pt?L"Perfil":Spanish()?L"Perfil":L"Profile"):(pt?L"Tentar novamente":Spanish()?L"Reintentar":L"Retry"),next,footer);
            back_prompt(Tr(T::Back));
        } else if (view.page.focus != GameOptionsFocus::Content || !view.page.page) {
            Round(0, G::FooterLine + 1, 1280, 720 - G::FooterLine - 1, 0, Palette::Canvas);
            float next = 56;
            next += view.page.focus == GameOptionsFocus::ManagerTabs ? internal_prompt(Tr(T::Category), next) :
                ControlPrompt(Navigation::Tabs, Tr(T::Category), next, footer);
            if (view.page.focus == GameOptionsFocus::ManagerTabs)
                Prompt(L"\u2193", Palette::Text, Tr(T::Select), next, footer);
            back_prompt(Tr(T::Back));
        }

        if(view.page.ps2_binding_picker && *view.page.ps2_binding_picker<Ps2Rows.size()) {
            hits.clear();
            const auto index=*view.page.ps2_binding_picker;
            const bool pt=I18n::CurrentUiLanguage().tag.starts_with(L"pt");
            const auto& setting=Ps2Rows[index];
            Round(0,0,1280,720,0,Palette::Canvas,.92f);
            Card(210,42,860,636,24);
            Type(pt?L"Escolher botão do Xbox":Spanish()?L"Elegir botón de Xbox":L"Choose Xbox button",TypeRole::HeadlineLarge,250,66,780,Palette::Text);
            const auto phase=view.page.ps2_binding_capture;
            const wchar_t* capture_hint=phase==1?(pt?L"Solte todos os botões":Spanish()?L"Suelta todos los botones":L"Release all buttons"):
                phase==2?(pt?L"Pressione o botão desejado":Spanish()?L"Pulsa el botón deseado":L"Press the desired input"):
                phase==3?(pt?L"Solte o botão":Spanish()?L"Suelta el botón":L"Release the input"):
                phase==4?(pt?L"Solte os botões":Spanish()?L"Suelta los botones":L"Release the inputs"):nullptr;
            Type(capture_hint?capture_hint:(pt?setting.pt:setting.en),TypeRole::BodyLarge,250,116,780,
                phase?Palette::Accent:Palette::TextSecondary);
            constexpr float cell_w=183,cell_h=54,gap=10;
            for(int cell=0;cell<26;++cell) {
                const int value=cell-1;
                const float x=250+float(cell%4)*(cell_w+gap),y=162+float(cell/4)*(cell_h+gap);
                const bool active=value==view.page.ps2_binding_choice;
                const bool saved=value==view.page.ps2_graphics.values[index];
                if(active) FocusGlow(x,y,cell_w,cell_h,12,1);
                Round(x,y,cell_w,cell_h,12,active?Palette::RowActive:Palette::Row);
                if(active) Outline(x+.5f,y+.5f,cell_w-1,cell_h-1,11.5f,Palette::Accent,1,2);
                const auto inherited=view.page.ps2_global_graphics.values[index];
                const auto name=value<0?
                    (view.page.ps2_per_game&&inherited>=0?Ps2SettingLabel(index,inherited,pt)+L" · global":
                    std::wstring(view.page.ps2_per_game?(pt?L"Padrão global":Spanish()?L"Predeterminado global":L"Global default"):(pt?L"Padrão do motor":Spanish()?L"Predeterminado del motor":L"Engine default"))):
                    Ps2SettingLabel(index,value,pt);
                Type(name,TypeRole::LabelLarge,x+6,y+12,cell_w-12,active?Palette::Text:Palette::TextSecondary,1,TextAlign::Center);
                if(saved) Round(x+cell_w/2-12,y+cell_h-8,24,3,1.5f,Palette::Accent);
            }
            if(!view.notice.empty()) Type(I18n::Format(view.notice,{PromptKey(Navigation::Play).letters}),
                TypeRole::Label,250,606,780,Palette::Warning);
            if(!phase) {
                ControlPrompt(Navigation::Play,Tr(T::Select),250,638);
                ControlPrompt(Navigation::AddFolder,pt?L"Capturar botão":Spanish()?L"Capturar botón":L"Capture input",470,638);
                ControlPrompt(Navigation::Back,Tr(T::Back),850,638);
            }
        }
    }
    /// A picture file in memory (PNG, JPEG...) decoded to side x side; null when it is not one.
    ComPtr<ID2D1Bitmap1> DecodeSquare(const void* data, std::size_t size, UINT side, bool preserve_aspect=false) {
        ComPtr<ID2D1Bitmap1> bitmap;
        if (size == 0 || size > 0xffffffffu) return bitmap;
        try {
            ComPtr<IWICStream> stream;
            winrt::check_hresult(wic->CreateStream(&stream));
            winrt::check_hresult(stream->InitializeFromMemory(static_cast<BYTE*>(const_cast<void*>(data)),
                                                             static_cast<DWORD>(size)));
            ComPtr<IWICBitmapDecoder> decoder;
            winrt::check_hresult(wic->CreateDecoderFromStream(stream.Get(), nullptr,
                WICDecodeMetadataCacheOnDemand, &decoder));
            ComPtr<IWICBitmapFrameDecode> frame;
            winrt::check_hresult(decoder->GetFrame(0, &frame));
            UINT w, h;
            winrt::check_hresult(frame->GetSize(&w, &h));
            if (w == 0 || h == 0 || w > 4096 || h > 4096)
                winrt::throw_hresult(E_INVALIDARG);
            ComPtr<IWICBitmapScaler> scaler;
            winrt::check_hresult(wic->CreateBitmapScaler(&scaler));
            const auto extent=preserve_aspect?FitCover(float(w),float(h),float(side),float(side)):CoverExtent{float(side),float(side)};
            const auto decode_width=std::max(1u,static_cast<UINT>(extent.width+0.5f));
            const auto decode_height=std::max(1u,static_cast<UINT>(extent.height+0.5f));
            winrt::check_hresult(scaler->Initialize(frame.Get(),decode_width,decode_height,WICBitmapInterpolationModeFant));
            ComPtr<IWICFormatConverter> converter;
            winrt::check_hresult(wic->CreateFormatConverter(&converter));
            winrt::check_hresult(converter->Initialize(scaler.Get(), GUID_WICPixelFormat32bppPBGRA,
                WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom));
            winrt::check_hresult(target->CreateBitmapFromWicBitmap(converter.Get(), nullptr, &bitmap));
        } catch (const winrt::hresult_error&) {
            bitmap.Reset();
        }
        return bitmap;
    }
    /// The entry's icon decoded to 256x256, or nullptr while it is not read (or not a picture).
    ID2D1Bitmap1* CoverBitmap(const LibraryEntry& entry) {
        // The launch path is unique; relative paths repeat across internal and USB sources.
        auto found = covers.find(entry.launch_path);
        if (found == covers.end()) {
            if (entry.icon.empty()) return nullptr;
            // Box art keeps its shape: PS2 and Xbox 360 cases, and a classic console's box, wide or tall.
            const bool portrait=entry.platform==GamePlatform::PS2||entry.platform==GamePlatform::Xbox360||entry.platform==GamePlatform::Classic;
            auto bitmap = DecodeSquare(entry.icon.data(),entry.icon.size(),portrait?384u:256u,portrait);
            // The rail and four rows of the collection: 256x256 BGRA, 256 KiB each.
            if (covers.size() >= MaxCovers) covers.clear();
            found = covers.emplace(entry.launch_path, std::move(bitmap)).first;
        }
        return found->second.Get();
    }
    /// The Nextendo account picture (128x128), decoded once per download; null: draw the initial.
    ID2D1Bitmap1* AvatarBitmap(const std::shared_ptr<const std::string>& bytes) {
        if (bytes != avatar_source) {
            avatar_source = bytes;
            avatar_bitmap = bytes ? DecodeSquare(bytes->data(), bytes->size(), 128) : ComPtr<ID2D1Bitmap1>{};
        }
        return avatar_bitmap.Get();
    }
    /// A round picture at (x, y), size across, under a hairline ring.
    void RoundPicture(ID2D1Bitmap1* bitmap, float x, float y, float size) {
        if (!circle_mask) {
            ComPtr<ID2D1Factory> factory;
            target->GetFactory(&factory);
            winrt::check_hresult(factory->CreateEllipseGeometry(D2D1::Ellipse(D2D1::Point2F(0.5f, 0.5f), 0.5f, 0.5f),
                                                                &circle_mask));
        }
        D2D1_LAYER_PARAMETERS1 layer{};
        layer.contentBounds = D2D1::RectF(x, y, x + size, y + size);
        layer.geometricMask = circle_mask.Get();
        layer.maskAntialiasMode = D2D1_ANTIALIAS_MODE_PER_PRIMITIVE;
        layer.maskTransform = D2D1::Matrix3x2F::Scale(size, size) * D2D1::Matrix3x2F::Translation(x, y);
        layer.opacity = 1;
        target->PushLayer(&layer, nullptr);
        target->DrawBitmap(bitmap, D2D1::RectF(x, y, x + size, y + size), 1, D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC);
        target->PopLayer();
    }
    CoverExtent CoverExtentFor(const LibraryEntry& entry,float size) {
        const bool ps2=entry.platform==GamePlatform::PS2;
        if(!ps2&&entry.platform!=GamePlatform::Xbox360&&entry.platform!=GamePlatform::Classic)return {size,size};
        if(auto* bitmap=CoverBitmap(entry)){
            const auto original=bitmap->GetPixelSize();
            return FitCover(float(original.width),float(original.height),size,size);
        }
        return ps2?FitCover(2,3,size,size):CoverExtent{size,size};
    }
    void Cover(const LibraryEntry& entry, float x, float y, float size, float alpha = 1) {
        const auto extent=CoverExtentFor(entry,size);
        x+=(size-extent.width)/2;
        y+=(size-extent.height)/2;
        const float w=extent.width,h=extent.height;
        Round(x,y,w,h,12,Palette::Graphite,alpha);
        if (auto* bitmap = CoverBitmap(entry)) {
            // One unit mask for every size: the layer's transform places and scales it, so a
            // cover growing into focus allocates nothing.
            if (!cover_mask) {
                ComPtr<ID2D1Factory> factory;
                target->GetFactory(&factory);
                winrt::check_hresult(factory->CreateRoundedRectangleGeometry(
                    D2D1::RoundedRect(D2D1::RectF(0, 0, 1, 1), 1 / 12.0f, 1 / 12.0f), &cover_mask));
            }
            D2D1_LAYER_PARAMETERS1 layer{};
            layer.contentBounds = D2D1::RectF(x,y,x+w,y+h);
            layer.geometricMask = cover_mask.Get();
            layer.maskAntialiasMode = D2D1_ANTIALIAS_MODE_PER_PRIMITIVE;
            layer.maskTransform = D2D1::Matrix3x2F::Scale(w,h) * D2D1::Matrix3x2F::Translation(x, y);
            layer.opacity = alpha;
            target->PushLayer(&layer, nullptr);
            target->DrawBitmap(bitmap, D2D1::RectF(x,y,x+w,y+h), 1, D2D1_INTERPOLATION_MODE_LINEAR);
            target->PopLayer();
        } else {
            Outline(x + 0.5f, y + 0.5f, w - 1, h - 1, 11.5f, 0xffffff, 0.08f * alpha);
            // A classic game not played yet shows its console, not its file's extension.
            const auto* classic = entry.platform == GamePlatform::Classic
                ? Classic::ForMediaPath(entry.launch_path.empty() ? entry.relative_path.generic_string() : entry.launch_path)
                : nullptr;
            const auto extension = entry.relative_path.extension().wstring();
            if (classic)
                Type(Upper(std::wstring_view{classic->short_name}), TypeRole::Caps, x + 8, y + h / 2 - 8, w - 16,
                     Palette::TextSecondary, alpha, TextAlign::Center);
            else if (extension.size() > 1)
                Type(Upper(std::wstring_view{extension}.substr(1)), TypeRole::Caps, x, y + h / 2 - 8, w,
                     Palette::TextSecondary, alpha, TextAlign::Center);
        }
    }
    /// The focused game's cover behind the screen: blurred, a touch more saturated, cropped to
    /// 16:9. Shown only once its bitmap exists, so a game whose icon is still being read fades in
    /// when it arrives instead of leaving the previous one up.
    void UpdateBackdrop(const LibraryEntry* game, Tween::Clock::time_point now) {
        std::string shown;
        if (game && BackdropOf(*game)) shown = game->launch_path;
        if (shown == backdrop_now) return;
        backdrop_before = std::move(backdrop_now);
        backdrop_now = std::move(shown);
        backdrop_fade.Snap(0);
        backdrop_fade.Set(1, now);
    }
    ID2D1Bitmap1* FindBackdrop(const std::string& key) {
        for (auto& [path, bitmap] : backdrops)
            if (path == key) return bitmap.Get();
        return nullptr;
    }
    /// A recently used backdrop, or a new one when the cover is decoded (least recent dropped).
    ID2D1Bitmap1* BackdropOf(const LibraryEntry& entry) {
        const auto found = std::find_if(backdrops.begin(), backdrops.end(),
                                        [&](const auto& backdrop) { return backdrop.first == entry.launch_path; });
        if (found != backdrops.end()) {
            std::rotate(found, found + 1, backdrops.end());
            return backdrops.back().second.Get();
        }
        auto* cover = CoverBitmap(entry);
        if (!cover) return nullptr;
        auto bitmap = RenderBackdrop(cover);
        if (!bitmap) return nullptr;
        if (backdrops.size() >= MaxBackdrops) backdrops.erase(backdrops.begin());
        backdrops.emplace_back(entry.launch_path, std::move(bitmap));
        return backdrops.back().second.Get();
    }
    static D2D1_MATRIX_5X4_F Saturation(float amount) {
        // Rec. 709 luma stays; chroma scales by `amount`.
        constexpr float r = 0.2126f, g = 0.7152f, b = 0.0722f;
        const float k = 1 - amount;
        return D2D1::Matrix5x4F(r * k + amount, r * k, r * k, 0,
                                g * k, g * k + amount, g * k, 0,
                                b * k, b * k, b * k + amount, 0,
                                0, 0, 0, 1,
                                0, 0, 0, 0);
    }
    /// Renders once, small: shown 4x larger, the blur hides the scaling. Costs one 320x180 pass
    /// per game focused, then a single bitmap draw per frame.
    ComPtr<ID2D1Bitmap1> RenderBackdrop(ID2D1Bitmap1* cover) {
        if (!backdrop_color) {
            // Edges clamp, so the blur does not darken toward the borders.
            if (FAILED(target->CreateEffect(CLSID_D2D1Border, &backdrop_border)) ||
                FAILED(target->CreateEffect(CLSID_D2D1GaussianBlur, &backdrop_blur)) ||
                FAILED(target->CreateEffect(CLSID_D2D1ColorMatrix, &backdrop_color))) {
                backdrop_border.Reset();
                backdrop_blur.Reset();
                backdrop_color.Reset();
                return {};
            }
            backdrop_border->SetValue(D2D1_BORDER_PROP_EDGE_MODE_X, D2D1_BORDER_EDGE_MODE_CLAMP);
            backdrop_border->SetValue(D2D1_BORDER_PROP_EDGE_MODE_Y, D2D1_BORDER_EDGE_MODE_CLAMP);
            backdrop_blur->SetInputEffect(0, backdrop_border.Get());
            backdrop_blur->SetValue(D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION, 12.0f);
            backdrop_blur->SetValue(D2D1_GAUSSIANBLUR_PROP_OPTIMIZATION, D2D1_GAUSSIANBLUR_OPTIMIZATION_QUALITY);
            backdrop_color->SetInputEffect(0, backdrop_blur.Get());
            backdrop_color->SetValue(D2D1_COLORMATRIX_PROP_COLOR_MATRIX, Saturation(1.18f));
        }
        ComPtr<ID2D1Bitmap1> bitmap;
        const auto properties = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
        if (FAILED(target->CreateBitmap(D2D1::SizeU(BackdropWidth, BackdropHeight), nullptr, 0, properties, &bitmap)))
            return {};
        ComPtr<ID2D1Image> screen;
        target->GetTarget(&screen);
        D2D1_MATRIX_3X2_F transform;
        target->GetTransform(&transform);
        backdrop_border->SetInput(0, cover);
        target->SetTarget(bitmap.Get());
        target->BeginDraw();
        target->Clear(D2D1::ColorF(0, 0, 0, 0));
        // The square cover fills the width; its middle band shows.
        const auto size = cover->GetSize();
        const float scale = BackdropWidth / size.width;
        target->SetTransform(D2D1::Matrix3x2F::Scale(scale, scale) *
                             D2D1::Matrix3x2F::Translation(0, (BackdropHeight - size.height * scale) / 2));
        target->DrawImage(backdrop_color.Get());
        const HRESULT drawn = target->EndDraw();
        target->SetTarget(screen.Get());
        target->SetTransform(transform);
        backdrop_border->SetInput(0, nullptr);
        if (FAILED(drawn)) return {};
        return bitmap;
    }
    /// The backdrops (crossfading), then the scrims that keep text legible over any art.
    void DrawBackdrop(Tween::Clock::time_point now) {
        const float t = backdrop_fade.Value(now);
        // A slow drift: the art breathes and wanders, and a larger, fainter copy of it flows the
        // other way. The periods share no factor, so the motion never visibly repeats; each copy
        // is scaled enough that its edges stay off screen. Two quads of the cached bitmap a frame.
        constexpr float Tau = 6.2831853f;
        const float s = std::chrono::duration<float>(now - ambient_epoch).count();
        const auto rect = [](float scale, float dx, float dy) {
            const float w = 640 * scale, h = 360 * scale;
            return D2D1::RectF(640 - w + dx, 360 - h + dy, 640 + w + dx, 360 + h + dy);
        };
        const auto art = rect(1.2f + 0.08f * std::sin(Tau * s / 17), 60 * std::sin(Tau * s / 19),
                              36 * std::sin(Tau * s / 13 + 1.3f));
        const auto glow = rect(1.7f + 0.15f * std::sin(Tau * s / 23 + 2), -100 * std::sin(Tau * s / 17 + 0.7f),
                               60 * std::sin(Tau * s / 11));
        // The flowing copy also swells and fades, as light passing over the art.
        const float shine = 0.3f + 0.2f * std::sin(Tau * s / 9 + 0.4f);
        const auto layer = [&](const std::string& key, float opacity) {
            if (key.empty() || opacity <= 0.002f) return;
            if (auto* bitmap = FindBackdrop(key)) {
                target->DrawBitmap(bitmap, art, opacity, D2D1_INTERPOLATION_MODE_LINEAR);
                target->DrawBitmap(bitmap, glow, opacity * shine, D2D1_INTERPOLATION_MODE_LINEAR);
            }
        };
        layer(backdrop_before, BackdropOpacity * (1 - t));
        layer(backdrop_now, BackdropOpacity * t);
        if (!scrims[0]) MakeScrims();
        for (const auto& scrim : scrims)
            if (scrim) target->FillRectangle(D2D1::RectF(0, 0, 1280, 720), scrim.Get());
    }
    void MakeScrims() {
        const auto canvas = [](float alpha) { return D2D1::ColorF(Palette::Canvas, alpha); };
        const auto stops = [&](std::initializer_list<D2D1_GRADIENT_STOP> list) {
            ComPtr<ID2D1GradientStopCollection> collection;
            winrt::check_hresult(target->CreateGradientStopCollection(list.begin(), static_cast<UINT32>(list.size()),
                                                                      &collection));
            return collection;
        };
        const auto linear = [&](D2D1_POINT_2F from, D2D1_POINT_2F to, std::initializer_list<D2D1_GRADIENT_STOP> list) {
            ComPtr<ID2D1LinearGradientBrush> brush;
            winrt::check_hresult(target->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(from, to),
                                                                   stops(list).Get(), &brush));
            return ComPtr<ID2D1Brush>{brush};
        };
        // The hero's side, the header and the bottom with the rows and the prompts.
        scrims[0] = linear({0, 0}, {820, 0}, {{0, canvas(0.85f)}, {0.5f, canvas(0.55f)}, {1, canvas(0)}});
        scrims[1] = linear({0, 0}, {0, 160}, {{0, canvas(0.7f)}, {1, canvas(0)}});
        scrims[2] = linear({0, 380}, {0, 720}, {{0, canvas(0)}, {0.5f, canvas(0.7f)}, {1, canvas(0.92f)}});
        ComPtr<ID2D1RadialGradientBrush> vignette;
        winrt::check_hresult(target->CreateRadialGradientBrush(
            D2D1::RadialGradientBrushProperties({640, 320}, {0, 0}, 860, 520),
            stops({{0.6f, canvas(0)}, {1, canvas(0.55f)}}).Get(), &vignette));
        scrims[3] = vignette;
    }
    /// `text` in capitals by the user's locale (unchanged when that would change its length).
    static std::wstring Upper(std::wstring_view text) {
        std::wstring upper(text);
        if (!text.empty() &&
            LCMapStringEx(LOCALE_NAME_USER_DEFAULT, LCMAP_UPPERCASE | LCMAP_LINGUISTIC_CASING, text.data(),
                          static_cast<int>(text.size()), upper.data(), static_cast<int>(upper.size()), nullptr,
                          nullptr, 0) == 0)
            upper = text;
        return upper;
    }
    /// The mods store's pictures (UiPainter::Picture): decoded once, at most 640 px wide.
    bool Picture(const std::filesystem::path& file, float x, float y, float w, float h) override {
        if (file.empty() || w < 1 || h < 1) return false;
        auto found = pictures.find(file.native());
        if (found == pictures.end()) {
            if (pictures.size() >= MaxPictures) pictures.clear();
            found = pictures.emplace(file.native(), DecodePicture(file, 640)).first;
        }
        const auto& bitmap = found->second;
        if (!bitmap) return false;
        // Cropped around the middle to the rectangle's shape.
        const auto size = bitmap->GetSize();
        float crop_w = size.width, crop_h = size.height;
        if (crop_w / crop_h > w / h) crop_w = crop_h * w / h;
        else crop_h = crop_w * h / w;
        const auto source = D2D1::RectF((size.width - crop_w) / 2, (size.height - crop_h) / 2,
                                        (size.width + crop_w) / 2, (size.height + crop_h) / 2);
        auto& mask = picture_masks[(static_cast<unsigned>(w) << 16) | static_cast<unsigned>(h)];
        if (!mask) {
            ComPtr<ID2D1Factory> factory;
            target->GetFactory(&factory);
            if (FAILED(factory->CreateRoundedRectangleGeometry(
                    D2D1::RoundedRect(D2D1::RectF(0, 0, w, h), 12, 12), &mask)))
                return false;
        }
        D2D1_LAYER_PARAMETERS1 layer{};
        layer.contentBounds = D2D1::RectF(x, y, x + w, y + h);
        layer.geometricMask = mask.Get();
        layer.maskAntialiasMode = D2D1_ANTIALIAS_MODE_PER_PRIMITIVE;
        layer.maskTransform = D2D1::Matrix3x2F::Translation(x, y);
        layer.opacity = 1;
        target->PushLayer(&layer, nullptr);
        target->DrawBitmap(bitmap.Get(), D2D1::RectF(x, y, x + w, y + h), 1, D2D1_INTERPOLATION_MODE_LINEAR,
                           &source);
        target->PopLayer();
        return true;
    }
    ComPtr<ID2D1Bitmap1> DecodePicture(const std::filesystem::path& file, unsigned max_width) {
        ComPtr<ID2D1Bitmap1> bitmap;
        try {
            ComPtr<IWICBitmapDecoder> decoder;
            winrt::check_hresult(wic->CreateDecoderFromFilename(file.c_str(), nullptr, GENERIC_READ,
                WICDecodeMetadataCacheOnDemand, &decoder));
            ComPtr<IWICBitmapFrameDecode> frame;
            winrt::check_hresult(decoder->GetFrame(0, &frame));
            UINT w, h;
            winrt::check_hresult(frame->GetSize(&w, &h));
            if (w == 0 || h == 0 || w > 8192 || h > 8192) winrt::throw_hresult(E_INVALIDARG);
            const UINT width = std::min(w, max_width);
            const UINT height = std::max(1U, static_cast<UINT>(static_cast<unsigned long long>(h) * width / w));
            ComPtr<IWICBitmapScaler> scaler;
            winrt::check_hresult(wic->CreateBitmapScaler(&scaler));
            winrt::check_hresult(scaler->Initialize(frame.Get(), width, height, WICBitmapInterpolationModeFant));
            ComPtr<IWICFormatConverter> converter;
            winrt::check_hresult(wic->CreateFormatConverter(&converter));
            winrt::check_hresult(converter->Initialize(scaler.Get(), GUID_WICPixelFormat32bppPBGRA,
                WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom));
            winrt::check_hresult(target->CreateBitmapFromWicBitmap(converter.Get(), nullptr, &bitmap));
        } catch (const winrt::hresult_error&) {
            bitmap.Reset(); // Not a picture WIC reads: the placeholder stays.
        }
        return bitmap;
    }
    static constexpr size_t MaxCovers = 48;
    static constexpr size_t MaxBackdrops = 8;
    static constexpr unsigned BackdropWidth = 320, BackdropHeight = 180;
    static constexpr float BackdropOpacity = 0.58f;
    /// The backdrop's drift moves a pixel or so a frame over blurred art: 30 frames a second show
    /// it as smooth as 60, at half the redraws of an idle library. Presses still draw at once.
    static constexpr auto AmbientFrame = std::chrono::milliseconds{30};
    /// The online mark breathes slowly: 20 frames a second are enough.
    static constexpr auto PulseFrame = std::chrono::milliseconds{50};
    bool online_pulse{};
    /// Two screens of the grid and a mod's gallery: 640 px wide at most, ~0.6 MiB each.
    static constexpr size_t MaxPictures = 48;
    static bool Spanish() { return I18n::CurrentUiLanguage().tag.starts_with(L"es"); }
    ComPtr<ID3D11DeviceContext> context;
    ComPtr<IDXGISwapChain1> swapchain;
    ComPtr<ID2D1DeviceContext> target;
    ComPtr<IWICImagingFactory> wic;
    ComPtr<ID2D1PathGeometry> controller_outline;
    /// L, R, ZL, ZR.
    std::array<ComPtr<ID2D1PathGeometry>, 4> controller_shoulders;
    ComPtr<ID2D1PathGeometry> pad_outline; ///< The header's controller (DrawPadGlyph).
    PromptFamily prompt_family{PromptFamily::Keyboard};
    HRESULT last_draw_error{S_OK}; ///< Logged once, not every frame.
    bool swap_prompt_faces{};
    std::filesystem::path asset_root;
    std::wstring version_text;
    /// Where the pointer can press, as last drawn.
    struct Hit {
        D2D1_RECT_F rect;
        LibraryTarget target;
    };
    std::vector<Hit> hits;
    LibraryLayout::LibraryTab shown_tab{LibraryLayout::LibraryTab::Count};
    bool header_shown{};
    TileKey focused_tile, left_tile;
    bool rows_shown{};
    std::size_t online_first{}; ///< The first public room the Online tab shows.
    std::size_t nextendo_first{}; ///< The first catalog game the Nextendo view shows.
    std::string nextendo_qr_link;          ///< What nextendo_qr encodes.
    std::optional<Ui::QrCode> nextendo_qr; ///< The sign-in's pairing link as a QR code.
    ComPtr<ID2D1Bitmap1> jadyx_logo;       ///< Assets/JadyxLogo.png, over the QR code's centre.
    bool jadyx_logo_tried{};               ///< Loaded once; a missing file leaves a white centre.
    /// The opening (ui/arara_intro.h), once per app process: it goes on over a resized window and does
    /// not come back after a game. Its own clock, so a slow first frame delays it instead of skipping it.
    static inline float intro_clock{};
    static inline std::optional<Tween::Clock::time_point> intro_last;
    std::array<ComPtr<ID2D1PathGeometry>, Intro::PartCount> intro_shapes;
    static inline bool intro_chime_tried{};
    Startup::ChimePlayer intro_chime;
    bool animating{};
    bool ambient{}; ///< The backdrop shows, so it drifts.
    Tween::Clock::time_point ambient_epoch{Tween::Clock::now()}, last_frame{};
    std::string hero_path;
    Tween management_collapse{0, std::chrono::milliseconds{180}, EaseFocus};
    /// The first row of a manager's list and of the store's grid, gliding between rows.
    Tween list_scroll{0, std::chrono::milliseconds{160}, EaseFocus};
    Tween grid_scroll{0, std::chrono::milliseconds{220}, EaseFocus};
    Tween scroll{0, std::chrono::milliseconds{320}, EaseFocus};
    Tween focus_in{1, std::chrono::milliseconds{220}, EaseFocus};
    Tween ps2_focus_in{1, std::chrono::milliseconds{120}, EaseFocus};
    std::size_t ps2_focus_key=static_cast<std::size_t>(-1);
    Tween focus_out{0, std::chrono::milliseconds{220}, EaseFocus};
    Tween hero{1, std::chrono::milliseconds{360}, EaseHero};
    Tween backdrop_fade{1, std::chrono::milliseconds{400}, EaseHero};
    Tween tab_slide{0, std::chrono::milliseconds{260}, EaseFocus};
    Tween filter_slide{0, std::chrono::milliseconds{260}, EaseFocus};
    ComPtr<ID2D1RoundedRectangleGeometry> cover_mask;
    ComPtr<ID2D1EllipseGeometry> circle_mask;   ///< Unit circle: the round account pictures.
#ifdef ARARA_ACHIEVEMENTS_ENABLED
    std::shared_ptr<const arara::achievements::Image> local_avatar_source;
    ComPtr<ID2D1Bitmap1> local_avatar_bitmap;
    ID2D1Bitmap1* LocalProfileBitmap(const std::shared_ptr<const arara::achievements::Image>& image){
        if(image==local_avatar_source)return local_avatar_bitmap.Get();
        local_avatar_source=image;local_avatar_bitmap.Reset();
        if(!image||image->width<1||image->height<1||image->width>512||image->height>512||
           image->rgba.size()!=static_cast<std::size_t>(image->width)*image->height*4)return nullptr;
        // D2D uses premultiplied BGRA; normalized Store pixels are straight RGBA.
        auto pixels=image->rgba;
        for(std::size_t i=0;i<pixels.size();i+=4){
            const unsigned a=pixels[i+3],r=pixels[i],g=pixels[i+1],b=pixels[i+2];
            pixels[i]=static_cast<unsigned char>((b*a+127)/255);pixels[i+1]=static_cast<unsigned char>((g*a+127)/255);pixels[i+2]=static_cast<unsigned char>((r*a+127)/255);
        }
        D2D1_BITMAP_PROPERTIES1 props{};
        props.pixelFormat={DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED};
        props.dpiX=props.dpiY=96;
        if(FAILED(target->CreateBitmap(D2D1::SizeU(image->width,image->height),pixels.data(),image->width*4,&props,&local_avatar_bitmap)))local_avatar_bitmap.Reset();
        return local_avatar_bitmap.Get();
    }
    // Covers and trophies of the open profile page, uploaded once each.
    std::map<std::shared_ptr<const arara::achievements::Image>,ComPtr<ID2D1Bitmap1>> profile_pictures;
    bool DrawProfilePicture(const std::shared_ptr<const arara::achievements::Image>& image,float x,float y,float w,float h,bool circle=false){
        if(!image||w<=0||h<=0)return false;
        auto found=profile_pictures.find(image);
        if(found==profile_pictures.end()){
            if(profile_pictures.size()>=192)profile_pictures.clear();
            LocalProfileBitmap(image);
            found=profile_pictures.emplace(image,local_avatar_bitmap).first;
            local_avatar_source.reset();local_avatar_bitmap.Reset(); // The header's avatar uploads again when next drawn.
        }
        auto* bitmap=found->second.Get();
        if(!bitmap)return false;
        // Fill the frame and crop what does not fit: a disc's portrait cover is never squashed.
        const float scale=std::max(w/float(image->width),h/float(image->height));
        ComPtr<ID2D1BitmapBrush> picture;
        if(FAILED(target->CreateBitmapBrush(bitmap,&picture)))return false;
        picture->SetInterpolationMode(D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        picture->SetTransform(D2D1::Matrix3x2F::Scale(scale,scale)*D2D1::Matrix3x2F::Translation(
            x+(w-image->width*scale)/2,y+(h-image->height*scale)/2));
        const float corner=circle?std::min(w,h)/2:std::min(16.f,std::min(w,h)*.16f);
        target->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x,y,x+w,y+h),corner,corner),picture.Get());
        return true;
    }
    void DrawAchievementToast(const AchievementView::ProfileNavigation& n){
        AchievementView::DrawToast(*this,n.toast,AchievementView::NavToastLabels(I18n::CurrentUiLanguage().tag),
            [&](std::string_view key,float x,float y,float w,float h){
                const auto found=n.toast_pictures.find(key);
                return found!=n.toast_pictures.end()&&DrawProfilePicture(found->second,x,y,w,h);
            });
    }
#endif
    std::shared_ptr<const std::string> avatar_source; ///< The bytes avatar_bitmap was decoded from.
    ComPtr<ID2D1Bitmap1> avatar_bitmap;         ///< The Nextendo account picture.
    /// Blurred covers, least recently used first.
    std::vector<std::pair<std::string, ComPtr<ID2D1Bitmap1>>> backdrops;
    std::string backdrop_now, backdrop_before;
    ComPtr<ID2D1Effect> backdrop_border, backdrop_blur, backdrop_color;
    std::array<ComPtr<ID2D1Brush>, 4> scrims;
    std::unordered_map<std::string, ComPtr<ID2D1Bitmap1>> covers;
    std::unordered_map<std::wstring, ComPtr<ID2D1Bitmap1>> pictures;
    std::unordered_map<unsigned, ComPtr<ID2D1RoundedRectangleGeometry>> picture_masks;
};
LibraryCanvas::LibraryCanvas(void* window, unsigned width, unsigned height)
    : impl{std::make_unique<Impl>(window, width, height)} {
    // The console's own "show animations": off, Arara moves nothing either. Read again each time
    // the library is drawn anew (a resize, coming back from a game).
    try { ReduceMotion = !winrt::Windows::UI::ViewManagement::UISettings{}.AnimationsEnabled(); } catch (...) {}
}
LibraryCanvas::~LibraryCanvas() = default;
void LibraryCanvas::InvalidateCovers() { impl->InvalidateCovers(); }
void LibraryCanvas::Draw(const LibraryView& view) { impl->Draw(view); }
bool LibraryCanvas::Animating() const { return impl->Animating(); }
bool LibraryCanvas::DismissIntro() { return impl->DismissIntro(); }
LibraryTarget LibraryCanvas::HitAt(float x, float y) const { return impl->HitAt(x, y); }
} // namespace Jadyx
