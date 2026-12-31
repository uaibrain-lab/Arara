// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include "jadyx/app/native_classic.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <filesystem>
#include <future>
#include <mutex>
#include <optional>
#include <random>
#include <string>
#include <thread>
#include <tuple>
#include <vector>

#include <windows.h>
#include <d2d1_1.h>
#include <dwrite.h>
#include <wincodec.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <dxgi1_2.h>
#include <wrl/client.h>
#include <fileapifromapp.h>
#include <xaudio2.h>
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Gaming.Input.h>
#include <winrt/Windows.Graphics.Display.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.UI.Core.h>

#include "jadyx/app/boot_diag.h"
#include "jadyx/app/engine_recovery.h"
#include "jadyx/app/menu_shortcut_hold.h"
#include "jadyx/classic/classic_achievements.h"
#include "jadyx/classic/classic_audio.h"
#include "jadyx/classic/classic_core.h"
#include "jadyx/classic/libretro.h"
#include "jadyx/classic/classic_controls.h"
#include "jadyx/classic/classic_rewind.h"
#include "jadyx/classic/classic_menu.h"
#include "jadyx/classic/classic_netplay.h"
#include "jadyx/classic/classic_netplay_options.h"
#include "jadyx/classic/classic_netplay_room.h"
#include "jadyx/classic/classic_netplay_socket.h"
#include "jadyx/classic/classic_picture.h"
#include "jadyx/classic/classic_settings.h"
#include "jadyx/classic/classic_states.h"
#include "jadyx/game/game_menu_surface.h"
#include "jadyx/i18n/localization.h"
#include "jadyx/library/play_history.h"
#include "jadyx/network/retroachievements_http.h"
#include "jadyx/storage/atomic_file.h"
#include "jadyx/storage/storage_path.h"
#include "jadyx/storage/utf8.h"
#include "jadyx/storage/uwp_rom_storage.h"
#include "jadyx/ui/launch_splash.h"

namespace Jadyx {

using Microsoft::WRL::ComPtr;
namespace fs = std::filesystem;

namespace {

[[maybe_unused]] const wchar_t* Say(const wchar_t* en, const wchar_t* pt, const wchar_t* es) {
    const auto tag = I18n::CurrentUiLanguage().tag;
    return tag.starts_with(L"pt") ? pt : tag.starts_with(L"es") ? es : en;
}


fs::path PackageRoot() {
    try {
        return fs::path{winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path().c_str()};
    } catch (...) { return {}; }
}

fs::path ClassicRoot() {
    try {
        return fs::path{winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path().c_str()} / L"classic";
    } catch (...) { return {}; }
}

/// The core's place inside the package, as LoadPackagedLibrary takes it.
fs::path CorePath(const Classic::SystemInfo& info) { return fs::path{L"classic"} / std::wstring{info.core}; }

std::string Utf8(const fs::path& path) {
    const auto text = path.u8string();
    return {reinterpret_cast<const char*>(text.data()), text.size()};
}

/// The whole file, through the calls a UWP app may use on a USB drive.
std::optional<std::vector<std::uint8_t>> ReadAppFile(const std::wstring& file) {
    const HANDLE handle = CreateFile2FromAppW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING, nullptr);
    if (handle == INVALID_HANDLE_VALUE) return std::nullopt;
    struct Close { HANDLE h; ~Close() { CloseHandle(h); } } close{handle};
    LARGE_INTEGER size{};
    // The largest cartridge of these consoles is 64 MiB (a PlayStation program reads its CD itself).
    if (!GetFileSizeEx(handle, &size) || size.QuadPart <= 0 || size.QuadPart > (128ll << 20)) return std::nullopt;
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size.QuadPart));
    std::size_t done = 0;
    while (done < bytes.size()) {
        DWORD read = 0;
        const auto ask = static_cast<DWORD>(std::min<std::size_t>(bytes.size() - done, 1u << 24));
        if (!ReadFile(handle, bytes.data() + done, ask, &read, nullptr) || !read) return std::nullopt;
        done += read;
    }
    return bytes;
}

/// The first `length` bytes of a file, or fewer when it is shorter; empty when it cannot be read.
std::vector<std::uint8_t> ReadAppFileStart(const std::wstring& file, std::size_t length) {
    std::vector<std::uint8_t> bytes;
    const HANDLE handle = CreateFile2FromAppW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING, nullptr);
    if (handle == INVALID_HANDLE_VALUE) return bytes;
    struct Close { HANDLE h; ~Close() { CloseHandle(h); } } close{handle};
    bytes.resize(length);
    std::size_t done = 0;
    while (done < length) {
        DWORD read = 0;
        if (!ReadFile(handle, bytes.data() + done, static_cast<DWORD>(length - done), &read, nullptr) || !read) break;
        done += read;
    }
    bytes.resize(done);
    return bytes;
}

// ---------------------------------------------------------------------------------------------
// The picture: Direct2D over a D3D11 swapchain on the window. The game's frame is one bitmap drawn
// to fit the screen, the menu another over it. No shader of our own, nothing compiled at runtime.

/// The Direct3D 11 device of the session: made before the core, which may draw on it, and kept
/// until the core is gone.
struct GraphicsDevice {
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    D3D_FEATURE_LEVEL level{};

    bool Create() {
        UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
        const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0};
        return SUCCEEDED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, levels,
                                           static_cast<UINT>(std::size(levels)), D3D11_SDK_VERSION, &device, &level,
                                           &context));
    }
};

/// libretro's Direct3D 11 interface, version 1 (libretro_d3d11.h): the device and the immediate
/// context, used by the core on this thread, between our own frames.
struct RetroD3D11Interface {
    retro_hw_render_interface_type interface_type;
    unsigned interface_version;
    void* handle;
    ID3D11Device* device;
    ID3D11DeviceContext* context;
    D3D_FEATURE_LEVEL feature_level;
    pD3DCompile compile;
};

/// The device given to a core that draws on it. When it shows a picture it leaves that picture bound
/// at pixel shader slot 0; it is copied into a texture of ours, which the screen draws until the next.
class D3D11Render final : public Classic::HardwareRender {
public:
    explicit D3D11Render(const GraphicsDevice& gpu) : device{gpu.device}, context{gpu.context} {
        face = {RETRO_HW_RENDER_INTERFACE_D3D11, 1, this, device.Get(), context.Get(), gpu.level, &D3DCompile};
    }

    [[nodiscard]] unsigned ContextType() const override { return RETRO_HW_CONTEXT_D3D11; }
    const void* Interface() override { return &face; }

    bool TakeFrame(unsigned width, unsigned height) override {
        ComPtr<ID3D11ShaderResourceView> view;
        context->PSGetShaderResources(0, 1, &view);
        if (!view) return false;
        ComPtr<ID3D11Resource> resource;
        view->GetResource(&resource);
        ComPtr<ID3D11Texture2D> source;
        if (!resource || FAILED(resource.As(&source))) return false;
        D3D11_TEXTURE2D_DESC desc{};
        source->GetDesc(&desc);
        D3D11_SHADER_RESOURCE_VIEW_DESC view_desc{};
        view->GetDesc(&view_desc);
        if (desc.SampleDesc.Count != 1) return false;
        // The copy keeps the source's family of formats; the screen draws either order of bytes.
        const auto format = Family(view_desc.Format != DXGI_FORMAT_UNKNOWN ? view_desc.Format : desc.Format);
        if (format == DXGI_FORMAT_UNKNOWN || Family(desc.Format) != format) return false;
        width = std::min<unsigned>(width, desc.Width);
        height = std::min<unsigned>(height, desc.Height);
        if (!width || !height) return false;
        if (!copy || copy_width != width || copy_height != height || copy_format != format) {
            copy.Reset();
            D3D11_TEXTURE2D_DESC out{};
            out.Width = width;
            out.Height = height;
            out.MipLevels = 1;
            out.ArraySize = 1;
            out.Format = format;
            out.SampleDesc.Count = 1;
            out.Usage = D3D11_USAGE_DEFAULT;
            out.BindFlags = D3D11_BIND_SHADER_RESOURCE;
            if (FAILED(device->CreateTexture2D(&out, nullptr, &copy))) return false;
            copy_width = width;
            copy_height = height;
            copy_format = format;
            staging.Reset();
        }
        const D3D11_BOX box{0, 0, 0, width, height, 1};
        context->CopySubresourceRegion(copy.Get(), 0, 0, 0, 0, source.Get(),
                                       D3D11CalcSubresource(view_desc.Texture2D.MostDetailedMip, 0, desc.MipLevels), &box);
        ++serial;
        return true;
    }

    bool ReadPixels(std::vector<std::uint32_t>& pixels, unsigned width, unsigned height) override {
        if (!copy || width != copy_width || height != copy_height) return false;
        if (!staging) {
            D3D11_TEXTURE2D_DESC desc{};
            copy->GetDesc(&desc);
            desc.Usage = D3D11_USAGE_STAGING;
            desc.BindFlags = 0;
            desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
            if (FAILED(device->CreateTexture2D(&desc, nullptr, &staging))) return false;
        }
        context->CopyResource(staging.Get(), copy.Get());
        D3D11_MAPPED_SUBRESOURCE mapped{};
        if (FAILED(context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped))) return false;
        pixels.resize(std::size_t{width} * height);
        const bool rgba = copy_format == DXGI_FORMAT_R8G8B8A8_UNORM;
        for (unsigned y = 0; y < height; ++y) {
            const auto* row = static_cast<const std::uint8_t*>(mapped.pData) + std::size_t{y} * mapped.RowPitch;
            auto* out = pixels.data() + std::size_t{y} * width;
            for (unsigned x = 0; x < width; ++x, row += 4) {
                const std::uint32_t r = rgba ? row[0] : row[2], g = row[1], b = rgba ? row[2] : row[0];
                out[x] = 0xFF000000u | r << 16 | g << 8 | b;
            }
        }
        context->Unmap(staging.Get(), 0);
        return true;
    }

    /// The last picture the core showed, and a number that changes with each one.
    [[nodiscard]] ID3D11Texture2D* Texture() const { return copy.Get(); }
    [[nodiscard]] std::uint64_t Serial() const { return serial; }

private:
    /// The 8-bit formats Direct2D draws, as the one each family is copied into; any other: none.
    static DXGI_FORMAT Family(DXGI_FORMAT format) {
        switch (format) {
        case DXGI_FORMAT_R8G8B8A8_TYPELESS:
        case DXGI_FORMAT_R8G8B8A8_UNORM:
        case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB: return DXGI_FORMAT_R8G8B8A8_UNORM;
        case DXGI_FORMAT_B8G8R8A8_TYPELESS:
        case DXGI_FORMAT_B8G8R8A8_UNORM:
        case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB: return DXGI_FORMAT_B8G8R8A8_UNORM;
        default: return DXGI_FORMAT_UNKNOWN;
        }
    }

    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    RetroD3D11Interface face{};
    ComPtr<ID3D11Texture2D> copy, staging;
    unsigned copy_width{}, copy_height{};
    DXGI_FORMAT copy_format{};
    std::uint64_t serial{};
};

class Presenter {
public:
    bool Create(IUnknown* window, std::uint32_t width, std::uint32_t height, const GraphicsDevice& gpu) {
        device = gpu.device;
        context = gpu.context;
        if (!device || !context) return false;
        ComPtr<IDXGIDevice1> dxgi;
        ComPtr<IDXGIAdapter> adapter;
        ComPtr<IDXGIFactory2> factory;
        if (FAILED(device.As(&dxgi)) || FAILED(dxgi->GetAdapter(&adapter)) || FAILED(adapter->GetParent(IID_PPV_ARGS(&factory))))
            return false;
        DXGI_SWAP_CHAIN_DESC1 desc{};
        desc.Width = width;
        desc.Height = height;
        desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.BufferCount = 2;
        desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        desc.Scaling = DXGI_SCALING_STRETCH;
        if (FAILED(factory->CreateSwapChainForCoreWindow(device.Get(), window, &desc, nullptr, &swapchain))) return false;
        dxgi->SetMaximumFrameLatency(1);
        D2D1_FACTORY_OPTIONS options{};
        if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1), &options, &d2d)))
            return false;
        ComPtr<ID2D1Device> d2d_device;
        if (FAILED(d2d->CreateDevice(dxgi.Get(), &d2d_device)) ||
            FAILED(d2d_device->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &dc)))
            return false;
        size = {width, height};
        // The notices over the game (an achievement unlocked); the game shows without them if this fails.
        if (SUCCEEDED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                          reinterpret_cast<IUnknown**>(dwrite.GetAddressOf()))))
            dc->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1, 1), &brush);
        return BindTarget();
    }

    /// A short notice in the screen's upper right corner, over the game.
    struct Toast {
        std::wstring title, detail;
        std::string picture; ///< A badge (PNG) at its left, when there is one.
        std::uint64_t serial{}; ///< Each toast its own, so that its picture is decoded once.
    };

    bool Resize(std::uint32_t width, std::uint32_t height) {
        if (!swapchain || (width == size.first && height == size.second) || !width || !height) return true;
        dc->SetTarget(nullptr);
        target.Reset();
        if (FAILED(swapchain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0))) return false;
        size = {width, height};
        return BindTarget();
    }

    [[nodiscard]] std::pair<std::uint32_t, std::uint32_t> Size() const { return size; }

    /// One screen: the frame fitted with `aspect`, then the menu image (RGBA) over everything.
    bool Present(const Classic::Frame& frame, float aspect, Classic::Menu::PictureMode mode,
                 const D3D12::MenuImage* overlay, bool overlay_changed, const D3D11Render* hardware = nullptr,
                 const Toast* toast = nullptr) {
        if (!target) return false;
        if (frame.hardware && hardware && hardware->Texture() && hardware->Serial() != uploaded_hw) {
            // The core's picture is already on the device: a bitmap over our copy of it, made again
            // only when the copy is a new texture (another size).
            if (hardware->Texture() != game_texture) {
                game.Reset();
                ComPtr<IDXGISurface> surface;
                D3D11_TEXTURE2D_DESC desc{};
                hardware->Texture()->GetDesc(&desc);
                const auto props = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_NONE,
                    D2D1::PixelFormat(desc.Format, D2D1_ALPHA_MODE_IGNORE));
                if (FAILED(hardware->Texture()->QueryInterface(IID_PPV_ARGS(&surface))) ||
                    FAILED(dc->CreateBitmapFromDxgiSurface(surface.Get(), &props, &game)))
                    return false;
                game_texture = hardware->Texture();
                game_size = {desc.Width, desc.Height};
            }
            uploaded_hw = hardware->Serial();
            uploaded = ~0ull;
        } else if (!frame.hardware && frame.width && frame.height && frame.serial != uploaded) {
            if (game_texture) { game.Reset(); game_texture = nullptr; uploaded_hw = ~0ull; }
            if (!game || game_size != std::pair{frame.width, frame.height}) {
                game.Reset();
                const auto props = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_NONE,
                    D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE));
                if (FAILED(dc->CreateBitmap({frame.width, frame.height}, nullptr, 0, props, &game))) return false;
                game_size = {frame.width, frame.height};
            }
            game->CopyFromMemory(nullptr, frame.pixels.data(), frame.width * 4);
            uploaded = frame.serial;
        }
        if (overlay && overlay_changed) {
            menu.Reset();
            if (overlay->width && overlay->height && overlay->pixels.size() >= std::size_t{overlay->width} * overlay->height * 4) {
                // RGBA to premultiplied BGRA.
                std::vector<std::uint8_t> bgra(overlay->pixels.size());
                for (std::size_t i = 0; i + 3 < overlay->pixels.size(); i += 4) {
                    const unsigned a = overlay->pixels[i + 3];
                    bgra[i + 0] = static_cast<std::uint8_t>(overlay->pixels[i + 2] * a / 255);
                    bgra[i + 1] = static_cast<std::uint8_t>(overlay->pixels[i + 1] * a / 255);
                    bgra[i + 2] = static_cast<std::uint8_t>(overlay->pixels[i + 0] * a / 255);
                    bgra[i + 3] = static_cast<std::uint8_t>(a);
                }
                const auto props = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_NONE,
                    D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
                if (FAILED(dc->CreateBitmap({overlay->width, overlay->height}, bgra.data(), overlay->width * 4, props, &menu)))
                    menu.Reset();
                menu_place = std::make_tuple(overlay->placed, overlay->x, overlay->y);
            }
        }
        dc->BeginDraw();
        dc->Clear(D2D1::ColorF(0, 0, 0, 1));
        const float sw = static_cast<float>(size.first), sh = static_cast<float>(size.second);
        if (game) {
            D2D1_RECT_F dest{0, 0, sw, sh};
            if (mode != Classic::Menu::PictureMode::Stretched && aspect > 0.1f) {
                float w = sw, h = sw / aspect;
                if (h > sh) { h = sh; w = sh * aspect; }
                // Sharp pixels: a whole number of screen lines for each of the game's lines, when it fits.
                const bool whole_lines = mode == Classic::Menu::PictureMode::Sharp ||
                                         mode == Classic::Menu::PictureMode::HandheldLcd;
                if (whole_lines && game_size.second && h >= game_size.second) {
                    const float lines = std::floor(h / static_cast<float>(game_size.second));
                    if (lines >= 1 && lines * game_size.second >= h * 0.85f) {
                        h = lines * game_size.second;
                        w = h * aspect;
                    }
                }
                dest = {(sw - w) / 2, (sh - h) / 2, (sw + w) / 2, (sh + h) / 2};
            }
            const bool old_tv = mode == Classic::Menu::PictureMode::OldTv;
            const bool tv = mode == Classic::Menu::PictureMode::TvLines || old_tv;
            const bool lcd = mode == Classic::Menu::PictureMode::HandheldLcd;
            dc->DrawBitmap(game.Get(), dest, 1.0f,
                           mode == Classic::Menu::PictureMode::Smooth ? D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC
                           : tv                                       ? D2D1_INTERPOLATION_MODE_LINEAR
                                                                      : D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
            if (tv && game_size.second) {
                const auto lines = Classic::TvLineCount(game_size.second);
                if (!tv_mask || tv_mask_lines != lines) MakeTvMask(lines);
                // Stretched over the picture with linear filtering: each line fades into the dark band
                // after it, as on a television, at any screen height.
                if (tv_mask) dc->DrawBitmap(tv_mask.Get(), dest, 1.0f, D2D1_INTERPOLATION_MODE_LINEAR);
            }
            if (old_tv) DrawVignette(dest);
            if (lcd) DrawLcdGrid(dest);
        }
        if (overlay && menu) {
            const auto ms = menu->GetPixelSize();
            float x = std::get<0>(menu_place) ? static_cast<float>(std::get<1>(menu_place)) : (sw - ms.width) / 2;
            float y = std::get<0>(menu_place) ? static_cast<float>(std::get<2>(menu_place)) : (sh - ms.height) / 2;
            // A menu drawn for a smaller screen is stretched to this one.
            D2D1_RECT_F rect{x, y, x + ms.width, y + ms.height};
            if (!std::get<0>(menu_place) && (ms.width < size.first || ms.height < size.second)) rect = {0, 0, sw, sh};
            dc->DrawBitmap(menu.Get(), rect, 1.0f, D2D1_INTERPOLATION_MODE_LINEAR);
        }
        if (toast && !overlay) DrawToast(*toast, sw, sh);
        if (FAILED(dc->EndDraw())) return false;
        return SUCCEEDED(swapchain->Present(1, 0));
    }

    /// The window is free for the next swapchain once this returns and its events ran.
    void Release() {
        if (dc) dc->SetTarget(nullptr);
        game.Reset();
        game_texture = nullptr;
        menu.Reset();
        tv_mask.Reset();
        vignette.Reset();
        lcd_brush.Reset();
        target.Reset();
        brush.Reset();
        badge.Reset();
        wic.Reset();
        title_format.Reset();
        detail_format.Reset();
        dwrite.Reset();
        dc.Reset();
        d2d.Reset();
        swapchain.Reset();
        if (context) {
            context->ClearState();
            context->Flush();
        }
        context.Reset();
        device.Reset();
    }

    ~Presenter() { Release(); }

private:
    void DrawToast(const Toast& toast, float sw, float sh) {
        if (!dwrite || !brush) return;
        const float scale = std::max(0.5f, sh / 1080.0f);
        if (!title_format || toast_scale != scale) {
            title_format.Reset();
            detail_format.Reset();
            toast_scale = scale;
            if (FAILED(dwrite->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STYLE_NORMAL,
                                                DWRITE_FONT_STRETCH_NORMAL, 26 * scale, L"", &title_format)) ||
                FAILED(dwrite->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
                                                DWRITE_FONT_STRETCH_NORMAL, 21 * scale, L"", &detail_format))) {
                title_format.Reset();
                return;
            }
            for (auto* format : {title_format.Get(), detail_format.Get()}) {
                format->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
                format->SetTrimming(nullptr, nullptr);
            }
        }
        if (toast.serial != badge_serial) {
            badge_serial = toast.serial;
            badge = DecodeBadge(toast.picture);
        }
        const float width = std::min(sw * 0.4f, 620 * scale), pad = 18 * scale, margin = 36 * scale;
        const float side = badge ? 64 * scale : 0, text_left = badge ? pad + side + 14 * scale : pad;
        ComPtr<IDWriteTextLayout> title, detail;
        if (FAILED(dwrite->CreateTextLayout(toast.title.c_str(), static_cast<UINT32>(toast.title.size()), title_format.Get(), width - text_left - pad, sh, &title)))
            return;
        if (!toast.detail.empty())
            dwrite->CreateTextLayout(toast.detail.c_str(), static_cast<UINT32>(toast.detail.size()), detail_format.Get(), width - text_left - pad, sh, &detail);
        DWRITE_TEXT_METRICS tm{}, dm{};
        title->GetMetrics(&tm);
        if (detail) detail->GetMetrics(&dm);
        const float gap = detail ? 6 * scale : 0;
        const float height = std::min(sh * 0.4f, std::max(pad * 2 + side, pad * 2 + tm.height + gap + dm.height));
        const float x = sw - margin - width, y = margin;
        brush->SetColor(D2D1::ColorF(0.07f, 0.08f, 0.10f, 0.88f));
        dc->FillRoundedRectangle({{x, y, x + width, y + height}, 14 * scale, 14 * scale}, brush.Get());
        brush->SetColor(D2D1::ColorF(0.98f, 0.76f, 0.22f, 1)); // the trophy's gold, down its left edge
        dc->FillRectangle({x, y + 10 * scale, x + 5 * scale, y + height - 10 * scale}, brush.Get());
        dc->PushAxisAlignedClip({x, y, x + width, y + height}, D2D1_ANTIALIAS_MODE_ALIASED);
        if (badge) dc->DrawBitmap(badge.Get(), {x + pad, y + pad, x + pad + side, y + pad + side}, 1.0f, D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC);
        brush->SetColor(D2D1::ColorF(1, 1, 1, 1));
        dc->DrawTextLayout({x + text_left, y + pad}, title.Get(), brush.Get());
        if (detail) {
            brush->SetColor(D2D1::ColorF(0.82f, 0.85f, 0.9f, 1));
            dc->DrawTextLayout({x + text_left, y + pad + tm.height + gap}, detail.Get(), brush.Get());
        }
        dc->PopAxisAlignedClip();
    }

    /// An achievement's badge, a PNG RetroAchievements gave, as a bitmap to draw; none when it is not one.
    ComPtr<ID2D1Bitmap1> DecodeBadge(const std::string& png) {
        if (png.empty()) return nullptr;
        try {
            if (!wic) winrt::check_hresult(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic)));
            ComPtr<IWICStream> stream;
            ComPtr<IWICBitmapDecoder> decoder;
            ComPtr<IWICBitmapFrameDecode> frame;
            ComPtr<IWICFormatConverter> converter;
            winrt::check_hresult(wic->CreateStream(&stream));
            winrt::check_hresult(stream->InitializeFromMemory(reinterpret_cast<BYTE*>(const_cast<char*>(png.data())), static_cast<DWORD>(png.size())));
            winrt::check_hresult(wic->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &decoder));
            winrt::check_hresult(decoder->GetFrame(0, &frame));
            UINT w = 0, h = 0;
            winrt::check_hresult(frame->GetSize(&w, &h));
            if (!w || !h || w > 512 || h > 512) return nullptr;
            winrt::check_hresult(wic->CreateFormatConverter(&converter));
            winrt::check_hresult(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0,
                                                       WICBitmapPaletteTypeCustom));
            ComPtr<ID2D1Bitmap1> bitmap;
            winrt::check_hresult(dc->CreateBitmapFromWicBitmap(converter.Get(), nullptr, &bitmap));
            return bitmap;
        } catch (...) { return nullptr; }
    }

    /// One column of rows, TvLinePattern for each of the console's lines: black, by how much it darkens.
    /// The curved tube's darker edges, over the picture only.
    void DrawVignette(const D2D1_RECT_F& dest) {
        const float w = dest.right - dest.left, h = dest.bottom - dest.top;
        if (w <= 0 || h <= 0) return;
        if (!vignette) {
            const auto& v = Classic::OldTvVignette;
            const D2D1_GRADIENT_STOP stops[]{{0.0f, D2D1::ColorF(0, 0, 0, 0)},
                                             {v.clear, D2D1::ColorF(0, 0, 0, 0)},
                                             {1.0f, D2D1::ColorF(0, 0, 0, v.edge)}};
            ComPtr<ID2D1GradientStopCollection> collection;
            if (FAILED(static_cast<ID2D1RenderTarget*>(dc.Get())->CreateGradientStopCollection(stops, 3, &collection)) ||
                FAILED(dc->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties({0, 0}, {0, 0}, 1, 1),
                                                     collection.Get(), &vignette)))
                return;
        }
        // The ellipse reaches the picture's corners: half its diagonal along each side.
        constexpr float corner = 1.41421356f;
        vignette->SetCenter({(dest.left + dest.right) / 2, (dest.top + dest.bottom) / 2});
        vignette->SetRadiusX(w / 2 * corner);
        vignette->SetRadiusY(h / 2 * corner);
        dc->FillRectangle(dest, vignette.Get());
    }

    /// The grid of a handheld's screen: one 4x4 cell for each of the console's pixels, tiled by a brush.
    void DrawLcdGrid(const D2D1_RECT_F& dest) {
        const auto grid = Classic::ConsolePixels(game_size.first, game_size.second);
        if (!grid.columns || !grid.rows) return;
        if (!lcd_brush) {
            const auto& pattern = Classic::LcdGridPattern;
            std::vector<std::uint8_t> cell(pattern.size() * 4, 0);
            for (std::size_t i = 0; i < pattern.size(); ++i) cell[i * 4 + 3] = pattern[i]; // Premultiplied black.
            const auto props = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_NONE,
                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
            ComPtr<ID2D1Bitmap1> bitmap;
            const auto n = static_cast<std::uint32_t>(Classic::LcdCell);
            const auto brush_props = D2D1::BitmapBrushProperties1(D2D1_EXTEND_MODE_WRAP, D2D1_EXTEND_MODE_WRAP,
                                                                  D2D1_INTERPOLATION_MODE_LINEAR);
            if (FAILED(dc->CreateBitmap({n, n}, cell.data(), n * 4, props, &bitmap)) ||
                FAILED(dc->CreateBitmapBrush(bitmap.Get(), &brush_props, nullptr, &lcd_brush)))
                return;
        }
        const float cell = static_cast<float>(Classic::LcdCell);
        const float sx = (dest.right - dest.left) / (grid.columns * cell);
        const float sy = (dest.bottom - dest.top) / (grid.rows * cell);
        lcd_brush->SetTransform(D2D1::Matrix3x2F::Scale(sx, sy) * D2D1::Matrix3x2F::Translation(dest.left, dest.top));
        dc->FillRectangle(dest, lcd_brush.Get());
    }

    void MakeTvMask(std::uint32_t lines) {
        tv_mask.Reset();
        tv_mask_lines = lines;
        const auto& pattern = Classic::TvLinePattern;
        std::vector<std::uint8_t> rows(std::size_t{lines} * pattern.size() * 4, 0);
        for (std::size_t i = 0; i < std::size_t{lines} * pattern.size(); ++i)
            rows[i * 4 + 3] = pattern[i % pattern.size()]; // Premultiplied black: only the alpha.
        const auto props = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_NONE,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
        if (FAILED(dc->CreateBitmap({1, lines * static_cast<std::uint32_t>(pattern.size())}, rows.data(), 4, props, &tv_mask)))
            tv_mask.Reset();
    }

    bool BindTarget() {
        ComPtr<IDXGISurface> surface;
        if (FAILED(swapchain->GetBuffer(0, IID_PPV_ARGS(&surface)))) return false;
        const auto props = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE));
        if (FAILED(dc->CreateBitmapFromDxgiSurface(surface.Get(), &props, &target))) return false;
        dc->SetTarget(target.Get());
        dc->SetUnitMode(D2D1_UNIT_MODE_PIXELS);
        return true;
    }

    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    ComPtr<IDXGISwapChain1> swapchain;
    ComPtr<ID2D1Factory1> d2d;
    ComPtr<ID2D1DeviceContext> dc;
    ComPtr<ID2D1Bitmap1> target, game, menu, tv_mask;
    ComPtr<IDWriteFactory> dwrite;
    ComPtr<IDWriteTextFormat> title_format, detail_format;
    ComPtr<ID2D1SolidColorBrush> brush;
    ComPtr<ID2D1RadialGradientBrush> vignette; ///< Old TV's edges.
    ComPtr<ID2D1BitmapBrush1> lcd_brush;       ///< The handheld screen's grid cell.
    ComPtr<IWICImagingFactory> wic;
    ComPtr<ID2D1Bitmap1> badge;
    std::uint64_t badge_serial{~0ull};
    float toast_scale{};
    std::uint32_t tv_mask_lines{};
    std::pair<std::uint32_t, std::uint32_t> size{}, game_size{};
    std::tuple<bool, std::uint32_t, std::uint32_t> menu_place{};
    std::uint64_t uploaded{~0ull}, uploaded_hw{~0ull};
    ID3D11Texture2D* game_texture{}; ///< The hardware picture `game` was made over; not owned.
};

/// What RetroAchievements' notice says on the screen; none for what needs no word (a connection back).
std::optional<Presenter::Toast> AchievementToast(const Classic::Achievements::Notice& notice) {
    using Kind = Classic::Achievements::Notice::Kind;
    const auto title = Utf8ToUtf16(notice.title), detail = Utf8ToUtf16(notice.detail);
    switch (notice.kind) {
    case Kind::Unlock:
        return Presenter::Toast{::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiAchievementUnlocked) + title,
                                detail + (detail.empty() ? L"" : L" · ") + std::to_wstring(notice.points) + L" pts", notice.picture};
    case Kind::LeaderboardStarted:
        return Presenter::Toast{::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiLeaderboard) + title, detail};
    case Kind::LeaderboardFailed:
        return Presenter::Toast{::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiLeaderboardAttemptOver) + title, {}};
    case Kind::LeaderboardSubmitted:
        return Presenter::Toast{::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiScoreSent) + title, detail};
    case Kind::Reset: return std::nullopt;
    case Kind::Mastered:
        return Presenter::Toast{::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiEveryAchievementOfTheGame), title};
    case Kind::Game:
        if (detail.ends_with(L"/0"))
            return Presenter::Toast{L"RetroAchievements · " + title,
                                    ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiThisGameHasNoAchievementsYet)};
        return Presenter::Toast{L"RetroAchievements · " + title,
                                detail + L" " + ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiAchievementsUnlocked)};
    case Kind::Unknown:
        return Presenter::Toast{L"RetroAchievements",
                                ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiThisCopyOfTheGameIs)};
    case Kind::SignInFailed:
        return Presenter::Toast{L"RetroAchievements",
                                ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiCouldNotConnectToYourAccount) + detail};
    case Kind::Offline:
        return Presenter::Toast{L"RetroAchievements",
                                ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiNoConnectionUnlocksAreSentOnce)};
    case Kind::Online: return std::nullopt;
    }
    return std::nullopt;
}

// ---------------------------------------------------------------------------------------------
// The sound: one XAudio2 voice at 48 kHz, fed after each frame.

class Speaker {
public:
    static constexpr std::uint32_t Rate = 48000;
    static constexpr std::size_t Slots = 16;

    bool Create() {
        if (FAILED(XAudio2Create(&engine, 0, XAUDIO2_DEFAULT_PROCESSOR))) return false;
        if (FAILED(engine->CreateMasteringVoice(&master, 2, Rate, 0, nullptr, nullptr, AudioCategory_GameEffects))) return false;
        WAVEFORMATEX format{};
        format.wFormatTag = WAVE_FORMAT_PCM;
        format.nChannels = 2;
        format.nSamplesPerSec = Rate;
        format.wBitsPerSample = 16;
        format.nBlockAlign = 4;
        format.nAvgBytesPerSec = Rate * 4;
        if (FAILED(engine->CreateSourceVoice(&voice, &format))) return false;
        return SUCCEEDED(voice->Start());
    }

    /// Frames submitted and not yet played.
    [[nodiscard]] std::size_t Queued() const {
        if (!voice) return 0;
        XAUDIO2_VOICE_STATE state{};
        voice->GetState(&state);
        return submitted > state.SamplesPlayed ? static_cast<std::size_t>(submitted - state.SamplesPlayed) : 0;
    }

    void Play(std::vector<std::int16_t> stereo) {
        if (!voice || stereo.size() < 2) return;
        XAUDIO2_VOICE_STATE state{};
        voice->GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
        if (state.BuffersQueued >= Slots - 1) return; // Far behind: drop rather than wait.
        auto& slot = buffers[next];
        next = (next + 1) % Slots;
        slot = std::move(stereo);
        XAUDIO2_BUFFER buffer{};
        buffer.AudioBytes = static_cast<UINT32>(slot.size() * sizeof(std::int16_t));
        buffer.pAudioData = reinterpret_cast<const BYTE*>(slot.data());
        if (SUCCEEDED(voice->SubmitSourceBuffer(&buffer))) submitted += slot.size() / 2;
    }

    void Pause(bool paused) {
        if (!voice) return;
        if (paused) voice->Stop();
        else voice->Start();
    }

    /// Drops what waits: after a state or the menu, the old sound must not play.
    void Flush() {
        if (!voice) return;
        voice->Stop();
        voice->FlushSourceBuffers();
        XAUDIO2_VOICE_STATE state{};
        voice->GetState(&state);
        submitted = state.SamplesPlayed;
        voice->Start();
    }

    ~Speaker() {
        if (voice) voice->DestroyVoice();
        if (master) master->DestroyVoice();
        engine.Reset();
    }

private:
    ComPtr<IXAudio2> engine;
    IXAudio2MasteringVoice* master{};
    IXAudio2SourceVoice* voice{};
    std::array<std::vector<std::int16_t>, Slots> buffers;
    std::size_t next{};
    std::uint64_t submitted{};
};

// ---------------------------------------------------------------------------------------------
// The controllers, as the RetroPad: the Xbox pad's bottom button is B, as on the Super Nintendo.

/// The player's map turns the pad's buttons into the console's (classic_controls.h); the D-pad and
/// the sticks are always where they are.
Classic::PadState ReadPad(const winrt::Windows::Gaming::Input::GamepadReading& r, bool stick_moves_dpad,
                          const Classic::ButtonMap& map) {
    using winrt::Windows::Gaming::Input::GamepadButtons;
    using namespace Classic;
    const auto has = [&](GamepadButtons b) { return (r.Buttons & b) == b; };
    PadState pad;
    XboxPress press{.left_trigger = r.LeftTrigger, .right_trigger = r.RightTrigger};
    const auto mark = [&](XboxButton b) { press.buttons |= 1u << static_cast<unsigned>(b); };
    if (has(GamepadButtons::A)) mark(XboxButton::A);
    if (has(GamepadButtons::B)) mark(XboxButton::B);
    if (has(GamepadButtons::X)) mark(XboxButton::X);
    if (has(GamepadButtons::Y)) mark(XboxButton::Y);
    if (has(GamepadButtons::LeftShoulder)) mark(XboxButton::LB);
    if (has(GamepadButtons::RightShoulder)) mark(XboxButton::RB);
    if (r.LeftTrigger > 0.5) mark(XboxButton::LT);
    if (r.RightTrigger > 0.5) mark(XboxButton::RT);
    if (has(GamepadButtons::LeftThumbstick)) mark(XboxButton::LS);
    if (has(GamepadButtons::RightThumbstick)) mark(XboxButton::RS);
    if (has(GamepadButtons::Menu)) mark(XboxButton::Menu);
    if (has(GamepadButtons::View)) mark(XboxButton::View);
    ApplyButtons(map, press, pad);
    std::uint16_t bits = pad.buttons;
    if (has(GamepadButtons::DPadUp)) bits |= Up;
    if (has(GamepadButtons::DPadDown)) bits |= Down;
    if (has(GamepadButtons::DPadLeft)) bits |= Left;
    if (has(GamepadButtons::DPadRight)) bits |= Right;
    if (stick_moves_dpad) {
        constexpr double dead = 0.5;
        if (r.LeftThumbstickY > dead) bits |= Up;
        if (r.LeftThumbstickY < -dead) bits |= Down;
        if (r.LeftThumbstickX < -dead) bits |= Left;
        if (r.LeftThumbstickX > dead) bits |= Right;
    }
    pad.buttons = bits;
    const auto axis = [](double v) { return static_cast<std::int16_t>(std::clamp(v, -1.0, 1.0) * 32767.0); };
    pad.analog = {axis(r.LeftThumbstickX), axis(-r.LeftThumbstickY), axis(r.RightThumbstickX), axis(-r.RightThumbstickY)};
    return pad;
}

/// The pad holds `button` (a trigger more than half way).
bool Holds(const winrt::Windows::Gaming::Input::GamepadReading& r, Classic::XboxButton button) {
    using winrt::Windows::Gaming::Input::GamepadButtons;
    using enum Classic::XboxButton;
    const auto has = [&](GamepadButtons b) { return (r.Buttons & b) == b; };
    switch (button) {
    case A: return has(GamepadButtons::A);
    case B: return has(GamepadButtons::B);
    case X: return has(GamepadButtons::X);
    case Y: return has(GamepadButtons::Y);
    case LB: return has(GamepadButtons::LeftShoulder);
    case RB: return has(GamepadButtons::RightShoulder);
    case LT: return r.LeftTrigger > 0.5;
    case RT: return r.RightTrigger > 0.5;
    case LS: return has(GamepadButtons::LeftThumbstick);
    case RS: return has(GamepadButtons::RightThumbstick);
    case Menu: return has(GamepadButtons::Menu);
    case View: return has(GamepadButtons::View);
    default: return false;
    }
}

/// The last seconds of the game, for going back in time: a moment every few frames, the oldest
/// dropped past the time or the memory it may take. Older moments are kept as what changed
/// (classic_rewind.h), so a Nintendo DS's fits too.
class Rewind {
public:
    static constexpr unsigned FramesApart = 10;
    static constexpr std::size_t MaxMoments = 90;            ///< About 15 seconds at 60 frames a second.
    static constexpr std::size_t MaxBytes = 48u << 20;
    void Clear() { history.Clear(); since = 0; }
    void AfterFrame(Classic::Core& core) {
        if (++since < FramesApart) return;
        since = 0;
        auto state = core.SaveState();
        if (!state || state->empty()) return;
        history.Push(std::move(*state));
    }
    /// One step back; false when there is nothing older.
    bool Back(Classic::Core& core) {
        const auto moment = history.Pop();
        if (!moment) return false;
        since = 0;
        return core.LoadState(*moment);
    }
private:
    Classic::RewindHistory history{MaxMoments, MaxBytes};
    unsigned since{};
};

/// The settings a game keeps: how its picture fills the screen and the core's own options.
struct GameSettings {
    Classic::Menu::PictureMode picture{Classic::Menu::PictureMode::Sharp};
    std::map<std::string, std::string> options;
};

GameSettings ReadSettings(const fs::path& file) {
    GameSettings out;
    const auto bytes = ReadWholeFile(file);
    if (!bytes) return out;
    std::size_t start = 0;
    while (start < bytes->size()) {
        auto end = bytes->find('\n', start);
        if (end == std::string::npos) end = bytes->size();
        const std::string line = bytes->substr(start, end - start);
        start = end + 1;
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        const auto key = line.substr(0, eq), value = line.substr(eq + 1);
        if (key == "picture") {
            if (value == "smooth") out.picture = Classic::Menu::PictureMode::Smooth;
            else if (value == "tvlines") out.picture = Classic::Menu::PictureMode::TvLines;
            else if (value == "oldtv") out.picture = Classic::Menu::PictureMode::OldTv;
            else if (value == "lcd") out.picture = Classic::Menu::PictureMode::HandheldLcd;
            else if (value == "stretched") out.picture = Classic::Menu::PictureMode::Stretched;
        } else if (key.starts_with("core.")) out.options[key.substr(5)] = value;
    }
    return out;
}

void WriteSettings(const fs::path& file, const GameSettings& settings) {
    std::string text = "picture=";
    text += settings.picture == Classic::Menu::PictureMode::Smooth ? "smooth" :
            settings.picture == Classic::Menu::PictureMode::TvLines ? "tvlines" :
            settings.picture == Classic::Menu::PictureMode::OldTv ? "oldtv" :
            settings.picture == Classic::Menu::PictureMode::HandheldLcd ? "lcd" :
            settings.picture == Classic::Menu::PictureMode::Stretched ? "stretched" : "sharp";
    text += '\n';
    for (const auto& [key, value] : settings.options)
        if (key.find_first_of("=\n") == std::string::npos && value.find('\n') == std::string::npos)
            text += "core." + key + "=" + value + "\n";
    if (!WriteFileAtomically(file, text)) WriteDiag("Classic: game settings could not be saved");
}

/// Restarts the app into the library (engine_recovery.h) when the session's thread stops answering:
/// a frame that never returns, or an exit whose core never lets go. The state saved on leaving is
/// already on disk by then, so the game resumes there. It counts its own checks, not the clock, so
/// the time the console keeps the app suspended never counts against the game.
class Watchdog {
public:
    Watchdog() : thread([this] { Watch(); }) {}
    ~Watchdog() {
        {
            std::lock_guard lock{mutex};
            done = true;
        }
        wake.notify_all();
        thread.join();
    }
    Watchdog(const Watchdog&) = delete;
    Watchdog& operator=(const Watchdog&) = delete;

    /// The thread is alive, at `where`, and may stay there for up to `seconds` (0: as long as it takes).
    void Beat(const char* where, unsigned seconds) {
        step.store(where, std::memory_order_relaxed);
        checks.store(seconds * ChecksPerSecond, std::memory_order_relaxed);
        beats.fetch_add(1, std::memory_order_release);
    }

private:
    static constexpr unsigned ChecksPerSecond = 2;

    void Watch() {
        std::unique_lock lock{mutex};
        unsigned last = beats.load(std::memory_order_acquire), stale = 0;
        while (!wake.wait_for(lock, std::chrono::milliseconds(1000 / ChecksPerSecond), [&] { return done; })) {
            const unsigned now = beats.load(std::memory_order_acquire);
            if (now != last) {
                last = now;
                stale = 0;
                continue;
            }
            const unsigned limit = checks.load(std::memory_order_relaxed);
            if (limit == 0 || ++stale < limit) continue;
            // The restart first: the stuck thread may hold the log's lock, and the recovery waits a moment
            // for the last lines anyway.
            (void)EngineRecovery::Fail(static_cast<unsigned>(NativeClassicReleaseFailed));
            WriteDiag(std::string{"Classic: no answer for "} + std::to_string(limit / ChecksPerSecond) + " s while " +
                      step.load(std::memory_order_relaxed) + "; restarting the app");
            return;
        }
    }

    std::atomic<unsigned> beats{0}, checks{0};
    std::atomic<const char*> step{"starting"};
    std::mutex mutex;
    std::condition_variable wake;
    bool done = false;
    std::thread thread;
};

} // namespace

const Classic::SystemInfo* NativeClassicSystem(std::string_view path) {
    return ClassifyMediaPath(path) == MediaKind::ClassicRom ? Classic::ForMediaPath(path) : nullptr;
}

bool NativeClassicStaged(std::string_view path) {
    const auto* info = NativeClassicSystem(path);
    if (!info) return false;
    std::error_code ec;
    const auto root = PackageRoot();
    return !root.empty() && fs::is_regular_file(root / CorePath(*info), ec);
}

std::wstring NativeClassicSystemFolder() {
    const auto root = ClassicRoot();
    return root.empty() ? std::wstring{} : (root / L"system").wstring();
}

std::string NativeClassicCover(std::string_view path) {
    try {
        const auto* info = NativeClassicSystem(path);
        const auto root = ClassicRoot();
        if (!info || root.empty()) return {};
        // The same folder the game keeps its states in: its console and its file's name.
        const fs::path file{std::u8string{path.begin(), path.end()}};
        const auto folder = Classic::GameFolder(root, info->id, Utf8(file.filename().stem()));
        return Classic::CoverBitmap(Classic::ReadPicture(folder, Classic::ExitSlot));
    } catch (...) { return {}; }
}

bool NativeClassicBiosMissingFor(std::string_view path) {
    const auto* info = NativeClassicSystem(path);
    if (!info || !Classic::NeedsBios(*info)) return false;
    const fs::path system{NativeClassicSystemFolder()};
    std::error_code ec;
    for (const auto& bios : info->bios)
        if (!bios.name.empty() && fs::is_regular_file(system / fs::path{std::string{bios.name}}, ec)) return false;
    return true;
}

std::wstring NativeClassicBiosText(std::string_view path) {
    const auto* info = NativeClassicSystem(path);
    if (!info) return {};
    std::wstring files;
    for (const auto& bios : info->bios) {
        if (bios.name.empty()) continue;
        if (!files.empty()) files += L", ";
        files += std::wstring{bios.name.begin(), bios.name.end()};
    }
    std::wstring text = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiThe);
    text += info->name;
    text += ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiNeedsItsConsoleSBIOS);
    text += files;
    // Where the Portal has it: PlayStation 1's BIOS is a file type of the PlayStation 2 card.
    text += ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSendItFromThePortalIn);
    return text;
}

int RunNativeClassic(const winrt::Windows::UI::Core::CoreWindow& window, const BootSurface& surface,
                     const std::string& path) {
    struct EndSplash { ~EndSplash() { ReleaseLaunchSplash(); } } end_splash;
    using namespace winrt::Windows::UI::Core;
    using namespace winrt::Windows::Gaming::Input;
    using Clock = std::chrono::steady_clock;
    const auto* info = NativeClassicSystem(path);
    if (!info || !NativeClassicStaged(path)) return NativeClassicUnavailable;
    if (NativeClassicBiosMissingFor(path)) return NativeClassicBiosMissing;

    bool closed = false, focused = true;
    CoreWindow::Closed_revoker close;
    CoreWindow::Activated_revoker activation;
    std::wstring file;
    std::optional<std::vector<std::uint8_t>> bytes;
    try {
        close = window.Closed(winrt::auto_revoke, [&](auto&&, auto&&) { closed = true; });
        activation = window.Activated(winrt::auto_revoke, [&](auto&&, const WindowActivatedEventArgs& args) {
            focused = args.WindowActivationState() != CoreWindowActivationState::Deactivated;
        });
        // The drive and the file are slow: off this thread, with the window still answering.
        const bool disc = info->system == Classic::System::PlayStation || info->system == Classic::System::Dreamcast ||
                          info->system == Classic::System::Psp || info->system == Classic::System::GameCube;
        auto task = std::async(std::launch::async, [path, disc]() -> std::pair<std::wstring, std::optional<std::vector<std::uint8_t>>> {
            winrt::init_apartment(winrt::apartment_type::multi_threaded);
            struct Apartment { ~Apartment() { winrt::uninit_apartment(); } } apartment;
            std::wstring native = IsStoragePath(path) ? ResolveDirectExternalGame(path) : std::wstring{winrt::to_hstring(path)};
            if (native.empty()) return {};
            // A disc is hundreds of megabytes, and its core reads it itself (classic_vfs.h): only the path.
            if (disc) return {std::move(native), std::nullopt};
            auto data = ReadAppFile(native);
            return {std::move(native), std::move(data)};
        });
        while (task.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready) {
            if (closed) { task.wait(); return 0; }
            window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
            ::Sleep(16);
        }
        auto [native, data] = task.get();
        file = std::move(native);
        bytes = std::move(data);
    } catch (...) { WriteDiag("Classic: the game could not be read"); return 16; }
    if (file.empty()) return 16;

    const auto root = ClassicRoot();
    if (root.empty()) return 16;
    const fs::path game_file{file};
    std::string game_stem = Utf8(game_file.stem());
    const auto game_folder = Classic::GameFolder(root, info->id, game_stem);
    const auto settings_file = game_folder / L"settings.txt";
    const auto resume_mark = game_folder / L"resume";
    auto settings = ReadSettings(settings_file);
    // The emulator's own settings are the console's, for all its games (a game's older ones on top).
    const auto console_file = root / L"consoles" / fs::path{std::u8string{info->id.begin(), info->id.end()} + u8".txt"};
    auto console_settings = ReadSettings(console_file);

    std::string error;
    auto library = Classic::OpenLibrary(CorePath(*info), error);
    if (!library) { WriteDiag("Classic: " + error); return NativeClassicUnavailable; }
    Classic::CoreSetup setup;
    // A core whose files ship beside it (fonts, shaders) reads them from the package; any other, the
    // player's system folder (BIOS).
    setup.system_dir = info->assets.empty() ? root / L"system" : PackageRoot() / L"classic";
    setup.save_dir = root / L"saves" / fs::path{std::u8string{info->id.begin(), info->id.end()}};
    {
        const auto tag = I18n::CurrentUiLanguage().tag;
        setup.language = winrt::to_string(winrt::hstring{tag});
    }
    setup.options = console_settings.options;
    setup.start_values = Classic::Guide::StartValues();
    setup.hidden_values = Classic::Guide::HiddenValues();
    for (const auto& [key, value] : settings.options) setup.options[key] = value;
    // Network play, Arara's own setting, with the core's settings of the consoles that can play it.
    if (Classic::Netplay::Offered(info->system)) setup.extra_options = Classic::Netplay::Definitions(setup.language);
    setup.log = [core = std::string{info->core_name}](int level, const std::string& text) {
        if (level >= 2) WriteDiag("Classic (" + core + "): " + text);
    };
    // The graphics device first: a core that draws on it gets it with the game, before the screen.
    GraphicsDevice gpu;
    if (!gpu.Create()) {
        WriteDiag("Classic: no graphics device");
        return 15;
    }
    std::optional<D3D11Render> hardware;
    if (info->gpu) {
        hardware.emplace(gpu);
        setup.hardware = &*hardware;
    }
    std::error_code ec;
    fs::create_directories(setup.system_dir, ec);
    auto core = Classic::Core::Open(std::move(library), std::move(setup), error);
    if (!core) { WriteDiag("Classic: " + error); return NativeClassicUnavailable; }
    WriteDiag("Classic: " + core->CoreName() + " " + core->CoreVersion() + " for " + std::string{info->id});
    // The game as network play tells it to the other console: its size and the checksum of its start.
    std::string net_game;
    {
        const auto start = bytes ? std::vector<std::uint8_t>(bytes->begin(), bytes->begin() + static_cast<std::ptrdiff_t>(std::min<std::size_t>(bytes->size(), 1u << 20)))
                                 : ReadAppFileStart(file, 1u << 20);
        char text[32];
        std::snprintf(text, sizeof text, "%zu %08x", bytes ? bytes->size() : start.size(), static_cast<unsigned>(Classic::Netplay::Crc32(start)));
        net_game = text;
    }
    if (core->NeedsPath()) bytes.reset();
    else if (!bytes) { WriteDiag("Classic: the game file could not be read"); return 16; }
    // RetroAchievements recognizes the game by its file: the player's account, when they signed in,
    // and a copy of a cartridge's bytes for it (a disc is read by its path).
    const auto ra_account = Classic::ReadRaAccount(root);
    std::vector<std::uint8_t> ra_bytes;
    if (ra_account.Valid() && bytes && Classic::RaConsole(info->system)) ra_bytes = *bytes;
    const bool loaded = bytes ? core->LoadGame(game_file, std::move(*bytes), error) : core->LoadGame(game_file, error);
    if (!loaded) { WriteDiag("Classic: " + error); return 2; }

    // The core's settings as its menu shows them, for Settings > Emulators in the library, which
    // never opens a core (classic_settings.h). Written when they differ from what the file holds.
    const auto options_file = root / L"consoles" / fs::path{std::u8string{info->id.begin(), info->id.end()} + u8".options"};
    const auto keep_option_info = [&] {
        std::vector<Classic::OptionInfo> list;
        for (const auto& option : core->Options()) {
            if (!option.visible || option.values.size() < 2 || Classic::Menu::HiddenCoreOption(option.key, option.values)) continue;
            list.push_back({option.key, option.label, option.info, option.default_value, option.values});
        }
        const auto text = Classic::SerializeOptionInfo(list);
        if (const auto old = ReadWholeFile(options_file); old && *old == text) return;
        std::error_code made;
        fs::create_directories(options_file.parent_path(), made);
        if (!WriteFileAtomically(options_file, text)) WriteDiag("Classic: the emulator's settings list could not be saved");
    };
    keep_option_info();

    // Back where the player left: the state saved on leaving, while its mark says it is current. Not in
    // RetroAchievements' hardcore, which loads no state: the game starts from its own save.
    const bool ra_hardcore = ra_account.Valid() && ra_account.hardcore && Classic::RaConsole(info->system);
    if (ra_hardcore && fs::exists(resume_mark, ec)) WriteDiag("Classic: hardcore; the state saved on exit is not loaded");
    else if (fs::exists(resume_mark, ec)) {
        if (auto state = Classic::ReadState(game_folder, Classic::ExitSlot); state && core->LoadState(*state))
            WriteDiag("Classic: resumed from the state saved on exit");
        else WriteDiag("Classic: the state saved on exit could not be loaded; the game starts over");
    }

    window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
    if (closed) return 0;
    uint32_t width = surface.width, height = surface.height;
    try {
        const auto bounds = window.Bounds();
        const auto scale = winrt::Windows::Graphics::Display::DisplayInformation::GetForCurrentView().RawPixelsPerViewPixel();
        if (bounds.Width > 0 && bounds.Height > 0 && scale > 0) {
            width = static_cast<uint32_t>(bounds.Width * scale + 0.5);
            height = static_cast<uint32_t>(bounds.Height * scale + 0.5);
        }
    } catch (...) {}
    ReleaseLaunchSplash();
    window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);

    // A game frame may take a while (a shader, a disc read), never this long; the exit has its own limit.
    constexpr unsigned PlayLimit = 45, ExitLimit = 20;
    Watchdog watchdog;
    int result = RETURN_TO_LIBRARY;
    {
        Presenter presenter;
        if (!presenter.Create(static_cast<IUnknown*>(surface.core_window), std::max(1u, width), std::max(1u, height), gpu)) {
            WriteDiag("Classic: the screen could not be created");
            return 15;
        }
        Speaker speaker;
        if (!speaker.Create()) WriteDiag("Classic: no sound device; the game plays silent");
        Classic::Resampler resampler{Speaker::Rate};
        resampler.SetInputRate(core->Av().sample_rate);
        std::optional<PlaySession> play;
        try { play.emplace(PlayLaunch{path}); } catch (...) { WriteDiag("Classic: play history unavailable"); }

        // On a console whose pad has no stick, and on the PlayStation, the left stick also works the D-pad
        // (Classic::StickMovesDpad). On Dreamcast, PSP and GameCube the D-pad is its own control in the games.
        const bool stick_dpad = Classic::StickMovesDpad(info->system);
        // A GameCube game takes the Xbox pad's buttons by their letters; a Wii game keeps the RetroPad's
        // places, which Dolphin turns into the Wii Remote's buttons.
        const bool wii = info->system == Classic::System::GameCube &&
                         Classic::IsWiiDisc(Utf8(game_file), ReadAppFileStart(file, 0x8020));
        const bool buttons_by_name = info->system == Classic::System::GameCube && !wii;
        // RetroAchievements for a player who signed in: softcore (states, rewind and cheats stay), or
        // hardcore when the player chose it.
        std::optional<Classic::Achievements> ra;
        if (ra_account.Valid() && Classic::RaConsole(info->system, wii)) {
            try {
                ra.emplace(*core, Classic::RaConsole(info->system, wii), ra_account, &Classic::SendToRetroAchievements);
                ra->BeginGame(Utf8(game_file), ra_bytes);
                WriteDiag("Classic: RetroAchievements is looking up the game");
            } catch (...) { ra.reset(); WriteDiag("Classic: RetroAchievements could not start"); }
        }
        ra_bytes = {};
        std::optional<Presenter::Toast> toast;
        auto toast_until = Clock::time_point{};
        std::deque<Presenter::Toast> toasts;
        std::uint64_t toast_serial = 0;
        // Hardcore: no state loaded, no rewind and no cheats while the game plays (RetroAchievements' rule).
        const bool hardcore = ra && ra_account.hardcore;
        const auto keep_achievement_list = [&] {
            if (!ra || ra->Now() != Classic::Achievements::State::Ready) return;
            const auto text = Classic::Achievements::SerializeList(ra->Title(), ra->List());
            if (const auto old = ReadWholeFile(game_folder / L"achievements.txt"); old && *old == text) return;
            std::error_code made;
            fs::create_directories(game_folder, made);
            WriteFileAtomically(game_folder / L"achievements.txt", text);
        };
        // The player's buttons for this console (the Wii apart from the GameCube), kept between games.
        const auto controls_file = root / L"controls" / fs::path{std::u8string{info->id.begin(), info->id.end()} + (wii ? u8"-wii" : u8"") + u8".txt"};
        const auto default_buttons = Classic::DefaultButtons(buttons_by_name, info->system);
        Classic::ButtonMap buttons = default_buttons;
        if (const auto text = ReadWholeFile(controls_file)) buttons = Classic::ParseButtons(*text, default_buttons);
        const float aspect = info->aspect;
        const std::wstring title = Utf8ToUtf16(game_stem);
        const std::wstring console{info->name};

        // Menu state.
        bool menu_open = false, menu_dirty = false, leave = false, save_on_leave = false;
        Classic::Menu::Model model;
        model.picture = settings.picture;
        model.buttons = buttons;
        model.default_buttons = default_buttons;
        model.button_names = Classic::ButtonNames(info->system, wii);
        model.rewind = Classic::RewindSupported(info->system);
        model.achievements_on = ra.has_value();
        model.hardcore = hardcore;
        if (hardcore) model.rewind = false;
        // The game's cheat codes, sent from the Portal; the ones left on apply from the start.
        const auto cheats_file = game_folder / L"cheats.cht";
        if (const auto text = ReadWholeFile(cheats_file)) model.cheats = Classic::ParseCheats(*text);
        if (!model.cheats.empty() && !hardcore && !core->SetCheats(model.cheats)) WriteDiag("Classic: this emulator takes no cheats");
        // Network play with a second console (classic_netplay.h), when the player chose Host or Join: the
        // game waits until both are in, from the host's moment, then each frame waits for both pads.
        struct Net {
            std::unique_ptr<Classic::Netplay::Transport> socket;
            Classic::Netplay::Session session;
            Classic::Netplay::Session::Phase shown{Classic::Netplay::Session::Phase::Connecting};
        };
        std::optional<Net> net;
        const auto show = [&](std::wstring title, std::wstring detail) {
            Presenter::Toast t{std::move(title), std::move(detail), {}};
            t.serial = ++toast_serial;
            toasts.clear(); // The newest word on the network play is the one that counts.
            toast.reset();
            toasts.push_back(std::move(t));
        };
        // What the side that waits for the other sees: in the online room, or on this network.
        const auto show_waiting = [&] {
            const bool hosting = net->session.GetRole() == Classic::Netplay::Role::Host, online = net->socket->Online();
            if (hosting) show(I18n::TrC(I18n::Text::UiNetplayWaiting),
                              I18n::TrC(online ? I18n::Text::UiNetplayWaitingRoomDetail : I18n::Text::UiNetplayWaitingDetail));
            else show(I18n::TrC(I18n::Text::UiNetplaySearching),
                      I18n::TrC(online ? I18n::Text::UiNetplaySearchingRoomDetail : I18n::Text::UiNetplaySearchingDetail));
        };
        {
            const auto values = core->OptionValues();
            const auto chosen = values.find(std::string{Classic::Netplay::OptionKey});
            const auto mode = chosen == values.end() ? Classic::Netplay::Mode::Off : Classic::Netplay::ModeOf(chosen->second);
            if (mode != Classic::Netplay::Mode::Off && hardcore) WriteDiag("Classic: network play is left off in hardcore");
            else if (mode != Classic::Netplay::Mode::Off) {
                const bool hosting = mode == Classic::Netplay::Mode::Host;
                // In an online room (the Online tab, as for the Switch): over the internet through it.
                // Otherwise the console's own network.
                std::unique_ptr<Classic::Netplay::Transport> socket = Classic::Netplay::OpenRoomLink(hosting);
                if (!socket) {
                    auto local = hosting ? Classic::Netplay::Socket::Listen() : Classic::Netplay::Socket::Find();
                    if (local) socket = std::make_unique<Classic::Netplay::Socket>(std::move(*local));
                }
                if (!socket) {
                    WriteDiag("Classic: network play could not open its socket");
                    show(I18n::TrC(I18n::Text::UiNetplayEnded), I18n::TrC(I18n::Text::UiNetplayNoNetwork));
                } else {
                    const Classic::Netplay::Identity id{core->CoreName() + " " + core->CoreVersion(), net_game, Classic::Netplay::OptionsHash(values)};
                    const auto nonce = static_cast<std::uint32_t>(std::random_device{}()) | 1u;
                    const bool online = socket->Online();
                    const auto delay = socket->SuggestedDelay();
                    net.emplace(Net{std::move(socket), Classic::Netplay::Session{hosting ? Classic::Netplay::Role::Host : Classic::Netplay::Role::Guest, id, nonce, delay}});
                    WriteDiag(std::string{"Classic: network play, "} + (hosting ? "hosting" : "joining") + (online ? " through the online room" : " on this network") +
                              ", delay " + std::to_string(delay) + " frames, game " + net_game);
                    show_waiting();
                    model.rewind = false; // Each side's own moment in time would split the game in two.
                }
            }
        }
        // Packets in and out, the state the host gives and the guest loads, and a word when that changes.
        // Every turn of the loop, also with the menu open or the console at its home, or the other side
        // would take the silence for a lost connection.
        const auto pump = [&] {
            if (!net) return;
            using Phase = Classic::Netplay::Session::Phase;
            auto& session = net->session;
            const auto at = Clock::now();
            for (int i = 0; i < 4096; ++i) {
                auto packet = net->socket->Receive();
                if (!packet) break;
                if (!packet->empty()) session.Receive(*packet, at);
            }
            if (session.NeedsState()) {
                // The host's own game goes on from the very state it sends, as the guest's does.
                if (auto state = core->SaveState()) {
                    session.ProvideState(*state);
                    core->LoadState(*state);
                    WriteDiag("Classic: network play, sending the state (" + std::to_string(state->size()) + " bytes) at frame " + std::to_string(session.Frame()));
                } else {
                    WriteDiag("Classic: network play, this game gives no state now");
                    session.Leave();
                }
            }
            if (auto state = session.TakeStateToLoad()) {
                if (!core->LoadState(*state)) { WriteDiag("Classic: network play, the host's state could not be loaded"); session.Leave(); }
                else WriteDiag("Classic: network play, the host's state is loaded at frame " + std::to_string(session.Frame()));
            }
            for (const auto& packet : session.Poll(at)) net->socket->Send(packet);
            const auto phase = session.GetPhase();
            if (phase != net->shown) {
                if (phase == Phase::Transferring && net->shown == Phase::Playing) {
                    WriteDiag("Classic: network play, the two games went apart; the host sends its state again");
                    show(I18n::TrC(I18n::Text::UiNetplayResync), {});
                } else if (phase == Phase::Transferring) show(I18n::TrC(I18n::Text::UiNetplayStarting), {});
                else if (phase == Phase::Playing && net->shown == Phase::Transferring && session.Resyncs() == 0 && session.Frame() < 600) {
                    show(I18n::TrC(I18n::Text::UiNetplayConnected),
                         I18n::Format(I18n::Text::UiNetplayYouArePlayer, {std::to_wstring(session.LocalPlayer() + 1)}));
                } else if (phase == Phase::Failed) {
                    using F = Classic::Netplay::Failure;
                    const auto why = session.GetFailure();
                    const auto text = why == F::OtherGame ? I18n::Text::UiNetplayOtherGame : why == F::OtherOptions ? I18n::Text::UiNetplayOtherOptions
                                    : why == F::OtherCore || why == F::OtherVersion ? I18n::Text::UiNetplayOtherVersion : why == F::Busy ? I18n::Text::UiNetplayBusy
                                    : why == F::Lost ? I18n::Text::UiNetplayLost : I18n::Text::UiNetplayLeft;
                    WriteDiag("Classic: network play ended (" + std::to_string(static_cast<int>(why)) + ")");
                    show(I18n::TrC(I18n::Text::UiNetplayEnded), I18n::TrC(text));
                }
                net->shown = phase;
            }
            // While the other console is not there yet, the word stays on the screen.
            if (phase == Phase::Connecting && !toast && toasts.empty()) show_waiting();
            // Ended: the game goes on alone, with the player's own pads.
            if (phase == Phase::Failed) net.reset();
        };
        const auto leave_net = [&] {
            if (!net) return;
            net->session.Leave();
            for (const auto& packet : net->session.Poll(Clock::now())) net->socket->Send(packet);
            net.reset();
        };
        // Faster: each press the next speed, then normal again. Rewind: held, back in time.
        unsigned speed = 1;
        Rewind history;
        unsigned rewind_tick = 0;
        std::optional<GameMenuSurface> menu_surface;
        D3D12::MenuImage menu_image;
        Classic::StatePicture menu_moment; // The frame when the menu opened: a saved state's picture.
        Gamepad menu_pad{nullptr};
        struct Seen { Gamepad pad; GamepadButtons previous; bool armed; Clock::time_point since; unsigned nav{}; GamepadButtons blocked{};
                      bool faster_held{}; };
        std::vector<Seen> seen;
        auto repeat_at = Clock::time_point::max();
        int repeat_delta = 0;

        const auto refresh_slots = [&] {
            for (unsigned i = 0; i < Classic::SlotCount; ++i) {
                auto& slot = model.slots[i];
                const auto when = Classic::StateTime(game_folder, i);
                slot.used = when.has_value();
                slot.when = when ? Classic::Menu::When(*when) : std::wstring{};
                const auto picture = slot.used ? Classic::ReadPicture(game_folder, i) : Classic::StatePicture{};
                slot.picture = {picture.width, picture.height, picture.rgba};
            }
        };
        const auto draw_menu = [&] {
            if (!menu_surface) return;
            const auto [w, h] = presenter.Size();
            const GameMenuScene scene{title, console, L"", L"", false, false, console};
            menu_image = menu_surface->DrawEngineMenu(Classic::Menu::BuildPage(model, &Say), scene, {w, h});
            menu_dirty = true;
        };
        // The core's settings in view and the game's discs, as they are when the menu opens.
        const std::size_t language = [] {
            const auto tag = I18n::CurrentUiLanguage().tag;
            return tag.starts_with(L"pt") ? std::size_t{1} : tag.starts_with(L"es") ? std::size_t{2} : std::size_t{0};
        }();
        const auto refresh_core_rows = [&] {
            model.options.clear();
            model.resolution = -1;
            for (const auto& option : core->Options()) {
                if (!option.visible || option.values.size() < 2 || Classic::Menu::HiddenCoreOption(option.key, option.values)) continue;
                Classic::Menu::OptionRow row{option.key, Utf8ToUtf16(option.label), Utf8ToUtf16(option.info), {}, option.value, option.default_value};
                // Arara's words for the settings it names, in the player's language (classic_option_guide.h).
                if (const auto* entry = Classic::Guide::Find(option.key)) {
                    const std::array<std::wstring_view, 3> label{entry->en, entry->pt, entry->es}, hint{entry->hint_en, entry->hint_pt, entry->hint_es};
                    row.label = label[language];
                    if (!hint[language].empty()) row.info = hint[language];
                }
                for (const auto& [value, label] : option.values)
                    row.values.emplace_back(value, Classic::Guide::ValueLabel(Utf8ToUtf16(label), static_cast<int>(language)));
                if (model.resolution < 0 && std::find(Classic::Menu::ResolutionKeys.begin(), Classic::Menu::ResolutionKeys.end(),
                                                      option.key) != Classic::Menu::ResolutionKeys.end())
                    model.resolution = static_cast<int>(model.options.size());
                model.options.push_back(std::move(row));
            }
            keep_option_info();
            model.disc_count = core->DiscCount();
            model.disc = core->DiscIndex();
            model.disc_labels.clear();
            for (unsigned i = 0; i < model.disc_count; ++i) model.disc_labels.push_back(Utf8ToUtf16(core->DiscLabel(i)));
        };
        // A setting the player changed: on the core now, kept for the console (its default is not written).
        const auto keep_option = [&](const Classic::Menu::OptionRow& option) {
            core->SetOption(option.key, option.value);
            if (option.value == option.default_value) console_settings.options.erase(option.key);
            else console_settings.options[option.key] = option.value;
            if (settings.options.erase(option.key)) WriteSettings(settings_file, settings);
        };
        const auto save_console = [&] {
            std::error_code made;
            fs::create_directories(console_file.parent_path(), made);
            WriteSettings(console_file, console_settings);
        };
        // The paused frame, behind the menu, as RGBA.
        const auto set_backdrop = [&] {
            const auto& f = core->Picture();
            D3D12::MenuImage backdrop{f.width, f.height, std::vector<u8>(std::size_t{f.width} * f.height * 4)};
            for (std::size_t i = 0; i < f.pixels.size(); ++i) {
                const auto p = f.pixels[i];
                backdrop.pixels[i * 4 + 0] = static_cast<u8>(p >> 16);
                backdrop.pixels[i * 4 + 1] = static_cast<u8>(p >> 8);
                backdrop.pixels[i * 4 + 2] = static_cast<u8>(p);
                backdrop.pixels[i * 4 + 3] = 0xFF;
            }
            menu_surface->SetBackdrop(backdrop);
        };
        const auto refresh_achievements = [&] {
            if (!ra) return;
            keep_achievement_list();
            using State = Classic::Achievements::State;
            model.achievements.clear();
            model.achievements_note.clear();
            switch (ra->Now()) {
            case State::Ready: {
                for (const auto& row : ra->List())
                    model.achievements.push_back({Utf8ToUtf16(row.title), Utf8ToUtf16(row.description), Utf8ToUtf16(row.progress), row.points, row.unlocked});
                const auto [have, of] = ra->Count();
                model.achievements_value = of ? std::to_wstring(have) + L"/" + std::to_wstring(of) : ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiNoneYet);
                model.achievements_note = Utf8ToUtf16(ra->Title());
                if (hardcore) model.achievements_note += ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiHardcoreLeaderboardsOnNoStatesLoaded);
                if (!of) model.achievements_value = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiThisGameHasNoneYet);
                break;
            }
            case State::Waiting: model.achievements_value = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiLookingUpTheGame); break;
            case State::Unknown:
                model.achievements_value = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiNotRecognized);
                model.achievements_note = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiRetroAchievementsDoesNotKnowThisCopy);
                break;
            case State::Failed:
            case State::Off:
                model.achievements_value = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiUnavailable);
                model.achievements_note = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSignInAgainInSettingsEmulators);
                break;
            }
        };
        const auto open_menu = [&](Gamepad pad) {
            menu_open = true;
            history.Clear(); // A state loaded or a reset from the menu starts another past.
            menu_pad = pad;
            refresh_core_rows();
            refresh_achievements();
            model.page = Classic::Menu::Page::Main;
            model.row = Classic::Menu::Continue;
            model.notice = Classic::Menu::Notice::None;
            speaker.Pause(true);
            core->FlushSaveRam();
            menu_moment = Classic::Thumbnail(core->Picture(), aspect);
            refresh_slots();
            try {
                menu_surface.emplace();
                set_backdrop();
            } catch (...) { menu_surface.reset(); }
            if (!menu_surface) { menu_open = false; speaker.Pause(false); WriteDiag("Classic: the menu could not be drawn"); return; }
            draw_menu();
        };
        const auto close_menu = [&] {
            menu_open = false;
            menu_surface.reset();
            menu_image = {};
            menu_dirty = true;
            speaker.Flush();
            seen.clear(); // The buttons that closed it must not reach the game.
        };
        const auto save_exit_state = [&](bool mark) {
            auto state = core->SaveState();
            if (!state) return false;
            const auto picture = Classic::Thumbnail(core->Picture(), aspect);
            if (!Classic::WriteState(game_folder, Classic::ExitSlot, *state, picture)) return false;
            if (mark) WriteFileAtomically(resume_mark, "1\n");
            return true;
        };
        const auto run_command = [&](Classic::Menu::Command command) {
            using Classic::Menu::Command;
            using Classic::Menu::Notice;
            switch (command) {
            case Command::Resume: close_menu(); return;
            case Command::Save: {
                auto state = core->SaveState();
                const bool ok = state && Classic::WriteState(game_folder, model.ListSlot(), *state, menu_moment);
                model.notice = ok ? Notice::Saved : Notice::Failed;
                if (!ok) WriteDiag("Classic: a state could not be saved");
                refresh_slots();
                break;
            }
            case Command::Load: {
                auto state = Classic::ReadState(game_folder, model.ListSlot());
                if (state && core->LoadState(*state)) {
                    model.page = Classic::Menu::Page::Main;
                    model.row = Classic::Menu::Continue;
                    close_menu();
                    core->RunFrame(); // The loaded moment on the screen at once.
                    (void)core->TakeAudio();
                    return;
                }
                model.notice = Notice::Failed;
                WriteDiag("Classic: a state could not be loaded");
                break;
            }
            case Command::Reset:
                core->Reset();
                if (ra) ra->Reset();
                close_menu();
                return;
            case Command::SaveAndExit:
                WriteDiag("Classic: leaving from the menu, keeping this moment");
                save_on_leave = true;
                leave = true;
                return;
            case Command::Exit:
                WriteDiag("Classic: leaving from the menu without keeping this moment");
                fs::remove(resume_mark, ec);
                leave = true;
                return;
            case Command::PictureChanged:
                settings.picture = model.picture;
                WriteSettings(settings_file, settings);
                break;
            case Command::OptionChanged:
                if (model.changed < model.options.size()) {
                    keep_option(model.options[model.changed]);
                    save_console();
                    // The resolution changes at once: the core takes it in its next frames (Dolphin,
                    // PPSSPP and Flycast resize as the game runs), and the picture behind the menu
                    // shows it, so the player sees the new sharpness before going back to the game.
                    if (static_cast<int>(model.changed) == model.resolution) {
                        for (int i = 0; i < 2; ++i) core->RunFrame();
                        (void)core->TakeAudio();
                        try { if (menu_surface) set_backdrop(); } catch (...) {}
                    }
                }
                break;
            case Command::OptionsRestored:
                for (const auto& option : model.options) keep_option(option);
                save_console();
                break;
            case Command::CheatsChanged:
                if (!WriteFileAtomically(cheats_file, Classic::SerializeCheats(model.cheats))) WriteDiag("Classic: the cheats could not be saved");
                if (!core->SetCheats(model.cheats)) WriteDiag("Classic: this emulator takes no cheats");
                break;
            case Command::DiscChanged: {
                const bool ok = core->InsertDisc(model.disc);
                model.notice = ok ? Notice::DiscInserted : Notice::Failed;
                if (!ok) WriteDiag("Classic: the disc could not be changed");
                model.disc = core->DiscIndex();
                break;
            }
            case Command::ButtonsChanged: {
                buttons = model.buttons;
                std::error_code made;
                fs::create_directories(controls_file.parent_path(), made);
                if (!WriteFileAtomically(controls_file, Classic::SerializeButtons(buttons)))
                    WriteDiag("Classic: the buttons could not be saved");
                break;
            }
            default: break;
            }
            draw_menu();
        };

        auto dispatcher = window.Dispatcher();
        auto last_flush = Clock::now();
        auto last_present = Clock::now();
        double refresh = 1.0 / 60.0; // Seconds between presents, measured.
        double owed = 0;             // Frames of the game due and not yet run.
        bool was_focused = true;
        const auto chord = GamepadButtons::Menu | GamepadButtons::View;
        while (!leave) {
            watchdog.Beat("playing", PlayLimit);
            dispatcher.ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
            pump();
            if (closed) {
                // The console closes the app: keep the moment, as Quick Resume would. A restart now
                // would open the app the player just closed.
                watchdog.Beat("closing with the app", 0);
                core->FlushSaveRam();
                save_exit_state(true);
                result = 0;
                break;
            }
            if (focused != was_focused) {
                was_focused = focused;
                if (!focused) {
                    // To the console's home: the game waits, and is kept in case the app is closed there.
                    speaker.Pause(true);
                    core->FlushSaveRam();
                    save_exit_state(true);
                    seen.clear();
                } else {
                    fs::remove(resume_mark, ec);
                    if (!menu_open) speaker.Flush();
                }
            }
            if (!focused) {
                // A pad that reads pressed means the app has the input again: Windows only gives a
                // reading to the app in front. Its "activated" can go missing when a controller comes and
                // goes, and the game must not wait for it forever.
                bool input = false;
                try {
                    for (const auto& pad : Gamepad::Gamepads()) {
                        const auto r = pad.GetCurrentReading();
                        if (r.Buttons != GamepadButtons::None) input = true;
                    }
                } catch (...) {}
                if (input) {
                    WriteDiag("Classic: input came back without an activation; the game goes on");
                    focused = true;
                    continue;
                }
                ::Sleep(50);
                last_present = Clock::now();
                continue;
            }
            // Size changes of the window (resolution changes of the console).
            try {
                const auto bounds = window.Bounds();
                const auto scale = winrt::Windows::Graphics::Display::DisplayInformation::GetForCurrentView().RawPixelsPerViewPixel();
                const auto w = static_cast<uint32_t>(bounds.Width * scale + 0.5), h = static_cast<uint32_t>(bounds.Height * scale + 0.5);
                if (w && h && std::pair{w, h} != presenter.Size()) {
                    if (!presenter.Resize(w, h)) { result = 15; break; }
                    if (menu_open) draw_menu();
                }
            } catch (...) {}

            // Controllers: the first is player 1, the second player 2. Menu + View held opens the menu.
            const auto pads = Gamepad::Gamepads();
            std::erase_if(seen, [&](const Seen& s) {
                for (const auto& pad : pads) if (pad == s.pad) return false;
                return true;
            });
            // The pad that opened the menu is gone (switched off, out of battery): any pad drives it now.
            if (menu_pad) {
                bool present = false;
                for (const auto& pad : pads) if (pad == menu_pad) present = true;
                if (!present) menu_pad = nullptr;
            }
            std::array<Classic::PadState, 4> players{}; // four where the console takes them
            unsigned player = 0;
            bool rewinding = false;
            const auto now = Clock::now();
            for (const auto& pad : pads) {
                GamepadReading reading{};
                try { reading = pad.GetCurrentReading(); } catch (...) {
                    // Gone between the listing and this read.
                    if (pad == menu_pad) menu_pad = nullptr;
                    continue;
                }
                auto known = std::find_if(seen.begin(), seen.end(), [&](const Seen& s) { return s.pad == pad; });
                if (known == seen.end()) {
                    // Buttons held when a pad appears (or the menu closed) do nothing until let go.
                    seen.push_back({pad, reading.Buttons, (reading.Buttons & chord) != chord, now, ~0u, reading.Buttons});
                    if (player < players.size()) ++player;
                    continue;
                }
                const auto previous = known->previous;
                known->previous = reading.Buttons;
                known->blocked = known->blocked & reading.Buttons; // Free once let go.
                const bool chord_down = (reading.Buttons & chord) == chord;
                if (!chord_down) { known->armed = true; known->since = now; }
                else if ((previous & chord) != chord) known->since = now;
                const bool chord_edge = chord_down && known->armed && (menu_open || now - known->since >= MenuShortcutHold);
                if (chord_edge) known->armed = false;
                if (!menu_open) {
                    if (chord_edge) { open_menu(pad); continue; }
                    // Arara's own buttons, from any pad; held when the pad appeared, they wait to be let go.
                    const bool fast = Holds(reading, buttons.faster) && !known->faster_held;
                    known->faster_held = Holds(reading, buttons.faster);
                    if (fast && known->blocked == GamepadButtons::None) {
                        speed = Classic::NextSpeed(speed);
                        WriteDiag("Classic: speed " + std::to_string(speed) + "x");
                        if (speed == 1) speaker.Flush();
                    }
                    if (model.rewind && Holds(reading, buttons.rewind)) rewinding = true;
                    if (player < players.size()) {
                        auto game_reading = reading;
                        game_reading.Buttons = reading.Buttons & ~known->blocked;
                        auto state = ReadPad(game_reading, stick_dpad, buttons);
                        // Both held: neither reaches the game (some games reset on Start + Select).
                        if (chord_down) state.buttons &= ~(Classic::Start | Classic::Select);
                        players[player] = state;
                    }
                    ++player;
                    continue;
                }
                if (menu_pad && pad != menu_pad) continue;
                if (!menu_pad) menu_pad = pad;
                // The menu moves with the D-pad or the left stick, the same as the library.
                enum : unsigned { NavUp = 1, NavDown = 2, NavLeft = 4, NavRight = 8, NavA = 16, NavB = 32 };
                const auto has = [&](GamepadButtons b) { return (reading.Buttons & b) == b; };
                unsigned nav = 0;
                if (has(GamepadButtons::DPadUp) || reading.LeftThumbstickY > 0.6) nav |= NavUp;
                if (has(GamepadButtons::DPadDown) || reading.LeftThumbstickY < -0.6) nav |= NavDown;
                if (has(GamepadButtons::DPadLeft) || reading.LeftThumbstickX < -0.6) nav |= NavLeft;
                if (has(GamepadButtons::DPadRight) || reading.LeftThumbstickX > 0.6) nav |= NavRight;
                if (has(GamepadButtons::A)) nav |= NavA;
                if (has(GamepadButtons::B)) nav |= NavB;
                const unsigned edge = nav & ~known->nav;
                known->nav = nav;
                int delta = edge & NavUp ? -1 : edge & NavDown ? 1 : 0;
                if (delta) { repeat_delta = delta; repeat_at = now + std::chrono::milliseconds(400); }
                else if (repeat_delta && (nav & (repeat_delta < 0 ? NavUp : NavDown))) {
                    if (now >= repeat_at) { delta = repeat_delta; repeat_at = now + std::chrono::milliseconds(90); }
                } else { repeat_delta = 0; repeat_at = Clock::time_point::max(); }
                if (delta) { Classic::Menu::Move(model, delta); draw_menu(); }
                if (edge & NavLeft) run_command(Classic::Menu::Change(model, -1));
                if (edge & NavRight) run_command(Classic::Menu::Change(model, 1));
                if (edge & NavA) run_command(Classic::Menu::Choose(model));
                else if ((edge & NavB) || chord_edge) {
                    const auto command = chord_edge ? Classic::Menu::Command::Resume : Classic::Menu::Back(model);
                    run_command(command);
                    if (command == Classic::Menu::Command::None) draw_menu();
                }
                if (!menu_open || leave) break;
            }
            if (leave) break;

            if (!menu_open) {
                // Past two players, a console with an adapter for four gets it (Core::SetPlayers).
                core->SetPlayers(std::min(player, core->MaxPlayers()));
                for (unsigned i = 0; i < players.size(); ++i) core->SetPad(i, i < core->MaxPlayers() ? players[i] : Classic::PadState{});
                // One game frame per screen refresh when the two agree (60.1 against 60 Hz); else by time.
                const double ratio = core->Av().fps * refresh;
                int frames = 1;
                if (std::abs(ratio - 1.0) > 0.03) {
                    owed += ratio;
                    frames = static_cast<int>(std::floor(owed));
                    owed -= frames;
                    frames = std::clamp(frames, 0, 3);
                }
                const bool rewind_on = model.rewind && buttons.rewind != Classic::XboxButton::None;
                if (net) {
                    // The first pad here plays this console's player; the game runs a frame once the other
                    // console's buttons for it have come, one more when this side is behind.
                    speed = 1;
                    auto& session = net->session;
                    if (session.GetPhase() == Classic::Netplay::Session::Phase::Playing) {
                        if (session.RemoteLead() > 2) ++frames;
                        for (int i = 0; i < frames; ++i) {
                            session.SetLocalInput(players[0]);
                            const auto inputs = session.Inputs();
                            if (!inputs) break;
                            core->SetPlayers(2);
                            for (unsigned p = 0; p < players.size(); ++p)
                                core->SetPad(p, p < 2 ? (*inputs)[p] : Classic::PadState{});
                            core->RunFrame();
                            if (ra) ra->Frame();
                            session.FrameDone([&] {
                                const auto state = core->SaveState();
                                return state ? Classic::Netplay::Crc32(*state) : 0u;
                            });
                        }
                    }
                    for (const auto& packet : session.Poll(Clock::now())) net->socket->Send(packet);
                } else if (rewinding && rewind_on) {
                    // Back a moment every few screens (about three times as fast as it was played), with
                    // its picture and no sound; at the oldest, the game waits there.
                    if (++rewind_tick % 3 == 0 && history.Back(*core)) core->RunFrame();
                    (void)core->TakeAudio();
                } else {
                    rewind_tick = 0;
                    frames *= static_cast<int>(speed);
                    for (int i = 0; i < frames; ++i) {
                        core->RunFrame();
                        if (ra) ra->Frame();
                        if (rewind_on) history.AfterFrame(*core);
                    }
                }
                if (core->ShutdownRequested()) {
                    // The game closed itself: back to the library, not into it again next time. A game that
                    // never showed a picture did not start, which the library says.
                    fs::remove(resume_mark, ec);
                    if (core->LastFrame().serial == 0) result = 2;
                    leave = true;
                    break;
                }
                resampler.SetInputRate(core->Av().sample_rate);
                std::vector<std::int16_t> out;
                const auto in = core->TakeAudio();
                // Faster or back in time, the game plays without sound rather than with it broken.
                if (speed == 1 && !(rewinding && rewind_on)) {
                    resampler.Process(in, speaker.Queued(), Speaker::Rate / 15, out);
                    speaker.Play(std::move(out));
                }
                if (auto text = core->TakeMessage()) WriteDiag("Classic message: " + *text);
                if (now - last_flush > std::chrono::seconds(5)) {
                    if (!core->FlushSaveRam()) WriteDiag("Classic: the game's save could not be written");
                    last_flush = now;
                }
            }
            if (play) play->Tick(!menu_open);
            if (ra) {
                if (menu_open) ra->Idle();
                while (auto notice = ra->TakeNotice()) {
                    if (notice->kind == Classic::Achievements::Notice::Kind::Reset) {
                        // Hardcore came on with the game running: RetroAchievements has it start over.
                        core->Reset();
                        ra->Reset();
                        continue;
                    }
                    if (auto shown = AchievementToast(*notice)) {
                        shown->serial = ++toast_serial;
                        if (toasts.size() < 6) toasts.push_back(std::move(*shown));
                    }
                }
            }
            // The notices one after the other, five seconds each: RetroAchievements' and network play's.
            if (toast && now >= toast_until) toast.reset();
            if (!toast && !toasts.empty() && !menu_open) {
                toast = std::move(toasts.front());
                toasts.pop_front();
                toast_until = now + std::chrono::seconds(5);
            }
            const bool changed = std::exchange(menu_dirty, false);
            if (!presenter.Present(core->LastFrame(), aspect, model.picture, menu_open ? &menu_image : nullptr, changed,
                                   hardware ? &*hardware : nullptr, toast ? &*toast : nullptr)) {
                WriteDiag("Classic: the screen was lost");
                result = 15;
                break;
            }
            const auto presented = Clock::now();
            const double interval = std::chrono::duration<double>(presented - last_present).count();
            last_present = presented;
            if (interval > 0.004 && interval < 0.05) refresh = refresh * 0.95 + interval * 0.05;
        }
        leave_net(); // The other console is told at once, not after its wait for a lost connection.
        const bool watched = !closed; // Closed by the console: it ends the app itself.
        const auto step = [&](const char* name) { watchdog.Beat(name, watched ? ExitLimit : 0); };
        if (save_on_leave) {
            step("saving the state on exit");
            WriteDiag("Classic: saving the state on exit");
            if (!save_exit_state(true)) WriteDiag("Classic: the state on exit could not be saved");
            else WriteDiag("Classic: the state on exit is saved");
        }
        step("writing the game's save");
        if (!core->FlushSaveRam()) WriteDiag("Classic: the game's save could not be written on exit");
        step("closing the play history");
        if (play) play->Finish();
        keep_achievement_list();
        step("releasing the screen");
        menu_surface.reset();
        presenter.Release();
        WriteDiag("Classic: the screen is released; closing the emulator");
        step("closing the emulator");
    }
    core.reset();
    watchdog.Beat("going back to the library", closed ? 0 : ExitLimit);
    // DXGI lets the window go through this thread's events: the library binds its own swapchain next.
    window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
    WriteDiag("Classic: session ended");
    return result;
}

} // namespace Jadyx
