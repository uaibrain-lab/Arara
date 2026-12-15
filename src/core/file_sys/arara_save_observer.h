// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>
#include "core/file_sys/vfs/vfs.h"
#include "core/file_sys/arara_save_mount_epochs.h"

namespace FileSys::AraraSaveObserver {
// Host verifies exact application build and save schema before binding.
// Only one local account save, one leaf file, and bounded scalar fields.
// This is an observation of a guest Commit request, not a durability proof.
using Sink = void (*)(void*, uint64_t, uint32_t, const uint32_t*, uint32_t);
struct Field { uint32_t offset,width; };
inline std::mutex mutex;
inline MountEpochs mount_epochs;
inline uint64_t program=0,user0=0,user1=0;
inline uint32_t file_size=0;
inline std::string leaf;
inline std::vector<Field> fields;
inline Sink sink=nullptr;
inline void* context=nullptr;
inline bool ValidLeaf(const std::string& name){
    return !name.empty()&&name.size()<=128&&name!="."&&name!=".."&&
        name.find_first_of("/\\:") == std::string::npos&&name.find('\0')==std::string::npos;
}
inline bool Bind(uint64_t title,uint64_t uid0,uint64_t uid1,
                 std::string name,uint32_t size,const std::vector<Field>& reads,
                 Sink cb,void* ctx){
    if(!title||(!uid0&&!uid1)||!ValidLeaf(name)||!size||size>16u*1024u*1024u||
       reads.empty()||reads.size()>128||!cb)return false;
    for(auto f:reads)if((f.width!=1&&f.width!=2&&f.width!=4)||
        uint64_t(f.offset)+f.width>size)return false;
    std::lock_guard guard(mutex);
    if(sink)return false;
    leaf=std::move(name);fields=reads;program=title;user0=uid0;user1=uid1;file_size=size;
    context=ctx;sink=cb;mount_epochs.Reset();return true;
}
inline uint64_t Match(uint64_t title,uint64_t uid0,uint64_t uid1){
    std::lock_guard guard(mutex);
    return sink&&title==program&&uid0==user0&&uid1==user1?mount_epochs.Issue():0;
}
inline void Observe(uint64_t ticket,const VirtualDir& dir,uint32_t kind) noexcept{
    try{
        std::lock_guard guard(mutex);
        if(!sink||!mount_epochs.Valid(ticket))return;
        // The adapter resets baseline on a different mount epoch. A failed
        // read must also invalidate baseline, even when the VFS throws.
        try {
        if(!dir){sink(context,ticket,0,nullptr,0);return;}
        auto file=dir->GetFile(leaf);
        if(!file||file->GetSize()!=file_size){
            sink(context,ticket,0,nullptr,0);return;
        }
        std::array<uint32_t,128> values{};
        for(std::size_t i=0;i<fields.size();++i){
            std::array<uint8_t,4> bytes{};
            auto f=fields[i];
            if(file->Read(bytes.data(),f.width,f.offset)!=f.width){
                sink(context,ticket,0,nullptr,0);return;
            }
            for(uint32_t j=0;j<f.width;++j)values[i]|=uint32_t(bytes[j])<<(8*j);
        }
        if(file->GetSize()!=file_size){sink(context,ticket,0,nullptr,0);return;}
        sink(context,ticket,kind,values.data(),static_cast<uint32_t>(fields.size()));
        }catch(...){
            // Keep the lock: do not send invalidation to a newer lease.
            try{sink(context,ticket,0,nullptr,0);}catch(...){}
        }
    }catch(...){/* optional feature never fails guest filesystem */}
}
inline void Clear(){
    std::lock_guard guard(mutex);sink=nullptr;context=nullptr;fields.clear();leaf.clear();mount_epochs.Reset();
}
}
