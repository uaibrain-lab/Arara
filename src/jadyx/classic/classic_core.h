// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// One libretro core playing one game, with nothing of the platform in it: the window, the sound
// device and the controller belong to the caller (native_classic.h on the console, a test on a
// computer). The core is a library of the package; this side answers its questions, keeps its
// picture, its sound and its saves.
//
// libretro calls back through plain functions with no user pointer, so one Core is alive at a
// time in a process. Every call into the core happens on the thread that made the Core.

#include "jadyx/classic/classic_cheats.h"
#include "jadyx/classic/libretro.h"
#include <array>
#include <vector>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Jadyx::Classic {

/// The core's library: symbols by name. Close on destruction.
class Library {
public:
    virtual ~Library() = default;
    virtual void* Symbol(const char* name) = 0;
};

/// dlopen on a computer, LoadPackagedLibrary on the console (only files inside the package load).
std::unique_ptr<Library> OpenLibrary(const std::filesystem::path& file, std::string& error);

/// The picture the core drew last, as 0xFFRRGGBB words, top row first, `width` words a row.
struct Frame {
    std::uint32_t width{}, height{};
    std::vector<std::uint32_t> pixels;
    std::uint64_t serial{}; ///< Grows with each new picture; a repeated frame keeps it.
    /// Drawn on the graphics device (HardwareRender): `pixels` hold it only after Core::Picture().
    bool hardware{};
};

/// The graphics device for a core that draws its picture there (libretro's hardware render), as the
/// platform has it: a Direct3D 11 device on the console. The caller owns it; it outlives the Core.
class HardwareRender {
public:
    virtual ~HardwareRender() = default;
    /// The libretro context it offers (RETRO_HW_CONTEXT_*).
    [[nodiscard]] virtual unsigned ContextType() const = 0;
    /// What RETRO_ENVIRONMENT_GET_HW_RENDER_INTERFACE hands the core.
    virtual const void* Interface() = 0;
    /// The core showed a picture of this size (video_refresh with RETRO_HW_FRAME_BUFFER_VALID):
    /// keep it, it is what the screen shows until the next one. False when there was none to take.
    virtual bool TakeFrame(unsigned width, unsigned height) = 0;
    /// The kept picture as 0xFFRRGGBB words, for a state's picture and the menu's backdrop.
    virtual bool ReadPixels(std::vector<std::uint32_t>& pixels, unsigned width, unsigned height) = 0;
};

/// Joypad buttons as libretro numbers them (RETRO_DEVICE_ID_JOYPAD_*), one bit each.
enum Button : std::uint16_t {
    B = 1 << 0, Y = 1 << 1, Select = 1 << 2, Start = 1 << 3, Up = 1 << 4, Down = 1 << 5, Left = 1 << 6,
    Right = 1 << 7, A = 1 << 8, X = 1 << 9, L = 1 << 10, R = 1 << 11, L2 = 1 << 12, R2 = 1 << 13,
    L3 = 1 << 14, R3 = 1 << 15,
};

/// A core's name for an adapter that takes four players on one port (bsnes "Multitap", Mesen
/// "Four Score", Genesis cores "Team Player" / "4-Way Play"...), case ignored.
inline bool IsFourPlayerAdapter(std::string_view name) {
    std::string lower;
    for (const char c : name) lower += static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
    for (const char* word : {"multitap", "multi-tap", "multi tap", "four score", "fourscore", "four player", "4 player", "4-player",
                             "team player", "teamplayer", "4-way", "4 way", "ea 4"})
        if (lower.find(word) != std::string::npos) return true;
    return false;
}

struct PadState {
    std::uint16_t buttons{};
    std::array<std::int16_t, 4> analog{}; ///< Left x, y, right x, y; y grows downward.
    /// How far L2 and R2 are pressed, 0 to 0x7FFF, for the cores that read analog triggers (GameCube,
    /// Dreamcast). Zero while unset: the L2/R2 bits then stand in, fully pressed.
    std::array<std::int16_t, 2> triggers{};
};

/// One setting the core offers, as it named it, and the value in use.
struct CoreOption {
    std::string key, label, info, category;
    std::vector<std::pair<std::string, std::string>> values; ///< Value and its label.
    std::string value;
    std::string default_value; ///< What the core starts with.
    bool visible{true}; ///< The core can hide a setting that does nothing with the others as they are.
};

struct CoreSetup {
    std::filesystem::path system_dir; ///< BIOS files; read only for the core.
    std::filesystem::path save_dir;   ///< The game's battery save and anything the core keeps.
    std::string language{"en"};       ///< The interface language, "pt" etc.
    std::map<std::string, std::string> options; ///< Values chosen before; others start as the core says.
    /// Where Arara starts a setting at a value of its own (classic_option_guide.h): that value is then the
    /// setting's default, the one "back to default" gives, when it is one of the core's values.
    std::map<std::string, std::string> start_values;
    /// Values of a setting the console cannot use (a driver it cannot have), left out of its list.
    std::map<std::string, std::vector<std::string>> hidden_values;
    /// Arara's own settings, listed with the core's (null-terminated; network play), or null.
    const retro_core_option_definition* extra_options{};
    std::function<void(int level, const std::string&)> log; ///< 0 debug ... 3 error.
    HardwareRender* hardware{}; ///< Null: software pictures only.
};

struct AvInfo {
    std::uint32_t base_width{}, base_height{}, max_width{}, max_height{};
    float aspect{};        ///< What the core says; 0: width over height.
    double fps{60.0};
    double sample_rate{44100.0};
};

class Core {
public:
    /// The core is initialized but plays nothing yet. Null with `error` set when it cannot be used.
    static std::unique_ptr<Core> Open(std::unique_ptr<Library> core_library, CoreSetup config, std::string& error);
    ~Core();
    Core(const Core&) = delete;
    Core& operator=(const Core&) = delete;

    /// Loads the game: the core reads the file itself when it asks for a path, else the bytes are
    /// read here. The battery save beside it in `save_dir` is put back before the first frame.
    bool LoadGame(const std::filesystem::path& file, std::string& error);
    /// The same with the file already read (the console reads a USB drive's file through its own
    /// calls); a core that asks for a path still gets `file`.
    bool LoadGame(const std::filesystem::path& file, std::vector<std::uint8_t> bytes, std::string& error);
    /// The core reads the file itself (CD images, several files): the caller need not read it.
    [[nodiscard]] bool NeedsPath() const { return need_fullpath; }
    /// The game's name inside its folders (saves, states): the file's stem.
    [[nodiscard]] const std::string& GameName() const { return game_name; }

    void SetPad(unsigned port, const PadState& state);
    /// How many players hold a pad now (1 to 4). Past two, a console that takes four through an
    /// adapter on a port (SNES Multitap, NES Four Score, Mega Drive Team Player...) gets it plugged
    /// in, where its core offers one; consoles with four ports (Dreamcast, GameCube) take them as they are.
    void SetPlayers(unsigned count);
    /// The most players this core's console takes (2 when it says nothing of its ports).
    [[nodiscard]] unsigned MaxPlayers() const;
    /// One frame of the game: input read, picture and sound produced.
    void RunFrame();
    void Reset();
    /// The codes turned on, from now on (and none of the others); false when the core takes no cheats.
    bool SetCheats(const std::vector<Cheat>& cheats);
    /// A region of the console's memory as the core has it (RETRO_MEMORY_*), empty when it has none.
    std::span<std::uint8_t> Memory(unsigned id);
    /// The core's map of the console's memory (RETRO_ENVIRONMENT_SET_MEMORY_MAPS), or null.
    [[nodiscard]] const retro_memory_map* MemoryMap() const;

    [[nodiscard]] const Frame& LastFrame() const { return frame; }
    /// The last frame with its pixels, read back from the graphics device when the core drew it there.
    const Frame& Picture();
    /// The core draws on the graphics device (it took the HardwareRender).
    [[nodiscard]] bool DrawsInHardware() const { return hw_requested; }
    [[nodiscard]] const AvInfo& Av() const { return av; }
    [[nodiscard]] float DisplayAspect() const;
    /// Stereo samples (left, right) the core produced since the last call, at Av().sample_rate.
    std::vector<std::int16_t> TakeAudio();

    /// A save state of the running game; nothing when the core cannot make one now.
    std::optional<std::vector<std::uint8_t>> SaveState();
    bool LoadState(std::span<const std::uint8_t> state);

    /// Writes the battery save when it changed since the last write. False only on a failed write.
    bool FlushSaveRam();

    [[nodiscard]] const std::vector<CoreOption>& Options() const { return options; }
    /// Changes one setting; the core reads it at its next frame. False for an unknown key or value.
    bool SetOption(const std::string& key, const std::string& value);
    [[nodiscard]] std::map<std::string, std::string> OptionValues() const;

    [[nodiscard]] const std::string& CoreName() const { return core_name; }
    [[nodiscard]] const std::string& CoreVersion() const { return core_version; }
    [[nodiscard]] bool Loaded() const { return loaded; }
    /// The message the core last asked to show ("Disk 2 inserted"), taken once.
    std::optional<std::string> TakeMessage();

    /// The core asked to close the game (RETRO_ENVIRONMENT_SHUTDOWN): it runs no more frames.
    [[nodiscard]] bool ShutdownRequested() const { return shutdown_requested; }

    /// The game's discs, where the core can change them (a PlayStation game on two CDs, an .m3u list):
    /// how many, which is in, its name when the core gives one, and putting another in.
    [[nodiscard]] unsigned DiscCount() const;
    [[nodiscard]] unsigned DiscIndex() const;
    [[nodiscard]] std::string DiscLabel(unsigned index) const;
    bool InsertDisc(unsigned index);

private:
    Core() = default;
    struct Api;
    friend struct Callbacks;

    bool Environment(unsigned command, void* data);
    void Video(const void* data, unsigned width, unsigned height, std::size_t pitch);
    std::int16_t Input(unsigned port, unsigned device, unsigned index, unsigned id) const;
    void ReadAvInfo();
    std::filesystem::path SaveRamPath() const;
    void LoadSaveRam();
    void Log(int level, const std::string& text) const;

    std::unique_ptr<Library> library;
    std::unique_ptr<Api> api;
    CoreSetup setup;
    std::string system_dir_utf8, save_dir_utf8;
    std::string core_name, core_version;
    bool need_fullpath{};
    bool initialized{}, loaded{};
    unsigned pixel_format{}; ///< retro_pixel_format
    AvInfo av;
    float geometry_aspect{};
    Frame frame;
    std::vector<std::int16_t> audio;
    std::array<PadState, 4> pads{};
    /// The core's controllers for each port (SET_CONTROLLER_INFO): their names and device numbers.
    struct ControllerType { std::string name; unsigned id{}; };
    std::vector<std::vector<ControllerType>> controller_types;
    int adapter_port{-1};        ///< The port that takes a four-player adapter, -1 none.
    unsigned adapter_device{};   ///< Its device number there.
    bool adapter_in{};           ///< Plugged in now.
    std::vector<CoreOption> options;
    std::vector<retro_memory_descriptor> memory_descriptors;
    retro_memory_map memory_map{};
    bool options_changed{};
    std::vector<std::uint8_t> content; ///< Must outlive the game when the core reads from memory.
    std::string content_path;
    std::string game_name;
    std::vector<std::uint8_t> saved_ram; ///< What the battery save file holds now.
    std::optional<std::string> message;
    // Hardware render: what the core gave with RETRO_ENVIRONMENT_SET_HW_RENDER.
    bool hw_requested{}, hw_ready{};
    void (*hw_reset)(){};
    void (*hw_destroy)(){};
    std::uint64_t pixels_serial{}; ///< The frame whose pixels were read back last.
    bool shutdown_requested{};
    // The disc tray, as the core gave it with RETRO_ENVIRONMENT_SET_DISK_CONTROL(_EXT)_INTERFACE.
    struct DiskControl {
        bool (*set_eject_state)(bool){};
        bool (*get_eject_state)(){};
        unsigned (*get_image_index)(){};
        bool (*set_image_index)(unsigned){};
        unsigned (*get_num_images)(){};
        bool (*get_image_label)(unsigned, char*, std::size_t){};
    } disk;
};

} // namespace Jadyx::Classic
