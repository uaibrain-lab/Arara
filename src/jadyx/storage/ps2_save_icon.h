// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <vector>

namespace Jadyx {
// Render a bounded, static preview of the save's own PS2 triangle mesh.
// Format reference: https://ryubara.github.io/coney/research/formats/memory-card-icon/
// Invalid/unsupported models yield an empty image (the UI uses its fallback).
inline constexpr unsigned Ps2SaveIconSide=96;
inline std::vector<std::uint32_t> RenderPs2SaveIcon(std::span<const std::uint8_t> data){
    constexpr unsigned S=Ps2SaveIconSide;
    const auto u16=[&](std::size_t p){return unsigned(data[p])|(unsigned(data[p+1])<<8);};
    const auto u32=[&](std::size_t p){return std::uint32_t(u16(p))|(std::uint32_t(u16(p+2))<<16);};
    const auto fixed=[&](std::size_t p){return float(static_cast<std::int16_t>(u16(p)))/4096.0f;};
    if(data.size()<40||data.size()>2*1024*1024||u32(0)!=0x10000)return {};
    const auto shapes=u32(4),type=u32(8),count=u32(16);
    if(!shapes||shapes>32||!count||count>12000||count%3)return {};
    const std::size_t stride=8*shapes+16,animation=20+std::size_t(count)*stride;
    if(animation+20>data.size())return {};
    std::size_t p=animation+20;
    const auto frames=u32(animation+16);
    if(frames>256)return {};
    for(unsigned f=0;f<frames;++f){
        if(p+8>data.size())return {};
        const auto keys=u32(p+4);p+=8;
        if(keys>(data.size()-p)/8)return {};
        p+=std::size_t(keys)*8;
    }
    // Bit 2 marks a texture, bit 3 RLE. A signed 16-bit run token
    // represents literal pixels when negative and repeated pixels otherwise.
    std::array<std::uint32_t,128*128> texture{};
    auto color=[](unsigned c){
        const auto r=(c&31)*255/31,g=((c>>5)&31)*255/31,b=((c>>10)&31)*255/31;
        return 0xff000000u|(r<<16)|(g<<8)|b;
    };
    if(!(type&4))texture.fill(0xffffffffu);
    else if(type&8){
        if(data.size()-p<4)return {};
        const auto bytes=u32(p);p+=4;
        if(!bytes||bytes%2||bytes>data.size()-p)return {};
        const auto end=p+bytes;std::size_t out=0;
        while(p<end&&out<texture.size()){
            if(end-p<2)return {};
            const auto token=u16(p);p+=2;
            const auto run=token>=0xff00?0x10000-token:token;
            if(!run||run>texture.size()-out)return {};
            if(token>=0xff00){
                if(run>(end-p)/2)return {};
                for(unsigned i=0;i<run;++i){texture[out++]=color(u16(p));p+=2;}
            }else{
                if(end-p<2)return {};
                std::fill_n(texture.begin()+out,run,color(u16(p)));p+=2;out+=run;
            }
        }
        if(out!=texture.size()||p!=end)return {};
    }else{
        if(data.size()-p<32768)return {};
        for(unsigned i=0;i<texture.size();++i)texture[i]=color(u16(p+i*2));
    }
    struct Vertex{float x,y,z,u,v,light;};
    std::vector<Vertex> vertices;vertices.reserve(count);
    float minx=1e9f,miny=1e9f,maxx=-1e9f,maxy=-1e9f;
    // Three-quarter view, modest tilt, fixed first morph shape.
    for(unsigned i=0;i<count;++i){
        const auto a=20+std::size_t(i)*stride,n=a+8*shapes;
        const float x=fixed(a),y=fixed(a+2),z=fixed(a+4);
        const float rx=x*0.8660254f+z*0.5f,rz=-x*0.5f+z*0.8660254f;
        const float ry=y*0.9659258f-rz*0.258819f,depth=y*0.258819f+rz*0.9659258f;
        const float nx=fixed(n),ny=fixed(n+2),nz=fixed(n+4);
        const float light=std::clamp(0.75f+0.25f*(nx*0.25f-ny*0.5f+nz*0.7f),0.45f,1.0f);
        vertices.push_back({rx,ry,depth,fixed(n+8),fixed(n+10),light});
        minx=std::min(minx,rx);maxx=std::max(maxx,rx);miny=std::min(miny,ry);maxy=std::max(maxy,ry);
    }
    const auto extent=std::max(maxx-minx,maxy-miny);if(extent<0.0001f)return {};
    const auto scale=(S-12)/extent;
    for(auto& v:vertices){v.x=(v.x-(minx+maxx)/2)*scale+S/2;v.y=(v.y-(miny+maxy)/2)*scale+S/2;}
    std::vector<std::uint32_t> pixels(S*S,0);
    std::vector<float> depth(S*S,-1e9f);
    const auto edge=[](const Vertex& a,const Vertex& b,float x,float y){return (x-a.x)*(b.y-a.y)-(y-a.y)*(b.x-a.x);};
    std::size_t pixel_budget=3000000;
    for(unsigned i=0;i<count;i+=3){
        const auto& a=vertices[i];const auto& b=vertices[i+1];const auto& c=vertices[i+2];
        const float area=edge(a,b,c.x,c.y);if(std::abs(area)<0.001f)continue;
        const int x0=std::clamp(int(std::floor(std::min({a.x,b.x,c.x}))),0,int(S)-1);
        const int x1=std::clamp(int(std::ceil(std::max({a.x,b.x,c.x}))),0,int(S)-1);
        const int y0=std::clamp(int(std::floor(std::min({a.y,b.y,c.y}))),0,int(S)-1);
        const int y1=std::clamp(int(std::ceil(std::max({a.y,b.y,c.y}))),0,int(S)-1);
        const auto cost=std::size_t(x1-x0+1)*std::size_t(y1-y0+1);
        if(cost>pixel_budget)return {};
        pixel_budget-=cost;
        for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
            const float wa=edge(b,c,x+0.5f,y+0.5f)/area,wb=edge(c,a,x+0.5f,y+0.5f)/area,wc=1-wa-wb;
            if(wa<0||wb<0||wc<0)continue;
            const float z=wa*a.z+wb*b.z+wc*c.z;const auto j=unsigned(y)*S+unsigned(x);
            if(z<=depth[j])continue;
            const auto u=std::clamp(int((wa*a.u+wb*b.u+wc*c.u)*127),0,127);
            const auto v=std::clamp(int((wa*a.v+wb*b.v+wc*c.v)*127),0,127);
            const auto color=texture[v*128+u];const float light=wa*a.light+wb*b.light+wc*c.light;
            pixels[j]=0xff000000u|(unsigned(((color>>16)&255)*light)<<16)|(unsigned(((color>>8)&255)*light)<<8)|unsigned((color&255)*light);
            depth[j]=z;
        }
    }
    if(std::none_of(pixels.begin(),pixels.end(),[](auto n){return n!=0;}))return {};
    return pixels;
}
} // namespace Jadyx
