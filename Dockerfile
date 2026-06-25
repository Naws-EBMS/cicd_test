# Unified dev/build environment — one image that builds BOTH sides locally.
#
# Why a container? Two reasons, weighted differently per side:
#   * Embedded: arm-none-eabi-gcc 13.x vs 10.x produce different code size and
#     can differ in behaviour, so pinning the version is essential.
#   * Software (host tests): version matters less — but a single image gives you
#     local/CI parity and one source of truth for the whole toolchain.
#
# So this image carries host compilers (gcc + clang), the ARM cross-compiler,
# and the analysis tools. CI may still run the *software* matrix on hosted
# runners (native gcc/clang, faster) — see the note in software-ci.yml.
#
# Build it:   docker build -t cicd-dev .
# Host tests: docker run --rm -v "$PWD":/work -w /work cicd-dev make test
# Firmware:   docker run --rm -v "$PWD":/work -w /work/firmware cicd-dev make
#
# For *fully* reproducible builds, pin ubuntu by @sha256 digest below.
FROM ubuntu:24.04

# DEBIAN_FRONTEND avoids interactive tzdata prompts during apt install.
ENV DEBIAN_FRONTEND=noninteractive

# apt versions are stable within an Ubuntu release; for stricter pinning swap
# the ARM packages for the official tarball from developer.arm.com + checksum.
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential \
        clang \
        cmake \
        ninja-build \
        lcov \
        gcc-arm-none-eabi \
        binutils-arm-none-eabi \
        libnewlib-arm-none-eabi \
        make \
        cppcheck \
        clang-format \
    && rm -rf /var/lib/apt/lists/*

# Record toolchain versions into the image for traceability.
RUN { gcc --version | head -1; arm-none-eabi-gcc --version | head -1; } \
        > /toolchain-version.txt

WORKDIR /work
