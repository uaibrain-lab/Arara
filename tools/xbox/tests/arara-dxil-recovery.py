#!/usr/bin/env python3
"""Compile the production DXIL disk cache with portable logging/timing/hash stubs.
This tests record and session semantics, not the real D3D12 translator or Xbox.
Run from any directory: python3 tools/xbox/tests/arara-dxil-recovery.py
"""
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[3]
SOURCE = ROOT / "src/video_core/renderer_d3d12/d3d12_dxil_disk_cache.cpp"
STUBS = {
    "common/common_types.h": """#pragma once
#include <cstdint>
using u8 = std::uint8_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;
""",
    "common/cityhash.h": """#pragma once
#include <cstddef>
#include <cstdint>
namespace Common {
inline std::uint64_t CityHash64(const char* p, std::size_t n) {
    std::uint64_t h = 14695981039346656037ULL;
    for (std::size_t i=0; i<n; ++i) {
        h ^= static_cast<unsigned char>(p[i]);
        h *= 1099511628211ULL;
    }
    return h;
}
}
""",
    "common/logging.h": """#pragma once
#define LOG_INFO(...) ((void)0)
#define LOG_WARNING(...) ((void)0)
#define LOG_ERROR(...) ((void)0)
""",
    "video_core/renderer_d3d12/d3d12_pipeline_stats.h": """#pragma once
#include <cstdint>
namespace D3D12 { inline std::uint64_t SteadyMicros() { return 0; } }
""",
}
TEST = r"""
#include "video_core/renderer_d3d12/d3d12_dxil_disk_cache.h"
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <vector>
using D3D12::DxilDiskCache;
void check(bool b) { if (!b) throw std::runtime_error("DXIL regression"); }
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const std::filesystem::path dir = argv[1];
    const auto a = dir / "a.cache";
    const auto b = dir / "b.cache";
    const DxilDiskCache::Key key{1,2};
    const std::vector<u8> old{1,2,3}, good{4,5,6};
    DxilDiskCache c;
    check(c.ActiveSession() == 0);
    c.Open(a, 1);
    const auto first = c.ActiveSession();
    check(first != 0);
    c.Store(key, old, first);
    u64 old_record{};
    u64 other_reader{};
    check(c.Find(key, first, &old_record) == old && old_record != 0);
    check(c.Find(key, first, &other_reader) == old && other_reader == old_record);
    c.Invalidate(key, first, old_record);
    check(!c.Contains(key, first));
    c.Store(key, good, first);
    u64 new_record{};
    check(c.Find(key, first, &new_record) == good && new_record != old_record);
    // A delayed reader of the old payload cannot evict the repaired record.
    c.Invalidate(key, first, other_reader);
    check(c.Find(key, first) == good);
    c.Close();
    check(c.ActiveSession() == 0);
    c.Open(a, 1);
    const auto second = c.ActiveSession();
    check(second != first && second != 0);
    check(c.Find(key, second) == good);
    c.Open(b, 1);
    const auto third = c.ActiveSession();
    check(third != second && third != 0);
    c.Store(key, old, first);
    c.Store(key, old, 0);
    check(!c.Contains(key, third));
    c.Store(key, good, third);
    c.Invalidate(key, second, old_record);
    u64 missing_record = 123;
    check(!c.Find(key, second, &missing_record) && missing_record == 0);
    check(c.Find(key, third) == good);
    check(!c.Find(key, second));
    c.Close();
    // Independently corrupt each header field after indexing. No payload bytes change.
    for (const auto offset : {16, 20}) {
        const auto path = dir / ("corrupt-" + std::to_string(offset));
        c.Open(path, 1);
        const auto token = c.ActiveSession();
        c.Store(key, good, token);
        {
            std::fstream f(path, std::ios::binary | std::ios::in | std::ios::out);
            check(bool(f));
            f.seekp(offset);
            const u32 bad = 0xffffffffU;
            f.write(reinterpret_cast<const char*>(&bad), sizeof bad);
            f.flush();
            check(bool(f));
        }
        check(!c.Find(key, token));
        c.Close();
    }
}
"""
with tempfile.TemporaryDirectory(prefix="arara-dxil-") as tmp:
    work = Path(tmp)
    for rel, content in STUBS.items():
        p = work / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(content, encoding="utf-8")
    test = work / "test.cpp"
    test.write_text(TEST, encoding="utf-8")
    exe = work / "regression"
    subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-O2", "-DNDEBUG",
                    "-pthread", "-I", str(work), "-I", str(ROOT / "src"),
                    str(SOURCE), str(test), "-o", str(exe)], check=True)
    subprocess.run([str(exe), str(work)], check=True)
print("PASS: DXIL replacement, record validation and session isolation")
