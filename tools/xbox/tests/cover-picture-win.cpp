// SPDX-License-Identifier: GPL-3.0-or-later
// Windows or Wine: the cover of a God of War III dump. Arguments: square.png wide.png big-square.png out-dir
#include "jadyx/library/cover_picture.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#define CHECK(x) do { if (!(x)) { std::printf("FAIL %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)
using Bytes = std::vector<unsigned char>;
static Bytes Read(const char* path) {
    std::ifstream in{path, std::ios::binary};
    return Bytes{std::istreambuf_iterator<char>{in}, {}};
}
static void Size(const Bytes& bytes, UINT& w, UINT& h) {
    Microsoft::WRL::ComPtr<IWICImagingFactory> wic; Microsoft::WRL::ComPtr<IWICStream> in;
    Microsoft::WRL::ComPtr<IWICBitmapDecoder> decoder; Microsoft::WRL::ComPtr<IWICBitmapFrameDecode> frame;
    CHECK(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic))));
    CHECK(SUCCEEDED(wic->CreateStream(&in)) && SUCCEEDED(in->InitializeFromMemory(const_cast<BYTE*>(bytes.data()), DWORD(bytes.size()))));
    CHECK(SUCCEEDED(wic->CreateDecoderFromStream(in.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &decoder)));
    CHECK(SUCCEEDED(decoder->GetFrame(0, &frame)) && SUCCEEDED(frame->GetSize(&w, &h)));
}
int main(int argc, char** argv) {
    CHECK(argc == 5 && SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)));
    constexpr std::size_t limit = 1u << 20;
    const auto square = Read(argv[1]), wide = Read(argv[2]), big = Read(argv[3]);
    CHECK(square.size() < limit && big.size() > limit);
    CHECK(Jadyx::CoverPicture::Fit(square, limit) == square); // The usual case is kept as it is.
    for (const auto* source : {&wide, &big}) {
        const auto fitted = Jadyx::CoverPicture::Fit(*source, limit);
        CHECK(fitted.size() > 2 && fitted.size() <= limit && fitted[0] == 0xFF && fitted[1] == 0xD8);
        UINT w = 0, h = 0; Size(fitted, w, h); CHECK(w == 512 && h == 512);
        std::ofstream{std::string{argv[4]} + (source == &wide ? "/wide.jpg" : "/big.jpg"), std::ios::binary}.write(reinterpret_cast<const char*>(fitted.data()), fitted.size());
    }
    auto cut = square; cut.resize(40);
    CHECK(Jadyx::CoverPicture::Fit(cut, limit).empty() && Jadyx::CoverPicture::Fit({}, limit).empty() && Jadyx::CoverPicture::Fit(Bytes(100, 7), limit).empty());
    std::puts("PASS: dump cover kept, cut to a square, made smaller or refused");
}
