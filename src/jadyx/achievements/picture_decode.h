// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// A PNG or JPEG in memory as the plain pixels the profile store keeps, at most side x side and
// with its own proportions. For a worker with COM initialized.
#include "arara/achievements/store.hpp"
#include <algorithm>
#include <optional>
#include <string_view>
#include <wincodec.h>
#include <wrl/client.h>
namespace Jadyx::AchievementView {
inline Microsoft::WRL::ComPtr<IWICImagingFactory> PictureFactory(){
    Microsoft::WRL::ComPtr<IWICImagingFactory> wic;
    (void)CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&wic));
    return wic;
}
inline std::optional<arara::achievements::Image> DecodePicture(IWICImagingFactory* wic,std::string_view bytes,UINT side){
    using Microsoft::WRL::ComPtr;
    ComPtr<IWICStream> stream;ComPtr<IWICBitmapDecoder> decoder;ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICBitmapScaler> scaler;ComPtr<IWICFormatConverter> converter;
    UINT w=0,h=0;
    if(!wic||bytes.empty()||bytes.size()>(std::size_t{8}<<20)||FAILED(wic->CreateStream(&stream))||
       FAILED(stream->InitializeFromMemory(reinterpret_cast<BYTE*>(const_cast<char*>(bytes.data())),static_cast<DWORD>(bytes.size())))||
       FAILED(wic->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnDemand,&decoder))||
       FAILED(decoder->GetFrame(0,&frame))||FAILED(frame->GetSize(&w,&h))||!w||!h||w>4096||h>4096)return std::nullopt;
    const auto longest=(std::max)(w,h);
    const auto fit=[&](UINT length){return longest<=side?length:(std::max)(1u,static_cast<UINT>(std::uint64_t{length}*side/longest));};
    const UINT out_w=fit(w),out_h=fit(h);
    if(FAILED(wic->CreateBitmapScaler(&scaler))||FAILED(scaler->Initialize(frame.Get(),out_w,out_h,WICBitmapInterpolationModeFant))||
       FAILED(wic->CreateFormatConverter(&converter))||FAILED(converter->Initialize(scaler.Get(),GUID_WICPixelFormat32bppRGBA,
            WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom)))return std::nullopt;
    arara::achievements::Image image{int(out_w),int(out_h),std::vector<std::uint8_t>(std::size_t{out_w}*out_h*4)};
    if(FAILED(converter->CopyPixels(nullptr,out_w*4,static_cast<UINT>(image.rgba.size()),image.rgba.data())))return std::nullopt;
    return image;
}
}
