# libchdr v0.3.0 (github.com/rtissera/libchdr, tag v0.3.0, commit 93d8c23), BSD-3-Clause (LICENSE.txt),
# with its LZMA decoder (public domain) and miniz (MIT): it reads the classic consoles' compressed
# discs (.chd) for RetroAchievements' hash of a disc. Vendored as released without its tests, the
# LZMA assembly and its zstd copy (the app's own zstd decodes); only these build lines are Arara's.
add_library(arara_chdr STATIC
    src/libchdr_bitstream.c src/libchdr_cdrom.c src/libchdr_chd.c src/libchdr_codec_cdfl.c src/libchdr_codec_cdlz.c
    src/libchdr_codec_cdzl.c src/libchdr_codec_cdzs.c src/libchdr_codec_flac.c src/libchdr_codec_huff.c
    src/libchdr_codec_lzma.c src/libchdr_codec_zlib.c src/libchdr_codec_zstd.c src/libchdr_flac.c src/libchdr_huffman.c
    deps/lzma-25.01/src/LzmaDec.c deps/miniz-3.1.1/miniz.c)
target_include_directories(arara_chdr PUBLIC include)
target_compile_definitions(arara_chdr PRIVATE CHDR_SYSTEM_ZSTD WANT_RAW_DATA_SECTOR=1 WANT_SUBCODE=1 VERIFY_BLOCK_CRC=1
    MINIZ_NO_ARCHIVE_APIS MINIZ_NO_DEFLATE_APIS MINIZ_NO_STDIO MINIZ_NO_TIME _CRT_SECURE_NO_WARNINGS)
target_link_libraries(arara_chdr PRIVATE zstd::zstd)
