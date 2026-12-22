# rcheevos v11.6.0 (github.com/RetroAchievements/rcheevos, commit 3106e6d), MIT licence (LICENSE):
# RetroAchievements' own library, which the classic consoles use to follow a game's achievements
# with the player's account. Vendored as released; only these build lines are Arara's.
add_library(rcheevos STATIC
    src/rc_client.c src/rc_compat.c src/rc_util.c src/rc_version.c src/rc_libretro.c
    src/rapi/rc_api_common.c src/rapi/rc_api_editor.c src/rapi/rc_api_info.c src/rapi/rc_api_runtime.c src/rapi/rc_api_user.c
    src/rcheevos/alloc.c src/rcheevos/condition.c src/rcheevos/condset.c src/rcheevos/consoleinfo.c src/rcheevos/format.c
    src/rcheevos/lboard.c src/rcheevos/memref.c src/rcheevos/operand.c src/rcheevos/rc_validate.c src/rcheevos/richpresence.c
    src/rcheevos/runtime.c src/rcheevos/runtime_progress.c src/rcheevos/trigger.c src/rcheevos/value.c
    src/rhash/aes.c src/rhash/cdreader.c src/rhash/hash.c src/rhash/md5.c
    src/rurl/url.c)
# rc_libretro.h (in src) reads the libretro header: the classic consoles' own (src/jadyx/classic).
target_include_directories(rcheevos PUBLIC include src "${ARARA_LIBRETRO_INCLUDE_DIR}")
target_compile_definitions(rcheevos PUBLIC RC_CLIENT_SUPPORTS_HASH RC_DISABLE_LUA PRIVATE _CRT_SECURE_NO_WARNINGS)
