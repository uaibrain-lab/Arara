# SwanStation (PlayStation), GPL-3.0: the sources its libretro Makefile builds for Windows, at the
# pinned revision, without D3D12. The patch (patches/swanstation.patch) makes the recompiler's and
# the RAM's memory with the calls a UWP app may use, and has Vulkan and OpenGL find nothing. Arara
# gives it no hardware renderer: it draws in software. Its fastmem mirrors need memory at fixed
# addresses, which a UWP app cannot map, so they are off; the recompiler stays.
set(CORE_OUTPUT swanstation_libretro)
set(CORE_CXX_STANDARD 17)
set(CORE_DEFINES __LIBRETRO__ WITH_RECOMPILER=1 XXH_X86DISPATCH_ALLOW_AVX VIXL_CODE_BUFFER_MALLOC
    "GIT_VERSION=\"arara\"" "GIT_HASH=\"c79458a\"" "BUILD_DATE=\"pinned\"" VFS_HYBRID_SANDBOXED=1 RETRO_ATOMIC_FORCE_MSVC)
set(CORE_INCLUDES src dep/libretro-common/include dep/libchdr/include dep/libchdr/deps/lzma-25.01/include
    dep/libchdr/deps/miniz-3.1.1 dep/libchdr/deps/zstd-1.5.7 dep/glad/include dep/vulkan-loader/include
    dep/stb/include dep/xxhash/include dep/openbios dep/xbyak/xbyak)
set(CORE_LINK_LIBRARIES d3d11 dxgi d3dcompiler)
# Its Windows header on every C++ file: Windows 10's declarations, and VirtualProtect as a UWP app has it.
set(CORE_CXX_FORCE_INCLUDES ${CLASSIC_CORE_SOURCE}/src/common/windows_headers.h)
set(CORE_SOURCES
    src/common/byte_stream.cpp
    src/common/cd_image.cpp
    src/common/cd_image_bin.cpp
    src/common/cd_image_cue.cpp
    src/common/cd_image_chd.cpp
    src/common/cd_image_ecm.cpp
    src/common/cd_image_m3u.cpp
    src/common/cd_image_memory.cpp
    src/common/cd_image_mds.cpp
    src/common/cd_image_pbp.cpp
    src/common/cd_image_ppf.cpp
    src/common/cd_subchannel_replacement.cpp
    src/common/cd_xa.cpp
    src/common/cue_parser.cpp
    src/common/error.cpp
    src/common/file_system.cpp
    src/common/image.cpp
    src/common/iso_reader.cpp
    src/common/jit_code_buffer.cpp
    src/common/log.cpp
    src/common/md5_digest.cpp
    src/common/memory_arena.cpp
    src/common/page_fault_handler.cpp
    src/common/progress_callback.cpp
    src/common/state_wrapper.cpp
    src/common/string.cpp
    src/common/string_util.cpp
    src/common/timer.cpp
    src/common/gl/program.cpp
    src/common/gl/shader_cache.cpp
    src/common/gl/stream_buffer.cpp
    src/common/gl/texture.cpp
    src/common/vulkan/builders.cpp
    src/common/vulkan/context.cpp
    src/common/vulkan/embedded_shaders.cpp
    src/common/vulkan/shader_cache.cpp
    src/common/vulkan/staging_buffer.cpp
    src/common/vulkan/staging_texture.cpp
    src/common/vulkan/stream_buffer.cpp
    src/common/vulkan/texture.cpp
    src/common/vulkan/util.cpp
    src/common/d3d11/shader_compiler.cpp
    src/common/d3d11/staging_texture.cpp
    src/common/d3d11/stream_buffer.cpp
    src/common/d3d11/texture.cpp
    src/common/d3d_common/embedded_shaders.cpp
    src/core/analog_controller.cpp
    src/core/analog_joystick.cpp
    src/core/bios.cpp
    src/core/bus.cpp
    src/core/cdrom.cpp
    src/core/cdrom_async_reader.cpp
    src/core/cheats.cpp
    src/core/controller.cpp
    src/core/cpu_code_cache.cpp
    src/core/cpu_core.cpp
    src/core/cpu_types.cpp
    src/core/digital_controller.cpp
    src/core/dma.cpp
    src/core/gpu.cpp
    src/core/gpu_backend.cpp
    src/core/gpu_commands.cpp
    src/core/gpu_hw.cpp
    src/core/gpu_hw_opengl.cpp
    src/core/gpu_hw_shadergen.cpp
    src/core/gpu_hw_vulkan.cpp
    src/core/gpu_sw.cpp
    src/core/gpu_sw_backend.cpp
    src/core/gte.cpp
    src/core/host_display.cpp
    src/core/host_interface.cpp
    src/core/host_interface_progress_callback.cpp
    src/core/interrupt_controller.cpp
    src/core/libcrypt_game_codes.cpp
    src/core/mdec.cpp
    src/core/memory_card.cpp
    src/core/memory_card_image.cpp
    src/core/multitap.cpp
    src/core/namco_guncon.cpp
    src/core/negcon.cpp
    src/core/negcon_rumble.cpp
    src/core/pad.cpp
    src/core/pgxp.cpp
    src/core/playstation_mouse.cpp
    src/core/psf_loader.cpp
    src/core/resources.cpp
    src/core/settings.cpp
    src/core/shadergen.cpp
    src/core/sio.cpp
    src/core/spu.cpp
    src/core/system.cpp
    src/core/texture_replacements.cpp
    src/core/timers.cpp
    src/core/timing_event.cpp
    src/core/gpu_hw_d3d11.cpp
    src/core/cpu_recompiler_code_generator.cpp
    src/core/cpu_recompiler_code_generator_generic.cpp
    src/core/cpu_recompiler_register_cache.cpp
    src/core/cpu_recompiler_code_generator_x64.cpp
    src/libretro/libretro_audio_stream.cpp
    src/libretro/libretro_game_settings.cpp
    src/libretro/libretro_host_display.cpp
    src/libretro/libretro_host_interface.cpp
    src/libretro/libretro_settings_interface.cpp
    dep/vulkan-loader/src/vulkan_loader.cpp
    dep/libretro-common/compat/compat_posix_string.c
    dep/libretro-common/compat/compat_strl.c
    dep/libretro-common/compat/fopen_utf8.c
    dep/libretro-common/encodings/encoding_utf.c
    dep/libretro-common/file/file_path.c
    dep/libretro-common/file/file_path_io.c
    dep/libretro-common/file/retro_dirent.c
    dep/libretro-common/formats/data_transfer.c
    dep/libretro-common/memmap/memmap.c
    dep/libretro-common/queues/retro_spsc.c
    dep/libretro-common/rthreads/retro_eventcount.c
    dep/libretro-common/rthreads/rthreads.c
    dep/libretro-common/streams/file_stream.c
    dep/libretro-common/string/stdstring.c
    dep/libretro-common/time/rtime.c
    dep/libretro-common/vfs/vfs_hybrid.c
    dep/libretro-common/vfs/vfs_implementation.c
    dep/glad/src/glad.c
    dep/glad/src/glad_wgl.c
    dep/stb/src/stb_image.c
    dep/stb/src/stb_image_resize.c
    dep/xxhash/src/xxhash.c
    dep/xxhash/src/xxh_x86dispatch.c
    dep/libchdr/deps/lzma-25.01/src/LzmaDec.c
    dep/libchdr/deps/miniz-3.1.1/miniz.c
    dep/libchdr/deps/zstd-1.5.7/zstddeclib.c
    dep/libchdr/src/libchdr_bitstream.c
    dep/libchdr/src/libchdr_cdrom.c
    dep/libchdr/src/libchdr_chd.c
    dep/libchdr/src/libchdr_codec_cdfl.c
    dep/libchdr/src/libchdr_codec_cdlz.c
    dep/libchdr/src/libchdr_codec_cdzl.c
    dep/libchdr/src/libchdr_codec_cdzs.c
    dep/libchdr/src/libchdr_codec_flac.c
    dep/libchdr/src/libchdr_codec_huff.c
    dep/libchdr/src/libchdr_codec_lzma.c
    dep/libchdr/src/libchdr_codec_zlib.c
    dep/libchdr/src/libchdr_codec_zstd.c
    dep/libchdr/src/libchdr_flac.c
    dep/libchdr/src/libchdr_huffman.c
)
set(CORE_EXTRA_INCLUDES ${CMAKE_CURRENT_LIST_DIR}/../swanstation)
