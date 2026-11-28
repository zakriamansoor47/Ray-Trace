#!/bin/bash
set -e

SDK=/opt/sdk

mkdir -p "$SDK"
git config --global --add safe.directory '*' 2>/dev/null || true

echo "=== Updating S2SDK (cs2) ==="

if [ ! -d "$SDK/s2sdk/.git" ]; then
    git clone \
      --branch cs2 \
      https://github.com/alliedmodders/s2sdk \
      "$SDK/s2sdk"
else
    cd "$SDK/s2sdk"
    git pull --ff-only
fi


echo "=== Updating Metamod ==="

if [ ! -d "$SDK/metamod-source/.git" ]; then
    git clone --recursive \
      https://github.com/alliedmodders/metamod-source \
      "$SDK/metamod-source"
else
    cd "$SDK/metamod-source"
    git pull --ff-only
    git submodule update --init --recursive
fi

chmod +x "$SDK/s2sdk/devtools/bin/linux/protoc"

export S2SDK_PATH="/opt/sdk/s2sdk"
export S2SDKCS2="/opt/sdk/s2sdk"
export MMS_PATH="/opt/sdk/metamod-source"
export MMSOURCE_DEV="/opt/sdk/metamod-source"

echo "Using S2SDK_PATH=$S2SDK_PATH"
echo "Using MMS_PATH=$MMS_PATH"
echo "=== SDK ready ==="

### --- Build ---------------------------------------------------------------

cd /app/source

echo "=== Starting build ==="

rm -rf build
mkdir build
cd build

cmake .. -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=gcc \
  -DCMAKE_CXX_COMPILER=g++ \
  -DS2SDK_PATH="$S2SDK_PATH" \
  -DMMS_PATH="$MMS_PATH"

echo "=== Building with GCC | Release | All ==="
cmake --build . -j"$(nproc)"

echo "=== Done Building ==="
