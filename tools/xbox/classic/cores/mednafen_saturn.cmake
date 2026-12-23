# Beetle Saturn (Sega Saturn), GPL-2.0: the libretro Makefile.common list at the pinned revision, with
# threads, CD images (.cue, .ccd, .chd) and its interpreters (no JIT). It needs the Saturn's BIOS.
# toolset: ClangCL
# Its CPU cores are written with GNU extensions (case ranges, __label__), which clang-cl takes and cl does not.
# Without WANT_JIT its x86 JIT files hold only stubs.
set(CORE_OUTPUT mednafen_saturn_libretro)
set(CORE_DEFINES WANT_THREADING HAVE_THREADS NEED_DEINTERLACER WANT_32BPP NO_COMPUTED_GOTO NEED_CD HAVE_CHD HAVE_RCHD_DEFLATE
    HAVE_RCHD_LZMA HAVE_RCHD_FLAC HAVE_RCHD_ZSTD NEED_TREMOR STDC_HEADERS __STDC_LIMIT_MACROS __LIBRETRO__
    _LOW_ACCURACY_ __STDC_CONSTANT_MACROS NDEBUG asm=__asm__)
set(CORE_INCLUDES . mednafen mednafen/include mednafen/intl mednafen/hw_sound mednafen/hw_cpu mednafen/hw_misc libretro-common/include)
set(CORE_SOURCES
    mednafen/ss/ss.c
    mednafen/ss/scsp_dsp_jit.c
    mednafen/ss/jitdump.c
    mednafen/ss/db.c
    mednafen/ss/smpc.c
    mednafen/ss/cdb.c
    mednafen/ss/mpeg.c
    mednafen/ss/vdp2.c
    mednafen/ss/vdp2_render.c
    mednafen/ss/scu_dsp_gen.c
    mednafen/ss/scu_dsp_mvi.c
    mednafen/ss/scu_dsp_jmp.c
    mednafen/ss/scu_dsp_misc.c
    mednafen/ss/scu_dsp_jit.c
    mednafen/ss/a64emit.c
    mednafen/ss/x86emit.c
    mednafen/ss/scu_dsp_jit_x86.c
    mednafen/ss/scsp_dsp_jit_x86.c
    mednafen/ss/sh7095_jit_x86.c
    mednafen/ss/sound.c
    mednafen/ss/vdp1.c
    mednafen/ss/vdp1_line.c
    mednafen/ss/vdp1_sprite.c
    mednafen/ss/vdp1_poly.c
    mednafen/ss/ak93c45.c
    mednafen/ss/stvio.c
    mednafen/ss/cart.c
    mednafen/ss/cart/backup.c
    mednafen/ss/cart/cs1ram.c
    mednafen/ss/cart/bootrom.c
    mednafen/ss/cart/extram.c
    mednafen/ss/cart/rom.c
    mednafen/ss/cart/stv.c
    mednafen/ss/cart/stv_5881.c
    mednafen/ss/cart/ar4mp.c
    mednafen/hash/crc.c
    mednafen/ss/smpc_iodevice.c
    mednafen/hw_cpu/m68k/m68k.c
    mednafen/tremor/bitwise.c
    mednafen/tremor/block.c
    mednafen/tremor/codebook.c
    mednafen/tremor/floor0.c
    mednafen/tremor/floor1.c
    mednafen/tremor/framing.c
    mednafen/tremor/info.c
    mednafen/tremor/mapping0.c
    mednafen/tremor/mdct.c
    mednafen/tremor/registry.c
    mednafen/tremor/res012.c
    mednafen/tremor/sharedbook.c
    mednafen/tremor/synthesis.c
    mednafen/tremor/vorbisfile.c
    mednafen/tremor/window.c
    mednafen/cdrom/edc_crc32.c
    mednafen/cdrom/galois.c
    mednafen/cdrom/recover-raw.c
    mednafen/cdrom/l-ec.c
    mednafen/cdrom/lec.c
    mednafen/cdrom/CDUtility.c
    mednafen/cdrom/audioreader.c
    mednafen/cdrom/CDAccess.c
    mednafen/cdrom/CDAccess_CCD.c
    mednafen/cdrom/CDAccess_Image.c
    mednafen/cdrom/cdromif.c
    libretro-common/encodings/encoding_deflate.c
    libretro-common/encodings/encoding_crc32.c
    mednafen/cdrom/CDAccess_CHD.c
    libretro-common/formats/chd/rchd.c
    libretro-common/formats/7z/r7z_lzma.c
    libretro-common/formats/flac/rflac.c
    libretro-common/encodings/encoding_huffman.c
    libretro-common/encodings/encoding_rzstd.c
    libretro-common/encodings/encoding_xxh64.c
    mednafen/state.c
    mednafen/cdstream.c
    mednafen/save_writer.c
    mednafen/general.c
    mednafen/mempatcher.c
    mednafen/settings.c
    calendar_rtc.c
    disc.c
    input.c
    libretro.c
    libretro_settings.c
    link_sci.c
    zip_reader.c
    mednafen/video/Deinterlacer.c
    mednafen/hash/md5.c
    mednafen/hash/sha256.c
    libretro-common/formats/mpeg1/rmpeg1_ps.c
    libretro-common/formats/mpeg1/rmpeg1_video.c
    libretro-common/formats/mp3/rmp3.c
    libretro-common/streams/file_stream.c
    libretro-common/streams/file_stream_transforms.c
    libretro-common/file/file_path.c
    libretro-common/file/retro_dirent.c
    libretro-common/lists/dir_list.c
    libretro-common/lists/string_list.c
    libretro-common/vfs/vfs_implementation.c
    libretro-common/compat/compat_posix_string.c
    libretro-common/compat/compat_strl.c
    libretro-common/compat/compat_strcasestr.c
    libretro-common/compat/fopen_utf8.c
    libretro-common/encodings/encoding_utf.c
    libretro-common/memmap/memalign.c
    libretro-common/string/stdstring.c
    libretro-common/string/rstrtod.c
    libretro-common/time/rtime.c
    libretro-common/features/features_cpu.c
    libretro-common/rthreads/rthreads.c
    libretro-common/queues/retro_spsc.c
    mednafen/thread_queue.c
    mednafen/thread_eventcount.c
    mednafen/thread_eventcount_common.c
    libretro-common/vfs/vfs_hybrid.c
    libretro-common/file/file_path_io.c
)
# Its intrinsics, each behind a check of the processor at run time.
set(CORE_COMPILE_OPTIONS -Wno-everything /clang:-mcrc32 /clang:-mpclmul /clang:-mmwaitx /clang:-mwaitpkg)
set(CORE_EXTRA_INCLUDES ${CMAKE_CURRENT_LIST_DIR}/../posix)
set(CORE_C_FORCE_INCLUDES ${CMAKE_CURRENT_LIST_DIR}/../posix/posix-compat.h)
