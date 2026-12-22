// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/library/gow3_preparation.h"
#include "jadyx/library/engine_settings_storage.h"
#include "jadyx/library/xenia_game_settings.h"
#include "jadyx/library/library_session.h"
#include "jadyx/storage/atomic_file.h"
#include "jadyx/library/library_overrides.h"
#include "common/fs/path_util.h"
#include <winrt/Windows.Storage.Pickers.h>
#include <winrt/Windows.Storage.Streams.h>
#include "jadyx/library/ps2_profile_storage.h"
#include <windows.h>
#include <winrt/Windows.ApplicationModel.h>

namespace Jadyx {
using I18n::Tr;

namespace {
std::filesystem::path Gow3GraphicsPath() {
    const auto folder = winrt::Windows::Storage::ApplicationData::Current().LocalFolder();
    // Isolated engine user directory; the embedded launch adapter must use this
    // same directory for --user, as the original loader uses user/graphics.cfg.
    return std::filesystem::path{folder.Path().c_str()} / L"gow3" / L"user" / L"graphics.cfg";
}
Ps2UsbCatalogue ReadNativePs2UsbCatalogue() {
    Ps2UsbCatalogue result;
    try {
        const std::filesystem::path root{
            winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path().c_str()};
        if (!std::filesystem::is_regular_file(root / L"PS2-Native-Dependencies.json") ||
            !std::filesystem::is_regular_file(root / L"uaibrain_ps2_embedded.dll")) return result;
        static HMODULE module=LoadPackagedLibrary(L"uaibrain_ps2_embedded.dll",0);
        if(!module) return result;
        using Query=int (*)(int,int,wchar_t*,uint32_t);
        const auto query=reinterpret_cast<Query>(GetProcAddress(module,"uaibrain_ps2_core_usb_subtypes_v2"));
        if(!query) return result;
        for(int type=0;type<static_cast<int>(result.subtypes.size());++type) {
            const int count=query(type,-1,nullptr,0);
            if(count<0 || count>16) continue;
            auto& labels=result.subtypes[type];
            for(int index=0;index<count;++index) {
                wchar_t label[256]{};
                if(query(type,index,label,256)!=1) {labels.clear();break;}
                labels.emplace_back(label);
            }
            result.available[type]=static_cast<int>(labels.size())==count;
        }
    } catch (...) {}
    return result;
}
Ps2AudioCatalogue ReadNativePs2AudioCatalogue(const Ps2GraphicsSettings& current,const Ps2GraphicsSettings& global,bool per_game) {
    Ps2AudioCatalogue result;
    const int backend=Ps2EffectiveAudioBackend(current,global,per_game);
    if(backend<0 || backend>2) return result;
    try {
        const std::filesystem::path root{winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path().c_str()};
        if(!std::filesystem::is_regular_file(root/L"PS2-Native-Dependencies.json") ||
           !std::filesystem::is_regular_file(root/L"uaibrain_ps2_embedded.dll")) return result;
        static HMODULE module=LoadPackagedLibrary(L"uaibrain_ps2_embedded.dll",0);
        if(!module) return result;
        using Query=int (*)(int,int,const char*,int,char*,uint32_t,wchar_t*,uint32_t);
        const auto query=reinterpret_cast<Query>(GetProcAddress(module,"uaibrain_ps2_core_audio_options_v2"));
        if(!query) return result;
        const auto driver=Ps2EffectiveAudioToken(current,global,per_game,Ps2AudioRow("Driver"));
        for(int kind=0;kind<2;++kind) {
            const int count=query(backend,kind,driver.c_str(),-1,nullptr,0,nullptr,0);
            if(count<0||count>256) continue;
            auto& entries=kind?result.devices:result.drivers;
            for(int i=0;i<count;++i) {
                char token[4097]{}; wchar_t label[1024]{};
                if(query(backend,kind,driver.c_str(),i,token,4097,label,1024)!=1 || !SafePs2AudioToken(token)) {entries.clear();break;}
                entries.emplace_back(token,label);
            }
            (kind?result.devices_available:result.drivers_available)=static_cast<int>(entries.size())==count;
        }
    } catch(...) {}
    return result;
}
Ps2UsbEndpoints ReadNativePs2UsbEndpoints(const Ps2GraphicsSettings& current,const Ps2GraphicsSettings& global,bool per_game) {
    Ps2UsbEndpoints result;
    try {
        const std::filesystem::path root{winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path().c_str()};
        if(!std::filesystem::is_regular_file(root/L"PS2-Native-Dependencies.json") ||
           !std::filesystem::is_regular_file(root/L"uaibrain_ps2_embedded.dll")) return result;
        static HMODULE module=LoadPackagedLibrary(L"uaibrain_ps2_embedded.dll",0);
        if(!module) return result;
        using Query=int (*)(int,int,const char*,int,char*,uint32_t,wchar_t*,uint32_t);
        const auto query=reinterpret_cast<Query>(GetProcAddress(module,"uaibrain_ps2_core_usb_options_v2"));
        if(!query) return result;
        for(std::size_t k=0;k<Ps2Rows.size();++k) {
            if(Ps2Rows[k].type!=Ps2Value::UsbEndpoint) continue;
            auto& list=result[k];
            const int type=Ps2EffectiveUsbType(current,global,per_game,k);
            if(type<=0) {list.status=-2;continue;}
            const int sub=Ps2EffectiveUsbSubtype(current,global,per_game,k);
            const char* name=Ps2Rows[k].key+8;
            const int count=query(type,sub,name,-1,nullptr,0,nullptr,0);
            list.status=count;
            if(count<0 || count>256) {if(count>256) list.status=-1;continue;}
            for(int i=0;i<count;++i) {
                char token[4097]{};wchar_t label[1024]{};
                if(query(type,sub,name,i,token,4097,label,1024)!=1 || !SafePs2AudioToken(token)) {
                    list.entries.clear();list.status=-1;break;
                }
                list.entries.emplace_back(token,label);
            }
        }
    } catch(...) {}
    return result;
}
Ps2UsbBindings ReadNativePs2UsbBindings(const Ps2GraphicsSettings& current,const Ps2GraphicsSettings& global,bool per_game) {
    Ps2UsbBindings result;
    try {
        const std::filesystem::path root{winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path().c_str()};
        if(!std::filesystem::is_regular_file(root/L"PS2-Native-Dependencies.json") ||
           !std::filesystem::is_regular_file(root/L"uaibrain_ps2_embedded.dll")) return result;
        static HMODULE module=LoadPackagedLibrary(L"uaibrain_ps2_embedded.dll",0);
        if(!module) return result;
        using Query=int (*)(int,int,int,char*,uint32_t,wchar_t*,uint32_t);
        const auto query=reinterpret_cast<Query>(GetProcAddress(module,"uaibrain_ps2_core_usb_binding_v2"));
        if(!query) return result;
        for(int port=1;port<=2;++port) {
            const auto prefix=std::string("USBPort")+std::to_string(port)+"Binding";
            const auto first=std::find_if(Ps2Rows.begin(),Ps2Rows.end(),[&](const auto& row){return row.key==prefix+"0";});
            if(first==Ps2Rows.end()) continue;
            const auto base=static_cast<std::size_t>(first-Ps2Rows.begin());
            const int type=Ps2EffectiveUsbType(current,global,per_game,base);
            if(type<=0) continue;
            const int sub=Ps2EffectiveUsbSubtype(current,global,per_game,base);
            const int count=query(type,sub,-1,nullptr,0,nullptr,0);
            for(int i=0;i<count && i<64;++i) {
                char identity[256]{};wchar_t label[512]{};
                const int kind=query(type,sub,i,identity,256,label,512);
                if(kind<1||kind>6||!SafePs2UsbBinding(identity)) continue;
                result.emplace(base+i,Ps2UsbBindingInfo{identity,std::wstring(L"USB ")+std::to_wstring(port)+L" · "+label,kind});
            }
        }
    } catch(...) {}
    return result;
}
bool CreateNativePs2Card(unsigned kind) {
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
        return create(name.c_str(), static_cast<int>(kind)) != 0;
    } catch (...) { return false; }
}
bool CreateNativePs2Hdd(unsigned kind) {
    constexpr std::array sizes{40u,80u,120u,250u,500u,1000u};
    if (kind >= sizes.size()) return false;
    try {
        const std::filesystem::path root{
            winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path().c_str()};
        if (!std::filesystem::is_regular_file(root / L"PS2-Native-Dependencies.json") ||
            !std::filesystem::is_regular_file(root / L"uaibrain_ps2_embedded.dll")) return false;
        static HMODULE module = LoadPackagedLibrary(L"uaibrain_ps2_embedded.dll", 0);
        if (!module) return false;
        using CreateHdd = int (*)(const wchar_t*, unsigned);
        const auto create = reinterpret_cast<CreateHdd>(GetProcAddress(module, "uaibrain_ps2_core_create_hdd_v2"));
        if (!create) return false;
        const auto stamp = std::chrono::system_clock::now().time_since_epoch().count();
        const std::wstring name = L"Arara-HDD-" + std::to_wstring(stamp) + L".raw";
        return create(name.c_str(), sizes[kind]) != 0;
    } catch (...) { return false; }
}
bool BackupNativePs2Card(const std::string& source) {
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
        return backup(winrt::to_hstring(source).c_str(),name.c_str()) != 0;
    } catch (...) { return false; }
}
std::vector<std::string> Ps2ImageFiles(bool usb) {
    const auto dir = usb ? Ps2LocalRoot() / L"usb-images" : Ps2LocalRoot();
    std::vector<std::string> result;
    std::error_code ec;
    for (std::filesystem::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code entry_ec;
        if (!it->is_regular_file(entry_ec) || entry_ec) continue;
        auto ext = it->path().extension().wstring();
        std::transform(ext.begin(),ext.end(),ext.begin(),[](wchar_t ch){return ch>=L'A'&&ch<=L'Z'?ch+32:ch;});
        if (ext != L".raw" && (!usb || (ext != L".img" && ext != L".bin"))) continue;
        auto size = it->file_size(entry_ec);
        if (entry_ec || size == 0 || (!usb && size % 512 != 0)) continue;
        const auto encoded = it->path().filename().u8string();
        const std::string filename(encoded.begin(),encoded.end());
        if (SafePs2Filename(filename)) result.push_back(filename);
    }
    std::sort(result.begin(),result.end());
    return result;
}
}

static std::filesystem::path OverridesFolder() {
    return Overrides::Folder(Common::FS::GetEdenPath(Common::FS::EdenPath::EdenDir));
}

void LibrarySession::HandleGameEdit(TimePoint now) {
    if (game_options.game >= scan.entries.size()) { actions = 0; return; }
    const auto& entry = scan.entries[game_options.game];
    if (actions & Quit) game_options.open = false;
    else if (actions & Play) {
        // The shared keyboard, over the options; FinishGameName keeps what it ends with.
        edit_game = entry.launch_path;
        system_page.name_editor.emplace(LibraryDisplayTitle(entry), 60, false);
        system_page.editor_purpose = EditorPurpose::GameName;
        system_page.editor_notice.clear();
    } else if (actions & AddFolder) {
        if (cover_picker || cover_job.valid() || picker) { actions = 0; return; }
        try {
            winrt::Windows::Storage::Pickers::FileOpenPicker file_picker;
            file_picker.SuggestedStartLocation(winrt::Windows::Storage::Pickers::PickerLocationId::ComputerFolder);
            for (const auto* type : {L".png", L".jpg", L".jpeg"}) file_picker.FileTypeFilter().Append(type);
            edit_game = entry.launch_path;
            cover_picker = file_picker.PickSingleFileAsync();
        } catch (...) { Notify(now, T::PickerOpenFailed); }
    } else if (actions & Refresh) {
        const auto folder = OverridesFolder();
        const bool done = Overrides::SetName(folder, entry.launch_path, "") && Overrides::SetCover(folder, entry.launch_path, "");
        if (done) ++Overrides::Changes;
        Notify(now, done ? T::SettingsSaved : T::SystemSaveFailed);
    }
    actions = 0;
    dirty = true;
}

void LibrarySession::FinishGameName(bool accept) {
    if (!system_page.name_editor) return;
    if (accept && !edit_game.empty()) {
        std::wstring value = system_page.name_editor->Value();
        while (!value.empty() && value.back() == L' ') value.pop_back();
        while (!value.empty() && value.front() == L' ') value.erase(value.begin());
        const bool saved = Overrides::SetName(OverridesFolder(), edit_game, I18n::ToUtf8(value));
        if (saved) ++Overrides::Changes;
        options_notice = Tr(saved ? T::SettingsSaved : T::SystemSaveFailed);
        options_notice_until = std::chrono::steady_clock::now() + std::chrono::seconds{4};
    }
    system_page.name_editor.reset();
}

void LibrarySession::PollCoverPicker(TimePoint now) {
    if (cover_picker && cover_picker.Status() != winrt::Windows::Foundation::AsyncStatus::Started) {
        winrt::Windows::Storage::StorageFile file{nullptr};
        try { file = cover_picker.GetResults(); } catch (...) {}
        cover_picker = nullptr;
        stick_navigation.Reset(); manager_dpad.Reset(); trigger_tabs.Reset();
        if (file) {
            // The picture is read on a worker: the UI thread never waits on the drive.
            std::packaged_task<bool()> task{[file, path = edit_game] {
                winrt::init_apartment(winrt::apartment_type::multi_threaded);
                struct Uninitialize { ~Uninitialize() { winrt::uninit_apartment(); } } guard;
                try {
                    const auto buffer = winrt::Windows::Storage::FileIO::ReadBufferAsync(file).get();
                    if (buffer.Length() > Overrides::CoverLimit) return false;
                    std::string bytes(buffer.Length(), '\0');
                    const auto reader = winrt::Windows::Storage::Streams::DataReader::FromBuffer(buffer);
                    reader.ReadBytes(winrt::array_view<std::uint8_t>(reinterpret_cast<std::uint8_t*>(bytes.data()),
                                                                     reinterpret_cast<std::uint8_t*>(bytes.data()) + bytes.size()));
                    return Overrides::SetCover(OverridesFolder(), path, bytes);
                } catch (...) { return false; }
            }};
            cover_job = task.get_future();
            cover_worker = std::jthread(std::move(task));
        }
        dirty = true;
    }
    if (cover_job.valid() && cover_job.wait_for(std::chrono::seconds{0}) == std::future_status::ready) {
        bool saved = false;
        try { saved = cover_job.get(); } catch (...) {}
        if (saved) ++Overrides::Changes;
        Notify(now, saved ? T::SettingsSaved : T::SystemSaveFailed);
        dirty = true;
    }
}

void LibrarySession::Notify(TimePoint now, T text) {
    options_notice = Tr(text);
    options_notice_until = now + std::chrono::seconds{4};
}

void LibrarySession::OpenGameOptions(bool on_game) {
    if (actions & Options && on_game && !game_options.open && !settings && !configuration.open &&
        !panel.BindingEditorOpen() && !loading && !picker && !validation.valid() && !scan.entries.empty()) {
        if (selected >= scan.entries.size()) { actions = 0; return; }
        const bool foreign = IsForeignMedia(ClassifyMediaPath(scan.entries[selected].launch_path));
        if (!network_portal.BlockForLocalOperation()) {
            notice=Tr(T::NetworkBusy); actions=0; dirty=true;
        } else {
        game_options = {true, selected};
        game_options.overview=true;game_options.activate=false;
        options_notice.clear();
        game_options.foreign = foreign;
        game_options.ps2 = ClassifyMediaPath(scan.entries[selected].launch_path) == MediaKind::PS2Disc;
        game_options.gow3 = scan.entries[selected].platform == GamePlatform::NativePort;
        game_options.classic = ClassifyMediaPath(scan.entries[selected].launch_path) == MediaKind::ClassicRom;
        if (foreign && !game_options.ps2 && !game_options.gow3 && !game_options.classic) {
            try {
                const auto own = ReadXeniaGameDisplay(scan.entries[selected].launch_path);
                game_options.xenia_own = own.has_value();
                game_options.xenia = own ? *own : ReadGlobalXeniaDisplay();
                game_options.xenia_loaded = true;
            } catch (...) { Notify(std::chrono::steady_clock::now(), T::SystemSaveFailed); }
        }
        if (game_options.gow3) {
            try {
                const auto path = Gow3GraphicsPath();
                if (const auto data = ReadWholeFile(path)) {
                    game_options.gow3_graphics = ParseGow3Graphics(*data);
                } else if (std::filesystem::exists(path)) {
                    Notify(std::chrono::steady_clock::now(), T::SystemSaveFailed);
                }
            } catch (...) { Notify(std::chrono::steady_clock::now(), T::SystemSaveFailed); }
        }
        if (game_options.ps2) {
            // These are options for the selected game, not the global console.
            // Keep the raw overrides (unset values inherit at boot).
            game_options.ps2_per_game = true;
            try {
                game_options.ps2_graphics = ReadPs2Settings(Ps2GameSettingsPath(scan.entries[selected].launch_path));
                game_options.ps2_global_graphics = ReadGlobalPs2EffectiveSettings();
                game_options.ps2_usb_catalogue = ReadNativePs2UsbCatalogue();
                game_options.ps2_audio_catalogue = ReadNativePs2AudioCatalogue(game_options.ps2_graphics,game_options.ps2_global_graphics,true);
                game_options.ps2_usb_endpoints = ReadNativePs2UsbEndpoints(game_options.ps2_graphics,game_options.ps2_global_graphics,true);
                game_options.ps2_usb_bindings = ReadNativePs2UsbBindings(game_options.ps2_graphics,game_options.ps2_global_graphics,true);
                game_options.ps2_bios_files = Ps2LocalFiles(true);
                game_options.ps2_card_files = Ps2LocalFiles(false);
                game_options.ps2_hdd_files = Ps2ImageFiles(false);
                game_options.ps2_usb_files = Ps2ImageFiles(true);
                game_options.ps2_settings_loaded = true;
            } catch (...) { Notify(std::chrono::steady_clock::now(), T::SystemSaveFailed); }
        }
        requested_game_option.reset();
        actions = 0;
        dirty = true;
        }
    }
}

void LibrarySession::ReturnToGameOptionsOverview(){
    if(configuration.open||game_options.game>=scan.entries.size()){game_options={};return;}
    game_options.overview=true;game_options.open=true;game_options.activate=false;
    game_options.page.reset();game_options.focus=GameOptionsFocus::Content;
    game_options.confirm_discard=game_options.discard=false;
    requested_game_option.reset();requested_manager_tab.reset();options_notice.clear();
    dirty=true;
}
void LibrarySession::HandleGameOptions(TimePoint now) {
    if(game_options.overview){
        const auto count=GameOptions(game_options.foreign,game_options.ps2,game_options.gow3,game_options.classic).size();
        if(actions&Quit){game_options={};dirty=true;}
        else if(count){
            auto& row=game_options.selected;
            row=std::min(row,count-1);
            if(actions&(Left|PreviousTab))row=(row+count-1)%count;
            else if(actions&(Right|NextTab))row=(row+1)%count;
            else if(actions&Up){if(row>=2)row-=2;}
            else if(actions&Down){if(row+2<count)row+=2;else if(row+1<count)++row;}
            if(requested_game_option&&*requested_game_option<count)SelectGameOption(game_options,*requested_game_option);
            else if(actions&Play)SelectGameOption(game_options,row);
            dirty|=actions!=0||requested_game_option.has_value();
        }
        actions=0;requested_game_option.reset();requested_manager_tab.reset();return;
    }
    auto& wizard=game_options.ps2_wizard;
    if(wizard.Active()){
        using Phase=Ps2BindingWizard::Phase;
        if(wizard.phase==Phase::Complete){
            bool saved=false;
            try{
                const auto path=game_options.ps2_per_game?Ps2GameSettingsPath(scan.entries[game_options.game].launch_path):Ps2GlobalSettingsPath();
                const auto original=ReadWholeFile(path);
                if(original||!std::filesystem::exists(path)){
                    const auto updated=UpdatePs2PadBindings(original.value_or(""),wizard.port,wizard.inputs);
                    saved=WriteFileAtomically(path,updated);
                    if(saved){
                        game_options.ps2_graphics=ReadPs2Settings(path);
                        if(!game_options.ps2_per_game)game_options.ps2_global_graphics=ReadGlobalPs2EffectiveSettings();
                    }
                }
            }catch(...){}
            wizard={};Notify(now,saved?T::SettingsSaved:T::SystemSaveFailed);dirty=true;
        }else if(wizard.phase==Phase::Cancelled){wizard={};dirty=true;}
        actions=0;requested_game_option.reset();requested_manager_tab.reset();return;
    }
    if(game_options.ps2_binding_picker) {
        const auto index=*game_options.ps2_binding_picker;
        if(index>=Ps2Rows.size() || Ps2Rows[index].type!=Ps2Value::Binding || !game_options.ps2_settings_loaded ||
           (actions & Quit)) {
            game_options.ps2_binding_picker.reset();game_options.ps2_binding_capture=0;actions=0;requested_game_option.reset();dirty=true;return;
        }
        if(game_options.ps2_binding_capture==5){
            game_options.ps2_binding_capture=0;actions=Play;
        }
        if(game_options.ps2_binding_capture) {
            // ReadPad owns release gating while the controller is present.
            // If it disconnects, allow the picker to recover without getting stuck.
            if(!pad && now>=game_options.ps2_capture_deadline) {game_options.ps2_binding_capture=0;dirty=true;}
            actions=0;requested_game_option.reset();return;
        }
        if(actions & AddFolder) {
            game_options.ps2_binding_capture=1;
            game_options.ps2_capture_deadline=now+std::chrono::seconds(10);
            actions=0;requested_game_option.reset();dirty=true;return;
        }
        // 26 entries: inherited, the 24 inputs, and explicitly disabled.
        auto& choice=game_options.ps2_binding_choice;
        const int prior_choice=choice;
        const int cell=choice+1;
        const bool committing=(actions & Play)!=0 && !(actions & (Left | Right | Up | Down));
        if(actions & Left) {if(cell%4!=0) choice=cell-2;}
        else if(actions & Right) {if(cell%4!=3 && cell<25) choice=cell;}
        else if(actions & Up) {if(cell>=4) choice=cell-5;}
        else if(actions & Down) {if(cell<24) choice=std::min(25,cell+4)-1;}
        else if(actions & Play) {
            auto next=game_options.ps2_graphics;
            next.values[index]=choice;
            bool saved=false;
            try {
                const auto path=game_options.ps2_per_game?
                    Ps2GameSettingsPath(scan.entries[game_options.game].launch_path):Ps2GlobalSettingsPath();
                saved=WriteFileAtomically(path,SerializePs2Graphics(next));
            } catch (...) {}
            if(saved) {
                game_options.ps2_graphics=next;
                if(!game_options.ps2_per_game) game_options.ps2_global_graphics=ApplyPs2InitialChoices(next);
                game_options.ps2_binding_picker.reset();
            }
            Notify(now,saved?T::SettingsSaved:T::SystemSaveFailed);
        }
        // Do not wake the renderer while this modal is idle.
        dirty |= choice!=prior_choice || committing;
        actions=0;requested_game_option.reset();requested_manager_tab.reset();return;
    }
    if (ps2_storage_task.valid()) {
        actions = 0;
        requested_game_option.reset();
        if (ps2_storage_task.wait_for(std::chrono::milliseconds{0}) != std::future_status::ready)
            return;
        bool ok = false;
        try { ok = ps2_storage_task.get(); } catch (...) {}
        game_options.ps2_storage_busy = false;
        if (ok) {
            game_options.ps2_card_files = Ps2LocalFiles(false);
            game_options.ps2_hdd_files = Ps2ImageFiles(false);
        }
        Notify(now, ok ? T::SettingsSaved : T::SystemSaveFailed);
        dirty = true;
        return;
    }
    const bool mods_active = game_options.page == GameOption::Mods && mod_session;
    const bool cheats_active = game_options.page == GameOption::Cheats && cheat_session;
    const bool graphics_nested=GameOptions(game_options.foreign,game_options.ps2,game_options.gow3,game_options.classic)[game_options.selected]==GameOption::Graphics&&game_graphics_cursor.section.has_value();
    if((actions&Quit)&&!configuration.open&&!content_session&&!x360_content&&!mods_active&&!cheats_active&&!graphics_nested){
        if(game_options.confirm_discard){game_options.confirm_discard=false;dirty=true;}
        else ReturnToGameOptionsOverview();
        actions=0;return;
    }
    const bool can_switch = !configuration.open && !picker && (!content_session || !content_session->Busy()) &&
        (!x360_content || !x360_content->Busy()) &&
        (!mods_active || (!mod_session->Busy() && mod_session->Downloads().empty()));
    const bool has_manager_tabs = mods_active ||
        (cheats_active && Cheats::CheatTabCount(cheat_session->Catalog()) > 0);
    const bool manager_busy = (mods_active && mod_session->Busy()) ||
        (content_session && content_session->Busy()) || (x360_content && x360_content->Busy());
    const bool manager_modal = mods_active && mods_page.screen != Mods::ModsScreen::List;
    if (actions & (PreviousTab | NextTab)) {
        if (can_switch && !manager_modal) {
            requested_game_option = actions & PreviousTab ?
                (game_options.selected + GameOptions(game_options.foreign, game_options.ps2, game_options.gow3, game_options.classic).size() - 1) % GameOptions(game_options.foreign, game_options.ps2, game_options.gow3, game_options.classic).size() :
                (game_options.selected + 1) % GameOptions(game_options.foreign, game_options.ps2, game_options.gow3, game_options.classic).size();
            dirty = true;
        }
        actions &= ~(PreviousTab | NextTab);
    }
    if ((actions & (PreviousManagerTab | NextManagerTab)) && !manager_busy && !manager_modal && has_manager_tabs) {
        if (game_options.focus == GameOptionsFocus::Sections)
            game_options.focus = GameOptionsFocus::ManagerTabs;
        dirty = true;
    }
    if (game_options.focus == GameOptionsFocus::Sections) {
        if (!can_switch) actions &= Quit;
        else {
            if (actions) dirty = true;
            if (actions & (Left | PreviousTab)) requested_game_option =
                (game_options.selected + GameOptions(game_options.foreign, game_options.ps2, game_options.gow3, game_options.classic).size() - 1) % GameOptions(game_options.foreign, game_options.ps2, game_options.gow3, game_options.classic).size();
            if (actions & (Right | NextTab)) requested_game_option =
                (game_options.selected + 1) % GameOptions(game_options.foreign, game_options.ps2, game_options.gow3, game_options.classic).size();
            if (actions & (Down | Play)) EnterGameOptionsPane(game_options, has_manager_tabs);
            actions &= ~(Left | Right | PreviousTab | NextTab | Up | Down | Play);
        }
    } else if (!configuration.open && !manager_busy) {
        // Only a pointer focuses the manager's tabs: any way down or out goes back to the
        // pane. In the pane, B at the manager's root closes the options.
        if (game_options.focus == GameOptionsFocus::ManagerTabs) {
            if (actions & (Up | Down | Play | Quit)) {
                game_options.focus = GameOptionsFocus::Content;
                actions &= ~(Up | Down | Play | Quit); dirty = true;
            }
            actions &= Left | Right | PreviousManagerTab | NextManagerTab;
        }
    }
    if (requested_game_option == game_options.selected && !game_options.activate && can_switch) {
        game_options.focus = GameOptionsFocus::Content;
        game_options.confirm_discard = false;
        requested_game_option.reset();
        if (!game_options.ps2 || game_options.ps2_settings_loaded) options_notice.clear();
        dirty = true;
    }
    if (requested_game_option && can_switch) {
        const auto changed = content_session && content_session->Changed() ?
            std::optional{content_session->Application()} : std::nullopt;
        content_session.reset(); x360_content.reset(); requested_manager_tab.reset();
        SelectGameOption(game_options, *requested_game_option);
        requested_game_option.reset();
        if (!game_options.ps2 || game_options.ps2_settings_loaded) options_notice.clear();
        if (changed) {
            mod_session.reset(); cheat_session.reset();
            ForgetContent(*changed);
        }
        dirty = true;
    } else if (requested_game_option) {
        requested_game_option.reset(); // Busy jobs retain their page and selection.
    }
    if (cheat_session && cheat_session->Poll()) {
        std::size_t entries = 0;
        for (const auto category : {Cheats::CheatCategory::Gameplay, Cheats::CheatCategory::Graphics, Cheats::CheatCategory::Mine})
            entries += cheat_session->Catalog().Cheats(category).size();
        LOG_INFO(Frontend, "Cheats manager: title={:016X} build={} entries={} source={}",
                 cheat_session->Game().title_id, Cheats::HexId(cheat_session->Game().build_id),
                 entries, static_cast<unsigned>(cheat_session->Source()));
        Common::Log::Stop();
        Cheats::ClampCheatsPage(cheats_page, cheat_session->Catalog(), Cheats::CheatsLayout::VisibleRows);
        dirty = true;
    }
    if (game_options.activate && !configuration.open && scan.entries[game_options.game].title_loaded)
        ActivateGameOption(now);
    if (x360_content) HandleX360ContentPane();
    else if (content_session) HandleContentPane();
    else if (game_options.page == GameOption::Mods && mod_session) HandleModsPane(now);
    else if (game_options.page == GameOption::Cheats && cheat_session && (actions || requested_manager_tab))
        HandleCheatsPane(now);
    else if (actions && GameOptions(game_options.foreign, game_options.ps2, game_options.gow3, game_options.classic)[game_options.selected] == GameOption::Graphics) HandleGameGraphicsPane(now);
    else if (actions) HandlePlainOption(now);
    actions = 0;
}

void LibrarySession::ActivateGameOption(TimePoint now) {
    game_options.activate = false;
    dirty = true; // The title may arrive with no input: nothing else redraws the pane.
    game_options.page = GameOptionHasManager(GameOptions(game_options.foreign, game_options.ps2, game_options.gow3, game_options.classic)[game_options.selected]) ?
        std::optional{GameOptions(game_options.foreign, game_options.ps2, game_options.gow3, game_options.classic)[game_options.selected]} : std::nullopt;
    if (GameOptions(game_options.foreign, game_options.ps2, game_options.gow3, game_options.classic)[game_options.selected] == GameOption::Graphics) {
        const auto& game = scan.entries[game_options.game];
        game_graphics_id = game.program_id;
        game_graphics = game.program_id ? LoadGameGraphics(game.program_id) : GameGraphics{};
        game_graphics_cursor = {};
        if (!game.program_id) Notify(now, T::CheatsUnavailable);
    }
    if (game_options.page == GameOption::X360Content)
        x360_content = std::make_unique<X360::ContentPage>(scan.entries[game_options.game].launch_path);
    if (game_options.page == GameOption::Updates || game_options.page == GameOption::Dlc) {
        const auto& game = scan.entries[game_options.game];
        if (!game.title_loaded || !game.program_id) {
            Notify(now, T::CheatsUnavailable); game_options.page.reset();
        } else {
            std::vector<std::uint64_t> bases;
            for (const auto& e : scan.entries) if (e.program_id) bases.push_back(FileSys::GetBaseTitleID(e.program_id));
            metadata_worker.request_stop();
            content_session = std::make_unique<Content::ContentSession>(game.program_id, game.launch_path,
                *game_options.page == GameOption::Updates ? Content::Kind::Update : Content::Kind::Dlc,
                std::move(bases), std::move(metadata_worker));
            metadata = {};
        }
    }
    if (game_options.page == GameOption::Mods && !mod_session) {
        // Mods are kept per title id; the build id (of the version that boots, update
        // included) tells which mods' patches fit it.
        const auto& game = scan.entries[game_options.game];
        if (game.title_loaded && game.program_id == 0) {
            Notify(now, T::ModsHomebrew);
            game_options.page.reset();
        } else if (!game.title_loaded) {
            Notify(now, T::CheatsUnavailable);
            game_options.page.reset();
        } else {
            std::string build_id;
            if (std::any_of(game.build_id.begin(), game.build_id.end(), [](std::uint8_t b) { return b != 0; }))
                for (const auto b : game.build_id) build_id += fmt::format("{:02X}", b);
            // The store and the installs log what went wrong; the log opens with the page.
            if (!logging_ready) { Common::Log::Initialize(); logging_ready = true; }
            mod_session = std::make_unique<Mods::ModSession>(game.program_id, std::move(build_id),
                                                             game.launch_path, I18n::ToUtf8(game.name),
                                                             system_page.settings.show_adult_mods);
            mods_page = {};
            options_notice.clear();
        }
    }
    if (game_options.page == GameOption::Cheats && !cheat_session) {
        // Cheat files are named after the game's title and main build ids, which the
        // library reads with the title (uwp_library_metadata.cpp).
        const auto& game = scan.entries[game_options.game];
        const bool known = std::any_of(game.build_id.begin(), game.build_id.end(),
                                       [](std::uint8_t b) { return b != 0; });
        if (game.title_loaded && game.program_id == 0) {
            Notify(now, T::CheatsHomebrew);
            game_options.page.reset();
        } else if (!game.title_loaded || !known) {
            Notify(now, T::CheatsUnavailable);
            game_options.page.reset();
        } else {
            Cheats::CheatGame cheat_game{game.program_id};
            std::copy(game.build_id.begin(), game.build_id.end(), cheat_game.build_id.begin());
            cheat_session.emplace(cheat_game);
            cheats_page = {};
            options_notice.clear();
        }
    }
}

void LibrarySession::HandleContentPane() {
    dirty |= content_session->Poll();
    if (content_session->Busy()) dirty = true;
    const auto send = [&](unsigned bits, Content::Input input) {
        if ((actions & bits) && content_session && content_session->Handle(input)) {
            const bool changed = content_session->Changed();
            const auto application = content_session->Application();
            content_session.reset(); ReturnToGameOptionsOverview();
            if (changed) ForgetContent(application);
        }
    };
    send(Up, Content::Input::Up); send(Down, Content::Input::Down);
    send(Play, Content::Input::Confirm); send(Swap | AddFolder, Content::Input::Import);
    send(PreviousManagerTab | NextManagerTab, Content::Input::Storage); send(Refresh, Content::Input::Refresh);
    send(Quit, Content::Input::Back);
    if (content_session && content_session->TakeAuthorizeRequest() && !picker) {
        try {
            winrt::Windows::Storage::Pickers::FolderPicker folder_picker;
            folder_picker.SuggestedStartLocation(winrt::Windows::Storage::Pickers::PickerLocationId::ComputerFolder);
            folder_picker.FileTypeFilter().Append(L"*"); picker_kind = 3;
            picker = folder_picker.PickSingleFolderAsync();
        } catch (...) { options_notice = Tr(T::PickerOpenFailed); }
    }
    dirty |= actions != 0;
}

void LibrarySession::HandleX360ContentPane() {
    dirty |= x360_content->Poll();
    if (x360_content->Busy()) dirty = true;
    const auto send = [&](unsigned bits, Content::Input input) {
        if ((actions & bits) && x360_content && x360_content->Handle(input)) {
            x360_content.reset();
            ReturnToGameOptionsOverview();
        }
    };
    send(Up, Content::Input::Up);
    send(Down, Content::Input::Down);
    send(Play, Content::Input::Confirm);
    send(Quit, Content::Input::Back);
    if (x360_content && x360_content->TakeAuthorizeRequest() && !picker) {
        try {
            winrt::Windows::Storage::Pickers::FolderPicker folder_picker;
            folder_picker.SuggestedStartLocation(winrt::Windows::Storage::Pickers::PickerLocationId::ComputerFolder);
            folder_picker.FileTypeFilter().Append(L"*");
            picker_kind = PickContent;
            picker = folder_picker.PickSingleFolderAsync();
        } catch (...) { options_notice = Tr(T::PickerOpenFailed); }
    }
    dirty |= actions != 0;
}

void LibrarySession::HandleModsPane(TimePoint now) {
    using Kind = Mods::ModsCommand::Kind;
    using Mods::ModJob;
    const ModJob finished = mod_session->Poll();
    if (finished != ModJob::None) {
        const auto& result = mod_session->View();
        const bool online = result.origin.kind == Mods::SourceKind::GameBanana ||
                            result.origin.kind == Mods::SourceKind::Cnx;
        if (result.error != Mods::ModError::None) Notify(now, Mods::ErrorText(result.error));
        if (finished == ModJob::Reading && result.error == Mods::ModError::None)
            Mods::ShowVariants(mods_page, result.candidates.size());
        // A download with several mods in it: the player picks, wherever they are.
        if (finished == ModJob::Installing && result.error == Mods::ModError::None &&
            result.installed == 0 && !result.candidates.empty())
            Mods::ShowVariants(mods_page, result.candidates.size());
        if (finished == ModJob::Installing && result.installed > 0) {
            // From a folder, back to the list where the new mods sit on top; from the
            // store, the player stays where they browse.
            if (!online) Mods::ShowInstalled(mods_page);
            if (result.error == Mods::ModError::None) {
                options_notice = result.save      ? std::wstring{Tr(T::ModsSaveInstalled)}
                                 : result.updated ? std::wstring{Tr(T::ModsUpdated)}
                                                  : I18n::Plural(T::ModsInstalledOne, T::ModsInstalledOther,
                                                               result.installed);
                options_notice_until = now + std::chrono::seconds{4};
            }
        }
        if (finished == ModJob::Browsing) mods_page.selected = mods_page.first = 0;
        if (mods_page.tab != Mods::ModsTab::Explore)
            Mods::ClampModsList(mods_page, mods_page.tab == Mods::ModsTab::Installed ? result.mods.size()
                                                                                    : result.files.size());
        dirty = true;
    }
    if (mod_session->Tick()) dirty = true;
    const auto failed = mod_session->TakeNotice();
    if (failed) Notify(now, Mods::ErrorText(*failed));
    // The log keeps lines in memory until an error: a job's end or a failure writes
    // them out, so the file pulled from the console tells what happened.
    if (finished != ModJob::None || failed) Common::Log::Stop();
    if (mod_session->Busy()) dirty = true; // The progress moves.
    const std::wstring mods_game = scan.entries[game_options.game].name;
    const auto send = [&](unsigned bits, Mods::ModsInput input) {
        if ((bits && !(actions & bits)) || !mod_session) return;
        const auto counts = Mods::CountsFor(*mod_session, mods_page, mods_game);
        const auto command = Mods::HandleModsInput(mods_page, counts, input);
        switch (command.kind) {
        case Kind::Toggle:
            if (!mod_session->Toggle(command.index)) Notify(now, T::ModsSaveFailed);
            break;
        case Kind::Move:
            if (!mod_session->Move(command.index, command.to)) Notify(now, T::ModsSaveFailed);
            break;
        case Kind::Remove: mod_session->Remove(command.index); break;
        case Kind::Open: options_notice.clear(); mod_session->Open(command.index); break;
        case Kind::Up: mod_session->Up(); break;
        case Kind::Install:
            mod_session->Install(mods_page.chosen);
            mods_page.screen = Mods::ModsScreen::List;
            break;
        case Kind::Dismiss: mod_session->Dismiss(); break;
        case Kind::Cancel: mod_session->Cancel(); break;
        case Kind::Store: mod_session->OpenStore(); break;
        case Kind::Retry: mod_session->RetryStore(); break;
        case Kind::Want: mod_session->Want(command.index); break;
        case Kind::Detail: mod_session->OpenDetail(command.index); break;
        case Kind::Update: mod_session->OpenUpdate(command.index); break;
        case Kind::CloseDetail: mod_session->CloseDetail(); break;
        case Kind::Download:
            if (mod_session->Download(command.index)) {
                const auto& detail = mod_session->Store().detail;
                if (detail && command.index < detail->files.size()) {
                    options_notice = I18n::Format(T::ModsDownloadQueued,
                                                  {Wide(detail->files[command.index].name)});
                    options_notice_until = now + std::chrono::seconds{4};
                }
            } else {
                Notify(now, T::ModsDownloadRefused);
            }
            break;
        case Kind::Sort: mod_session->CycleSort(); break;
        case Kind::Search: mod_session->Search(I18n::ToUtf8(command.text)); break;
        case Kind::Source: mod_session->SwitchSource(); break;
        case Kind::FindGame: mod_session->FindGame(I18n::ToUtf8(command.text)); break;
        case Kind::PickGame: mod_session->PickGame(command.index); break;
        case Kind::CancelDownloads: mod_session->CancelDownloads(); break;
        case Kind::Categories: mod_session->OpenCategories(); break;
        case Kind::EnterCategory: mod_session->EnterCategory(command.index); break;
        case Kind::LeaveCategory: mod_session->LeaveCategory(); break;
        case Kind::PickCategory: mod_session->PickCategory(command.index); break;
        case Kind::Close:
            mod_session.reset();
            ReturnToGameOptionsOverview();
            break;
        case Kind::None:
        case Kind::Moved:
            break;
        }
    };
    if (requested_manager_tab) {
        if (*requested_manager_tab < Mods::ModsTabCount && mods_page.screen == Mods::ModsScreen::List) {
            const auto steps = (*requested_manager_tab + Mods::ModsTabCount -
                static_cast<std::size_t>(mods_page.tab)) % Mods::ModsTabCount;
            for (std::size_t i = 0; i < steps; ++i) send(0, Mods::ModsInput::NextTab);
        }
        requested_manager_tab.reset();
    }
    send(Up, Mods::ModsInput::Up);
    send(Down, Mods::ModsInput::Down);
    const bool sub_tabs = game_options.focus == GameOptionsFocus::ManagerTabs;
    send(Left, sub_tabs ? Mods::ModsInput::PreviousTab : Mods::ModsInput::Left);
    send(Right, sub_tabs ? Mods::ModsInput::NextTab : Mods::ModsInput::Right);
    send(PreviousManagerTab, Mods::ModsInput::PreviousTab);
    send(NextManagerTab, Mods::ModsInput::NextTab);
    send(Play, Mods::ModsInput::Confirm);
    send(Swap | AddFolder, Mods::ModsInput::Alternate);
    send(Refresh, Mods::ModsInput::Menu);
    send(Options, Mods::ModsInput::Start);
    send(Quit, Mods::ModsInput::Back);
    if (mod_session && mod_session->TakeFolderRequest() && !picker) {
        try {
            winrt::Windows::Storage::Pickers::FolderPicker folder_picker;
            folder_picker.SuggestedStartLocation(winrt::Windows::Storage::Pickers::PickerLocationId::ComputerFolder);
            folder_picker.FileTypeFilter().Append(L"*");
            picker_kind = 4;
            picker = folder_picker.PickSingleFolderAsync();
        } catch (...) { options_notice = Tr(T::PickerOpenFailed); }
    }
    dirty |= actions != 0;
}

void LibrarySession::HandleCheatsPane(TimePoint now) {
    using Cheats::CheatsEffect;
    const auto send = [&](unsigned bits, MenuAction action) {
        if (bits && !(actions & bits)) return;
        const auto input = Cheats::CheatsInputForAction(action);
        if (!input) return;
        switch (Cheats::HandleCheatsInput(cheats_page, *cheat_session, *input,
                                          Cheats::CheatsLayout::VisibleRows)) {
        case CheatsEffect::Changed:
            if (!cheat_session->Saved()) Notify(now, T::CheatsSaveFailed);
            else options_notice.clear();
            break;
        case CheatsEffect::OverBudget: Notify(now, T::CheatsOverBudget); break;
        case CheatsEffect::Refresh: cheat_session->Retry(); break;
        case CheatsEffect::Back:
            cheat_session.reset();
            ReturnToGameOptionsOverview();
            break;
        case CheatsEffect::None:
        case CheatsEffect::Moved:
            break;
        }
    };
    if (requested_manager_tab) {
        std::array<Cheats::CheatCategory, Cheats::CategoryCount> storage;
        const auto tabs = Cheats::CheatTabs(cheat_session->Catalog(), storage);
        if (*requested_manager_tab < tabs.size()) {
            for (std::size_t i = 0; i < tabs.size() && cheats_page.category != tabs[*requested_manager_tab]; ++i)
                send(0, MenuAction::NextTab);
        }
        requested_manager_tab.reset();
    }
    send(Up, MenuAction::Up);
    send(Down, MenuAction::Down);
    send(Left | PreviousManagerTab, MenuAction::PreviousTab);
    send(Right | NextManagerTab, MenuAction::NextTab);
    send(Play, MenuAction::Confirm);
    send(Swap | AddFolder, MenuAction::Alternate);
    send(Refresh, MenuAction::Refresh);
    if (cheat_session) send(Quit, MenuAction::Back);
    dirty = true;
}

void LibrarySession::HandleGameGraphicsPane(TimePoint now) {
    // The game's list of graphics sections: Up on the first goes back to the options' sections, B
    // closes the options. In a graphics section B goes back to its list.
    const auto& game = scan.entries[game_options.game];
    const bool loaded = game.program_id != 0 && game_graphics_id == game.program_id;
    if (actions & Up && !game_graphics_cursor.section && game_graphics_cursor.selected == 0) {
        game_options.focus = GameOptionsFocus::Sections;
        actions &= ~Up;
    }
    const auto send = [&](unsigned bit, GraphicsInput input) {
        if (!loaded || !(actions & bit) || !HandleGameGraphicsInput(game_graphics, game_graphics_cursor, input))
            return;
        Notify(now, SaveGameGraphics(game.program_id, game_graphics) ? T::SettingsSaved : T::SystemSaveFailed);
    };
    send(Up, GraphicsInput::Up);
    send(Down, GraphicsInput::Down);
    send(Left, GraphicsInput::Left);
    send(Right, GraphicsInput::Right);
    send(Play, GraphicsInput::Confirm);
    // Y: the game follows Settings > Graphics again, from any of its lists.
    if (loaded && actions & Refresh) {
        const bool saved = !SyncGameGraphics(game_graphics) || SaveGameGraphics(game.program_id, game_graphics);
        Notify(now, saved ? T::GameGraphicsSynced : T::SystemSaveFailed);
    }
    if (actions & Quit) {
        if (game_graphics_cursor.section) send(Quit, GraphicsInput::Back);
        else HandleGameOptionsInput(game_options, GameOptionsInput::Back);
    }
    dirty = true;
}

void LibrarySession::HandlePlainOption(TimePoint now) {
    const auto send = [&](unsigned bit, GameOptionsInput input) {
        if (actions & bit) HandleGameOptionsInput(game_options, input);
    };

    const auto option = GameOptions(game_options.foreign, game_options.ps2, game_options.gow3, game_options.classic)[game_options.selected];
    if (option == GameOption::Gow3Graphics) {
        if (actions & Quit) { game_options.open = false; dirty = true; return; }
        auto& row = game_options.gow3_graphics_row;
        if (actions & Up) row = (row + Gow3GraphicsKeys.size() - 1) % Gow3GraphicsKeys.size();
        if (actions & Down) row = (row + 1) % Gow3GraphicsKeys.size();
        if (actions & (Play | Left | Right)) {
            bool saved = false;
            try {
                const auto path = Gow3GraphicsPath();
                const auto original = ReadWholeFile(path);
                // Re-read the engine's current values rather than write a stale UI
                // snapshot. Never replace an existing unreadable configuration.
                if (original || !std::filesystem::exists(path)) {
                    const auto current = ParseGow3Graphics(original.value_or(""));
                    const std::size_t count = row == 0 ? Gow3Resolutions.size() : 2;
                    const auto choice = (current.choices[row] + (actions & Left ? count - 1 : 1)) % count;
                    const auto updated = UpdateGow3GraphicsChoice(original.value_or(""), row, choice);
                    saved = WriteFileAtomically(path, updated);
                    if (saved) game_options.gow3_graphics = ParseGow3Graphics(updated);
                    if (saved && row == Gow3PreloadRow && choice) OfferGow3Preparation(path);
                }
            } catch (...) {}
            Notify(now, saved ? T::SettingsSaved : T::SystemSaveFailed);
        }
        dirty = true;
        return;
    }
    if (option == GameOption::X360Graphics) {
        if (actions & Quit) { game_options.open = false; dirty = true; return; }
        auto& row = game_options.xenia_row;
        if (actions & Up) row = (row + XeniaDisplayRows) % (XeniaDisplayRows + 1);
        if (actions & Down) row = (row + 1) % (XeniaDisplayRows + 1);
        if (actions & (Play | Left | Right)) {
            bool saved = false;
            try {
                // Never from a screen that could not read them. Changing anything gives the game its own.
                const auto& path = scan.entries.at(game_options.game).launch_path;
                if (game_options.xenia_loaded) {
                    auto next = ReadXeniaGameDisplay(path).value_or(ReadGlobalXeniaDisplay());
                    const bool forget = row == 0 && game_options.xenia_own;
                    if (row) CycleXeniaDisplay(next, row - 1, (actions & Left) != 0);
                    next.has_launch_fields = true;
                    saved = forget ? ForgetXeniaGameDisplay(path) : WriteXeniaGameDisplay(path, next);
                    if (saved) {
                        game_options.xenia_own = !forget;
                        game_options.xenia = forget ? ReadGlobalXeniaDisplay() : next;
                    }
                }
            } catch (...) { saved = false; }
            Notify(now, saved ? T::SettingsSaved : T::SystemSaveFailed);
        }
        dirty = true;
        return;
    }
    if (const auto page = Ps2OptionPage(option)) {
        if (actions & Quit) { game_options.open = false; dirty = true; return; }
        if(*page==Ps2Page::Controls && game_options.ps2_macro_bank==0 && (actions&AddFolder)){
            if(game_options.ps2_settings_loaded&&pad&&game_options.ps2_pad_port>=1&&game_options.ps2_pad_port<=8)
                game_options.ps2_wizard.Start(game_options.ps2_pad_port,{},now);
            else Notify(now,T::SystemSaveFailed);
            dirty=true;return;
        }
        const auto settings_path = [&](bool per_game) { return per_game ?
            Ps2GameSettingsPath(scan.entries[game_options.game].launch_path) : Ps2GlobalSettingsPath(); };
        if (actions & (Refresh | Pin)) {
            try {
                // Retry the current profile after a failed initial read.
                // Otherwise switch scope, committing the new view only on success.
                const bool per_game = game_options.ps2_settings_loaded ?
                    !game_options.ps2_per_game : game_options.ps2_per_game;
                auto next = ReadPs2Settings(settings_path(per_game));
                auto global = ReadGlobalPs2EffectiveSettings();
                auto usb_catalogue = ReadNativePs2UsbCatalogue();
                auto audio_catalogue = ReadNativePs2AudioCatalogue(next,global,per_game);
                auto usb_endpoints = ReadNativePs2UsbEndpoints(next,global,per_game);
                auto usb_bindings = ReadNativePs2UsbBindings(next,global,per_game);
                auto bios = Ps2LocalFiles(true);
                auto cards = Ps2LocalFiles(false);
                auto hdd = Ps2ImageFiles(false);
                auto usb = Ps2ImageFiles(true);
                game_options.ps2_graphics = std::move(next);
                game_options.ps2_global_graphics = std::move(global);
                game_options.ps2_usb_catalogue = std::move(usb_catalogue);
                game_options.ps2_audio_catalogue = std::move(audio_catalogue);
                game_options.ps2_usb_endpoints = std::move(usb_endpoints);
                game_options.ps2_usb_bindings = std::move(usb_bindings);
                game_options.ps2_bios_files = std::move(bios);
                game_options.ps2_card_files = std::move(cards);
                game_options.ps2_hdd_files = std::move(hdd);
                game_options.ps2_usb_files = std::move(usb);
                game_options.ps2_per_game = per_game;
                game_options.ps2_settings_loaded = true;
                game_options.ps2_graphics_row = 0;
                options_notice.clear();
            } catch (...) { Notify(now, T::SystemSaveFailed); }
            dirty = true;
            return;
        }
        if (*page == Ps2Page::Graphics && (actions & (PreviousManagerTab | NextManagerTab))) {
            game_options.ps2_graphics_bank = (game_options.ps2_graphics_bank +
                ((actions & PreviousManagerTab) ? Ps2GraphicsBankCount-1 : 1)) % Ps2GraphicsBankCount;
            game_options.ps2_graphics_row=0;
            dirty=true;
            return;
        }
        if (*page == Ps2Page::System && (actions & (PreviousManagerTab | NextManagerTab))) {
            game_options.ps2_system_bank = (game_options.ps2_system_bank + ((actions & PreviousManagerTab) ? Ps2SystemBanks.size()-1 : 1)) % Ps2SystemBanks.size();
            game_options.ps2_graphics_row = 0;
            dirty = true;
            return;
        }
        if (*page == Ps2Page::Controls && (actions & (PreviousManagerTab | NextManagerTab))) {
            game_options.ps2_pad_port = 1 + (game_options.ps2_pad_port - 1 +
                ((actions & PreviousManagerTab) ? 7 : 1)) % 8;
            game_options.ps2_graphics_row = 0;
            dirty = true;
            return;
        }
        const auto count = Ps2RowCount(*page, game_options.ps2_pad_port, game_options.ps2_macro_bank, game_options.ps2_system_bank,&game_options.ps2_usb_bindings,game_options.ps2_graphics_bank);
        if (count == 0) return;
        auto& row = game_options.ps2_graphics_row;
        if (row >= count) row = 0;
        if (actions & Up) row = (row + count - 1) % count;
        else if (actions & Down) row = (row + 1) % count;
        if (actions & (Play | Left | Right)) {
            const auto index=Ps2RowIndex(*page,row,game_options.ps2_pad_port,game_options.ps2_macro_bank,game_options.ps2_system_bank,&game_options.ps2_usb_bindings,game_options.ps2_graphics_bank);
            if(index>=Ps2Rows.size()) return;
            const auto type=Ps2Rows[index].type;
            if (type == Ps2Value::CreateCard) {
                if (actions & (Left | Right)) {
                    game_options.ps2_card_create_type = (game_options.ps2_card_create_type + ((actions & Left) ? 5 : 1)) % 6;
                } else if (actions & Play) {
                    try {
                        ps2_storage_task = std::async(std::launch::async, [kind = game_options.ps2_card_create_type] {
                            winrt::init_apartment(winrt::apartment_type::multi_threaded);
                            return CreateNativePs2Card(kind);
                        });
                        game_options.ps2_storage_busy = true;
                    } catch (...) { Notify(now, T::SystemSaveFailed); }
                }
                dirty = true;
                return;
            }
            if (type == Ps2Value::BackupCard) {
                const auto card_count = game_options.ps2_card_files.size();
                if (card_count == 0) { Notify(now, T::SystemSaveFailed); dirty = true; return; }
                auto& backup_card_index = game_options.ps2_backup_card_index;
                backup_card_index %= card_count;
                if (actions & (Left | Right)) {
                    backup_card_index = (backup_card_index + ((actions & Left) ? card_count - 1 : 1)) % card_count;
                } else if (actions & Play) {
                    try {
                        ps2_storage_task = std::async(std::launch::async, [source = game_options.ps2_card_files[backup_card_index]] {
                            winrt::init_apartment(winrt::apartment_type::multi_threaded);
                            return BackupNativePs2Card(source);
                        });
                        game_options.ps2_storage_busy = true;
                    } catch (...) { Notify(now, T::SystemSaveFailed); }
                }
                dirty = true;
                return;
            }
            if (type == Ps2Value::CreateHdd) {
                if (actions & (Left | Right)) {
                    game_options.ps2_hdd_create_type = (game_options.ps2_hdd_create_type + ((actions & Left) ? 5 : 1)) % 6;
                } else if (actions & Play) {
                    try {
                        ps2_storage_task = std::async(std::launch::async, [kind = game_options.ps2_hdd_create_type] {
                            winrt::init_apartment(winrt::apartment_type::multi_threaded);
                            return CreateNativePs2Hdd(kind);
                        });
                        game_options.ps2_storage_busy = true;
                    } catch (...) { Notify(now, T::SystemSaveFailed); }
                }
                dirty = true;
                return;
            }
            if (type == Ps2Value::MacroBank) {
                game_options.ps2_macro_bank = (game_options.ps2_macro_bank + ((actions & Left) ? 16 : 1)) % 17;
                row = 0;
                dirty = true;
                return;
            }
            if (!game_options.ps2_settings_loaded) {
                Notify(now, T::SystemSaveFailed);
                dirty = true;
                return;
            }
            auto next = game_options.ps2_graphics;
            if(Ps2Rows[index].type==Ps2Value::Binding && (actions & Play) && !(actions & (Left | Right))) {
                game_options.ps2_binding_picker=index;
                game_options.ps2_binding_capture=0;
                game_options.ps2_binding_choice=std::clamp(next.values[index],-1,24);
                dirty=true;return;
            }
            if (Ps2Rows[index].type == Ps2Value::File) {
                const std::string_view section = Ps2Rows[index].section;
                const auto& files = section == "Network" ? game_options.ps2_hdd_files :
                    section == "USB" ? game_options.ps2_usb_files :
                    *page == Ps2Page::System ? game_options.ps2_bios_files : game_options.ps2_card_files;
                CyclePs2File(next,index,files,(actions & Left) != 0);
            }
            else if(Ps2Rows[index].type == Ps2Value::UsbBinding) {
                if(!CyclePs2UsbBinding(next,game_options.ps2_usb_bindings,index,(actions & Left)!=0)) { Notify(now,T::SystemSaveFailed); dirty=true; return; }
            }
            else if(Ps2Rows[index].type == Ps2Value::UsbEndpoint) {
                if(!CyclePs2UsbEndpoint(next,game_options.ps2_usb_endpoints,index,(actions & Left)!=0)) {
                    Notify(now,T::SystemSaveFailed); dirty=true; return;
                }
            }
            else if(Ps2Rows[index].type == Ps2Value::AudioEndpoint) {
                if(!CyclePs2AudioEndpoint(next,game_options.ps2_audio_catalogue,index,(actions & Left)!=0)) {
                    Notify(now,T::SystemSaveFailed); dirty=true; return;
                }
                if(std::string_view(Ps2Rows[index].key)=="Driver") {
                    const auto device=Ps2AudioRow("Device");
                    if(device<Ps2Rows.size()) next.files[device]="default";
                }
            }
            else if(Ps2Rows[index].type == Ps2Value::UsbSubtype) {
                if(!CyclePs2UsbSubtype(next,game_options.ps2_global_graphics,game_options.ps2_per_game,
                                       game_options.ps2_usb_catalogue,index,(actions & Left)!=0)) {
                    Notify(now,T::SystemSaveFailed); dirty=true; return;
                }
                ClearPs2UsbEndpoints(next,index);
            } else {
                if(game_options.ps2_per_game)CyclePs2Setting(next,index,(actions & Left) != 0);
                else CyclePs2GlobalChoice(next,index,(actions & Left) != 0);
                if(Ps2Rows[index].type==Ps2Value::AudioBackend) {
                    for(const auto* key:{"Driver","Device"}) {
                        const auto k=Ps2AudioRow(key);
                        if(k<Ps2Rows.size()) next.files[k]=next.values[index]<0?std::string{}:"default";
                    }
                }
                if(Ps2Rows[index].type==Ps2Value::UsbDevice) {
                    const auto sub=Ps2UsbRow(index,Ps2Value::UsbSubtype);
                    if(sub<Ps2Rows.size()) next.values[sub]=-1;
                    ClearPs2UsbEndpoints(next,index);
                }
            }
            bool saved = false;
            try { saved = WriteFileAtomically(settings_path(game_options.ps2_per_game), SerializePs2Graphics(next)); } catch (...) {}
            if (saved) {
                game_options.ps2_graphics = next;
                if(!game_options.ps2_per_game) game_options.ps2_global_graphics=ApplyPs2InitialChoices(next);
                if(Ps2Rows[index].type==Ps2Value::AudioBackend || Ps2Rows[index].type==Ps2Value::AudioEndpoint)
                    game_options.ps2_audio_catalogue=ReadNativePs2AudioCatalogue(next,game_options.ps2_global_graphics,game_options.ps2_per_game);
                if(Ps2Rows[index].type==Ps2Value::UsbDevice || Ps2Rows[index].type==Ps2Value::UsbSubtype) {
                    game_options.ps2_usb_endpoints=ReadNativePs2UsbEndpoints(next,game_options.ps2_global_graphics,game_options.ps2_per_game);
                    game_options.ps2_usb_bindings=ReadNativePs2UsbBindings(next,game_options.ps2_global_graphics,game_options.ps2_per_game);
                }
            }
            Notify(now, saved ? T::SettingsSaved : T::SystemSaveFailed);
        }
        dirty = true;
        return;
    }
    if (option == GameOption::Edit) {
        HandleGameEdit(now);
        return;
    }
    if (option == GameOption::Favorite) {
        if (actions & Quit) game_options.open = false;
        else if (actions & Play) {
            const auto path = scan.entries[game_options.game].launch_path;
            auto updated = favorites;
            if (updated.contains(path)) updated.erase(path);
            else updated.insert(path);
            if (SaveFavorites(updated)) {
                favorites = std::move(updated);
                game_options.open = false;
                RefreshPlay(path);
            } else Notify(now, T::PinSaveFailed);
        }
        dirty = true;
        return;
    }
    if (!GameOptionHasManager(option)) send(Play, GameOptionsInput::Confirm);
    send(Quit, GameOptionsInput::Back);
    if (option == GameOption::Remove && (game_options.confirm_discard || game_options.discard)) {
        const auto& game = scan.entries[game_options.game];
        auto files = FindDumpFiles(scan.entries, game.launch_path);
        if (!game.program_id || files.external) {
            game_options.confirm_discard = game_options.discard = false;
            Notify(now, files.external ? T::GameRemoveExternal : T::GameRemoveFailed);
        } else if (std::exchange(game_options.discard, false)) {
            // The storage worker deletes it once the options have closed.
            removed_copy = files.kept;
            removal_request = std::move(files);
            game_options.open = false;
            options_notice.clear();
        } else {
            options_notice = Tr(files.kept ? T::GameRemoveCopyConfirm : T::GameRemoveConfirm);
            options_notice_until = std::chrono::steady_clock::time_point::max();
        }
    } else if (game_options.confirm_discard || game_options.discard) {
        auto& game = scan.entries[game_options.game];
        if (game.pulse_saved.empty()) {
            game_options.confirm_discard = game_options.discard = false;
            Notify(now, T::PulseNone);
        } else if (std::exchange(game_options.discard, false)) {
            Notify(now, PulseSessions::Discard(game.launch_path) ? T::PulseDiscarded : T::PulseDiscardFailed);
            RefreshPulse();
        } else {
            options_notice = Tr(T::PulseDiscardConfirm);
            options_notice_until = std::chrono::steady_clock::time_point::max();
        }
    } else if (options_notice == Tr(T::PulseDiscardConfirm) || options_notice == Tr(T::GameRemoveConfirm) ||
               options_notice == Tr(T::GameRemoveCopyConfirm)) {
        options_notice.clear();
    }
    dirty = true;
}

} // namespace Jadyx
