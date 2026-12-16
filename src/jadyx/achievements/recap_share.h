// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/achievements/recap_view.h"
#include <wincodec.h>
#include <objidl.h>
#include <wrl/client.h>
#include <string>
namespace Jadyx::AchievementView {
// Separate share layout, not a screenshot of gameplay, controller prompts
// or private profile pages. Display name is opt-in. No account IDs or paths.
inline void DrawRecapShare(UiPainter& p,const Ach::Recap& r,const RecapLabels& l,bool show_name=false){
    p.Round(0,0,1080,1350,0,Palette::Canvas);
    p.Type(L"A R A R A",TypeRole::HeadlineLarge,68,52,944,Palette::Text);
    p.Type(l.title,TypeRole::HeadlineMedium,68,112,944,Palette::TextHint);
    if(show_name)p.Type(Utf8ToUtf16(r.profile.name),TypeRole::BodyLarge,68,154,944,Palette::TextHint);
    p.Card(68,210,944,250,24);
    p.Type(l.total,TypeRole::HeadlineMedium,100,244,880,Palette::TextHint);
    p.Text(Time(r.seconds),100,304,76,Palette::Text,880,106,true);
    const std::wstring values[]{Number(r.games_played),Number(r.earned),Number(r.platinum)};
    const std::wstring_view labels[]{l.games,l.achievements,l.platinum};
    for(unsigned i=0;i<3;++i){
        const float x=68+i*320.f;
        p.Card(x,486,304,124,16);
        p.Type(labels[i],TypeRole::BodyLarge,x+20,503,264,Palette::TextHint);
        p.Type(values[i],TypeRole::HeadlineLarge,x+20,543,264,Palette::Text);
    }
    p.Type(l.ranking,TypeRole::HeadlineLarge,68,654,944,Palette::Text);
    if(r.top_games.empty())p.Type(l.empty,TypeRole::BodyLarge,68,724,944,Palette::TextHint);
    const auto max=r.top_games.empty()?0:r.top_games.front().seconds;
    for(std::size_t i=0;i<r.top_games.size()&&i<5;++i){
        const auto& g=r.top_games[i];const float y=726+i*102.f;
        p.Type(Number(i+1),TypeRole::HeadlineMedium,68,y+4,48,Palette::TextHint);
        p.Type(Utf8ToUtf16(g.title),TypeRole::HeadlineSmall,130,y,665,Palette::Text);
        p.Type(Time(g.seconds),TypeRole::BodyLarge,810,y+3,202,Palette::Text,1,TextAlign::Trailing);
        p.Type(Platform(g.platform),TypeRole::LabelLarge,130,y+32,700,Palette::TextHint);
        p.Round(130,y+64,882,8,4,Palette::Track);
        if(g.seconds>0)p.Round(130,y+64,882*Ratio(g.seconds,max),8,4,Palette::Accent);
    }
    p.Round(68,1270,944,1,0,Palette::Graphite);
    p.Type(L"ARARA",TypeRole::Caps,68,1294,944,Palette::TextHint);
}
// Run on a COM-initialized worker with its own single-threaded D2D factory.
// Returns a complete PNG in memory only; caller handles explicit save or
// authenticated portal download. No screenshot/readback from live GPU.
inline std::optional<std::string> EncodeRecapPng(const Ach::Recap& r,const RecapLabels& l,bool show_name=false){
    using Microsoft::WRL::ComPtr;
    constexpr UINT width=1080,height=1350;
    ComPtr<IWICImagingFactory> wic;
    ComPtr<IWICBitmap> bitmap;
    ComPtr<ID2D1Factory> d2d;
    ComPtr<ID2D1RenderTarget> target;
    ComPtr<IDWriteFactory> writer;
    ComPtr<IStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&wic)))||
       FAILED(wic->CreateBitmap(width,height,GUID_WICPixelFormat32bppPBGRA,WICBitmapCacheOnLoad,&bitmap))||
       FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,IID_PPV_ARGS(&d2d)))||
       FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),reinterpret_cast<IUnknown**>(writer.GetAddressOf()))))return {};
    const auto props=D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED),96,96);
    if(FAILED(d2d->CreateWicBitmapRenderTarget(bitmap.Get(),props,&target)))return {};
    target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    {
        UiPainter p;p.Attach(target.Get(),writer.Get());p.SyncLanguage();
        target->BeginDraw();DrawRecapShare(p,r,l,show_name);
        if(FAILED(target->EndDraw()))return {};
    }
    target.Reset();
    if(FAILED(CreateStreamOnHGlobal(nullptr,TRUE,&stream))||
       FAILED(wic->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder))||
       FAILED(encoder->Initialize(stream.Get(),WICBitmapEncoderNoCache))||
       FAILED(encoder->CreateNewFrame(&frame,nullptr))||
       FAILED(frame->Initialize(nullptr))||FAILED(frame->SetSize(width,height)))return {};
    WICPixelFormatGUID format=GUID_WICPixelFormat24bppBGR;
    ComPtr<IWICFormatConverter> convert;
    if(FAILED(frame->SetPixelFormat(&format))||format!=GUID_WICPixelFormat24bppBGR||
       FAILED(wic->CreateFormatConverter(&convert))||
       FAILED(convert->Initialize(bitmap.Get(),format,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom))||
       FAILED(frame->WriteSource(convert.Get(),nullptr))||FAILED(frame->Commit())||FAILED(encoder->Commit()))return {};
    STATSTG stat{};
    if(FAILED(stream->Stat(&stat,STATFLAG_NONAME))||!stat.cbSize.QuadPart||stat.cbSize.QuadPart>8u*1024u*1024u)return {};
    LARGE_INTEGER zero{};
    if(FAILED(stream->Seek(zero,STREAM_SEEK_SET,nullptr)))return {};
    std::string png(static_cast<std::size_t>(stat.cbSize.QuadPart),'\0');ULONG read=0;
    if(FAILED(stream->Read(png.data(),static_cast<ULONG>(png.size()),&read))||read!=png.size())return {};
    return png;
}
}
