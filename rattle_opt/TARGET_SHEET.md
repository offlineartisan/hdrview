# Target Sheet: `wkjarosz/hdrview`

- **Upstream repo:** `https://github.com/wkjarosz/hdrview` (default branch: `master`, commit `0cb0560`)
- **Checkout dir:** `/home/offlineartisan/code/rattle-scratchpad/hdrview`
- **Root license:** `BSD-3-Clause` (`LICENSE.txt`)
- **Target file license:** `BSD-3-Clause` (`src/edit/filters.cpp:1-5`, `src/array2d.h:1-5`, `tests/test_filters.cpp:1-5`)
- **AI policy:** AI-friendly (`CLAUDE.md` present; only notes `dacap/clip` bans AI-co-authored contributions, so fixes to `clip` stay in HDRView).
- **CLA / DCO:** None detected.
- **Formatter:** `.clang-format` (4 spaces, 120 columns, Allman braces, Microsoft base style, `AlignConsecutive*`).
- **Compiler / flags (Linux Release default):** GCC 16.2.1, `-std=c++17 -O3 -DNDEBUG -fvisibility=hidden -Wall -Wextra -Wno-unused-parameter -pthread` (no `-march=native`, no `-ffast-math`).
- **Sanitizers:** ASan + UBSan (`-fsanitize=address,undefined -fno-omit-frame-pointer`).
- **Open overlapping PRs:** 1 open PR (`#268 Rewrite AI-written code comments under the writing rules`) — no overlap with `src/edit/filters.cpp` convolution logic.

## Target

- **File:** `src/edit/filters.cpp:108-178`
- **Symbol:** `convolve_separable(const Array2Df &src, const Box2i &region, const std::vector<float> &taps_x, const std::vector<float> &taps_y, AtomicProgress progress)`
- **Shipped callers:**
  - `gaussian_blurred` (`src/edit/filters.cpp:350-356`)
  - `unsharp_masked` (`src/edit/filters.cpp:425-445`, via `gaussian_blurred`)
  - `mip_level` (`src/edit/filters.cpp:566-610`, `MipFilter_Gaussian`)
- **Tests:** `tests/test_filters.cpp`, `tests/test_edit_commands.cpp`

## Optimization Plan

1. **Horizontal pass (`src/edit/filters.cpp:125-147`):**
   - Clamp `y` once per row (`src_row = src.data() + size_t(std::clamp(y, 0, src_h - 1)) * size_t(src_w)`).
   - Hoist `taps_x.empty()` out of the inner pixel loop.
   - Split each row into left clamped border `[0, i_in_begin)`, unclamped interior `[i_in_begin, i_in_end)` (direct raw row pointers), and right clamped border `[i_in_end, extent.x)`.
   - Use tap-outer accumulation on the interior so inner loop is contiguous unit-stride auto-vectorizable SIMD with exact sequential FP32 accumulation order.
2. **Vertical pass (`src/edit/filters.cpp:153-175`):**
   - Hoist `taps_y.empty()` out of the inner pixel loop (single `std::copy_n` per row).
   - Flip inner loops from pixel-outer / tap-inner (strided by `extent.x` per tap!) to tap-outer / pixel-inner (`for (int t = 0; t < ky; ++t) { const float w = taps_y[t]; for (int x = 0; x < extent.x; ++x) out_row[x] += w * in_row[x]; }`), turning every read and write into sequential unit-stride SIMD (preserving exact FP32 accumulation order since `out` is zero-initialized!).

## Numerical Contract Regime

- **Regime B** (exact IEEE-754 bit-for-bit `0 ULP` non-FMA parity for both `rattle_opt` and the C++ loop reordering at `-ffp-contract=off`), and we also verify parity under HDRView's default Release flags (`-O3 -DNDEBUG`, where GCC may contract FMA if enabled).
