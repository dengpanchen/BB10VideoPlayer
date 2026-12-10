#!/usr/bin/env bash
set -eo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/build/device"
IMAGE="docker.io/accupara/bbndk:latest"

TARGET="${1:-device}"
ACTION="${2:-all}"

if [[ "$TARGET" != "device" ]]; then
    echo "This project currently builds device (armle-v7) only." >&2
    exit 1
fi

mkdir -p "$BUILD_DIR"

if ! command -v docker &> /dev/null; then
    echo "Error: docker not found on host." >&2
    exit 1
fi

echo "=== Building BB10VideoPlayer (armle-v7) with $IMAGE ==="

docker run --rm --platform=linux/amd64 \
    --user "$(id -u):$(id -g)" \
    -e HOME=/tmp \
    --tmpfs /tmp:rw,exec,size=1024m,mode=1777 \
    -v "$SCRIPT_DIR:/project:ro" \
    -v "$BUILD_DIR:/output:rw" \
    --entrypoint /bin/bash "$IMAGE" -c "
set -eo pipefail
export QNX_CONFIGURATION=/tmp/qnx
mkdir -p \"\$QNX_CONFIGURATION\"
export MAKEFLAGS=\"-I\$QNX_TARGET/usr/include\"
export CPUVARDIR=armle-v7

mkdir -p /tmp/workspace
cp -R /project/src /tmp/workspace/
cp -R /project/assets /tmp/workspace/
cp /project/BB10VideoPlayer.pro /tmp/workspace/
cp /project/bar-descriptor.xml /tmp/workspace/
cp /project/icon.png /tmp/workspace/
cd /tmp/workspace

if [[ \"$ACTION\" == \"build\" || \"$ACTION\" == \"all\" ]]; then
    echo '--> Running qmake...'
    qmake -spec blackberry-armv7le-qcc BB10VideoPlayer.pro \
        \"CONFIG+=device\" \
        \"CONFIG+=debug\" \
        \"CONFIG-=release\" \
        \"QMAKE_CXXFLAGS_DEBUG+=-O2\" \
        \"QMAKE_CFLAGS_DEBUG+=-O2\" \
        \"DEFINES+=QT_NO_DEBUG\"
    echo '--> Compiling...'
    make -j\$(nproc || echo 4)
    cp o.le-v7-g/BB10VideoPlayer /output/BB10VideoPlayer
    echo '--> Binary copied to /output/BB10VideoPlayer'
fi

if [[ \"$ACTION\" == \"package\" || \"$ACTION\" == \"all\" ]]; then
    echo '--> Packaging BAR...'
    cp /output/BB10VideoPlayer /tmp/workspace/
    blackberry-nativepackager -package BB10VideoPlayer-unsigned.bar \\
        -devMode \\
        -platformVersion 10.2.0.0 \\
        -configuration Device-Debug \\
        bar-descriptor.xml
    cp BB10VideoPlayer-unsigned.bar /output/
    echo '--> BAR copied to /output/BB10VideoPlayer-unsigned.bar'
fi

echo '=== Build successful! ==='
"

echo "Artifacts are ready in $BUILD_DIR:"
ls -lh "$BUILD_DIR"
