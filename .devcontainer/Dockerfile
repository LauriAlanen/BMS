FROM mcr.microsoft.com/vscode/devcontainers/base:ubuntu-22.04

RUN apt update && export DEBIAN_FRONTEND=noninteractive \
    && apt install -y --no-install-recommends \
    build-essential \
    cmake \
    usbutils \
    python3 \
    python3-pip \
    python3-serial \
    ninja-build \
    openocd \
    stlink-tools \
    gcc-arm-none-eabi \
    binutils-arm-none-eabi \
    libnewlib-arm-none-eabi \
    clang-tidy \
    clangd \
    clang-format\
    git-lfs \
    minicom \
    gdb-multiarch

RUN apt autoremove -y && apt clean -y