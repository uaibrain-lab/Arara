// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <filesystem>
#include "jadyx/storage/atomic_file.h"

namespace Jadyx {
/// Turning the preparation on again asks the player again, after a "not now" the engine remembered.
inline void OfferGow3Preparation(const std::filesystem::path& settings){
    const auto record=settings.parent_path()/L"shader-preparation.txt";
    const auto state=ReadWholeFile(record);
    std::error_code ec;
    if(state&&state->starts_with("later"))std::filesystem::remove(record,ec);
}
} // namespace Jadyx
