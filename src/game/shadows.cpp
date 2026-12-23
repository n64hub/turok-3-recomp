// The characters' shadows, held whole. The game draws one in two steps (func_0025C300, in us.toml): the character as a
// silhouette, seen along the light, into a 128x128 8-bit image, then that image on a flat square on the floor
// (func_0025CD7C). Both take their place from the character's own position (its +0x8) and their size from one scale,
// 0.005: a window 200 units wide, 50 below the position and 150 above it in the light's view. The console cuts off what
// is outside it. A mutant's stride already reaches past its side, and a death throws the body up to 300 units away from
// a position that stays where the character stood: its shadow lost the limbs or the trunk along a straight line, or all
// of it, while the body still lay there.
//
// Here the window follows the body. Once the silhouette's display list is written, its vertices are taken through its
// matrices as the RSP will; when they stick out, the window moves by the least that holds them, and widens only when the
// body is larger than it. The silhouette's matrix gets the window's new place and scale, and the square on the floor the
// same. A shadow that fits is drawn as the game draws it, and one that starts to stick out moves on from there without a
// jump, since both changes start from none.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "recomp.h"

namespace {
    constexpr uint32_t kDisplayListHead = 0x80138230;
    constexpr uint32_t kRdramSize = 0x800000;

    // The window in the silhouette's normalized coordinates (the viewport is 256 pixels tall and wide around (64, 96)),
    // two of the image's texels in from each side.
    constexpr float kMargin = 2.0f / 128.0f;
    constexpr float kLeft = -0.5f + kMargin, kRight = 0.5f - kMargin;
    constexpr float kBottom = -0.25f + kMargin, kTop = 0.75f - kMargin;
    // The widest the window gets is 2.5 times the game's: the image has no more texels to give a larger one.
    constexpr float kMinScale = 0.4f;

    constexpr int kMaxCommands = 20000;
    constexpr int kMaxDepth = 8;

    struct Matrix {
        std::array<std::array<float, 4>, 4> m;
    };

    // One shadow at a time, on the game's own thread.
    uint32_t list_start = 0;
    uint32_t light_matrix = 0;
    bool moved = false;

    uint32_t read_word(uint8_t* rdram, uint32_t address) {
        return (uint32_t)MEM_W(0, (gpr)(int32_t)address);
    }

    float read_float(uint8_t* rdram, uint32_t address) {
        uint32_t bits = read_word(rdram, address);
        float value;
        std::memcpy(&value, &bits, sizeof(value));
        return value;
    }

    void write_float(uint8_t* rdram, uint32_t address, float value) {
        uint32_t bits;
        std::memcpy(&bits, &value, sizeof(bits));
        MEM_W(0, (gpr)(int32_t)address) = (int32_t)bits;
    }

    bool in_rdram(uint32_t address, uint32_t size) {
        return address >= 0x80000000 && address < 0x80000000 + kRdramSize - size;
    }

    // The RSP's matrices: 16 whole halves, then the 16 fractions.
    float read_fixed(uint8_t* rdram, uint32_t matrix, int row, int col) {
        uint32_t at = matrix + (row * 4 + col) * 2;
        return (float)MEM_H(0, (gpr)(int32_t)at) + (float)MEM_HU(0x20, (gpr)(int32_t)at) / 65536.0f;
    }

    float write_fixed(uint8_t* rdram, uint32_t matrix, int row, int col, float value) {
        int32_t fixed = (int32_t)std::lround((double)value * 65536.0);
        uint32_t at = matrix + (row * 4 + col) * 2;
        MEM_H(0, (gpr)(int32_t)at) = (int16_t)(fixed >> 16);
        MEM_H(0x20, (gpr)(int32_t)at) = (int16_t)(fixed & 0xFFFF);
        return (float)fixed / 65536.0f;
    }

    Matrix read_matrix(uint8_t* rdram, uint32_t matrix) {
        Matrix out;
        for (int row = 0; row < 4; row++) {
            for (int col = 0; col < 4; col++) {
                out.m[row][col] = read_fixed(rdram, matrix, row, col);
            }
        }
        return out;
    }

    Matrix multiply(const Matrix& a, const Matrix& b) {
        Matrix out;
        for (int row = 0; row < 4; row++) {
            for (int col = 0; col < 4; col++) {
                out.m[row][col] = a.m[row][0] * b.m[0][col] + a.m[row][1] * b.m[1][col] + a.m[row][2] * b.m[2][col] +
                    a.m[row][3] * b.m[3][col];
            }
        }
        return out;
    }

    // Where the silhouette's vertices fall in the light's view: its display list (F3DEX2) followed as the RSP will, for
    // its matrices, segments, vertices and the lists it calls.
    struct Silhouette {
        uint8_t* rdram;
        uint32_t end;
        Matrix light;
        Matrix model{};
        Matrix both{};
        std::array<uint32_t, 16> segments{};
        int commands = 0;
        bool whole = true;
        float left = INFINITY, right = -INFINITY, bottom = INFINITY, top = -INFINITY;

        uint32_t address(uint32_t segmented) const {
            uint32_t segment = segmented >> 24;
            return segment < 16 ? segments[segment] + (segmented & 0xFFFFFF) : segmented;
        }

        void vertices(uint32_t at, uint32_t count) {
            if (!in_rdram(at, count * 16)) {
                whole = false;
                return;
            }
            for (uint32_t i = 0; i < count; i++, at += 16) {
                float x = MEM_H(0, (gpr)(int32_t)at), y = MEM_H(2, (gpr)(int32_t)at), z = MEM_H(4, (gpr)(int32_t)at);
                float across = x * both.m[0][0] + y * both.m[1][0] + z * both.m[2][0] + both.m[3][0];
                float up = x * both.m[0][1] + y * both.m[1][1] + z * both.m[2][1] + both.m[3][1];
                left = std::min(left, across);
                right = std::max(right, across);
                bottom = std::min(bottom, up);
                top = std::max(top, up);
            }
        }

        void follow(uint32_t at, int depth) {
            while (at != end) {
                if (depth > kMaxDepth || ++commands > kMaxCommands || !in_rdram(at, 8)) {
                    whole = false;
                    return;
                }
                uint32_t w0 = read_word(rdram, at), w1 = read_word(rdram, at + 4);
                at += 8;
                switch (w0 >> 24) {
                case 0x01: // G_VTX
                    vertices(address(w1), (w0 >> 12) & 0xFF);
                    break;
                case 0xDA: // G_MTX: the projection is the light's, known already
                    if ((w0 & 4) == 0) {
                        uint32_t matrix = address(w1);
                        if (!in_rdram(matrix, 64)) {
                            whole = false;
                            return;
                        }
                        model = (w0 & 2) ? read_matrix(rdram, matrix) : multiply(read_matrix(rdram, matrix), model);
                        both = multiply(model, light);
                    }
                    break;
                case 0xDB: // G_MOVEWORD, of a segment
                    if (((w0 >> 16) & 0xFF) == 0x06) {
                        segments[((w0 & 0xFFFF) / 4) & 15] = w1;
                    }
                    break;
                case 0xDE: // G_DL: a call, or a jump
                    if ((w0 >> 16) & 1) {
                        at = address(w1);
                    }
                    else {
                        follow(address(w1), depth + 1);
                    }
                    break;
                case 0xDF: // G_ENDDL
                    return;
                }
            }
        }
    };
}

// The light's matrix (matrix, in the RSP's form) is made and its command is the next one written.
extern "C" void t3_shadow_begin(uint8_t* rdram, uint32_t matrix) {
    light_matrix = matrix;
    list_start = read_word(rdram, kDisplayListHead);
}

// The silhouette's list is written. position is the character's (three floats), eye the point the light looks from,
// and scale the game's own, which the return value replaces: the new position and eye are written at new_position and
// new_eye.
extern "C" float t3_shadow_fit(uint8_t* rdram, uint32_t position, uint32_t eye, float scale, uint32_t new_position,
    uint32_t new_eye) {
    moved = false;
    Silhouette body{ rdram, read_word(rdram, kDisplayListHead), read_matrix(rdram, light_matrix) };
    body.follow(list_start, 0);
    if (!body.whole || !(body.left <= body.right)) {
        return scale;
    }
    if (body.left >= kLeft && body.right <= kRight && body.bottom >= kBottom && body.top <= kTop) {
        return scale;
    }

    // The scale first, about the position, then the least move that brings the body inside.
    float size = std::max(body.right - body.left, body.top - body.bottom);
    float shrink = std::clamp((kRight - kLeft) / size, kMinScale, 1.0f);
    auto move = [shrink](float low, float high, float window_low, float window_high) {
        low *= shrink;
        high *= shrink;
        if (high - low > window_high - window_low) {
            return (window_low + window_high - low - high) / 2.0f;
        }
        return std::max(window_low - low, 0.0f) + std::min(window_high - high, 0.0f);
    };
    float across = move(body.left, body.right, kLeft, kRight);
    float up = move(body.bottom, body.top, kBottom, kTop);

    // The step on the floor (x and z) that moves the picture so.
    const auto& light = body.light.m;
    float det = light[0][0] * light[2][1] - light[0][1] * light[2][0];
    if (std::abs(det) < 0.1f * scale * scale) {
        return scale;
    }
    float u = -across / shrink, v = -up / shrink;
    float step_x = (u * light[2][1] - v * light[2][0]) / det;
    float step_z = (v * light[0][0] - u * light[0][1]) / det;

    std::array<float, 3> at, from;
    for (uint32_t i = 0; i < 3; i++) {
        at[i] = read_float(rdram, position + i * 4);
        from[i] = read_float(rdram, eye + i * 4);
    }

    // The matrix's rows are scaled, and its last one puts the position where the old matrix and the move say. The rows
    // are a few hundred 65536ths, so a position thousands of units out would show the rounding of each as a jump.
    for (int col = 0; col < 2; col++) {
        double was = light[3][col], now = 0.0;
        for (int row = 0; row < 3; row++) {
            was += (double)at[row] * light[row][col];
            now += (double)at[row] * write_fixed(rdram, light_matrix, row, col, light[row][col] * shrink);
        }
        write_fixed(rdram, light_matrix, 3, col, (float)(was * shrink + (col == 0 ? across : up) - now));
    }

    const std::array<float, 3> step = { step_x, 0.0f, step_z };
    for (uint32_t i = 0; i < 3; i++) {
        write_float(rdram, new_position + i * 4, at[i] + step[i]);
        write_float(rdram, new_eye + i * 4, from[i] + step[i]);
    }
    moved = true;
    return scale * shrink;
}

// Whether the shadow being drawn takes the new position and eye.
extern "C" int t3_shadow_moved() {
    return moved;
}
