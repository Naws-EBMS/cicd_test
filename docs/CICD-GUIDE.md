# CI/CD Deep Dive — Optimisation, Embedded Specifics & Exercises

A companion to the [README](../README.md). Read that first for the fundamentals.

---

## Part A — Optimising pipelines

CI/CD optimisation is about three things: **speed** (faster feedback), **cost**
(fewer runner minutes), and **trust** (catch real bugs, no flakiness).

### A1. Caching

Re-downloading/rebuilding the same things every run is the #1 time sink.

```yaml
- uses: actions/cache@v4
  with:
    path: build
    key: ${{ runner.os }}-${{ matrix.cc }}-${{ hashFiles('lib/**','tests/**') }}
    restore-keys: ${{ runner.os }}-${{ matrix.cc }}-
```

- `key` is an exact match. When inputs change (via `hashFiles`), the key changes
  and you get a fresh cache.
- `restore-keys` give a *partial* fallback — reuse the most recent compatible
  cache even on a miss.
- **Embedded extras:** cache the apt-installed toolchain, and use **`ccache`**
  to skip recompiling unchanged translation units (big win for large firmware).

### A2. Parallelism, matrices, and job dependencies

- Jobs run in parallel by default. Our `lint`, `test`, `sanitizers`, `coverage`
  jobs all run at once.
- A **matrix** multiplies one job over a set of configs:
  ```yaml
  strategy:
    fail-fast: false        # see ALL failures, not just the first
    matrix:
      cc: [gcc, clang]
      # could add: os: [ubuntu-24.04, macos-14], build_type: [debug, release]
  ```
- Use `needs:` to sequence (e.g. `release` *needs* a green `build`):
  ```yaml
  jobs:
    build: { ... }
    deploy:
      needs: build          # only runs if build succeeded
  ```

### A3. Don't run what you don't need

- **Path filters** (`on.push.paths`) — skip the firmware pipeline for a
  docs-only change. Already used in both CI workflows here.
- **`concurrency` + `cancel-in-progress`** — when you push twice quickly, cancel
  the obsolete run:
  ```yaml
  concurrency:
    group: firmware-${{ github.ref }}
    cancel-in-progress: true
  ```
- **Conditional steps** — `if: github.event_name == 'push'` to run heavy jobs
  only on `main`, lighter ones on PRs.

### A4. Fast feedback ordering

Put cheap checks (formatting, lint) where they fail in seconds, before the
expensive build/test. A 2-second `clang-format` failure beats waiting 10 minutes
for a build that was going to be rejected anyway.

### A5. Reproducible & containerized builds

- Pin the **runner image** (`ubuntu-24.04`, not `ubuntu-latest`) so a runner
  upgrade doesn't silently change your build.
- Pin the **toolchain** in a Docker image (see [`Dockerfile`](../Dockerfile)).
- **Prebuild the image once** and push to a registry, then reference it directly
  so jobs don't rebuild it every time:
  ```yaml
  jobs:
    build:
      container:
        image: ghcr.io/<you>/cicd-embedded:1.0   # toolchain already inside
  ```
- Pin **actions to a commit SHA** (`uses: actions/checkout@<sha>`) — a moving tag
  like `@v4` can change under you and is a supply-chain risk.

### A6. Self-hosted & larger runners

- **Self-hosted runners** — your own machine registered to the repo. Needed for
  **hardware-in-the-loop** (a real board on a bench) and for caching large
  toolchains locally. Tradeoff: you maintain/secure them.
- **Larger GitHub-hosted runners** — more CPU/RAM for heavy compiles; cost more
  per minute but can be cheaper overall if they cut wall-clock time.

### A7. Reusable workflows & composite actions

When you have many similar repos/boards, factor shared steps out:
- **Reusable workflow** (`on: workflow_call`) — call one workflow from another.
- **Composite action** — bundle several steps into one `uses:`.
This keeps a 10-board firmware org from copy-pasting YAML 10 times.

---

## Part B — Embedded-specific CI/CD

Desktop software runs on the runner. Firmware's target is a chip you don't have
in the cloud — so you split testing into three tiers:

### B1. Tier 1 — Host unit tests (fast, the bulk of your tests)
Compile the **portable logic** with the host compiler and test it like normal
software. This repo's `tests/` + `software-ci.yml` do exactly this. Aim to put
as much logic as possible here. This is why `sensor.c` has zero hardware deps.

### B2. Tier 2 — Build + static checks for the real target
Cross-compile with `arm-none-eabi-gcc` to prove the code *compiles for the chip*,
run `cppcheck`/clang-tidy, and **check the size budget**:
```
arm-none-eabi-size build/firmware.elf
   text    data     bss     dec     hex
    412       0    2080    2492     9bc
```
Fail the build if `text+data` exceeds your flash, or `data+bss` exceeds RAM.
(`firmware-ci.yml` prints this into the job summary.)

### B3. Tier 3 — Run the firmware
You can't plug a board into a GitHub-hosted runner, so:
- **Emulation** — run the `.elf` under **QEMU** (`qemu-system-arm -machine
  lm3s6965evp ...`) or **Renode** (great for multi-peripheral SoCs). Lets you run
  on-target tests in the cloud, no hardware.
- **Hardware-in-the-loop (HIL)** — a **self-hosted runner** next to a real board,
  flashing via OpenOCD/J-Link/pyOCD and asserting on UART/GPIO/logic-analyzer
  output. Highest fidelity, most setup.

### B4. Embedded gotchas CI helps with
- **Size creep** — gate on flash/RAM size (Tier 2).
- **Compiler drift** — pin the toolchain (containerize).
- **Map/symbol diffing** — diff the `.map` between builds to catch unexpected
  growth.
- **No `printf`/no OS** — your test harness asserts via host-side logic (Tier 1)
  or via on-target semihosting/UART (Tier 3).

---

## Part C — Exercises (do these in order)

1. **Green build:** push to GitHub, open the Actions tab, watch all three
   workflows. Find the firmware **size report** in the `firmware-ci` job summary.
2. **Red on purpose:** change an expected value in `tests/test_sensor.c`, open a
   PR, watch it fail. Fix it, watch it go green.
3. **Add coverage:** add a `sensor_min/max` function + tests; download the
   `coverage-info` artifact and confirm the new lines are covered.
4. **Trip the size gate:** add a large `const` array to `firmware/main.c`, and a
   step that fails if `text` > some small number. Watch the embedded build fail.
5. **Cache win:** add `ccache` to the firmware build and the Dockerfile; compare
   build times across two runs.
6. **Prebuilt image:** build the `Dockerfile`, push to **GHCR**, and switch
   `firmware-ci.yml`'s `container.image` to it. Note the time saved.
7. **Emulate:** add a job that installs QEMU and boots `firmware.elf`, asserting
   it doesn't crash. (Stretch: add a semihosting test.)
8. **Reusable workflow:** extract the firmware build into a `workflow_call`
   workflow and invoke it from both `firmware-ci` and `release`.

---

## Quick reference — files in this repo

| File | Teaches |
|------|---------|
| `.github/workflows/software-ci.yml` | triggers, path filters, concurrency, matrix, caching, sanitizers, coverage, artifacts |
| `.github/workflows/firmware-ci.yml` | containerized build, static analysis, cross-compile, size gate, job summary, binary artifacts |
| `.github/workflows/release.yml` | tag triggers, permissions, building deliverables, GitHub Releases |
| `Dockerfile` | pinned/reproducible embedded toolchain |
| `Makefile` / `firmware/Makefile` | host vs cross builds, coverage, asan |
| `lib/` vs `firmware/` | the portable-core / thin-hardware-layer split |
