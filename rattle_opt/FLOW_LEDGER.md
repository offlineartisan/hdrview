# Flow Ledger: `wkjarosz/hdrview`

## Step 1: Target & Baseline
- Upstream: `https://github.com/wkjarosz/hdrview`, base `master` (`0cb0560`), license `BSD-3-Clause`, no CLA/DCO, AI-friendly (`CLAUDE.md`).
- Target: `src/edit/filters.cpp:108-178` (`convolve_separable`).
- Callers: `gaussian_blurred` (`filters.cpp:355`), `unsharp_masked` (`filters.cpp:428`), `mip_level` (`filters.cpp:596`).
- Open PRs checked: `#268 Rewrite AI-written code comments under the writing rules` (no overlap).
- Baseline standalone Release compile (`g++ 16.2.1 -std=c++17 -O3 -DNDEBUG -fvisibility=hidden -Wall -Wextra -Wno-unused-parameter -pthread`), pinned to CPU 0 (`taskset -c 0`), 20 rounds after 3 warmup:
  - `1024x1024_s2`: med 318.134 ms, min 118.668 ms, digest `0c2341ce4f9621d5`
  - `1024x1024_s4`: med 551.354 ms, min 423.394 ms, digest `50fb0685279dfbb1`
  - `1920x1080_s3`: med 410.147 ms, min 204.525 ms, digest `3381cbb01481ca64`
  - `2048x2048_s2`: med 580.609 ms, min 361.393 ms, digest `2627e97858038ac2`
  - `2048x2048_s4`: med 1455.187 ms, min 981.498 ms, digest `459994290d0df03b`
  - `mip_2048->1024`: med 756.426 ms, min 362.522 ms, digest `6332e564767b22fe`

## Step 2: Portable Rattle Proofs (`rattle_opt/`)
- Reused `@rattle_dsp_proofs//dsp_core`: `fir_mac32`, `fir_mac_f32x8`, `load_f32x8`, `store_f32x8`, `clane_f32`, `lane_f32`, `zero32`, `Canon`, `GridIndex::idx2d_lt`, `SimdLanes::{elem_lane_f32_rec, splat_lane_eq}`.
- `//base:hdrview_base_test`: PASSED (0 axioms, 0 `unsafe`, `#![total]`, `proved = True`).
  - `clamp_coord_u`, `conv_horiz_row_base`, `conv_vert_row_base`.
- `//opt:hdrview_opt_test`: PASSED (0 axioms, 0 `unsafe`, `#![total]`, `proved = True`).
  - `clamp_interior_eq`, `conv_horiz_int_eq_clamped` (0-ULP bit-exact interior equivalence).
  - `conv_horiz_row_opt` (split left/right clamped borders + unclamped interior tap-outer AVX2 `f32x8`).
  - `conv_vert_row_opt` (row-major tap-outer sequential AVX2 `f32x8`, proved bit-exact `0 ULP` vs column-strided `conv_vert_row_base`).
- `//:hdrview_bridge` & `//:libhdrview_rattle.so`: BUILT (`objdump -d`: 164 `ymm` instructions, 0 `ud2` in hot loops).
- Duplicate check (`dup_scan.py --min 2 --extra rattle_opt`): 0 duplicates of `dsp_core`.
- Rattle planted-bug check: corrupted `let s_off = x + kt - rx;` -> `let s_off = x + kt;` in `opt/src/lib.rt` -> `bazel test //opt:hdrview_opt_test` failed (`PLANTED_BUG_EXIT=1`, `load_f32x8-xv-requires` & `omega` counterexample). Restored -> PASSED.
- Direct FFI parity harness (`rattle_opt/harness/test_rattle_ffi.cpp`): PASS 145/145 sweeps (0-ULP bit-exact across `base`, `opt`, and C++ `-ffp-contract=off` reference, including NaN, Inf, `-0.0`, subnormals, `w < 2*r+1`, `w = 1`, `r = 0`, odd widths up to `257`).
