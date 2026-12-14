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
    const auto root=Ps2LocalRoot()/L"memcards";
    for(const auto& card:ListPs2ExportCards(root))
        if(card.size>=8388608&&Ps2CardSize(card.size)&&SafePs2CardName(card.name))out.push_back(card.name);
    for(const auto& name:Ps2LocalFiles(false))
        if(SafePs2CardName(name)&&Ps2FolderCard(root/std::filesystem::path(std::u8string(name.begin(),name.end()))))out.push_back(name);
    std::sort(out.begin(),out.end());out.erase(std::unique(out.begin(),out.end()),out.end());
    return out;
}
inline Ps2SaveManagerResult InspectNativePs2Card(const std::string& name){
    Ps2SaveManagerResult out;
    try{
        if(!SafePs2CardName(name)){out.error="file";return out;}
        const auto root=Ps2LocalRoot()/L"memcards";
        const auto path=root/std::filesystem::path(std::u8string(name.begin(),name.end()));
        if(Ps2FolderCard(path)){
            std::string zip;
            out.error=ExportPs2FolderBackup(path,zip);
            if(!out.error.empty())return out;
            const auto snapshot=Ps2FolderSnapshot::Parse(zip);
            if(!snapshot){out.error="ps2_card_format";return out;}
            out.revision=Ps2FolderRevision(zip);
            std::size_t icon_budget=128,model_budget=24*1024*1024;
            for(const auto& id:snapshot->Saves()){
                const auto prefix=id+"/";
                Ps2ManagedSave save{id,Ps2SaveDisplayName(id),0,{}};
                for(const auto& e:snapshot->entries)if(e.path.starts_with(prefix))save.bytes+=e.data.size();
                const auto* sys=snapshot->Find(prefix+"icon.sys");
                if(sys&&sys->data.size()>=324&&std::memcmp(sys->data.data(),"PS2D",4)==0){
                    const auto* first=sys->data.data()+192;const auto* last=std::find(first,first+68,std::uint8_t(0));
                    save.title=Ps2SaveDisplayName(id,{reinterpret_cast<const char*>(first),std::size_t(last-first)});
                    const auto* model=sys->data.data()+260;const auto* end=std::find(model,model+64,std::uint8_t(0));
                    const std::string filename(reinterpret_cast<const char*>(model),end-model);
                    if(!filename.empty()&&filename.find('/')==std::string::npos&&icon_budget){
                        if(const auto* icon=snapshot->Find(prefix+filename);icon&&!icon->directory){
                            --icon_budget;save.icon=RenderPs2SaveIcon(icon->data);
                            if(!save.icon.empty()&&icon->data.size()<=model_budget&&Ps2IconLoopSeconds(icon->data)>0){model_budget-=icon->data.size();save.icon_model.assign(icon->data.begin(),icon->data.end());}
                        }
                    }
                }
                if(sys&&sys->data.size()>=324&&std::memcmp(sys->data.data(),"PS2D",4)==0){
                    auto operation_model=[&](unsigned field){
                        if(sys->data.size()<field+64||!model_budget)return std::vector<std::uint8_t>{};
                        const auto* first=sys->data.data()+field;const auto* last=std::find(first,first+64,std::uint8_t(0));
                        const std::string filename(reinterpret_cast<const char*>(first),last-first);
                        if(filename.empty()||filename.find('/')!=std::string::npos)return std::vector<std::uint8_t>{};
                        const auto* icon=snapshot->Find(prefix+filename);
                        if(!icon||icon->directory||icon->data.size()>model_budget||RenderPs2SaveIcon(icon->data).empty())return std::vector<std::uint8_t>{};
                        model_budget-=icon->data.size();return std::vector<std::uint8_t>(icon->data.begin(),icon->data.end());
                    };
                    save.delete_model=operation_model(388);save.copy_model=operation_model(324);
                }
                out.saves.push_back(std::move(save));
            }
            std::sort(out.saves.begin(),out.saves.end(),[](const auto& a,const auto& b){return a.title==b.title?a.id<b.id:a.title<b.title;});
            return out;
        }
        auto source=OpenPs2ExportCard(root,name);
        std::vector<std::uint8_t> bytes;
        if(!ReadPs2CardImage(source,bytes)){out.error="busy";return out;}
        out.revision=Ps2CardRevision(bytes);
        if(out.revision.empty()){out.error="disk";return out;}
        // An erased card has no saves yet, not a corrupt directory.
        if(std::all_of(bytes.begin(),bytes.end(),[](auto n){return n==255;}))return out;
        auto result=Ps2SaveDelete::Inspect(bytes,true);
        out.error=std::move(result.error);
        for(auto& rec:result.records)out.saves.push_back({rec.id,Ps2SaveDisplayName(rec.id,rec.title_sjis),rec.bytes,std::move(rec.icon),std::move(rec.icon_model),std::move(rec.delete_model),std::move(rec.copy_model)});
        std::sort(out.saves.begin(),out.saves.end(),[](const auto& a,const auto& b){return a.title==b.title?a.id<b.id:a.title<b.title;});
        return out;
    }catch(...){out.error="disk";return out;}
}
inline Ps2SaveManagerResult DeleteNativePs2Save(const std::string& card,const std::string& save,const std::string& revision){
    Ps2SaveManagerResult out;
    try{
        const auto edit=DeletePs2ManagedSave(Ps2LocalRoot()/L"memcards",card,save,revision);
        if(!edit.error.empty()){out.error=edit.error;out.backup=edit.backup;return out;}
        out=InspectNativePs2Card(card);
        out.deleted=true;out.backup=edit.backup;
        return out;
    }catch(...){out.error="disk";return out;}
}
inline std::vector<std::string> Ps2CopyDestinations(const std::string& source){
    std::vector<std::string> out;
    const auto root=Ps2LocalRoot()/L"memcards";
    if(!SafePs2CardName(source)||Ps2FolderCard(root/std::filesystem::path(std::u8string(source.begin(),source.end()))))return out;
    for(const auto& card:ListPs2ExportCards(root))
        if(card.name!=source&&card.size>=8388608&&Ps2CardSize(card.size)&&SafePs2CardName(card.name))out.push_back(card.name);
    return out;
}
inline Ps2SaveManagerResult CopyNativePs2Save(const std::string& card,const std::string& destination,const std::string& save,const std::string& revision){
    Ps2SaveManagerResult out;out.copy_attempt=true;
    try{
        const auto result=CopyPs2SaveBetweenFiles(Ps2LocalRoot()/L"memcards",card,destination,save,revision);
        out.error=result.error;out.backup=result.backup;out.copied=out.error.empty();return out;
    }catch(...){out.error="disk";return out;}
}
} // namespace Jadyx
