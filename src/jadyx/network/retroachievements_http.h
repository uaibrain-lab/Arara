// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// RetroAchievements' calls (classic_achievements.h) over the app's HTTPS client: rcheevos says what
// to send, this sends it, on the worker that asked.

#include "jadyx/classic/classic_achievements.h"
#include "jadyx/network/http.h"

namespace Jadyx::Classic {

inline RaResponse SendToRetroAchievements(const std::string& url, const std::string& body, const std::string& content_type,
                                          const std::string& agent, std::stop_token stop) {
    Http::ApiRequest request;
    request.method = body.empty() ? "GET" : "POST";
    request.url = url;
    request.body = body;
    request.content_type = content_type.empty() && !body.empty() ? "application/x-www-form-urlencoded" : content_type;
    request.user_agent = agent;
    request.max_bytes = 8u << 20; // a game's achievements, with their conditions
    const auto answer = Http::Send(request, stop);
    return {static_cast<int>(answer.status), answer.body};
}

} // namespace Jadyx::Classic
