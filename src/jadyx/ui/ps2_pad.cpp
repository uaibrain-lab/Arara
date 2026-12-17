// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/ui/ui_painter.h"

#include <array>
#include <utility>
#include <winrt/base.h>

namespace Jadyx {
using Microsoft::WRL::ComPtr;

void UiPainter::Ps2Pad(std::string_view key, bool highlight) {
    const auto active=[&](std::string_view part){return highlight&&key==part;};
    if (!ps2_pad_outline) {
        ComPtr<ID2D1Factory> factory;
        surface->GetFactory(&factory);
        ComPtr<ID2D1PathGeometry> geometry;
        ComPtr<ID2D1GeometrySink> sink;
        winrt::check_hresult(factory->CreatePathGeometry(&geometry));
        winrt::check_hresult(geometry->Open(&sink));
        sink->BeginFigure(D2D1::Point2F(330,345),D2D1_FIGURE_BEGIN_FILLED);
        const auto curve=[&](float x1,float y1,float x2,float y2,float x3,float y3) {
            sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(x1,y1),D2D1::Point2F(x2,y2),D2D1::Point2F(x3,y3)));
        };
        curve(290,345,275,338,250,338);
        curve(208,330,177,330,156,350);
        curve(136,372,126,437,128,475);
        curve(129,507,151,519,169,500);
        curve(192,474,202,450,222,451);
        curve(239,483,280,484,297,455);
        curve(305,441,355,441,363,455);
        curve(380,484,421,483,438,451);
        curve(458,450,468,474,491,500);
        curve(509,519,531,507,532,475);
        curve(534,437,524,372,504,350);
        curve(483,330,452,330,410,338);
        curve(385,338,370,345,330,345);
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        winrt::check_hresult(sink->Close());
        ps2_pad_outline=std::move(geometry);
    }
    const auto pill=[&](float x,float y,float w,float h,const wchar_t* label,std::string_view id) {
        const bool lit=active(id);
        Round(x,y+3,w,h,7,0x101218);
        Round(x,y,w,h,7,lit?Palette::Accent:0x454951);
        Outline(x+.5f,y+.5f,w-1,h-1,6.5f,lit?Palette::Text:0x777e89,lit?.9f:.45f);
        Text(label,x,y,13,lit?Palette::OnAccent:Palette::Text,w,h,true,false,true);
    };
    // Soft grounding shadow, drawn once per frame with the shared brush.
    brush->SetColor(D2D1::ColorF(0x000000,.20f));
    surface->FillEllipse(D2D1::Ellipse(D2D1::Point2F(330,501),197,12),brush.Get());
    pill(158,304,98,23,L"L2","L2"); pill(404,304,98,23,L"R2","R2");
    if (!ps2_pad_shading) {
        const D2D1_GRADIENT_STOP stops[]={
            {0,D2D1::ColorF(0x69707a)},{.13f,D2D1::ColorF(0x494e57)},
            {.42f,D2D1::ColorF(0x30343b)},{.82f,D2D1::ColorF(0x202329)},
            {1,D2D1::ColorF(0x13161b)}};
        ComPtr<ID2D1GradientStopCollection> collection;
        if (SUCCEEDED(surface->CreateGradientStopCollection(stops,5,&collection)))
            surface->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties({180,340},{310,510}),collection.Get(),&ps2_pad_shading);
    }
    if (ps2_pad_shading)
        surface->FillGeometry(ps2_pad_outline.Get(),ps2_pad_shading.Get());
    else {
        brush->SetColor(D2D1::ColorF(0x343943)); surface->FillGeometry(ps2_pad_outline.Get(),brush.Get());
    }
    brush->SetColor(D2D1::ColorF(0x79808a,.7f));
    surface->DrawGeometry(ps2_pad_outline.Get(),brush.Get(),1.5f);
    // Draw bumpers above the shell so their independent highlights are never obscured.
    pill(148,328,112,20,L"L1","L1"); pill(400,328,112,20,L"R1","R1");
    const auto disc=[&](float x,float y,float r,unsigned fill,unsigned edge) {
        const auto shape=D2D1::Ellipse(D2D1::Point2F(x,y),r,r);
        brush->SetColor(D2D1::ColorF(fill)); surface->FillEllipse(shape,brush.Get());
        brush->SetColor(D2D1::ColorF(edge)); surface->DrawEllipse(shape,brush.Get(),1.1f);
    };
    // Recessed wells and raised caps, using the same highlight for every physical part.
    disc(218,383,37,0x242830,0x505660);
    disc(440,385,38,0x272b32,0x515762);
    const auto button=[&](float x,float y,const wchar_t* label,std::string_view id,unsigned ink) {
        const bool lit=active(id);
        disc(x,y+1,14,0x111419,lit?Palette::Accent:0x414750);
        if(lit) disc(x,y,15,Palette::Accent,Palette::Text);
        disc(x,y-1,11.5f,lit?Palette::Accent:0x292d34,lit?Palette::Text:0x656b74);
        if(!lit) {
            brush->SetColor(D2D1::ColorF(0xaab0b9,.20f));
            surface->FillEllipse(D2D1::Ellipse(D2D1::Point2F(x,y-6),7,2),brush.Get());
        }
        Text(label,x-12,y-12,17,lit?Palette::OnAccent:ink,24,24,true,false,true);
    };
    button(440,409,L"×","Cross",0x8ca5f1); button(466,383,L"○","Circle",0xe49499);
    button(414,383,L"□","Square",0xd3a2d9); button(440,362,L"△","Triangle",0x9bd1bd);
    // Individual D-pad arms, not a single highlighted cross.
    const auto arm=[&](float x,float y,float w,float h,const wchar_t* label,std::string_view id) {
        const bool lit=active(id);
        Round(x,y,w,h,4,lit?Palette::Accent:0x181b21);
        Text(label,x,y,13,lit?Palette::OnAccent:Palette::TextHint,w,h,true,false,true);
    };
    // DualShock-style separate directional caps with a visible gap.
    arm(208,352,20,24,L"↑","Up"); arm(208,390,20,24,L"↓","Down");
    arm(187,373,24,20,L"←","Left"); arm(225,373,24,20,L"→","Right");
    pill(287,376,37,19,L"−","Select"); pill(336,376,37,19,L"+","Start");
    const auto stick=[&](float x,float y,bool left) {
        const auto press=left?"L3":"R3";
        const bool lit=active(press);
        disc(x,y+2,34,0x101318,0x535963);
        disc(x,y-1,29,0x252930,0x16191e);
        disc(x,y-3,25,lit?Palette::Accent:0x424751,lit?Palette::Text:0x727987);
        disc(x,y-3,20,lit?Palette::Accent:0x282c33,lit?Palette::Text:0x606670);
        if(!lit) {
            brush->SetColor(D2D1::ColorF(0xaab0b9,.13f));
            surface->FillEllipse(D2D1::Ellipse(D2D1::Point2F(x,y-13),12,3),brush.Get());
        }
        Text(left?L"L3":L"R3",x-18,y-10,12,lit?Palette::OnAccent:Palette::TextHint,36,20,true,false,true);
        constexpr std::array<std::string_view,4> left_ids{"LUp","LDown","LLeft","LRight"},right_ids{"RUp","RDown","RLeft","RRight"};
        constexpr std::array<const wchar_t*,4> arrows{L"↑",L"↓",L"←",L"→"};
        constexpr std::array<D2D1_POINT_2F,4> offsets{{{0,-34},{0,34},{-34,0},{34,0}}};
        for(std::size_t i=0;i<4;++i) if(active((left?left_ids:right_ids)[i])) {
            const float ax=x+offsets[i].x,ay=y+offsets[i].y;
            disc(ax,ay,12,Palette::Accent,Palette::Text);
            Text(arrows[i],ax-12,ay-12,16,Palette::OnAccent,24,24,true,false,true);
        }
    };
    stick(264,432,true); stick(396,432,false);
}

} // namespace Jadyx
