FROM ubuntu:24.04

ARG DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install --yes --no-install-recommends \
    build-essential \
    ca-certificates \
    ccache \
    clang \
    cmake \
    gdb \
    git \
    libasound2-dev \
    libgl1-mesa-dev \
    libglu1-mesa-dev \
    libpulse-dev \
    libsdl2-dev \
    libx11-dev \
    libxcursor-dev \
    libxi-dev \
    libxinerama-dev \
    libxrandr-dev \
    ninja-build \
    pkg-config \
    xauth \
  && rm -rf /var/lib/apt/lists/*

RUN mkdir -p /tmp/dev-home /tmp/ccache \
  && chmod 1777 /tmp/dev-home /tmp/ccache

ENV CCACHE_DIR=/tmp/ccache
ENV PATH=/usr/lib/ccache:${PATH}
ENV HOME=/tmp/dev-home

WORKDIR /workspace

CMD ["/bin/bash"]
