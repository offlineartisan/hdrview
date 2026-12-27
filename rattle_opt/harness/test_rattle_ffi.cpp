// SPDX-License-Identifier: MIT
#include "hdrview_rattle.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>

static uint32_t bits(float f) {
    uint32_t u = 0;
    std::memcpy(&u, &f, sizeof(u));
    return u;
}

static bool same_bits_or_nan(float a, float b) {
    if (std::isnan(a) && std::isnan(b)) return true;
    return bits(a) == bits(b);
}

static std::vector<float> ref_horiz(const std::vector<float> &src, size_t w, const std::vector<float> &taps, size_t rx) {
    std::vector<float> dst(w, 0.f);
    for (size_t x = 0; x < w; ++x) {
        float acc = 0.f;
        for (size_t k = 0; k < 2 * rx + 1; ++k) {
            int ix = int(x) + int(k) - int(rx);
            ix = std::clamp(ix, 0, int(w) - 1);
            float prod = src[size_t(ix)] * taps[k];
            acc = acc + prod;
        }
        dst[x] = acc;
    }
    return dst;
}

static std::vector<float> ref_vert(const std::vector<float> &horiz, size_t w, size_t y, const std::vector<float> &taps, size_t ry) {
    std::vector<float> dst(w, 0.f);
    for (size_t x = 0; x < w; ++x) {
        float acc = 0.f;
        for (size_t k = 0; k < 2 * ry + 1; ++k) {
            float prod = horiz[(y + k) * w + x] * taps[k];
            acc = acc + prod;
        }
        dst[x] = acc;
    }
    return dst;
}

int main() {
    int checks = 0;
    const size_t widths[] = {1, 2, 3, 7, 8, 9, 15, 16, 17, 33, 127, 257};
    const size_t radii[] = {0, 1, 2, 3, 6, 12};

    for (size_t w : widths) {
        for (size_t r : radii) {
            std::vector<float> src(w), taps(2 * r + 1);
            for (size_t i = 0; i < w; ++i)
                src[i] = std::sin(0.37f * float(i)) * 10.f - 0.5f;
            if (w >= 4) {
                src[0] = -0.0f;
                src[1] = std::numeric_limits<float>::denorm_min() * 3.f;
                src[w - 1] = 1e-30f;
            }
            for (size_t k = 0; k <= 2 * r; ++k) {
                float d = float(int(k) - int(r));
                taps[k] = std::exp(-0.25f * d * d);
            }
            std::vector<float> db(w, -1.f), do_(w, -2.f);
            int rc1 = hdrview_conv_horiz_row_base(src.data(), src.size(), db.data(), db.size(), w, taps.data(), taps.size(), r);
            int rc2 = hdrview_conv_horiz_row_opt(src.data(), src.size(), do_.data(), do_.size(), w, taps.data(), taps.size(), r);
            if (rc1 != 0 || rc2 != 0) {
                std::fprintf(stderr, "FAIL horiz rc w=%zu r=%zu: %d %d\n", w, r, rc1, rc2);
                return 1;
            }
            auto rf = ref_horiz(src, w, taps, r);
            for (size_t i = 0; i < w; ++i) {
                if (!same_bits_or_nan(db[i], do_[i]) || !same_bits_or_nan(rf[i], do_[i])) {
                    std::fprintf(stderr, "FAIL horiz mismatch w=%zu r=%zu i=%zu ref=%08x base=%08x opt=%08x\n",
                                 w, r, i, bits(rf[i]), bits(db[i]), bits(do_[i]));
                    return 1;
                }
            }
            ++checks;

            // Vertical
            size_t rows = 2 * r + 3;
            std::vector<float> horiz(rows * w);
            for (size_t i = 0; i < horiz.size(); ++i)
                horiz[i] = std::cos(0.19f * float(i)) * 5.f + 0.1f;
            size_t y = 1;
            rc1 = hdrview_conv_vert_row_base(horiz.data(), horiz.size(), db.data(), db.size(), w, rows, y, taps.data(), taps.size(), r);
            rc2 = hdrview_conv_vert_row_opt(horiz.data(), horiz.size(), do_.data(), do_.size(), w, rows, y, taps.data(), taps.size(), r);
            if (rc1 != 0 || rc2 != 0) {
                std::fprintf(stderr, "FAIL vert rc w=%zu r=%zu: %d %d\n", w, r, rc1, rc2);
                return 1;
            }
            auto vrf = ref_vert(horiz, w, y, taps, r);
            for (size_t i = 0; i < w; ++i) {
                if (!same_bits_or_nan(db[i], do_[i]) || !same_bits_or_nan(vrf[i], do_[i])) {
                    std::fprintf(stderr, "FAIL vert mismatch w=%zu r=%zu i=%zu ref=%08x base=%08x opt=%08x\n",
                                 w, r, i, bits(vrf[i]), bits(db[i]), bits(do_[i]));
                    return 1;
                }
            }
            ++checks;
        }
    }
    // Special values check: NaN, Inf, -0
    {
        std::vector<float> src = {std::numeric_limits<float>::quiet_NaN(), 1.f, -0.f, std::numeric_limits<float>::infinity(), 2.f, 3.f, 4.f, 5.f, 6.f, 7.f};
        std::vector<float> taps = {0.25f, 0.5f, 0.25f};
        std::vector<float> db(src.size()), do_(src.size());
        int rc1 = hdrview_conv_horiz_row_base(src.data(), src.size(), db.data(), db.size(), src.size(), taps.data(), taps.size(), 1);
        int rc2 = hdrview_conv_horiz_row_opt(src.data(), src.size(), do_.data(), do_.size(), src.size(), taps.data(), taps.size(), 1);
        if (rc1 != 0 || rc2 != 0) return 1;
        for (size_t i = 0; i < src.size(); ++i) {
            if (!same_bits_or_nan(db[i], do_[i])) {
                std::fprintf(stderr, "FAIL special i=%zu base=%08x opt=%08x\n", i, bits(db[i]), bits(do_[i]));
                return 1;
            }
        }
        ++checks;
    }
    std::printf("PASS: %d FFI parity sweeps (0-ULP bit-exact across base, opt, and C++ -ffp-contract=off reference)\n", checks);
    return 0;
}
