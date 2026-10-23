#include "StoryBoardJIT.hpp"
#include <cstdint>
#include <cmath>
#include <cstring>
#include <vector>
#include <string>
#include <string_view>
#include <unordered_map>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <numbers>
#include <filesystem>

// Разделили Scale (S) и VectorScale (V) на разные каналы, как в osu!lazer
enum class Channel : uint8_t {
    MoveX = 0, MoveY, Scale, VectorScaleX, VectorScaleY, Rotate, Fade,
    ColorR, ColorG, ColorB, ParameterFlipH, ParameterFlipV, ParameterAdditive,
    COUNT
};

struct CompiledCmd {
    int32_t start_time; int32_t end_time;
    float start_val; float end_val;
    uint8_t easing; Channel channel; uint16_t pad;
};

struct ChannelSpan { uint32_t offset = 0; uint32_t count = 0; };

struct CompiledSprite {
    uint32_t z_order;
    uint16_t texture_id;
    uint16_t frame_count;   // Для Animation
    float frame_delay;      // Для Animation
    uint8_t loop_type;      // 0 = LoopForever, 1 = LoopOnce
    uint8_t layer;
    uint8_t origin;
    int32_t start_time;
    int32_t end_time;
    float base_x;
    float base_y;
    ChannelSpan channels[static_cast<size_t>(Channel::COUNT)];
};

static float apply_easing(uint8_t e, float t) {
    constexpr float PI = std::numbers::pi_v<float>;
    switch (e) {
        case 0: return t;
        case 1: case 3: return t * (2.0f - t);
        case 2: case 4: return t * t;
        case 5: return t < 0.5f ? 2.0f * t * t : -1.0f + (4.0f - 2.0f * t) * t;
        case 6: return t * t * t;
        case 7: { float f = t - 1.0f; return f * f * f + 1.0f; }
        case 8: return t < 0.5f ? 4.0f * t * t * t : (t - 1.0f) * (2.0f * t - 2.0f) * (2.0f * t - 2.0f) + 1.0f;
        case 9: return t * t * t * t;
        case 10: { float f = t - 1.0f; return 1.0f - f * f * f * t; }
        case 15: return 1.0f - std::cos((t * PI) * 0.5f);
        case 16: return std::sin((t * PI) * 0.5f);
        case 17: return -0.5f * (std::cos(PI * t) - 1.0f);
        case 18: return t <= 0.0f ? 0.0f : std::pow(2.0f, 10.0f * (t - 1.0f));
        case 19: return t >= 1.0f ? 1.0f : 1.0f - std::pow(2.0f, -10.0f * t);
        default: return t;
    }
}

static std::string_view trim_sv(std::string_view s) {
    while (!s.empty() && static_cast<unsigned char>(s.front()) <= ' ') s.remove_prefix(1);
    while (!s.empty() && static_cast<unsigned char>(s.back()) <= ' ') s.remove_suffix(1);
    return s;
}

static void split_csv(std::string_view s, std::vector<std::string_view>& res) {
    res.clear();
    size_t start = 0;
    while (start <= s.size()) {
        size_t pos = s.find(',', start);
        if (pos == std::string_view::npos) { res.push_back(s.substr(start)); break; }
        res.push_back(s.substr(start, pos - start));
        start = pos + 1;
    }
}

static float fast_atof(std::string_view sv, float def = 0.0f) {
    sv = trim_sv(sv); if (sv.empty()) return def;
    char buf[64]; size_t len = std::min(sv.size(), sizeof(buf) - 1);
    std::memcpy(buf, sv.data(), len); buf[len] = '\0';
    return std::strtof(buf, nullptr);
}

static int32_t fast_atoi(std::string_view sv, int32_t def = 0) {
    sv = trim_sv(sv); if (sv.empty()) return def;
    char buf[32]; size_t len = std::min(sv.size(), sizeof(buf) - 1);
    std::memcpy(buf, sv.data(), len); buf[len] = '\0';
    return static_cast<int32_t>(std::strtol(buf, nullptr, 10));
}

static std::string get_anim_frame_path(std::string base_path, int frame) {
    if (base_path.size() >= 2 && base_path.front() == '"' && base_path.back() == '"') {
        base_path = base_path.substr(1, base_path.size() - 2);
    }
    size_t dot = base_path.find_last_of('.');
    if (dot == std::string::npos || dot == 0 || base_path.find('/', dot) != std::string::npos) {
        return base_path + std::to_string(frame);
    }
    return base_path.substr(0, dot) + std::to_string(frame) + base_path.substr(dot);
}

struct TempSprite {
    uint32_t z_order = 0; uint16_t texture_id = 0;
    uint16_t frame_count = 1; float frame_delay = 0.0f; uint8_t loop_type = 0;
    uint8_t layer = 0; uint8_t origin = 1;
    float base_x = 320.0f, base_y = 240.0f;
    std::vector<CompiledCmd> chan_cmds[static_cast<size_t>(Channel::COUNT)];
};

struct StoryboardContext {
    std::vector<std::string> textures;
    std::unordered_map<std::string, uint16_t> tex_map;
    std::unordered_map<std::string, std::string> variables;
    std::vector<CompiledSprite> sprites;
    std::vector<CompiledCmd> commands;
    std::vector<RenderInstance> out_buffer;

    uint16_t get_or_add_tex(std::string path) {
        if (path.size() >= 2 && path.front() == '"' && path.back() == '"') path = path.substr(1, path.size() - 2);
        for (char& c : path) if (c == '\\') c = '/';
        auto it = tex_map.find(path);
        if (it != tex_map.end()) return it->second;
        uint16_t id = static_cast<uint16_t>(textures.size());
        textures.push_back(path); tex_map[path] = id;
        return id;
    }
};

static uint8_t parse_layer(std::string_view s) {
    s = trim_sv(s);
    if (s == "0" || s == "Background") return 0;
    if (s == "1" || s == "Fail") return 1;
    if (s == "2" || s == "Pass") return 2;
    if (s == "3" || s == "Foreground") return 3;
    if (s == "4" || s == "Overlay") return 4; // Слой Overlay поверх геймплея!
    return 0;
}

static uint8_t parse_origin(std::string_view s) {
    s = trim_sv(s);
    if (s == "0" || s == "TopLeft") return 0;
    if (s == "1" || s == "Centre" || s == "Center") return 1;
    if (s == "2" || s == "CentreLeft") return 2;
    if (s == "3" || s == "TopRight") return 3;
    if (s == "4" || s == "BottomCentre") return 4;
    if (s == "5" || s == "TopCentre") return 5;
    if (s == "6" || s == "Custom") return 6;
    if (s == "7" || s == "CentreRight") return 7;
    if (s == "8" || s == "BottomLeft") return 8;
    if (s == "9" || s == "BottomRight") return 9;
    return 1;
}

static void emit_raw_cmd(TempSprite& sp, std::string_view cmd_type, uint8_t easing, int32_t t1, int32_t t2, const std::vector<std::string_view>& params) {
    if (t2 < t1) t2 = t1;
    int32_t dur = t2 - t1;

    auto push = [&](Channel ch, int32_t st, int32_t et, float v1, float v2) {
        sp.chan_cmds[static_cast<size_t>(ch)].push_back(CompiledCmd{st, et, v1, v2, easing, ch, 0});
    };

    if (cmd_type == "M") {
        if (params.size() < 2) return;
        if (params.size() == 2) {
            float x = fast_atof(params[0]), y = fast_atof(params[1]);
            push(Channel::MoveX, t1, t2, x, x); push(Channel::MoveY, t1, t2, y, y);
        } else {
            for (size_t i = 0; i + 3 < params.size(); i += 2) {
                int32_t step = static_cast<int32_t>(i / 2);
                push(Channel::MoveX, t1 + step * dur, t1 + (step + 1) * dur, fast_atof(params[i]), fast_atof(params[i + 2]));
                push(Channel::MoveY, t1 + step * dur, t1 + (step + 1) * dur, fast_atof(params[i + 1]), fast_atof(params[i + 3]));
            }
        }
    } else if (cmd_type == "MX" || cmd_type == "MY" || cmd_type == "F" || cmd_type == "R" || cmd_type == "S") {
        if (params.empty()) return;
        Channel ch = Channel::Scale;
        if (cmd_type == "MX") ch = Channel::MoveX;
        else if (cmd_type == "MY") ch = Channel::MoveY;
        else if (cmd_type == "F") ch = Channel::Fade;
        else if (cmd_type == "R") ch = Channel::Rotate;

        if (params.size() == 1) {
            float v = fast_atof(params[0]); push(ch, t1, t2, v, v);
        } else {
            for (size_t i = 0; i + 1 < params.size(); ++i) {
                push(ch, t1 + static_cast<int32_t>(i) * dur, t1 + static_cast<int32_t>(i + 1) * dur, fast_atof(params[i]), fast_atof(params[i + 1]));
            }
        }
    } else if (cmd_type == "V") {
        if (params.size() < 2) return;
        if (params.size() == 2) {
            float sx = fast_atof(params[0]), sy = fast_atof(params[1]);
            push(Channel::VectorScaleX, t1, t2, sx, sx);
            push(Channel::VectorScaleY, t1, t2, sy, sy);
        } else {
            for (size_t i = 0; i + 3 < params.size(); i += 2) {
                int32_t step = static_cast<int32_t>(i / 2);
                push(Channel::VectorScaleX, t1 + step * dur, t1 + (step + 1) * dur, fast_atof(params[i]), fast_atof(params[i + 2]));
                push(Channel::VectorScaleY, t1 + step * dur, t1 + (step + 1) * dur, fast_atof(params[i + 1]), fast_atof(params[i + 3]));
            }
        }
    } else if (cmd_type == "C") {
        if (params.size() < 3) return;
        float r1 = fast_atof(params[0]) / 255.0f, g1 = fast_atof(params[1]) / 255.0f, b1 = fast_atof(params[2]) / 255.0f;
        float r2 = params.size() >= 6 ? fast_atof(params[3]) / 255.0f : r1;
        float g2 = params.size() >= 6 ? fast_atof(params[4]) / 255.0f : g1;
        float b2 = params.size() >= 6 ? fast_atof(params[5]) / 255.0f : b1;
        push(Channel::ColorR, t1, t2, r1, r2); push(Channel::ColorG, t1, t2, g1, g2); push(Channel::ColorB, t1, t2, b1, b2);
    } else if (cmd_type == "P" && !params.empty()) {
        std::string_view p = trim_sv(params[0]);
        Channel ch = (p == "A") ? Channel::ParameterAdditive : (p == "H" ? Channel::ParameterFlipH : Channel::ParameterFlipV);
        push(ch, t1, t2, 1.0f, (t1 == t2) ? 1.0f : 0.0f);
    }
}

struct RawLoopCmd { std::string cmd_type; uint8_t easing; int32_t rel_t1, rel_t2; std::vector<std::string> params; };

static void parse_sb_text(StoryboardContext& ctx, const std::string& content, std::vector<TempSprite>& temp_sprites) {
    std::istringstream stream(content);
    std::string line; std::string section;
    bool in_loop = false; int32_t loop_start = 0; int32_t loop_count = 0;
    std::vector<RawLoopCmd> current_loop_cmds; std::vector<std::string_view> parts; parts.reserve(16);

    auto flush_loop = [&]() {
        if (!in_loop || temp_sprites.empty() || current_loop_cmds.empty()) { in_loop = false; current_loop_cmds.clear(); return; }
        int32_t min_t = current_loop_cmds[0].rel_t1; int32_t max_t = current_loop_cmds[0].rel_t2;
        for (const auto& lc : current_loop_cmds) { min_t = std::min(min_t, lc.rel_t1); max_t = std::max(max_t, lc.rel_t2); }
        int32_t iteration_dur = std::max(1, max_t - min_t);
        int32_t safe_loops = std::clamp(loop_count, 1, 2000);

        for (int32_t iter = 0; iter < safe_loops; ++iter) {
            int32_t base_offset = loop_start + iter * iteration_dur;
            for (const auto& lc : current_loop_cmds) {
                std::vector<std::string_view> sv_params; sv_params.reserve(lc.params.size());
                for (const auto& s : lc.params) sv_params.push_back(s);
                emit_raw_cmd(temp_sprites.back(), lc.cmd_type, lc.easing, base_offset + lc.rel_t1, base_offset + lc.rel_t2, sv_params);
            }
        }
        in_loop = false; current_loop_cmds.clear();
    };

    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::string_view sv = trim_sv(line);
        if (sv.empty() || sv.starts_with("//")) continue;

        if (sv.front() == '[' && sv.back() == ']') { flush_loop(); section = std::string(sv); continue; }

        if (section == "[Variables]") {
            size_t eq = sv.find('=');
            if (eq != std::string_view::npos) {
                std::string key(trim_sv(sv.substr(0, eq)));
                if (!key.empty()) ctx.variables[key] = std::string(trim_sv(sv.substr(eq + 1)));
            }
            continue;
        }

        if (section != "[Events]") continue;
        if (line.find('$') != std::string::npos && !ctx.variables.empty()) {
            for (const auto& [k, v] : ctx.variables) {
                if (k.empty()) continue;
                size_t pos = 0; while ((pos = line.find(k, pos)) != std::string::npos) { line.replace(pos, k.length(), v); pos += v.length(); }
            }
        }

        size_t indent = 0; while (indent < line.size() && (line[indent] == ' ' || line[indent] == '_')) indent++;
        std::string_view clean_line = trim_sv(std::string_view(line).substr(indent));
        split_csv(clean_line, parts); if (parts.empty()) continue;

        if (indent == 0) {
            flush_loop();
            std::string_view obj_type = trim_sv(parts[0]);
            
            if (obj_type == "Sprite" || obj_type == "4") {
                if (parts.size() >= 6) {
                    TempSprite sp{};
                    sp.z_order = static_cast<uint32_t>(temp_sprites.size());
                    sp.layer = parse_layer(parts[1]); sp.origin = parse_origin(parts[2]);
                    sp.texture_id = ctx.get_or_add_tex(std::string(trim_sv(parts[3])));
                    sp.base_x = fast_atof(parts[4], 320.0f); sp.base_y = fast_atof(parts[5], 240.0f);
                    temp_sprites.push_back(std::move(sp));
                }
            } 
            else if (obj_type == "Animation" || obj_type == "6") {
                if (parts.size() >= 8) {
                    TempSprite sp{};
                    sp.z_order = static_cast<uint32_t>(temp_sprites.size());
                    sp.layer = parse_layer(parts[1]); sp.origin = parse_origin(parts[2]);
                    sp.base_x = fast_atof(parts[4], 320.0f); sp.base_y = fast_atof(parts[5], 240.0f);
                    
                    sp.frame_count = std::max(1, fast_atoi(parts[6], 1));
                    sp.frame_delay = fast_atof(parts[7], 0.0f);
                    sp.loop_type = (parts.size() >= 9 && trim_sv(parts[8]) == "LoopOnce") ? 1 : 0;
                    
                    std::string base_path = std::string(trim_sv(parts[3]));
                    sp.texture_id = ctx.get_or_add_tex(get_anim_frame_path(base_path, 0));
                    for (int i = 1; i < sp.frame_count; ++i) {
                        ctx.get_or_add_tex(get_anim_frame_path(base_path, i));
                    }
                    temp_sprites.push_back(std::move(sp));
                }
            }
        } else if (!temp_sprites.empty()) {
            std::string_view cmd = trim_sv(parts[0]);
            if (indent == 1 && cmd == "L" && parts.size() >= 3) {
                flush_loop(); in_loop = true;
                loop_start = fast_atoi(parts[1], 0); loop_count = fast_atoi(parts[2], 1);
            } else if (indent == 1 && cmd == "T") {
                flush_loop();
            } else if (parts.size() >= 4) {
                if (indent == 1 && in_loop) flush_loop();
                uint8_t easing = static_cast<uint8_t>(fast_atoi(parts[1], 0));
                int32_t t1 = fast_atoi(parts[2], 0);
                int32_t t2 = trim_sv(parts[3]).empty() ? t1 : fast_atoi(parts[3], t1);

                if (in_loop && indent >= 2) {
                    RawLoopCmd lc{std::string(cmd), easing, t1, t2, {}};
                    for (size_t i = 4; i < parts.size(); ++i) lc.params.emplace_back(trim_sv(parts[i]));
                    current_loop_cmds.push_back(std::move(lc));
                } else {
                    std::vector<std::string_view> params(parts.begin() + 4, parts.end());
                    emit_raw_cmd(temp_sprites.back(), cmd, easing, t1, t2, params);
                }
            }
        }
    }
    flush_loop();
}

static void compile_storyboard(StoryboardContext& ctx, std::vector<TempSprite>& temp_sprites) {
    ctx.sprites.reserve(temp_sprites.size());
    for (auto& tsp : temp_sprites) {
        CompiledSprite csp{};
        csp.z_order = tsp.z_order; csp.texture_id = tsp.texture_id;
        csp.frame_count = tsp.frame_count; csp.frame_delay = tsp.frame_delay; csp.loop_type = tsp.loop_type;
        csp.layer = tsp.layer; csp.origin = tsp.origin;
        csp.base_x = tsp.base_x; csp.base_y = tsp.base_y;

        int32_t min_t = INT32_MAX, max_t = INT32_MIN;
        bool has_any_cmd = false;

        for (size_t ch = 0; ch < static_cast<size_t>(Channel::COUNT); ++ch) {
            auto& vec = tsp.chan_cmds[ch];
            if (vec.empty()) continue;
            has_any_cmd = true;
            std::sort(vec.begin(), vec.end(), [](const CompiledCmd& a, const CompiledCmd& b) { return a.start_time < b.start_time; });
            min_t = std::min(min_t, vec.front().start_time);
            for (const auto& c : vec) max_t = std::max(max_t, c.end_time);
            csp.channels[ch].offset = static_cast<uint32_t>(ctx.commands.size());
            csp.channels[ch].count = static_cast<uint32_t>(vec.size());
            ctx.commands.insert(ctx.commands.end(), vec.begin(), vec.end());
        }

        if (!has_any_cmd) continue;
        csp.start_time = min_t; csp.end_time = max_t;
        ctx.sprites.push_back(csp);
    }
    ctx.out_buffer.reserve(ctx.sprites.size());
}

static inline float eval_channel(const CompiledCmd* cmds, uint32_t count, int32_t time, float default_val) {
    if (count == 0) return default_val;
    if (time <= cmds[0].start_time) return cmds[0].start_val;
    uint32_t lo = 0, hi = count;
    while (lo < hi) {
        uint32_t mid = (lo + hi) >> 1;
        if (cmds[mid].start_time <= time) lo = mid + 1; else hi = mid;
    }
    const CompiledCmd& active = cmds[lo - 1];
    if (time >= active.end_time || active.end_time <= active.start_time) return active.end_val;
    float progress = static_cast<float>(time - active.start_time) / static_cast<float>(active.end_time - active.start_time);
    return active.start_val + (active.end_val - active.start_val) * apply_easing(active.easing, progress);
}

extern "C" {

    StoryboardContext* SBLoadFromFiles(const char* osu_path, const char* osb_path) {
        auto* ctx = new StoryboardContext();
        std::vector<TempSprite> temp_sprites;
        auto load_file = [&](const char* p) {
            if (!p || p[0] == '\0') return;
            try {
                std::filesystem::path fp = std::filesystem::u8path(p);
                std::ifstream in(fp, std::ios::binary);
                if (!in) return;
                std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
                parse_sb_text(*ctx, content, temp_sprites);
            } catch (...) {}
        };
        load_file(osu_path);
        load_file(osb_path);
        compile_storyboard(*ctx, temp_sprites);
        return ctx;
    }

    const RenderInstance* SBAt(StoryboardContext* ctx, int32_t offset_ms, uint32_t* out_count) {
        if (!ctx) { *out_count = 0; return nullptr; }
        ctx->out_buffer.clear();
        const CompiledCmd* base_cmds = ctx->commands.data();

        for (const auto& sp : ctx->sprites) {
            if (offset_ms < sp.start_time || offset_ms > sp.end_time) continue;

            float alpha = eval_channel(base_cmds + sp.channels[static_cast<size_t>(Channel::Fade)].offset, sp.channels[static_cast<size_t>(Channel::Fade)].count, offset_ms, 1.0f);
            if (alpha <= 0.001f) continue;

            float base_scale = eval_channel(base_cmds + sp.channels[static_cast<size_t>(Channel::Scale)].offset, sp.channels[static_cast<size_t>(Channel::Scale)].count, offset_ms, 1.0f);
            float vsx = eval_channel(base_cmds + sp.channels[static_cast<size_t>(Channel::VectorScaleX)].offset, sp.channels[static_cast<size_t>(Channel::VectorScaleX)].count, offset_ms, 1.0f);
            float vsy = eval_channel(base_cmds + sp.channels[static_cast<size_t>(Channel::VectorScaleY)].offset, sp.channels[static_cast<size_t>(Channel::VectorScaleY)].count, offset_ms, 1.0f);
            float final_sx = base_scale * vsx;
            float final_sy = base_scale * vsy;
            if (std::abs(final_sx) <= 0.0001f || std::abs(final_sy) <= 0.0001f) continue;

            uint16_t tex_id = sp.texture_id;
            if (sp.frame_count > 1 && sp.frame_delay > 0.0f) {
                int32_t active_time = offset_ms - sp.start_time;
                if (active_time >= 0) {
                    int32_t frame = static_cast<int32_t>(active_time / sp.frame_delay);
                    if (sp.loop_type == 1) tex_id += std::min<uint16_t>(frame, static_cast<uint16_t>(sp.frame_count - 1));
                    else tex_id += (frame % sp.frame_count);
                }
            }

            uint8_t flags = 0;
            if (eval_channel(base_cmds + sp.channels[static_cast<size_t>(Channel::ParameterAdditive)].offset, sp.channels[static_cast<size_t>(Channel::ParameterAdditive)].count, offset_ms, 0.0f) > 0.5f) flags |= 1;
            if (eval_channel(base_cmds + sp.channels[static_cast<size_t>(Channel::ParameterFlipH)].offset, sp.channels[static_cast<size_t>(Channel::ParameterFlipH)].count, offset_ms, 0.0f) > 0.5f) flags |= 2;
            if (eval_channel(base_cmds + sp.channels[static_cast<size_t>(Channel::ParameterFlipV)].offset, sp.channels[static_cast<size_t>(Channel::ParameterFlipV)].count, offset_ms, 0.0f) > 0.5f) flags |= 4;

            ctx->out_buffer.push_back(RenderInstance{
                eval_channel(base_cmds + sp.channels[static_cast<size_t>(Channel::MoveX)].offset, sp.channels[static_cast<size_t>(Channel::MoveX)].count, offset_ms, sp.base_x),
                eval_channel(base_cmds + sp.channels[static_cast<size_t>(Channel::MoveY)].offset, sp.channels[static_cast<size_t>(Channel::MoveY)].count, offset_ms, sp.base_y),
                final_sx, final_sy,
                eval_channel(base_cmds + sp.channels[static_cast<size_t>(Channel::Rotate)].offset, sp.channels[static_cast<size_t>(Channel::Rotate)].count, offset_ms, 0.0f),
                alpha,
                eval_channel(base_cmds + sp.channels[static_cast<size_t>(Channel::ColorR)].offset, sp.channels[static_cast<size_t>(Channel::ColorR)].count, offset_ms, 1.0f),
                eval_channel(base_cmds + sp.channels[static_cast<size_t>(Channel::ColorG)].offset, sp.channels[static_cast<size_t>(Channel::ColorG)].count, offset_ms, 1.0f),
                eval_channel(base_cmds + sp.channels[static_cast<size_t>(Channel::ColorB)].offset, sp.channels[static_cast<size_t>(Channel::ColorB)].count, offset_ms, 1.0f),
                tex_id, sp.layer, sp.origin, flags, {0, 0, 0}
            });
        }
        *out_count = static_cast<uint32_t>(ctx->out_buffer.size());
        return ctx->out_buffer.data();
    }

    uint32_t SBGetTextureCount(StoryboardContext* ctx) { return ctx ? static_cast<uint32_t>(ctx->textures.size()) : 0; }
    const char* SBGetTexturePath(StoryboardContext* ctx, uint32_t index) { return (!ctx || index >= ctx->textures.size()) ? "" : ctx->textures[index].c_str(); }
    uint32_t SBGetTotalSprites(StoryboardContext* ctx) { return ctx ? static_cast<uint32_t>(ctx->sprites.size()) : 0; }
    void SBFree(StoryboardContext* ctx) { delete ctx; }
}

