// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The opening: the logo's own facets (dist/uwp/Assets/AraraLockup.svg), folded like paper. It
// starts as the still picture Windows shows while the app loads, the macaw tucks itself in, opens
// facet by facet along the edges they share, beats its wings once and the name rises under it.
// Plain arithmetic: the canvas asks for the pose at a time and draws the polygons.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <span>

namespace Jadyx::Intro {

struct Point {
    float x, y;
};
/// Row-vector affine, as Direct2D's Matrix3x2F: x' = x*m11 + y*m21 + dx.
struct Affine {
    float m11{1}, m12{0}, m21{0}, m22{1}, dx{0}, dy{0};
    constexpr Point operator()(Point p) const {
        return {p.x * m11 + p.y * m21 + dx, p.x * m12 + p.y * m22 + dy};
    }
    /// This one first, then `next`.
    constexpr Affine Then(const Affine& n) const {
        return {m11 * n.m11 + m12 * n.m21,       m11 * n.m12 + m12 * n.m22,
                m21 * n.m11 + m22 * n.m21,       m21 * n.m12 + m22 * n.m22,
                dx * n.m11 + dy * n.m21 + n.dx, dx * n.m12 + dy * n.m22 + n.dy};
    }
};
constexpr Affine Move(float x, float y) { return {1, 0, 0, 1, x, y}; }
constexpr Affine Scale(float s, Point about) { return {s, 0, 0, s, about.x * (1 - s), about.y * (1 - s)}; }
/// Folded about the edge from `p` to `q`: 1 is flat and open, 0 is seen edge-on.
inline Affine Fold(Point p, Point q, float open) {
    const float ex = q.x - p.x, ey = q.y - p.y, length = std::sqrt(ex * ex + ey * ey);
    const float nx = -ey / length, ny = ex / length, k = open - 1;
    const float along = p.x * nx + p.y * ny;
    return {1 + k * nx * nx, k * nx * ny, k * nx * ny, 1 + k * ny * ny, -k * along * nx, -k * along * ny};
}

/// The logo's square, in its own units.
inline constexpr float Side = 160;
inline constexpr unsigned Background = 0x101114; ///< The manifest's splash background.

namespace Shape {
inline constexpr std::array LightWing{Point{23, 14}, Point{75, 27}, Point{97, 60}, Point{56, 47}};
inline constexpr std::array DarkWing{Point{23, 14}, Point{56, 47}, Point{20, 105}, Point{34, 50}};
inline constexpr std::array Body{Point{56, 47}, Point{97, 60}, Point{39, 109}};
inline constexpr std::array Head{Point{75, 27}, Point{102, 11}, Point{127, 21}, Point{135, 41}, Point{111, 36}, Point{97, 60}};
inline constexpr std::array Face{Point{102, 22}, Point{121, 25}, Point{111, 36}, Point{97, 35}};
inline constexpr std::array Beak{Point{127, 21}, Point{141, 35}, Point{135, 47}, Point{127, 35}};
inline constexpr std::array LegLeft{Point{7.02f, 0}, Point{10.92f, 0}, Point{3.9f, 19.5f}, Point{0, 19.5f}};
inline constexpr std::array LegRight{Point{7.02f, 0}, Point{10.92f, 0}, Point{17.94f, 19.5f}, Point{14.04f, 19.5f}};
inline constexpr std::array Bar{Point{3.9f, 11.7f}, Point{14.04f, 11.7f}, Point{15.21f, 14.82f}, Point{2.73f, 14.82f}};
inline constexpr std::array Stem{Point{0, 0}, Point{3.9f, 0}, Point{3.9f, 19.5f}, Point{0, 19.5f}};
inline constexpr std::array Bowl{Point{3.9f, 0}, Point{12.48f, 0}, Point{16.38f, 2.34f}, Point{16.38f, 8.58f}, Point{12.48f, 11.7f}, Point{3.9f, 11.7f},
                                 Point{3.9f, 8.58f}, Point{10.92f, 8.58f}, Point{12.48f, 7.02f}, Point{12.48f, 3.9f}, Point{10.92f, 3.12f}, Point{3.9f, 3.12f}};
inline constexpr std::array Foot{Point{7.8f, 10.14f}, Point{11.7f, 10.14f}, Point{17.94f, 19.5f}, Point{13.26f, 19.5f}};
} // namespace Shape

/// One polygon of a frame. `seam` draws its outline too, so facets sharing an edge leave no hairline.
struct Part {
    std::span<const Point> points; ///< Empty: the eye, a circle of EyeRadius around EyeCentre.
    Affine place;
    unsigned color{};
    bool seam{};
    bool visible{true};
};
inline constexpr Point EyeCentre{112, 25};
inline constexpr float EyeRadius = 3;
inline constexpr std::size_t Symbols = 7, Letters = 5, PartCount = Symbols + Letters * 3;

struct Frame {
    std::array<Part, PartCount> parts;
    Affine stage;     ///< The logo's units to the 1280x720 layout.
    float opacity{1}; ///< Of the whole opening over the screen behind it.
};

/// Seconds. The picture Windows showed holds until TuckEnd, when nothing is left of it.
inline constexpr float TuckEnd = 0.34f, ChimeAt = 0.42f, BeatAt = 1.2f, BeatFor = 0.62f, LettersAt = 1.14f,
                       LeaveAt = 2.3f, Length = 2.72f;

namespace Detail {
inline float Span(float t, float from, float length) { return std::clamp((t - from) / length, 0.0f, 1.0f); }
inline float In(float p) { return p * p * p; }
inline float Out(float p) { return 1 - (1 - p) * (1 - p) * (1 - p); }
/// Past the mark and back: paper springing flat.
inline float Spring(float p) {
    const float q = p - 1;
    return 1 + 2.3f * q * q * q + 1.3f * q * q;
}
inline unsigned Mix(unsigned from, unsigned to, float amount) {
    unsigned mixed = 0;
    for (const unsigned shift : {16u, 8u, 0u}) {
        const float a = static_cast<float>((from >> shift) & 255), b = static_cast<float>((to >> shift) & 255);
        mixed |= static_cast<unsigned>(std::lround(a + (b - a) * std::clamp(amount, 0.0f, 1.0f))) << shift;
    }
    return mixed;
}
/// How open a facet is: it closes at the start, then opens from `at`.
inline float Open(float t, float shut_at, float at, float length) {
    if (t < TuckEnd) return 1 - In(Span(t, shut_at, TuckEnd - 0.1f));
    return Spring(Span(t, at, length)) * (t > at ? 1.0f : 0.0f);
}
} // namespace Detail

inline Frame At(float t) {
    using namespace Detail;
    Frame frame;
    // One beat: down hard, back up, settled.
    const float b = Span(t, BeatAt, BeatFor);
    const float beat = std::sin(b * 2 * std::numbers::pi_v<float>) * (1 - b);
    // The facets around the light one, which the others hang from.
    const float light = Open(t, 0.1f, 0.4f, 0.42f);
    const float dark = Open(t, 0.0f, 0.56f, 0.46f), body = Open(t, 0.04f, 0.64f, 0.46f);
    const float head = Open(t, 0.06f, 0.74f, 0.42f), beak = Open(t, 0.0f, 0.96f, 0.36f);
    const float face = Open(t, 0.0f, 1.0f, 0.3f), eye = Open(t, 0.0f, 1.1f, 0.26f);

    const Affine fly = Move(0, -7.0f * std::sin(b * std::numbers::pi_v<float>));
    const Affine root = Fold({75, 27}, {97, 60}, light).Then(fly);
    const Affine neck = Fold({75, 27}, {97, 60}, head).Then(fly);
    const auto facet = [](std::span<const Point> points, unsigned color, const Affine& place, float open) {
        // Turned away from the light while it folds.
        return Part{points, place, Mix(color, Background, 0.6f * (1 - open)), true, open > 0.004f};
    };
    auto& p = frame.parts;
    p[0] = facet(Shape::LightWing, 0x2386F5, root, light);
    p[1] = facet(Shape::DarkWing, 0x1358BD, Fold({23, 14}, {56, 47}, dark * (1 - 0.62f * beat)).Then(root),
                 std::min(dark, light) * (1 - 0.3f * std::max(beat, 0.0f)));
    p[2] = facet(Shape::Body, 0xF5C735, Fold({56, 47}, {97, 60}, body * (1 - 0.42f * beat)).Then(root),
                 std::min(body, light) * (1 - 0.16f * std::max(beat, 0.0f)));
    p[3] = facet(Shape::Head, 0xEF4545, neck, head);
    p[4] = facet(Shape::Face, 0xF5F5F5, Fold({97, 35}, {111, 36}, face).Then(neck), std::min(face, head));
    p[4].seam = false;
    p[5] = Part{{}, Scale(std::max(eye, 0.001f), EyeCentre).Then(neck), Background, false, std::min(eye, head) > 0.004f};
    p[6] = facet(Shape::Beak, 0x858994, Fold({127, 21}, {127, 35}, beak).Then(neck), std::min(beak, head));

    constexpr std::array<float, Letters> left{22, 46.18f, 70.36f, 94.54f, 118.72f};
    for (std::size_t i = 0; i < Letters; ++i) {
        // Faded by color over the flat background: a letter's strokes overlap.
        const float out = 1 - Out(Span(t, 0, 0.2f));
        const float in = Out(Span(t, LettersAt + 0.075f * static_cast<float>(i), 0.42f));
        const float shown = t < TuckEnd ? out : in;
        const Affine place = Move(left[i], 126 + (t < TuckEnd ? 0 : 9 * (1 - in)));
        const unsigned color = Mix(Background, 0xFFFFFF, shown);
        const bool a = i % 2 == 0;
        const std::array<std::span<const Point>, 3> strokes{
            a ? std::span<const Point>{Shape::LegLeft} : Shape::Stem, a ? std::span<const Point>{Shape::LegRight} : Shape::Bowl,
            a ? std::span<const Point>{Shape::Bar} : Shape::Foot};
        for (std::size_t k = 0; k < 3; ++k) p[Symbols + i * 3 + k] = {strokes[k], place, color, false, shown > 0.004f};
    }
    // The splash picture's size and place first, so the cut to it does not show; larger by the end.
    const float leave = Span(t, LeaveAt, Length - LeaveAt);
    const float size = 2 + 0.55f * Out(Span(t, TuckEnd, 1.1f)) + 0.12f * In(leave);
    frame.stage = Move(-Side / 2, -Side / 2).Then({size, 0, 0, size, 640, 360});
    frame.opacity = 1 - leave * leave * (3 - 2 * leave);
    return frame;
}

} // namespace Jadyx::Intro
