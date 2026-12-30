// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include "jadyx/classic/classic_core.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <system_error>

#include "jadyx/classic/classic_vfs.h"
#include "jadyx/classic/libretro.h"
#include "jadyx/storage/atomic_file.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace Jadyx::Classic {

namespace {

#ifdef _WIN32
class WindowsLibrary final : public Library {
public:
    explicit WindowsLibrary(HMODULE loaded) : module{loaded} {}
    ~WindowsLibrary() override { FreeLibrary(module); }
    void* Symbol(const char* name) override { return reinterpret_cast<void*>(GetProcAddress(module, name)); }

private:
    HMODULE module;
};
#else
class PosixLibrary final : public Library {
public:
    explicit PosixLibrary(void* opened) : handle{opened} {}
    ~PosixLibrary() override { dlclose(handle); }
    void* Symbol(const char* name) override { return dlsym(handle, name); }

private:
    void* handle;
};
#endif

std::filesystem::path Utf8Path(const std::string& text) {
    return std::filesystem::path{std::u8string{text.begin(), text.end()}};
}

std::string PathUtf8(const std::filesystem::path& path) {
    const auto text = path.u8string();
    return {reinterpret_cast<const char*>(text.data()), text.size()};
}

Core* active = nullptr; // libretro gives its callbacks no user pointer: one core at a time.
std::string log_line;   // retro_log_printf is variadic; formatted here, then handed to the Core.

} // namespace

std::unique_ptr<Library> OpenLibrary(const std::filesystem::path& file, std::string& error) {
#ifdef _WIN32
#if defined(WINAPI_FAMILY) && WINAPI_FAMILY != WINAPI_FAMILY_DESKTOP_APP
    // A UWP app loads only libraries of its own package, by their path inside it.
    HMODULE module = LoadPackagedLibrary(file.c_str(), 0);
#else
    HMODULE module = LoadLibraryW(file.c_str());
#endif
    if (!module) {
        error = "the core " + PathUtf8(file.filename()) + " did not load (Win32 error " +
                std::to_string(GetLastError()) + ")";
        return nullptr;
    }
    return std::make_unique<WindowsLibrary>(module);
#else
    void* handle = dlopen(file.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!handle) {
        error = std::string{"the core did not load: "} + dlerror();
        return nullptr;
    }
    return std::make_unique<PosixLibrary>(handle);
#endif
}

struct Core::Api {
    unsigned (*api_version)(){};
    void (*init)(){};
    void (*deinit)(){};
    void (*get_system_info)(retro_system_info*){};
    void (*get_system_av_info)(retro_system_av_info*){};
    void (*set_environment)(retro_environment_t){};
    void (*set_video_refresh)(retro_video_refresh_t){};
    void (*set_audio_sample)(retro_audio_sample_t){};
    void (*set_audio_sample_batch)(retro_audio_sample_batch_t){};
    void (*set_input_poll)(retro_input_poll_t){};
    void (*set_input_state)(retro_input_state_t){};
    void (*set_controller_port_device)(unsigned, unsigned){};
    void (*reset)(){};
    void (*run)(){};
    size_t (*serialize_size)(){};
    bool (*serialize)(void*, size_t){};
    bool (*unserialize)(const void*, size_t){};
    bool (*load_game)(const retro_game_info*){};
    void (*unload_game)(){};
    void* (*get_memory_data)(unsigned){};
    size_t (*get_memory_size)(unsigned){};
    // Optional: a core without cheats has them as no-ops, or not at all.
    void (*cheat_reset)(){};
    void (*cheat_set)(unsigned, bool, const char*){};
};

struct Callbacks {
    static bool RETRO_CALLCONV Environment(unsigned command, void* data) {
        return active && active->Environment(command, data);
    }
    static void RETRO_CALLCONV Video(const void* data, unsigned width, unsigned height, size_t pitch) {
        if (active) active->Video(data, width, height, pitch);
    }
    static void RETRO_CALLCONV Sample(int16_t left, int16_t right) {
        if (!active) return;
        active->audio.push_back(left);
        active->audio.push_back(right);
    }
    static size_t RETRO_CALLCONV Batch(const int16_t* data, size_t frames) {
        if (!active || !data) return frames;
        active->audio.insert(active->audio.end(), data, data + frames * 2);
        return frames;
    }
    static void RETRO_CALLCONV Poll() {}
    static int16_t RETRO_CALLCONV State(unsigned port, unsigned device, unsigned index, unsigned id) {
        return active ? active->Input(port, device, index, id) : 0;
    }
    static void RETRO_CALLCONV LogPrintf(enum retro_log_level level, const char* format, ...) {
        if (!active || !format) return;
        char buffer[1024];
        va_list args;
        va_start(args, format);
        const int written = std::vsnprintf(buffer, sizeof buffer, format, args);
        va_end(args);
        if (written <= 0) return;
        log_line.assign(buffer, std::min<std::size_t>(static_cast<std::size_t>(written), sizeof buffer - 1));
        while (!log_line.empty() && (log_line.back() == '\n' || log_line.back() == '\r')) log_line.pop_back();
        active->Log(static_cast<int>(level), log_line);
    }
};

std::unique_ptr<Core> Core::Open(std::unique_ptr<Library> core_library, CoreSetup config, std::string& error) {
    if (active) {
        error = "another core is still running";
        return nullptr;
    }
    if (!core_library) {
        error = "no core";
        return nullptr;
    }
    std::unique_ptr<Core> core{new Core};
    core->library = std::move(core_library);
    core->setup = std::move(config);
    core->system_dir_utf8 = PathUtf8(core->setup.system_dir);
    core->save_dir_utf8 = PathUtf8(core->setup.save_dir);
    core->api = std::make_unique<Api>();
    auto& a = *core->api;
    bool complete = true;
    const auto find = [&](auto& slot, const char* name) {
        slot = reinterpret_cast<std::remove_reference_t<decltype(slot)>>(core->library->Symbol(name));
        if (!slot) complete = false;
    };
    find(a.api_version, "retro_api_version");
    find(a.init, "retro_init");
    find(a.deinit, "retro_deinit");
    find(a.get_system_info, "retro_get_system_info");
    find(a.get_system_av_info, "retro_get_system_av_info");
    find(a.set_environment, "retro_set_environment");
    find(a.set_video_refresh, "retro_set_video_refresh");
    find(a.set_audio_sample, "retro_set_audio_sample");
    find(a.set_audio_sample_batch, "retro_set_audio_sample_batch");
    find(a.set_input_poll, "retro_set_input_poll");
    find(a.set_input_state, "retro_set_input_state");
    find(a.set_controller_port_device, "retro_set_controller_port_device");
    find(a.reset, "retro_reset");
    find(a.run, "retro_run");
    find(a.serialize_size, "retro_serialize_size");
    find(a.serialize, "retro_serialize");
    find(a.unserialize, "retro_unserialize");
    find(a.load_game, "retro_load_game");
    find(a.unload_game, "retro_unload_game");
    find(a.get_memory_data, "retro_get_memory_data");
    find(a.get_memory_size, "retro_get_memory_size");
    a.cheat_reset = reinterpret_cast<decltype(a.cheat_reset)>(core->library->Symbol("retro_cheat_reset"));
    a.cheat_set = reinterpret_cast<decltype(a.cheat_set)>(core->library->Symbol("retro_cheat_set"));
    if (!complete) {
        error = "the core lacks part of the libretro API";
        return nullptr;
    }
    if (a.api_version() != RETRO_API_VERSION) {
        error = "the core speaks another libretro version";
        return nullptr;
    }
    retro_system_info info{};
    a.get_system_info(&info);
    core->core_name = info.library_name ? info.library_name : "";
    core->core_version = info.library_version ? info.library_version : "";
    core->need_fullpath = info.need_fullpath;
    core->pixel_format = RETRO_PIXEL_FORMAT_0RGB1555; // The API's default until the core says.

    active = core.get();
    // The environment comes first: cores register their options from it, some during init.
    a.set_environment(&Callbacks::Environment);
    a.init();
    core->initialized = true;
    // Arara's own settings go after the core's, with the values chosen before.
    if (core->setup.extra_options)
        core->Environment(RETRO_ENVIRONMENT_SET_CORE_OPTIONS, const_cast<retro_core_option_definition*>(core->setup.extra_options));
    a.set_video_refresh(&Callbacks::Video);
    a.set_audio_sample(&Callbacks::Sample);
    a.set_audio_sample_batch(&Callbacks::Batch);
    a.set_input_poll(&Callbacks::Poll);
    a.set_input_state(&Callbacks::State);
    return core;
}

Core::~Core() {
    if (active != this) return;
    // Each step goes to the log before it runs: a core that stops on the way out is found by the last line.
    if (loaded) {
        FlushSaveRam();
        // The device goes before the game: the core lets go of what it made on it.
        if (hw_ready && hw_destroy) { Log(2, "closing: the graphics device"); hw_destroy(); }
        Log(2, "closing: the game");
        api->unload_game();
    }
    if (initialized) { Log(2, "closing: the core"); api->deinit(); }
    active = nullptr;
    // The library closes after its last call returned.
    Log(2, "closing: the library");
    api.reset();
    library.reset();
}

void Core::Log(int level, const std::string& text) const {
    if (setup.log) setup.log(level, text);
}

bool Core::LoadGame(const std::filesystem::path& file, std::string& error) {
    std::vector<std::uint8_t> bytes;
    if (!need_fullpath) {
        std::ifstream in{file, std::ios::binary};
        if (!in) {
            error = "the game file could not be opened";
            return false;
        }
        bytes.assign(std::istreambuf_iterator<char>{in}, {});
        if (in.bad() || bytes.empty()) {
            error = "the game file could not be read";
            return false;
        }
    }
    return LoadGame(file, std::move(bytes), error);
}

bool Core::LoadGame(const std::filesystem::path& file, std::vector<std::uint8_t> bytes, std::string& error) {
    if (loaded) {
        error = "a game is already loaded";
        return false;
    }
    content_path = PathUtf8(file);
    game_name = PathUtf8(file.stem());
    retro_game_info game{};
    game.path = content_path.c_str();
    if (!need_fullpath) {
        if (bytes.empty()) {
            error = "the game file is empty";
            return false;
        }
        content = std::move(bytes);
        game.data = content.data();
        game.size = content.size();
    }
    std::error_code ec;
    std::filesystem::create_directories(setup.save_dir, ec);
    if (!api->load_game(&game)) {
        error = "the core did not accept this game";
        return false;
    }
    loaded = true;
    if (hw_requested) {
        // The device is the core's from here: it makes its resources now, before its first frame.
        hw_ready = true;
        if (hw_reset) hw_reset();
    }
    // A pad on each port the console has: two, or the four of a console with four.
    for (unsigned port = 0; port < std::min(4u, std::max(2u, static_cast<unsigned>(controller_types.size()))); ++port)
        api->set_controller_port_device(port, RETRO_DEVICE_JOYPAD);
    adapter_in = false;
    ReadAvInfo();
    LoadSaveRam();
    return true;
}

void Core::ReadAvInfo() {
    retro_system_av_info info{};
    api->get_system_av_info(&info);
    av.base_width = info.geometry.base_width;
    av.base_height = info.geometry.base_height;
    av.max_width = info.geometry.max_width;
    av.max_height = info.geometry.max_height;
    av.aspect = info.geometry.aspect_ratio > 0 ? info.geometry.aspect_ratio : 0.0f;
    if (info.timing.fps > 1 && info.timing.fps < 500) av.fps = info.timing.fps;
    if (info.timing.sample_rate > 1000) av.sample_rate = info.timing.sample_rate;
}

float Core::DisplayAspect() const {
    if (geometry_aspect > 0) return geometry_aspect;
    if (av.aspect > 0) return av.aspect;
    const auto w = frame.width ? frame.width : av.base_width;
    const auto h = frame.height ? frame.height : av.base_height;
    return h ? static_cast<float>(w) / static_cast<float>(h) : 4.0f / 3.0f;
}

std::filesystem::path Core::SaveRamPath() const {
    auto name = Utf8Path(game_name);
    name += ".srm";
    return setup.save_dir / name;
}

void Core::LoadSaveRam() {
    void* memory = api->get_memory_data(RETRO_MEMORY_SAVE_RAM);
    const std::size_t size = api->get_memory_size(RETRO_MEMORY_SAVE_RAM);
    if (!memory || !size) return;
    auto bytes = ReadWholeFile(SaveRamPath());
    if (!bytes || bytes->empty()) {
        saved_ram.clear(); // Nothing on disk yet: the first change writes it.
        return;
    }
    // A save from another core or size: what fits goes back, as RetroArch does.
    std::memcpy(memory, bytes->data(), std::min(size, bytes->size()));
    saved_ram.assign(static_cast<const std::uint8_t*>(memory), static_cast<const std::uint8_t*>(memory) + size);
}

bool Core::FlushSaveRam() {
    if (!loaded) return true;
    const void* memory = api->get_memory_data(RETRO_MEMORY_SAVE_RAM);
    const std::size_t size = api->get_memory_size(RETRO_MEMORY_SAVE_RAM);
    if (!memory || !size) return true;
    const auto* bytes = static_cast<const std::uint8_t*>(memory);
    if (saved_ram.size() == size && std::equal(bytes, bytes + size, saved_ram.begin())) return true;
    if (saved_ram.empty() && std::all_of(bytes, bytes + size, [](std::uint8_t b) { return b == 0 || b == 0xFF; }))
        return true; // Never played far enough to save: no empty file.
    if (!WriteFileAtomically(SaveRamPath(), {reinterpret_cast<const char*>(bytes), size})) return false;
    saved_ram.assign(bytes, bytes + size);
    return true;
}

void Core::SetPad(unsigned port, const PadState& state) {
    if (port < pads.size()) pads[port] = state;
}

unsigned Core::MaxPlayers() const {
    if (adapter_port >= 0) return 4;
    return std::clamp(static_cast<unsigned>(controller_types.size()), 2u, 4u);
}

void Core::SetPlayers(unsigned count) {
    if (!loaded || adapter_port < 0) return;
    const bool want = count > 2;
    if (want == adapter_in) return;
    // The adapter goes in once a third player picks up a pad, and out when two are left: some games
    // see no pad at all through an adapter they do not know.
    api->set_controller_port_device(static_cast<unsigned>(adapter_port), want ? adapter_device : RETRO_DEVICE_JOYPAD);
    adapter_in = want;
    Log(1, want ? "four-player adapter plugged in" : "four-player adapter taken out");
}

std::int16_t Core::Input(unsigned port, unsigned device, unsigned index, unsigned id) const {
    if (port >= pads.size()) return 0;
    const auto& pad = pads[port];
    switch (device & RETRO_DEVICE_MASK) {
    case RETRO_DEVICE_JOYPAD:
        if (id == RETRO_DEVICE_ID_JOYPAD_MASK) return static_cast<std::int16_t>(pad.buttons);
        return id < 16 && (pad.buttons >> id) & 1 ? 1 : 0;
    case RETRO_DEVICE_ANALOG:
        if (index == RETRO_DEVICE_INDEX_ANALOG_BUTTON) {
            if (id == RETRO_DEVICE_ID_JOYPAD_L2) return pad.triggers[0] ? pad.triggers[0] : pad.buttons & L2 ? 0x7FFF : 0;
            if (id == RETRO_DEVICE_ID_JOYPAD_R2) return pad.triggers[1] ? pad.triggers[1] : pad.buttons & R2 ? 0x7FFF : 0;
            return id < 16 && (pad.buttons >> id) & 1 ? 0x7FFF : 0;
        }
        if (index > RETRO_DEVICE_INDEX_ANALOG_RIGHT || id > RETRO_DEVICE_ID_ANALOG_Y) return 0;
        return pad.analog[index * 2 + id];
    default: return 0;
    }
}

void Core::RunFrame() {
    if (!loaded || shutdown_requested) return;
    api->run();
}

void Core::Reset() {
    if (loaded) api->reset();
}

std::span<std::uint8_t> Core::Memory(unsigned id) {
    if (!loaded) return {};
    auto* data = static_cast<std::uint8_t*>(api->get_memory_data(id));
    const auto size = api->get_memory_size(id);
    return data && size ? std::span<std::uint8_t>{data, size} : std::span<std::uint8_t>{};
}

const retro_memory_map* Core::MemoryMap() const {
    return memory_descriptors.empty() ? nullptr : &memory_map;
}

bool Core::SetCheats(const std::vector<Cheat>& cheats) {
    if (!loaded || !api->cheat_reset || !api->cheat_set) return false;
    api->cheat_reset();
    unsigned index = 0;
    for (const auto& cheat : cheats)
        if (cheat.enabled && !cheat.code.empty()) api->cheat_set(index++, true, cheat.code.c_str());
    return true;
}

std::vector<std::int16_t> Core::TakeAudio() {
    std::vector<std::int16_t> out;
    out.swap(audio);
    audio.reserve(out.capacity());
    return out;
}

std::optional<std::vector<std::uint8_t>> Core::SaveState() {
    if (!loaded) return std::nullopt;
    const std::size_t size = api->serialize_size();
    if (!size) return std::nullopt;
    std::vector<std::uint8_t> state(size);
    if (!api->serialize(state.data(), state.size())) return std::nullopt;
    return state;
}

bool Core::LoadState(std::span<const std::uint8_t> state) {
    return loaded && !state.empty() && api->unserialize(state.data(), state.size());
}

std::optional<std::string> Core::TakeMessage() {
    auto out = std::move(message);
    message.reset();
    return out;
}

unsigned Core::DiscCount() const {
    return disk.get_num_images && disk.set_image_index && disk.set_eject_state ? disk.get_num_images() : 0;
}

unsigned Core::DiscIndex() const { return disk.get_image_index ? disk.get_image_index() : 0; }

std::string Core::DiscLabel(unsigned index) const {
    char text[128]{};
    if (disk.get_image_label && disk.get_image_label(index, text, sizeof text) && text[0]) return text;
    return {};
}

bool Core::InsertDisc(unsigned index) {
    if (index >= DiscCount()) return false;
    if (index == DiscIndex()) return true;
    // Open the tray, change the disc, close it: as a player would on the console.
    if (!disk.set_eject_state(true)) return false;
    const bool changed = disk.set_image_index(index);
    const bool closed = disk.set_eject_state(false);
    return changed && closed;
}

bool Core::SetOption(const std::string& key, const std::string& value) {
    for (auto& option : options) {
        if (option.key != key) continue;
        const bool known = std::any_of(option.values.begin(), option.values.end(),
                                       [&](const auto& v) { return v.first == value; });
        if (!known) return false;
        if (option.value != value) {
            option.value = value;
            options_changed = true;
        }
        return true;
    }
    return false;
}

std::map<std::string, std::string> Core::OptionValues() const {
    std::map<std::string, std::string> out;
    for (const auto& option : options) out[option.key] = option.value;
    return out;
}

const Frame& Core::Picture() {
    if (frame.hardware && pixels_serial != frame.serial && setup.hardware) {
        if (setup.hardware->ReadPixels(frame.pixels, frame.width, frame.height)) pixels_serial = frame.serial;
        else frame.pixels.assign(std::size_t{frame.width} * frame.height, 0xFF000000u);
    }
    return frame;
}

void Core::Video(const void* data, unsigned width, unsigned height, std::size_t pitch) {
    if (data == RETRO_HW_FRAME_BUFFER_VALID) {
        if (!hw_ready || !width || !height || width > 8192 || height > 8192) return;
        if (!setup.hardware->TakeFrame(width, height)) return;
        frame.width = width;
        frame.height = height;
        frame.hardware = true;
        frame.pixels.clear();
        ++frame.serial;
        return;
    }
    if (!data || !width || !height) return; // Repeat the last frame.
    if (width > 4096 || height > 4096) return;
    frame.hardware = false;
    frame.width = width;
    frame.height = height;
    frame.pixels.resize(std::size_t{width} * height);
    const auto* row = static_cast<const std::uint8_t*>(data);
    auto* out = frame.pixels.data();
    for (unsigned y = 0; y < height; ++y, row += pitch, out += width) {
        switch (pixel_format) {
        case RETRO_PIXEL_FORMAT_XRGB8888: {
            const auto* in = reinterpret_cast<const std::uint32_t*>(row);
            for (unsigned x = 0; x < width; ++x) out[x] = in[x] | 0xFF000000u;
            break;
        }
        case RETRO_PIXEL_FORMAT_RGB565: {
            const auto* in = reinterpret_cast<const std::uint16_t*>(row);
            for (unsigned x = 0; x < width; ++x) {
                const std::uint32_t p = in[x];
                const std::uint32_t r = (p >> 11) & 31, g = (p >> 5) & 63, b = p & 31;
                out[x] = 0xFF000000u | ((r << 3 | r >> 2) << 16) | ((g << 2 | g >> 4) << 8) | (b << 3 | b >> 2);
            }
            break;
        }
        default: { // 0RGB1555
            const auto* in = reinterpret_cast<const std::uint16_t*>(row);
            for (unsigned x = 0; x < width; ++x) {
                const std::uint32_t p = in[x];
                const std::uint32_t r = (p >> 10) & 31, g = (p >> 5) & 31, b = p & 31;
                out[x] = 0xFF000000u | ((r << 3 | r >> 2) << 16) | ((g << 3 | g >> 2) << 8) | (b << 3 | b >> 2);
            }
            break;
        }
        }
    }
    ++frame.serial;
}

namespace {

unsigned LanguageOf(std::string_view tag) {
    if (tag.starts_with("pt")) return tag.starts_with("pt-PT") || tag.starts_with("pt_PT") ? RETRO_LANGUAGE_PORTUGUESE_PORTUGAL
                                                                                            : RETRO_LANGUAGE_PORTUGUESE_BRAZIL;
    if (tag.starts_with("es")) return RETRO_LANGUAGE_SPANISH;
    if (tag.starts_with("fr")) return RETRO_LANGUAGE_FRENCH;
    if (tag.starts_with("de")) return RETRO_LANGUAGE_GERMAN;
    if (tag.starts_with("it")) return RETRO_LANGUAGE_ITALIAN;
    if (tag.starts_with("ja")) return RETRO_LANGUAGE_JAPANESE;
    return RETRO_LANGUAGE_ENGLISH;
}

} // namespace

bool Core::Environment(unsigned command, void* data) {
    const auto add_option = [this](const char* key, const char* label, const char* info, const char* category,
                                   const retro_core_option_value* values, const char* fallback) {
        if (!key) return;
        CoreOption option;
        option.key = key;
        option.label = label ? label : key;
        option.info = info ? info : "";
        option.category = category ? category : "";
        const auto hidden = setup.hidden_values.find(option.key);
        const auto left_out = [&](const char* value) {
            return hidden != setup.hidden_values.end() &&
                   std::find(hidden->second.begin(), hidden->second.end(), value) != hidden->second.end();
        };
        for (std::size_t i = 0; i < RETRO_NUM_CORE_OPTION_VALUES_MAX && values[i].value; ++i)
            if (!left_out(values[i].value))
                option.values.emplace_back(values[i].value, values[i].label ? values[i].label : values[i].value);
        if (option.values.empty()) return;
        option.value = fallback && *fallback && !left_out(fallback) ? fallback : option.values.front().first;
        if (const auto start = setup.start_values.find(option.key); start != setup.start_values.end())
            for (const auto& v : option.values)
                if (v.first == start->second) option.value = start->second;
        option.default_value = option.value;
        if (const auto chosen = setup.options.find(option.key); chosen != setup.options.end()) {
            for (const auto& v : option.values)
                if (v.first == chosen->second) option.value = chosen->second;
        }
        const auto same = std::find_if(options.begin(), options.end(), [&](const auto& o) { return o.key == option.key; });
        if (same != options.end()) *same = std::move(option);
        else options.push_back(std::move(option));
    };

    switch (command) {
    case RETRO_ENVIRONMENT_GET_VFS_INTERFACE: {
        // Version 1, the file functions: what a core that opens its own files needs (classic_vfs.h).
        auto* info = static_cast<retro_vfs_interface_info*>(data);
        if (!info || info->required_interface_version > 1) return false;
        info->required_interface_version = 1;
        info->iface = Vfs::Interface();
        return true;
    }
    case RETRO_ENVIRONMENT_GET_CAN_DUPE:
        if (data) *static_cast<bool*>(data) = true;
        return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: {
        if (!data) return false;
        const auto format = *static_cast<const retro_pixel_format*>(data);
        if (format != RETRO_PIXEL_FORMAT_0RGB1555 && format != RETRO_PIXEL_FORMAT_XRGB8888 &&
            format != RETRO_PIXEL_FORMAT_RGB565)
            return false;
        pixel_format = format;
        return true;
    }
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
        if (!data) return false;
        *static_cast<const char**>(data) = system_dir_utf8.c_str();
        return true;
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
        if (!data) return false;
        *static_cast<const char**>(data) = save_dir_utf8.c_str();
        return true;
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
        if (!data) return false;
        static_cast<retro_log_callback*>(data)->log = &Callbacks::LogPrintf;
        return true;
    case RETRO_ENVIRONMENT_GET_LANGUAGE:
        if (!data) return false;
        *static_cast<unsigned*>(data) = LanguageOf(setup.language);
        return true;
    case RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION:
        if (data) *static_cast<unsigned*>(data) = 2;
        return true;
    case RETRO_ENVIRONMENT_SET_VARIABLES: {
        // "Label; first|second|third": the first value is the default.
        for (auto* v = static_cast<const retro_variable*>(data); v && v->key; ++v) {
            if (!v->value) continue;
            const std::string text = v->value;
            const auto semicolon = text.find(';');
            std::string label = text.substr(0, semicolon), list = semicolon == std::string::npos ? "" : text.substr(semicolon + 1);
            while (!list.empty() && list.front() == ' ') list.erase(list.begin());
            std::vector<std::string> names;
            for (std::size_t start = 0; start <= list.size();) {
                const auto bar = list.find('|', start);
                names.push_back(list.substr(start, bar == std::string::npos ? std::string::npos : bar - start));
                if (bar == std::string::npos) break;
                start = bar + 1;
            }
            std::vector<retro_core_option_value> values;
            for (const auto& name : names) values.push_back({name.c_str(), nullptr});
            values.push_back({nullptr, nullptr});
            add_option(v->key, label.c_str(), nullptr, nullptr, values.data(), nullptr);
        }
        options_changed = true;
        return true;
    }
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS: {
        for (auto* d = static_cast<const retro_core_option_definition*>(data); d && d->key; ++d)
            add_option(d->key, d->desc, d->info, nullptr, d->values, d->default_value);
        options_changed = true;
        return true;
    }
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_INTL: {
        const auto* intl = static_cast<const retro_core_options_intl*>(data);
        for (auto* d = intl ? intl->us : nullptr; d && d->key; ++d)
            add_option(d->key, d->desc, d->info, nullptr, d->values, d->default_value);
        options_changed = true;
        return true;
    }
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2:
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2_INTL: {
        const retro_core_options_v2* set = nullptr;
        if (command == RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2) set = static_cast<const retro_core_options_v2*>(data);
        else if (data) set = static_cast<const retro_core_options_v2_intl*>(data)->us;
        for (auto* d = set ? set->definitions : nullptr; d && d->key; ++d)
            add_option(d->key, d->desc, d->info, d->category_key, d->values, d->default_value);
        options_changed = true;
        return true;
    }
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_DISPLAY: {
        const auto* display = static_cast<const retro_core_option_display*>(data);
        if (!display || !display->key) return false;
        for (auto& option : options)
            if (option.key == display->key) option.visible = display->visible;
        return true;
    }
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_UPDATE_DISPLAY_CALLBACK:
        return true;
    case RETRO_ENVIRONMENT_GET_DISK_CONTROL_INTERFACE_VERSION:
        if (data) *static_cast<unsigned*>(data) = 1;
        return true;
    case RETRO_ENVIRONMENT_SET_DISK_CONTROL_INTERFACE: {
        const auto* control = static_cast<const retro_disk_control_callback*>(data);
        if (!control) return false;
        disk = {control->set_eject_state, control->get_eject_state, control->get_image_index,
                control->set_image_index, control->get_num_images, nullptr};
        return true;
    }
    case RETRO_ENVIRONMENT_SET_DISK_CONTROL_EXT_INTERFACE: {
        const auto* control = static_cast<const retro_disk_control_ext_callback*>(data);
        if (!control) return false;
        disk = {control->set_eject_state, control->get_eject_state, control->get_image_index,
                control->set_image_index, control->get_num_images, control->get_image_label};
        return true;
    }
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        auto* v = static_cast<retro_variable*>(data);
        if (!v || !v->key) return false;
        for (const auto& option : options)
            if (option.key == v->key) {
                v->value = option.value.c_str();
                return true;
            }
        v->value = nullptr;
        return false;
    }
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
        if (!data) return false;
        *static_cast<bool*>(data) = options_changed;
        options_changed = false;
        return true;
    case RETRO_ENVIRONMENT_SET_GEOMETRY: {
        const auto* geometry = static_cast<const retro_game_geometry*>(data);
        if (!geometry) return false;
        av.base_width = geometry->base_width;
        av.base_height = geometry->base_height;
        geometry_aspect = geometry->aspect_ratio > 0 ? geometry->aspect_ratio : 0.0f;
        return true;
    }
    case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO: {
        const auto* info = static_cast<const retro_system_av_info*>(data);
        if (!info) return false;
        av.base_width = info->geometry.base_width;
        av.base_height = info->geometry.base_height;
        av.max_width = info->geometry.max_width;
        av.max_height = info->geometry.max_height;
        av.aspect = info->geometry.aspect_ratio > 0 ? info->geometry.aspect_ratio : 0.0f;
        geometry_aspect = 0;
        if (info->timing.fps > 1 && info->timing.fps < 500) av.fps = info->timing.fps;
        if (info->timing.sample_rate > 1000) av.sample_rate = info->timing.sample_rate;
        return true;
    }
    case RETRO_ENVIRONMENT_GET_INPUT_BITMASKS:
        return true;
    case RETRO_ENVIRONMENT_GET_INPUT_MAX_USERS:
        if (data) *static_cast<unsigned*>(data) = static_cast<unsigned>(pads.size());
        return true;
    case RETRO_ENVIRONMENT_GET_AUDIO_VIDEO_ENABLE:
        if (data) *static_cast<int*>(data) = 3; // Picture and sound, always.
        return true;
    case RETRO_ENVIRONMENT_GET_FASTFORWARDING:
        if (data) *static_cast<bool*>(data) = false;
        return true;
    case RETRO_ENVIRONMENT_GET_MESSAGE_INTERFACE_VERSION:
        if (data) *static_cast<unsigned*>(data) = 1;
        return true;
    case RETRO_ENVIRONMENT_SET_MESSAGE: {
        const auto* m = static_cast<const retro_message*>(data);
        if (m && m->msg) message = m->msg;
        return true;
    }
    case RETRO_ENVIRONMENT_SET_MESSAGE_EXT: {
        const auto* m = static_cast<const retro_message_ext*>(data);
        if (m && m->msg && m->target != RETRO_MESSAGE_TARGET_LOG) message = m->msg;
        if (m && m->msg) Log(1, m->msg);
        return true;
    }
    case RETRO_ENVIRONMENT_SET_CONTROLLER_INFO: {
        controller_types.clear();
        adapter_port = -1;
        const auto* info = static_cast<const retro_controller_info*>(data);
        for (unsigned port = 0; info && info[port].types && port < 8; ++port) {
            auto& types = controller_types.emplace_back();
            for (unsigned i = 0; i < info[port].num_types; ++i)
                types.push_back({info[port].types[i].desc ? info[port].types[i].desc : "", info[port].types[i].id});
        }
        // The four-player adapter, by the name the cores give it, on the second port first.
        for (const int port : {1, 0}) {
            if (adapter_port >= 0 || port >= static_cast<int>(controller_types.size())) continue;
            for (const auto& type : controller_types[static_cast<std::size_t>(port)])
                if (IsFourPlayerAdapter(type.name)) { adapter_port = port; adapter_device = type.id; break; }
        }
        return true;
    }
    case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
        return true;
    case RETRO_ENVIRONMENT_SET_MEMORY_MAPS: {
        // Where the console's memory is: RetroAchievements reads a game's state through it.
        memory_descriptors.clear();
        if (const auto* map = static_cast<const retro_memory_map*>(data); map && map->descriptors)
            memory_descriptors.assign(map->descriptors, map->descriptors + map->num_descriptors);
        memory_map = {memory_descriptors.data(), static_cast<unsigned>(memory_descriptors.size())};
        return true;
    }
    case RETRO_ENVIRONMENT_SET_SUBSYSTEM_INFO:
    case RETRO_ENVIRONMENT_SET_PERFORMANCE_LEVEL:
    case RETRO_ENVIRONMENT_SET_SUPPORT_ACHIEVEMENTS:
    case RETRO_ENVIRONMENT_SET_SERIALIZATION_QUIRKS:
    case RETRO_ENVIRONMENT_SET_CONTENT_INFO_OVERRIDE:
    case RETRO_ENVIRONMENT_SET_MINIMUM_AUDIO_LATENCY:
    case RETRO_ENVIRONMENT_SET_FASTFORWARDING_OVERRIDE:
        return true;
    case RETRO_ENVIRONMENT_GET_PREFERRED_HW_RENDER:
        if (!setup.hardware || !data) return false;
        *static_cast<unsigned*>(data) = setup.hardware->ContextType();
        return true;
    case RETRO_ENVIRONMENT_SET_HW_RENDER: {
        // Only the platform's own device; a core that wants another draws in software or not at all.
        auto* callback = static_cast<retro_hw_render_callback*>(data);
        if (!setup.hardware || !callback || static_cast<unsigned>(callback->context_type) != setup.hardware->ContextType()) return false;
        hw_requested = true;
        hw_reset = callback->context_reset;
        hw_destroy = callback->context_destroy;
        // OpenGL's: no framebuffer of ours, no functions to look up, for a Direct3D device.
        callback->get_current_framebuffer = []() -> std::uintptr_t { return 0; };
        callback->get_proc_address = [](const char*) -> retro_proc_address_t { return nullptr; };
        return true;
    }
    case RETRO_ENVIRONMENT_GET_HW_RENDER_INTERFACE:
        if (!hw_requested || !data) return false;
        *static_cast<const retro_hw_render_interface**>(data) =
            static_cast<const retro_hw_render_interface*>(setup.hardware->Interface());
        return true;
    case RETRO_ENVIRONMENT_SHUTDOWN:
        // The game or the core is done (a PSP game that ends, a boot that failed): the player goes back
        // to the library, as on the console when a game quits.
        shutdown_requested = true;
        Log(2, "the core asked to close the game");
        return true;
    case RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME:
    case RETRO_ENVIRONMENT_SET_ROTATION:
    default:
        return false;
    }
}

} // namespace Jadyx::Classic
