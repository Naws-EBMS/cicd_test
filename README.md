# CI/CD Learning Project — Software *and* Embedded

A tiny, self-contained C project for learning **CI/CD with GitHub Actions**. One
shared codebase demonstrates both worlds:

| Layer | Lives in | CI workflow | "World" |
|-------|----------|-------------|---------|
| Portable logic (math, filters) | [`lib/`](lib/) | builds + unit-tested on a Linux runner | **Software** |
| Unit tests | [`tests/`](tests/) | `software-ci.yml` | **Software** |
| Bare-metal firmware | [`firmware/`](firmware/) | cross-compiled to ARM Cortex-M | **Embedded** |

The big idea: **keep your logic hardware-independent so you can test it on a PC,
and keep the hardware layer thin.** `lib/sensor.c` is compiled by *both* the host
tests and the firmware. That's what makes embedded code CI-friendly.

---

## 1. What is CI/CD, concretely?

- **CI (Continuous Integration)** — every push/PR automatically builds the code
  and runs checks (tests, linters, static analysis). The goal: catch breakage in
  minutes, not in code review or in the field.
- **CD (Continuous Delivery/Deployment)** — every green build is automatically
  turned into a deployable artifact (here: a versioned `.bin`/`.hex` attached to
  a GitHub Release). *Delivery* = ready to ship at the push of a button.
  *Deployment* = actually shipped automatically.

A **pipeline** is just a set of automated steps triggered by an event (a push, a
PR, a tag, a schedule, or a manual click).

## 2. The anatomy of a GitHub Actions pipeline

```
Event (push/PR/tag)  ──►  Workflow (.github/workflows/*.yml)
                              └─ Job (runs on a fresh runner / container)
                                   └─ Step (a shell command or an "action")
```

- **Workflow** = one `.yml` file. We have three: `software-ci`, `firmware-ci`,
  `release`.
- **Job** = a unit that runs on its own VM/container. Jobs run in **parallel** by
  default; use `needs:` to order them.
- **Step** = a command (`run:`) or a reusable **action** (`uses:`).
- **Runner** = the machine. GitHub-hosted (`ubuntu-24.04`) or self-hosted (your
  own box — needed for *hardware* testing, see below).

## 3. What can CI/CD *do*? (the menu)

Checks/stages you can automate — this repo shows the starred ones:

- ★ **Build** across multiple compilers/OSes (matrix)
- ★ **Unit tests** on the host
- ★ **Lint / formatting** (`clang-format`)
- ★ **Static analysis** (`cppcheck`; also clang-tidy, PVS-Studio, Coverity)
- ★ **Dynamic analysis** — Address/UB sanitizers
- ★ **Code coverage** (gcov/lcov) with uploaded reports
- ★ **Cross-compilation** to the target (ARM)
- ★ **Memory/size budget gate** (fail if firmware too big)
- ★ **Artifacts** — downloadable `.elf/.bin/.hex`
- ★ **Releases** — versioned deliverables on git tags
- Security scanning (CodeQL, dependency review)
- **Hardware-in-the-loop (HIL)** tests on a self-hosted runner with a real board
- **Emulation** (QEMU / Renode) to run firmware without hardware
- Auto-deploy / OTA firmware update, deploy to staging, notify Slack, etc.

## 4. Software vs Embedded — what's different?

| Topic | Software CI | Embedded CI |
|-------|-------------|-------------|
| Where tests run | directly on the runner | logic on host; on-target needs **emulator or real board** |
| Toolchain | preinstalled (`gcc`) | **cross-compiler** (`arm-none-eabi-gcc`), pin the version! |
| New concerns | — | **flash/RAM size budget**, timing, no OS, no `printf` |
| Reproducibility | usually fine | **critical** — pin the toolchain in a container |
| Running the build | trivial | host-test the portable core; emulate or use **HIL** for the rest |

This repo's `firmware-ci.yml` runs inside a **container** ([`Dockerfile`](Dockerfile))
precisely so the compiler version is fixed — see the reproducibility note in §5.

## 5. How CI/CD is optimised

See [`docs/CICD-GUIDE.md`](docs/CICD-GUIDE.md) for the full treatment. The
headlines, all demonstrated here:

1. **Caching** — restore dependencies/build outputs instead of rebuilding
   (`actions/cache`). Embedded bonus: `ccache` + cached toolchain.
2. **Parallelism & matrix** — independent jobs run concurrently; a matrix tests
   many configs at once. Use `fail-fast: false` to see all failures.
3. **Path filters** — only run the firmware pipeline when firmware changed.
4. **`concurrency` + `cancel-in-progress`** — kill stale runs when you push again.
5. **Right-sized triggers** — full matrix on `main`, lighter checks on PRs.
6. **Reproducible/containerized builds** — pin toolchains; prebuild & push the
   image to a registry so jobs start instantly.
7. **Fast feedback first** — cheap lint/format jobs fail in seconds before the
   expensive build runs.
8. **Pin actions to commit SHAs** — supply-chain safety + stable builds.

## 6. Try it / run it locally

You don't need any compiler on your host to run CI — that's the point. But to
experiment locally:

The project ships **two build systems side by side** so you can compare them —
plain **Make** (transparent, easy to read every flag) and **CMake** (what most
production C/C++ uses). Both produce identical results; pick whichever you want
to learn with. Build everything with no host toolchain via the container:

```bash
docker build -t cicd-dev .                                  # unified dev image
run() { docker run --rm -v "$PWD":/work -w /work cicd-dev bash -c "$1"; }

# --- Make ---
run "make test"                                             # host unit tests
run "make asan"                                             # ASan/UBSan
run "cd firmware && make"                                   # cross-compile firmware

# --- CMake (equivalent) ---
run "cmake -S . -B build-cmake -G Ninja && cmake --build build-cmake \
     && ctest --test-dir build-cmake --output-on-failure"   # host tests
run "cmake -S firmware -B firmware/build-cmake -G Ninja \
     -DCMAKE_TOOLCHAIN_FILE=/work/cmake/arm-none-eabi.cmake \
     && cmake --build firmware/build-cmake"                  # cross-compile firmware
```

**Make vs CMake — the CI barely changes.** The pipeline just swaps the build
command; every CI concept (caching, matrix, artifacts, size gate) is identical.
See [`CMakeLists.txt`](CMakeLists.txt), [`firmware/CMakeLists.txt`](firmware/CMakeLists.txt),
and the cross-compile [`cmake/arm-none-eabi.cmake`](cmake/arm-none-eabi.cmake)
toolchain file. Rule of thumb: **plain Make to *learn*, CMake to *ship*.**

## 7. Suggested learning path

1. Push this repo to GitHub → watch the three workflows run in the **Actions** tab.
2. Break a test on purpose → see the PR turn red.
3. Add a new function to `lib/sensor.c` + a test for it → watch coverage change.
4. Bump the firmware so it overflows flash → see the size gate fail.
5. `git tag v0.1.0 && git push --tags` → watch `release.yml` publish binaries.
6. Read [`docs/CICD-GUIDE.md`](docs/CICD-GUIDE.md) and try the exercises there
   (caching, GHCR-hosted image, QEMU emulation, a reusable workflow).

## Project layout

```
lib/        sensor.h/.c   — portable, hardware-free logic (shared)
tests/      test_sensor.c — host unit tests + tiny test framework
firmware/   main.c, startup.c, linker.ld, Makefile, CMakeLists.txt — bare-metal ARM app
cmake/      arm-none-eabi.cmake — CMake cross-compile toolchain file
Dockerfile                — unified dev image: host gcc+clang, ARM toolchain, cmake/ninja
Makefile / CMakeLists.txt — host build/test (two equivalent build systems)
.github/workflows/        — software-ci, firmware-ci, release
docs/CICD-GUIDE.md        — deeper dive: optimisation, HIL, emulation, exercises
```
