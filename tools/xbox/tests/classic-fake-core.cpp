// SPDX-License-Identifier: GPL-3.0-or-later
// A libretro core small enough to read: what classic-core.cpp expects of the host, one call each.
#include <cstdint>
#include <cstring>
#include <vector>
#include "jadyx/classic/libretro.h"

namespace {
retro_environment_t env;
retro_video_refresh_t video;
retro_audio_sample_batch_t batch;
retro_input_poll_t poll;
retro_input_state_t input;
retro_log_printf_t log_printf;
std::vector<std::uint8_t> rom;
std::uint8_t sram[64];
std::uint32_t counter;
std::uint16_t pixels[4 * 2];
std::int16_t sound[735 * 2];
// A game whose file starts "FAKE hw" draws on the frontend's graphics device, as a Direct3D 11 core does.
bool hardware;
int resets, destroys;
const retro_hw_render_interface* device;

retro_core_option_v2_definition definitions[] = {
    {"fake_color", "Color", nullptr, "Picture color", nullptr, "video", {{"red", "Red"}, {"blue", "Blue"}, {nullptr, nullptr}}, "blue"},
    {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, {{nullptr, nullptr}}, nullptr},
};
retro_core_option_v2_category categories[] = {{"video", "Video", nullptr}, {nullptr, nullptr, nullptr}};
retro_core_options_v2 options{categories, definitions};
} // namespace

static bool ejected;
static unsigned disc;
extern "C" {
RETRO_API unsigned retro_api_version() { return RETRO_API_VERSION; }
RETRO_API void retro_set_environment(retro_environment_t cb) {
    env = cb;
    unsigned version = 0;
    if (env(RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION, &version) && version >= 2)
        env(RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2, &options);
    // Two discs, the second named, and the tray as a CD console has it.
    static retro_disk_control_ext_callback disks{};
    disks.set_eject_state = [](bool e) { ejected = e; return true; };
    disks.get_eject_state = [] { return ejected; };
    disks.get_image_index = [] { return disc; };
    disks.set_image_index = [](unsigned i) { if (!ejected || i >= 2) return false; disc = i; return true; };
    disks.get_num_images = [] { return 2u; };
    disks.get_image_label = [](unsigned i, char* s, size_t n) { if (i != 1 || n < 8) return false; std::strcpy(s, "Disco B"); return true; };
    env(RETRO_ENVIRONMENT_SET_DISK_CONTROL_EXT_INTERFACE, &disks);
    // Two ports, the second taking a four-player adapter, as bsnes has the SNES's.
    static const retro_controller_description pad[] = {{"SNES Joypad", RETRO_DEVICE_JOYPAD}};
    static const retro_controller_description second[] = {{"SNES Joypad", RETRO_DEVICE_JOYPAD},
                                                         {"Super Multitap", RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 1)}};
    static const retro_controller_info ports[] = {{pad, 1}, {second, 2}, {nullptr, 0}};
    env(RETRO_ENVIRONMENT_SET_CONTROLLER_INFO, const_cast<retro_controller_info*>(ports));
}
RETRO_API void retro_set_video_refresh(retro_video_refresh_t cb) { video = cb; }
RETRO_API void retro_set_audio_sample(retro_audio_sample_t) {}
RETRO_API void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb) { batch = cb; }
RETRO_API void retro_set_input_poll(retro_input_poll_t cb) { poll = cb; }
RETRO_API void retro_set_input_state(retro_input_state_t cb) { input = cb; }
RETRO_API void retro_init() {
    retro_log_callback cb{};
    if (env(RETRO_ENVIRONMENT_GET_LOG_INTERFACE, &cb)) log_printf = cb.log;
    if (log_printf) log_printf(RETRO_LOG_INFO, "fake core %d up\n", 1);
}
RETRO_API void retro_deinit() { rom.clear(); }
RETRO_API void retro_get_system_info(retro_system_info* info) {
    *info = {"Fake", "1.0", "fake", false, false};
}
RETRO_API void retro_get_system_av_info(retro_system_av_info* info) {
    *info = {{4, 2, 4, 2, 2.0f}, {60.0, 44100.0}};
}
static unsigned port_devices[4];
RETRO_API void retro_set_controller_port_device(unsigned port, unsigned device) { if (port < 4) port_devices[port] = device; }
RETRO_API unsigned fake_port_device(unsigned port) { return port < 4 ? port_devices[port] : ~0u; }
RETRO_API void retro_reset() { counter = 0; }
static std::int16_t triggers[2];
RETRO_API void retro_run() {
    poll();
    // "FAKE bye": the game ends itself on its first frame, as a PSP game that quits does.
    if (rom.size() >= 8 && std::memcmp(rom.data(), "FAKE bye", 8) == 0) { env(RETRO_ENVIRONMENT_SHUTDOWN, nullptr); return; }
    bool updated = false;
    retro_variable var{"fake_color", nullptr};
    env(RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE, &updated);
    const bool blue = env(RETRO_ENVIRONMENT_GET_VARIABLE, &var) && var.value && std::strcmp(var.value, "blue") == 0;
    const auto mask = static_cast<std::uint16_t>(input(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_MASK));
    const bool a = input(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_A) != 0;
    triggers[0] = input(0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_BUTTON, RETRO_DEVICE_ID_JOYPAD_L2);
    triggers[1] = input(0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_BUTTON, RETRO_DEVICE_ID_JOYPAD_R2);
    const std::uint16_t color = a ? 0x07E0 : blue ? 0x001F : 0xF800; // green while A is held
    for (auto& p : pixels) p = color;
    pixels[0] = mask;
    if (hardware) video(RETRO_HW_FRAME_BUFFER_VALID, 640, 480, 0);
    else video(pixels, 4, 2, 4 * sizeof(std::uint16_t));
    for (std::size_t i = 0; i < 735 * 2; ++i) sound[i] = static_cast<std::int16_t>(counter);
    batch(sound, 735);
    if (input(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_START)) sram[0] = static_cast<std::uint8_t>(counter + 1);
    ++counter;
}
RETRO_API size_t retro_serialize_size() { return sizeof counter; }
RETRO_API bool retro_serialize(void* data, size_t size) {
    if (size < sizeof counter) return false;
    std::memcpy(data, &counter, sizeof counter);
    return true;
}
RETRO_API bool retro_unserialize(const void* data, size_t size) {
    if (size < sizeof counter) return false;
    std::memcpy(&counter, data, sizeof counter);
    return true;
}
RETRO_API void retro_cheat_reset() {}
RETRO_API void retro_cheat_set(unsigned, bool, const char*) {}
RETRO_API bool retro_load_game(const retro_game_info* game) {
    if (!game || !game->data || game->size < 4) return false;
    auto format = RETRO_PIXEL_FORMAT_RGB565;
    if (!env(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &format)) return false;
    const char* system = nullptr;
    if (!env(RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY, &system) || !system) return false;
    rom.assign(static_cast<const std::uint8_t*>(game->data), static_cast<const std::uint8_t*>(game->data) + game->size);
    counter = 0;
    std::memset(sram, 0, sizeof sram);
    hardware = false;
    if (game->size >= 7 && std::memcmp(rom.data(), "FAKE hw", 7) == 0) {
        unsigned preferred = RETRO_HW_CONTEXT_NONE;
        if (!env(RETRO_ENVIRONMENT_GET_PREFERRED_HW_RENDER, &preferred) || preferred != RETRO_HW_CONTEXT_D3D11) return false;
        retro_hw_render_callback cb{};
        cb.context_type = RETRO_HW_CONTEXT_OPENGL_CORE;
        if (env(RETRO_ENVIRONMENT_SET_HW_RENDER, &cb)) return false; // not the device the frontend has
        cb.context_type = RETRO_HW_CONTEXT_D3D11;
        cb.version_major = 11;
        cb.context_reset = [] { ++resets; env(RETRO_ENVIRONMENT_GET_HW_RENDER_INTERFACE, &device); };
        cb.context_destroy = [] { ++destroys; device = nullptr; };
        if (!env(RETRO_ENVIRONMENT_SET_HW_RENDER, &cb)) return false;
        if (resets) return false; // the device is given after the game is loaded
        hardware = true;
    }
    return std::memcmp(rom.data(), "FAKE", 4) == 0;
}
RETRO_API int fake_hw_resets() { return resets; }
/// How far L2 (0) and R2 (1) read as pressed in the last frame.
RETRO_API int fake_trigger(unsigned which) { return which < 2 ? triggers[which] : -1; }
RETRO_API int fake_hw_destroys() { return destroys; }
RETRO_API unsigned fake_hw_interface() { return device ? device->interface_version : 0; }
RETRO_API bool retro_load_game_special(unsigned, const retro_game_info*, size_t) { return false; }
RETRO_API void retro_unload_game() { rom.clear(); }
RETRO_API unsigned retro_get_region() { return RETRO_REGION_NTSC; }
RETRO_API void* retro_get_memory_data(unsigned id) { return id == RETRO_MEMORY_SAVE_RAM ? sram : nullptr; }
RETRO_API size_t retro_get_memory_size(unsigned id) { return id == RETRO_MEMORY_SAVE_RAM ? sizeof sram : 0; }
}
