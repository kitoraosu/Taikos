#pragma once

#include <vector>
#include <cmath>
#include <SFML/Graphics.hpp>
#include "../mods/ModManager.hpp"

namespace Rails {

constexpr float HIT_X = 260.0f;
constexpr float LANE_Y = 260.0f;
constexpr float RAIL_STEP = 4.0f;
constexpr float PI = 3.14159265358979323846f;

struct PointHeading {
    float x;
    float y;
    float heading; // in radians
};

class RailCurve {
public:
    std::vector<PointHeading> pts;
    float totalLength = 1000.0f;

    void buildStraight(float len) {
        pts.clear();
        totalLength = len;
        size_t n = static_cast<size_t>(std::ceil(len / RAIL_STEP)) + 2;
        pts.reserve(n);
        for (size_t i = 0; i < n; ++i) {
            float s = i * RAIL_STEP;
            pts.push_back({ HIT_X + s, LANE_Y, 0.0f });
        }
    }

    void buildZigzag(float len) {
        pts.clear();
        totalLength = len;
        size_t n = static_cast<size_t>(std::ceil(len / RAIL_STEP)) + 2;
        pts.reserve(n);
        float x = HIT_X, y = LANE_Y, a = 0.0f;
        for (size_t i = 0; i < n; ++i) {
            pts.push_back({ x, y, a });
            float s = (i + 0.5f) * RAIL_STEP;
            float bend = 0.0f;
            if (s >= 120.0f) {
                int k = static_cast<int>((s - 120.0f) / 150.0f);
                float angle = (k == 0) ? (PI / 6.0f) : ((k % 2 == 1) ? (-PI / 3.0f) : (PI / 3.0f));
                float at = 120.0f + 150.0f * k;
                if (s >= at && s < at + 36.0f) {
                    bend = angle / 36.0f;
                }
            }
            float turn = bend * RAIL_STEP;
            float mid = a + turn * 0.5f;
            x += std::cos(mid) * RAIL_STEP;
            y -= std::sin(mid) * RAIL_STEP;
            a += turn;
        }
    }

    void buildUTurn(float len) {
        pts.clear();
        totalLength = len;
        size_t n = static_cast<size_t>(std::ceil(len / RAIL_STEP)) + 2;
        pts.reserve(n);
        float x = HIT_X, y = LANE_Y, a = 0.0f;
        for (size_t i = 0; i < n; ++i) {
            pts.push_back({ x, y, a });
            float s = (i + 0.5f) * RAIL_STEP;
            float bend = 0.0f;
            if (s >= 240.0f && s < 240.0f + PI * 100.0f) {
                bend = 1.0f / 100.0f; // Turn by PI over PI*100 units
            }
            float turn = bend * RAIL_STEP;
            float mid = a + turn * 0.5f;
            x += std::cos(mid) * RAIL_STEP;
            y -= std::sin(mid) * RAIL_STEP;
            a += turn;
        }
    }

    void buildSpiral(float len) {
        pts.clear();
        totalLength = len;
        size_t n = static_cast<size_t>(std::ceil(len / RAIL_STEP)) + 2;
        pts.reserve(n);
        float x = HIT_X, y = LANE_Y, a = 0.0f;
        for (size_t i = 0; i < n; ++i) {
            pts.push_back({ x, y, a });
            float s = (i + 0.5f) * RAIL_STEP;
            float bend = 0.0f;
            if (s >= 340.0f) {
                bend = 1.0f / (90.0f + 0.15f * (s - 340.0f));
            }
            float turn = bend * RAIL_STEP;
            float mid = a + turn * 0.5f;
            x += std::cos(mid) * RAIL_STEP;
            y -= std::sin(mid) * RAIL_STEP;
            a += turn;
        }
    }

    void buildLoop(float len) {
        pts.clear();
        totalLength = len;
        size_t n = static_cast<size_t>(std::ceil(len / RAIL_STEP)) + 2;
        pts.reserve(n);
        float x = HIT_X, y = LANE_Y, a = 0.0f;
        float loopAt = 300.0f;
        float loopR = 90.0f;
        float loopTurn = 2.0f * PI * 0.85f;
        for (size_t i = 0; i < n; ++i) {
            pts.push_back({ x, y, a });
            float s = (i + 0.5f) * RAIL_STEP;
            float bend = 0.0f;
            if (s >= loopAt && s < loopAt + loopTurn * loopR) {
                bend = 1.0f / loopR;
            }
            float turn = bend * RAIL_STEP;
            float mid = a + turn * 0.5f;
            x += std::cos(mid) * RAIL_STEP;
            y -= std::sin(mid) * RAIL_STEP;
            a += turn;
        }
    }

    void buildElbow(float len) {
        pts.clear();
        totalLength = len;
        size_t n = static_cast<size_t>(std::ceil(len / RAIL_STEP)) + 2;
        pts.reserve(n);
        float x = HIT_X, y = LANE_Y, a = 0.0f;
        for (size_t i = 0; i < n; ++i) {
            pts.push_back({ x, y, a });
            float s = (i + 0.5f) * RAIL_STEP;
            float bend = 0.0f;
            if (s >= 220.0f && s < 220.0f + PI * 40.0f) {
                bend = (PI / 2.0f) / (PI * 40.0f);
            }
            float turn = bend * RAIL_STEP;
            float mid = a + turn * 0.5f;
            x += std::cos(mid) * RAIL_STEP;
            y -= std::sin(mid) * RAIL_STEP;
            a += turn;
        }
    }

    void buildMaze(float len) {
        pts.clear();
        totalLength = len;
        size_t n = static_cast<size_t>(std::ceil(len / RAIL_STEP)) + 2;
        pts.reserve(n);
        float x = HIT_X, y = LANE_Y, a = 0.0f;
        float mazeR = 60.0f;
        float arc = (PI / 2.0f) * mazeR;
        float steps[] = { 180.0f, 120.0f, 90.0f, 150.0f, 100.0f, 140.0f };
        float dirs[]  = { 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, -1.0f };

        for (size_t i = 0; i < n; ++i) {
            pts.push_back({ x, y, a });
            float s = (i + 0.5f) * RAIL_STEP;
            float bend = 0.0f;
            float at = 0.0f;
            for (size_t k = 0; k < 6; ++k) {
                at += steps[k];
                if (s >= at && s < at + arc) {
                    bend = (dirs[k] * (PI / 2.0f)) / arc;
                    break;
                }
                at += arc;
            }
            float turn = bend * RAIL_STEP;
            float mid = a + turn * 0.5f;
            x += std::cos(mid) * RAIL_STEP;
            y -= std::sin(mid) * RAIL_STEP;
            a += turn;
        }
    }

    PointHeading at(float s) const {
        if (pts.empty() || s <= 0.0f) {
            return { HIT_X + s, LANE_Y, 0.0f };
        }
        float f = s / RAIL_STEP;
        size_t k = static_cast<size_t>(f);
        if (k + 1 >= pts.size()) {
            const auto& last = pts.back();
            float d = s - (pts.size() - 1) * RAIL_STEP;
            return { last.x + std::cos(last.heading) * d, last.y - std::sin(last.heading) * d, last.heading };
        }
        float u = f - static_cast<float>(k);
        const auto& p0 = pts[k];
        const auto& p1 = pts[k + 1];
        return {
            p0.x + (p1.x - p0.x) * u,
            p0.y + (p1.y - p0.y) * u,
            p0.heading + (p1.heading - p0.heading) * u
        };
    }
};

class RailManager {
private:
    RailCurve curveStraight;
    RailCurve curveZigzag;
    RailCurve curveUTurn;
    RailCurve curveSpiral;
    RailCurve curveLoop;
    RailCurve curveElbow;
    RailCurve curveMaze;

public:
    RailManager() {
        curveStraight.buildStraight(1100.0f);
        curveZigzag.buildZigzag(1200.0f);
        curveUTurn.buildUTurn(1200.0f);
        curveSpiral.buildSpiral(1400.0f);
        curveLoop.buildLoop(1300.0f);
        curveElbow.buildElbow(1100.0f);
        curveMaze.buildMaze(1300.0f);
    }

    const RailCurve& getActiveCurve(const ModManager& mods) const {
        if (mods.has(Mod::Zigzag)) return curveZigzag;
        if (mods.has(Mod::UTurn)) return curveUTurn;
        if (mods.has(Mod::Spiral)) return curveSpiral;
        if (mods.has(Mod::Loop)) return curveLoop;
        if (mods.has(Mod::Elbow)) return curveElbow;
        if (mods.has(Mod::Maze)) return curveMaze;
        return curveStraight;
    }

    sf::Vector2f getNotePosition(
        float u,
        const ModManager& mods,
        double songTime,
        double beatPhase,
        bool isKat,
        int noteIndex = 0
    ) const {
        // Warp & scroll modifiers
        if (mods.has(Mod::Accel)) {
            if (u >= 0.0f && u <= 1.0f) u = 1.6f * u - 0.6f * u * u;
        } else if (mods.has(Mod::Brake)) {
            if (u >= 0.0f && u <= 1.0f) u = 0.4f * u + 0.6f * u * u;
        }

        if (mods.has(Mod::Wave)) {
            u += 0.06f * std::sin(static_cast<float>(songTime * 0.004 + u * 8.0f)) * std::clamp(u, 0.0f, 1.0f);
        }

        if (mods.has(Mod::Pulse)) {
            float nearMult = std::clamp(u, 0.0f, 1.0f);
            float warp = (1.0f - std::pow(1.0f - static_cast<float>(beatPhase), 3.0f)) - static_cast<float>(beatPhase);
            u -= 0.15f * warp * nearMult;
        } else if (mods.has(Mod::Stutter)) {
            float nearMult = std::clamp(u, 0.0f, 1.0f);
            float p = static_cast<float>(beatPhase);
            float x = std::clamp((p - 0.5f) / 0.5f, 0.0f, 1.0f);
            float warp = (x * x * (3.0f - 2.0f * x) - p);
            u -= 0.15f * warp * nearMult;
        }

        // Crossfire: Drum in middle (x=640). Dons come from right, Kats from left
        if (mods.has(Mod::Crossfire)) {
            float drumX = 640.0f;
            float laneDist = 580.0f;
            float xPos = isKat ? (drumX - u * laneDist) : (drumX + u * laneDist);
            return { xPos, LANE_Y };
        }

        const auto& curve = getActiveCurve(mods);
        float s = u * curve.totalLength;
        PointHeading ph = curve.at(s);

        // Snake: transversal oscillation along heading
        if (mods.has(Mod::Snake) && u > 0.0f) {
            float snakeOffset = std::sin(s * 0.02f + static_cast<float>(songTime * 0.005)) * 26.0f * std::clamp(u, 0.0f, 1.0f);
            ph.x += -std::sin(ph.heading) * snakeOffset;
            ph.y -= std::cos(ph.heading) * snakeOffset;
        }

        // Playfield transformations (Tilt, Spin, Mania, Mirror)
        sf::Vector2f pos(ph.x, ph.y);

        if (mods.has(Mod::Tilt)) {
            float angle = std::sin(static_cast<float>(songTime * 0.003)) * 0.18f; // ~10 degrees
            float dx = pos.x - HIT_X;
            float dy = pos.y - LANE_Y;
            pos.x = HIT_X + dx * std::cos(angle) - dy * std::sin(angle);
            pos.y = LANE_Y + dx * std::sin(angle) + dy * std::cos(angle);
        } else if (mods.has(Mod::Spin)) {
            float angle = static_cast<float>(fmod(songTime * 0.001 * 0.5, 2.0 * PI));
            float dx = pos.x - 640.0f;
            float dy = pos.y - LANE_Y;
            pos.x = 640.0f + dx * std::cos(angle) - dy * std::sin(angle);
            pos.y = LANE_Y + dx * std::sin(angle) + dy * std::cos(angle);
        } else if (mods.has(Mod::Mania)) {
            // Lane stands upright: notes fall from top to drum
            float dx = pos.x - HIT_X;
            pos.x = HIT_X;
            pos.y = LANE_Y - dx;
        }

        if (mods.has(Mod::Mirror)) {
            pos.x = 1280.0f - pos.x;
        }

        return pos;
    }
};

} // namespace Rails
