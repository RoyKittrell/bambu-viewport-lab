# Bambu Studio viewport experiments for macOS

Can a camera update reach the next frame sooner when macOS is too busy to deliver an idle event? These independent source patches and measurements are for review. Feedback from other Macs, especially on sustained camera movement, is welcome in [Issues](https://github.com/RoyKittrell/bambu-viewport-lab/issues).

The upstream canvas normally redraws on idle. It already arms a 16 ms timer as a backup. The [scheduling patch](patches/schedule.patch) requests a single earlier wake-up after an eligible Prepare camera rotation or pan. Additional updates share the pending deadline. Idle can still redraw first and cancel the timer. The regular fallback cadence resumes after the early callback.

## What changed in the test

Three runs on one Apple M1 Max, with a 1,817,644-triangle STL and a 2558 × 1992 viewport. Each cell is a median across 120 camera updates. Times start immediately before the camera rotation. Handoff ends when SwapBuffers returns.

| Condition | Default to draw | Early to draw | Default to handoff | Early to handoff |
|---|---:|---:|---:|---:|
| Normal idle processing | 1.154 ms | 1.235 ms | 9.065 ms | 8.079 ms |
| Idle callback deliberately suppressed | 17.037 ms | 1.327 ms | 24.580 ms | 8.480 ms |

**The 16.10 ms handoff saving applies to the simulated fallback condition.** Every normal update reached rendering before the timer fired. The normal run gives no clear evidence of a scheduling improvement. The test does not establish how often idle starvation occurs, measure physical input-to-display latency, or show a general FPS increase.

The test used a local arm64 Release build with other performance changes held constant in both modes. The comparison runs inside a single process. The patches here target [BambuStudio 02.09.02.65](https://github.com/bambulab/BambuStudio/commit/7aff212e8ab491fb29065973e65de5e5fe0918b8). The standalone patches were checked for clean application to that revision. The complete upstream application with only these patches has not been separately benchmarked.

## Reproduce

Use a clean source checkout at the linked revision for each experiment. From its root, with this repository cloned alongside it, choose **one** of these patches.

- `git apply ../bambu-viewport-lab/patches/schedule.patch` adds the scheduling change without instrumentation.
- `git apply ../bambu-viewport-lab/patches/measure.patch` includes the change and the test harness. Use this for measurements.

Follow the [upstream macOS build instructions](https://github.com/bambulab/BambuStudio/blob/7aff212e8ab491fb29065973e65de5e5fe0918b8/doc/How%20to%20build%20-%20Mac%20OS.md). Test with an isolated profile and a disposable project. In the diagnostic build, open a model in Prepare, then choose **Help → Measure camera scheduling** and leave the window untouched for about eight seconds. The test restores the camera and writes camera-probe.csv to the Studio data directory, replacing the previous run. Copy it before repeating.

The probe requests a rotation every 50 ms, waiting for any previous frame to finish. Each group of four uses default, early, early, default scheduling. Groups alternate normal idle and suppression of the canvas idle handler only while the update is pending. The latter exercises the actual fallback timer, without needing a busy embedded browser. This is a controlled camera test. Automated mouse drags did not produce usable camera event traces. Continuous drag performance, energy use and high-refresh displays still need testing.

From this repository run `python3 summarize.py results/run*.csv` to check the published measurements, or supply your own CSV paths. The script reports medians and nearest-rank p95 values and rejects incomplete runs. The timer column records whether the fallback callback ran before the sampled frame completed.

## Other independent patches

- [Mouse ray calculation](patches/ray.patch) shares a camera matrix inverse between the near and far points. Across [ten microbenchmark runs](results/rays.csv), median computation time fell from 80.58 to 42.11 ns per ray. The test checks 10,000 inputs, including perspective and orthographic projections. This is a calculation-level result.
- [Passive overlay hover](patches/hover.patch) lets the idle path handle eligible pointer movement instead of immediately drawing again. Please check tooltips, picking and active gizmos before relying on it.

To run the ray test, apply ray.patch to a clean upstream checkout and run these commands from that checkout.

```sh
clang++ -std=gnu++17 -O3 -DNDEBUG -mcpu=native -Isrc/slic3r/GUI -Isrc/libigl -isystem src/eigen ../bambu-viewport-lab/ray_test.cpp -o ray_test
./ray_test
```

When reporting results, include Mac model, macOS version, display refresh rate, viewport size, approximate triangle count and whether you had opened Filament Manager. Please exclude account details, printer identifiers and private models.

Unofficial research project. No affiliation with Bambu Lab. Based on Bambu Studio and its contributors’ work. Changes to the upstream canvas and diagnostic menu are dated 23 December 2026. Distributed under the [GNU Affero General Public License v3](LICENSE).
