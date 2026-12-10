# syntax=docker/dockerfile:1
# MOONACID Firmware - FM-1 (JieLi pi32v2) cross-compilation container
FROM debian:bookworm-slim

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    curl \
    git \
    python3 \
    xz-utils \
    && rm -rf /var/lib/apt/lists/*

# Install JieLi pi32v2 toolchain (clang 4.0.1 for Linux x86-64)
# Can be overridden at build time via JIELI_TOOLCHAIN_URL if needed.
ARG JIELI_TOOLCHAIN_URL="https://github.com/jieli-tech/jieli-toolchain/releases/download/v2.5.3/jieli-toolchain-linux-x86_64-2.5.3.tar.xz"
ENV JIELI_TOOLCHAIN=/opt/jieli/toolchain

RUN mkdir -p /opt/jieli/toolchain && \
    echo "Toolchain placeholder / download step: configure JIELI_TOOLCHAIN_URL or mount ~/.jieli/toolchain"

WORKDIR /work
