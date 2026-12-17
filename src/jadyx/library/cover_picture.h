// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// The pictures a God of War III dump carries, as the library keeps them. COM must be initialized.

#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>
#include <wincodec.h>
#include <wrl/client.h>

namespace Jadyx::CoverPicture {

/// Best first: the square the PS4's own menu shows, where extractors leave it when it is not beside
/// the game (Sc0/), then the wide background, cut to a square.
inline constexpr std::array Candidates{
    L"sce_sys/icon0.png", L"../Sc0/icon0.png", L"Sc0/icon0.png", L"sce_sys/pic1.png", L"sce_sys/pic0.png", L"../Sc0/pic1.png"};
inline constexpr std::size_t MaxFile = std::size_t{16} << 20;
inline constexpr UINT Side = 512;

inline bool IsPng(const std::vector<unsigned char>& bytes) {
    return bytes.size() > 8 && bytes[0] == 0x89 && bytes[1] == 'P' && bytes[2] == 'N' && bytes[3] == 'G';
}

/// `bytes` when it is already a square PNG of at most `limit` bytes; otherwise its middle as a JPEG
/// of at most Side x Side. Empty when it is not a picture.
inline std::vector<unsigned char> Fit(std::vector<unsigned char> bytes, std::size_t limit) {
    using Microsoft::WRL::ComPtr;
    if (!IsPng(bytes) || bytes.size() > MaxFile) return {};
    ComPtr<IWICImagingFactory> wic;
    ComPtr<IWICStream> in;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    UINT w = 0, h = 0;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic))) ||
        FAILED(wic->CreateStream(&in)) || FAILED(in->InitializeFromMemory(bytes.data(), static_cast<DWORD>(bytes.size()))) ||
        FAILED(wic->CreateDecoderFromStream(in.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &decoder)) ||
        FAILED(decoder->GetFrame(0, &frame)) || FAILED(frame->GetSize(&w, &h)) || !w || !h || w > 8192 || h > 8192)
        return {};
    if (w == h && w <= 4096 && bytes.size() <= limit) return bytes;
    const UINT side = (std::min)(w, h), out = (std::min)(side, Side);
    const WICRect middle{static_cast<INT>((w - side) / 2), static_cast<INT>((h - side) / 2), static_cast<INT>(side), static_cast<INT>(side)};
    ComPtr<IWICFormatConverter> color;
    ComPtr<IWICBitmapClipper> clipper;
    ComPtr<IWICBitmapScaler> scaler;
    ComPtr<IStream> memory;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> target;
    WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR;
    if (FAILED(wic->CreateFormatConverter(&color)) ||
        FAILED(color->Initialize(frame.Get(), GUID_WICPixelFormat24bppBGR, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) ||
        FAILED(wic->CreateBitmapClipper(&clipper)) || FAILED(clipper->Initialize(color.Get(), &middle)) ||
        FAILED(wic->CreateBitmapScaler(&scaler)) || FAILED(scaler->Initialize(clipper.Get(), out, out, WICBitmapInterpolationModeFant)) ||
        FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &memory)) ||
        FAILED(wic->CreateEncoder(GUID_ContainerFormatJpeg, nullptr, &encoder)) ||
        FAILED(encoder->Initialize(memory.Get(), WICBitmapEncoderNoCache)) || FAILED(encoder->CreateNewFrame(&target, nullptr)) ||
        FAILED(target->Initialize(nullptr)) || FAILED(target->SetSize(out, out)) || FAILED(target->SetPixelFormat(&format)) ||
        FAILED(target->WriteSource(scaler.Get(), nullptr)) || FAILED(target->Commit()) || FAILED(encoder->Commit()))
        return {};
    STATSTG stat{};
    if (FAILED(memory->Stat(&stat, STATFLAG_NONAME)) || !stat.cbSize.QuadPart || stat.cbSize.QuadPart > limit) return {};
    std::vector<unsigned char> result(static_cast<std::size_t>(stat.cbSize.QuadPart));
    ULONG read = 0;
    if (FAILED(memory->Seek({}, STREAM_SEEK_SET, nullptr)) ||
        FAILED(memory->Read(result.data(), static_cast<ULONG>(result.size()), &read)) || read != result.size())
        return {};
    return result;
}

} // namespace Jadyx::CoverPicture
