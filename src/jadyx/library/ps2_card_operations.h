// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/library/ps2_local_files.h"
#include "jadyx/library/engine_settings.h"
#include "jadyx/storage/ps2_save_file_edit.h"
#include <chrono>
#include <windows.h>
#include <winrt/Windows.ApplicationModel.h>

namespace Jadyx {
inline bool CreateNativePs2Card(unsigned kind) {
    if (kind > 5) return false;
    try {
        const std::filesystem::path root{
            winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path().c_str()};
        if (!std::filesystem::is_regular_file(root / L"PS2-Native-Dependencies.json") ||
            !std::filesystem::is_regular_file(root / L"uaibrain_ps2_embedded.dll")) return false;
        // Keep the packaged module loaded for the process, as native_ps2.h does.
        static HMODULE module = LoadPackagedLibrary(L"uaibrain_ps2_embedded.dll", 0);
        if (!module) return false;
        using CreateCard = int (*)(const wchar_t*, int);
        const auto create = reinterpret_cast<CreateCard>(GetProcAddress(module, "uaibrain_ps2_core_create_card_v2"));
        if (!create) return false;
        const auto stamp = std::chrono::system_clock::now().time_since_epoch().count();
        const std::wstring name = L"Arara-" + std::to_wstring(stamp) + L".ps2";
        // Never deliberately reuse a name already in the local card directory.
        if (std::filesystem::exists(Ps2LocalRoot()/L"memcards"/name)) return false;
        return create(name.c_str(), static_cast<int>(kind)) != 0;
    } catch (...) { return false; }
}
inline bool BackupNativePs2Card(const std::string& source) {
    if (!SafePs2Filename(source)) return false;
    try {
        const std::filesystem::path root{
            winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path().c_str()};
        if (!std::filesystem::is_regular_file(root / L"PS2-Native-Dependencies.json") ||
            !std::filesystem::is_regular_file(root / L"uaibrain_ps2_embedded.dll")) return false;
        static HMODULE module = LoadPackagedLibrary(L"uaibrain_ps2_embedded.dll", 0);
        if (!module) return false;
        using BackupCard = int (*)(const wchar_t*, const wchar_t*);
        const auto backup = reinterpret_cast<BackupCard>(GetProcAddress(module, "uaibrain_ps2_core_backup_card_v2"));
        if (!backup) return false;
        const auto stamp = std::chrono::system_clock::now().time_since_epoch().count();
        const std::wstring name = L"Arara-Backup-" + std::to_wstring(stamp) + L".ps2";
        if (std::filesystem::exists(Ps2LocalRoot()/L"memcards"/name)) return false;
        return backup(winrt::to_hstring(source).c_str(),name.c_str()) != 0;
    } catch (...) { return false; }
}
inline std::wstring Ps2SaveDisplayName(std::string_view id,std::string_view title={}){
    // icon.sys titles are Shift-JIS. Invalid or missing metadata falls back
    // to the unique directory identifier without ever changing that ID.
    if(!title.empty()){
        const int len=MultiByteToWideChar(932,MB_ERR_INVALID_CHARS,title.data(),static_cast<int>(title.size()),nullptr,0);
        if(len>0){
            std::wstring w(static_cast<std::size_t>(len),L' ');
            if(MultiByteToWideChar(932,MB_ERR_INVALID_CHARS,title.data(),static_cast<int>(title.size()),w.data(),len)==len){
                for(auto& c:w)if(c<32||c==127||(c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069))c=L' ';
                if(w.find_first_not_of(L' ')!=std::wstring::npos)return w;
            }
        }
    }
    std::wstring w;for(unsigned char c:id)w+=c>=32&&c<127?static_cast<wchar_t>(c):L'?';
    return w;
}
inline std::vector<std::string> ManageablePs2Cards(){
    std::vector<std::string> out;
    for(const auto& card:ListPs2ExportCards(Ps2LocalRoot()/L"memcards"))
        if(card.size>=8388608&&Ps2CardSize(card.size)&&SafePs2CardName(card.name))out.push_back(card.name);
    return out;
}
inline Ps2SaveManagerResult InspectNativePs2Card(const std::string& name){
    Ps2SaveManagerResult out;
    try{
        if(!SafePs2CardName(name)){out.error="file";return out;}
        auto source=OpenPs2ExportCard(Ps2LocalRoot()/L"memcards",name);
        std::vector<std::uint8_t> bytes;
        if(!ReadPs2CardImage(source,bytes)){out.error="busy";return out;}
        out.revision=Ps2CardRevision(bytes);
        if(out.revision.empty()){out.error="disk";return out;}
        // An erased card has no saves yet, not a corrupt directory.
        if(std::all_of(bytes.begin(),bytes.end(),[](auto n){return n==255;}))return out;
        auto result=Ps2SaveDelete::Inspect(bytes,true);
        out.error=std::move(result.error);
        for(auto& rec:result.records)out.saves.push_back({rec.id,Ps2SaveDisplayName(rec.id,rec.title_sjis),rec.bytes,std::move(rec.icon)});
        std::sort(out.saves.begin(),out.saves.end(),[](const auto& a,const auto& b){return a.title==b.title?a.id<b.id:a.title<b.title;});
        return out;
    }catch(...){out.error="disk";return out;}
}
inline Ps2SaveManagerResult DeleteNativePs2Save(const std::string& card,const std::string& save,const std::string& revision){
    Ps2SaveManagerResult out;
    try{
        const auto edit=DeletePs2SaveFromFile(Ps2LocalRoot()/L"memcards",card,save,revision);
        if(!edit.error.empty()){out.error=edit.error;out.backup=edit.backup;return out;}
        out=InspectNativePs2Card(card);
        out.deleted=true;out.backup=edit.backup;
        return out;
    }catch(...){out.error="disk";return out;}
}
} // namespace Jadyx
