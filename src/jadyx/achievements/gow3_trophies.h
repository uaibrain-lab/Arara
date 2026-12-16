// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// God of War III's own trophies, from the player's own game files into the profile. The engine
// asks the bridge below; nothing here talks to a network or ships a name, a picture or a key.
#include "jadyx/achievements/achievement_runtime.h"
#include "jadyx/achievements/trophy_package.h"
#include "jadyx/i18n/localization.h"
#include <array>
#include <cstdio>
#include <filesystem>
#include <string>
#include <windows.h>
#include <fileapifromapp.h>
#include <wincodec.h>
#include <wrl/client.h>
namespace Jadyx::AchievementView {
struct Gow3TrophySet {
    std::array<std::uint32_t,4> valid{},earned{},required{};
    int platinum=-1;
    bool ready=false;
};
// The game folder may be on a USB drive, which only the *FromApp calls can open.
inline std::string ReadGameFile(const std::filesystem::path& path,std::size_t limit){
    struct File{HANDLE h;~File(){if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);}} file{
        CreateFile2FromAppW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,OPEN_EXISTING,nullptr)};
    LARGE_INTEGER size{};
    if(file.h==INVALID_HANDLE_VALUE||!GetFileSizeEx(file.h,&size)||size.QuadPart<=0||
       static_cast<std::uint64_t>(size.QuadPart)>limit)return {};
    std::string bytes(static_cast<std::size_t>(size.QuadPart),'\0');
    for(std::size_t at=0;at<bytes.size();){
        DWORD got=0;
        const auto want=static_cast<DWORD>((std::min)(bytes.size()-at,std::size_t{1}<<20));
        if(!ReadFile(file.h,bytes.data()+at,want,&got,nullptr)||got==0)return {};
        at+=got;
    }
    return bytes;
}
inline std::optional<arara::achievements::Image> DecodeTrophyPicture(IWICImagingFactory* wic,std::string_view png){
    using Microsoft::WRL::ComPtr;
    constexpr UINT side=128;
    ComPtr<IWICStream> stream;ComPtr<IWICBitmapDecoder> decoder;ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICBitmapScaler> scaler;ComPtr<IWICFormatConverter> converter;
    UINT w=0,h=0;
    if(!wic||png.empty()||png.size()>(std::size_t{8}<<20)||FAILED(wic->CreateStream(&stream))||
       FAILED(stream->InitializeFromMemory(reinterpret_cast<BYTE*>(const_cast<char*>(png.data())),static_cast<DWORD>(png.size())))||
       FAILED(wic->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnDemand,&decoder))||
       FAILED(decoder->GetFrame(0,&frame))||FAILED(frame->GetSize(&w,&h))||!w||!h||w>2048||h>2048||
       FAILED(wic->CreateBitmapScaler(&scaler))||FAILED(scaler->Initialize(frame.Get(),side,side,WICBitmapInterpolationModeFant))||
       FAILED(wic->CreateFormatConverter(&converter))||FAILED(converter->Initialize(scaler.Get(),GUID_WICPixelFormat32bppRGBA,
            WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom)))return std::nullopt;
    arara::achievements::Image image{int(side),int(side),std::vector<std::uint8_t>(side*side*4)};
    if(FAILED(converter->CopyPixels(nullptr,side*4,static_cast<UINT>(image.rgba.size()),image.rgba.data())))return std::nullopt;
    return image;
}
// On the boot preparation worker (MTA), before the engine runs. Without a readable package the
// game still plays and its time still counts; it only earns nothing here.
inline Gow3TrophySet PrepareGow3Trophies(const std::filesystem::path& dump){
    Gow3TrophySet out;
    try{
        auto& store=GetRuntime().store;
        const auto profile=store.active_profile();
        if(!profile)return out;
        const auto bytes=ReadGameFile(dump/L"sce_sys"/L"trophy"/L"trophy00.trp",std::size_t{64}<<20);
        if(bytes.empty()){WriteDiag("GoW3: the game folder has no readable sce_sys/trophy/trophy00.trp; no trophies");return out;}
        const std::wstring_view language=I18n::CurrentUiLanguage().tag;
        const bool pt=language.starts_with(L"pt"),es=language.starts_with(L"es");
        const auto set=Trophies::ReadTrophyPackage(bytes,pt?"TROP_17":es?"TROP_03":"TROP_01");
        if(!set){WriteDiag("GoW3: trophy package not understood; no trophies");return out;}
        const auto game=PlayedGame(PlayPlatform::Gow3,0,{},{},"God of War III Remastered");
        store.upsert_game(game);
        std::map<std::string,arara::achievements::AchievementRow> known;
        for(auto& row:store.achievement_rows(*profile,game.id,true))known.emplace(row.id,std::move(row));
        Microsoft::WRL::ComPtr<IWICImagingFactory> wic;
        (void)CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&wic));
        for(const auto& trophy:set->trophies){
            const auto id=std::to_string(trophy.id);
            const auto before=known.find(id);
            // The names inside are usually encrypted: number them, and never swap a real name
            // read earlier for a number.
            if(set->named||before==known.end()){
                char number[40];
                std::snprintf(number,sizeof number,"%s %02d",pt?"Troféu":es?"Trofeo":"Trophy",trophy.id);
                store.upsert_definition({game.id,id,"ps4-native",trophy.title.empty()?std::string{number}:trophy.title,
                    trophy.detail,{},trophy.tier,0,trophy.hidden,true});
            }
            if(before!=known.end()&&before->second.earned)out.earned[trophy.id/32]|=std::uint32_t{1}<<(trophy.id%32);
            if(before==known.end()||before->second.icon.empty())
                if(const auto image=DecodeTrophyPicture(wic.Get(),trophy.png))
                    store.set_achievement_icon(game.id,id,store.put_image(*image));
        }
        out.valid=set->valid;out.required=set->required;out.platinum=set->platinum;out.ready=true;
        WriteDiag("GoW3: trophies ready, "+std::to_string(set->trophies.size())+(set->named?" named":" without readable names"));
    }catch(const std::exception& e){WriteDiag(std::string{"GoW3: trophies unavailable: "}+e.what());out={};}
    return out;
}
}
