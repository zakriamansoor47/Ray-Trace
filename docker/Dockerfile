FROM registry.gitlab.steamos.cloud/steamrt/sniper/sdk:latest

WORKDIR /app

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    g++ \
    cmake \
    ninja-build \
    git \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

RUN git config --system --add safe.directory '*'

RUN mkdir -p /opt/sdk \
    && git clone --depth=1 -b cs2 https://github.com/alliedmodders/s2sdk.git /opt/sdk/s2sdk \
    && git clone --depth=1 https://github.com/alliedmodders/metamod-source.git /opt/sdk/metamod-source

ENV S2SDK_PATH=/opt/sdk/s2sdk \
    MMS_PATH=/opt/sdk/metamod-source \
    S2SDKCS2=/opt/sdk/s2sdk \
    MMSOURCE_DEV=/opt/sdk/metamod-source

WORKDIR /app/source

COPY . /app/source

CMD ["bash", "-lc", "set -euo pipefail && cmake -S . -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DS2SDK_PATH=\"${S2SDK_PATH}\" -DMMS_PATH=\"${MMS_PATH}\" && cmake --build build-linux --parallel && strip --strip-unneeded build-linux/addons/RayTrace/bin/linuxsteamrt64/RayTrace.so && mkdir -p build/addons && cp -a build-linux/addons/. build/addons/"]
