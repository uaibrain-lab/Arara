// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// A console's BIOS, sent from the Portal or found on a drive: checked by its name and size, then put
// in the classic consoles' system folder under the name its core looks for: the PlayStation's, the
// Saturn's and the PC Engine CD's System Card. An error word for the Portal, empty when it is in place.

#include <filesystem>
#include <fstream>
#include <stop_token>
#include <string>
#include <system_error>

#include "jadyx/classic/classic_systems.h"
#include "jadyx/storage/atomic_file.h"

namespace Jadyx::Classic {

inline std::string ImportBios(const std::filesystem::path& file, const std::filesystem::path& system_dir,
                              const std::string& name, std::stop_token stop = {}) {
    const auto* console = ForBiosName(name);
    if (!console) return "psx_bios_name";
    std::error_code ec;
    const auto size = std::filesystem::file_size(file, ec);
    if (ec || !BiosSizeFits(console->system, size)) return "psx_bios_size";
    if (stop.stop_requested()) return "interrupted";
    const auto bytes = ReadWholeFile(file);
    if (!bytes || bytes->size() != size) return "disk";
    // Every PlayStation BIOS carries this text near its start.
    if (console->system == System::PlayStation && bytes->find("Sony Computer Entertainment") == std::string::npos) return "psx_bios_file";
    if (!WriteFileAtomically(system_dir / std::filesystem::path{Lower(name)}, *bytes)) return "disk";
    return {};
}

} // namespace Jadyx::Classic
