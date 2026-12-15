#!/bin/bash
set -euo pipefail

# Standalone build script for Suruzan Kernel (alioth / HyperOS)
TOOLCHAIN_BIN="${TOOLCHAIN_BIN:-$HOME/zyc-clang/bin}"
DEFCONFIG="${1:-suruzan_alioth_defconfig}"
ENABLE_KSU="${2:-true}"

if [ ! -d "${TOOLCHAIN_BIN}" ]; then
    echo "Error: Clang toolchain not found at ${TOOLCHAIN_BIN}"
    exit 1
fi

export PATH="${TOOLCHAIN_BIN}:/usr/lib/ccache:${PATH}"
export ARCH=arm64
export SUBARCH=arm64
export KBUILD_BUILD_USER="${KBUILD_BUILD_USER:-fuxilover}"
export KBUILD_BUILD_HOST="${KBUILD_BUILD_HOST:-suruzan}"

MAKE_OPTS=(
    O=out
    ARCH=arm64
    SUBARCH=arm64
    LLVM=1
    LLVM_IAS=1
    CC="ccache clang"
    HOSTCC="ccache clang"
    CROSS_COMPILE=aarch64-linux-gnu-
    CROSS_COMPILE_ARM32=arm-linux-gnueabi-
)

if [ "${ENABLE_KSU}" = "true" ] || [ "${ENABLE_KSU}" = "ksu" ]; then
    if [ ! -d KernelSU ]; then
        curl -LSs "https://github.com/liyafe1997/SukiSU-Ultra/raw/4ff14cf0051d04209c4abd5027d99d8e7780ef5b/kernel/setup.sh" | bash -s f4863b20cc8dc0f8cc67418980f022e43014b598
    fi
fi

rm -rf out
make "${MAKE_OPTS[@]}" "${DEFCONFIG}"

if [ "${ENABLE_KSU}" = "true" ] || [ "${ENABLE_KSU}" = "ksu" ]; then
    scripts/config --file out/.config \
        -e KSU \
        -e KSU_MANUAL_HOOK \
        -e KPM \
        -e KSU_SUSFS \
        -e KSU_SUSFS_HAS_MAGIC_MOUNT \
        -e KSU_SUSFS_SUS_PATH \
        -e KSU_SUSFS_SUS_MOUNT \
        -e KSU_SUSFS_AUTO_ADD_SUS_KSU_DEFAULT_MOUNT \
        -e KSU_SUSFS_AUTO_ADD_SUS_BIND_MOUNT \
        -e KSU_SUSFS_SUS_KSTAT \
        -d KSU_SUSFS_SUS_OVERLAYFS \
        -e KSU_SUSFS_TRY_UMOUNT \
        -e KSU_SUSFS_AUTO_ADD_TRY_UMOUNT_FOR_BIND_MOUNT \
        -e KSU_SUSFS_SPOOF_UNAME \
        -e KSU_SUSFS_ENABLE_LOG \
        -e KSU_SUSFS_HIDE_KSU_SUSFS_SYMBOLS \
        -e KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG \
        -e KSU_SUSFS_OPEN_REDIRECT \
        -d KSU_SUSFS_SUS_SU
    TAG_STR="SukiSU-KPM-SUSFS157"
else
    scripts/config --file out/.config -d KSU
    TAG_STR="NoKSU"
fi

make "${MAKE_OPTS[@]}" olddefconfig
make -j"$(nproc)" "${MAKE_OPTS[@]}" 2>&1 | tee compile.log

test -f out/arch/arm64/boot/Image
find out/arch/arm64/boot/dts -name '*.dtb' -exec cat {} + > out/arch/arm64/boot/dtb

if [ "${ENABLE_KSU}" = "true" ] || [ "${ENABLE_KSU}" = "ksu" ]; then
    pushd out/arch/arm64/boot >/dev/null
    wget -q "https://github.com/SukiSU-Ultra/SukiSU_KernelPatch_patch/releases/download/0.12.0/patch_linux" -O patch_linux
    chmod +x patch_linux
    ./patch_linux
    mv -f oImage Image
    popd >/dev/null
fi

rm -rf anykernel
git clone https://github.com/liyafe1997/AnyKernel3 -b kona --single-branch --depth=1 anykernel
mkdir -p anykernel/kernels
cp out/arch/arm64/boot/Image anykernel/kernels/
cp out/arch/arm64/boot/dtb anykernel/kernels/
sed -i '/ui_print "  -> \$os_string is detected!";/a ui_print "  -> Suruzan Kernel v1.0 (alioth / HyperOS)";' anykernel/anykernel.sh

BUILD_DATE=$(date +'%Y%m%d-%H%M')
SHORT_SHA=$(git rev-parse --short=8 HEAD)
ZIP_NAME="Suruzan-v1.0-alioth-HyperOS-${TAG_STR}-${BUILD_DATE}-${SHORT_SHA}.zip"
(cd anykernel && zip -r9 "../${ZIP_NAME}" ./* -x .git .gitignore out/ ./*.zip)
echo "Built ${ZIP_NAME}"
