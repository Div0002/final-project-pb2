SUMMARY = "PocketBeagle 2 TechLab configuration"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = "file://pb2-techlab-init"
S = "${UNPACKDIR}"

DEPENDS += "dtc-native"
PACKAGE_ARCH = "${MACHINE_ARCH}"

inherit deploy update-rc.d

INITSCRIPT_NAME = "pb2-techlab"
INITSCRIPT_PARAMS = "defaults 20 80"

RDEPENDS:${PN} += " \
    kmod \
    kernel-module-mma8452 \
    kernel-module-industrialio \
    kernel-module-led-class-multicolor \
    kernel-module-leds-pwm-multicolor \
"

do_deploy[depends] += "virtual/kernel:do_deploy"

do_deploy() {
    install -d ${DEPLOYDIR}

    BASE="${DEPLOY_DIR_IMAGE}/k3-am62-pocketbeagle2.dtb"
    OVERLAY="${DEPLOY_DIR_IMAGE}/k3-am62-pocketbeagle2-techlab-cape.dtbo"

    if [ ! -f "$BASE" ]; then
        BASE="${DEPLOY_DIR_IMAGE}/ti/k3-am62-pocketbeagle2.dtb"
        OVERLAY="${DEPLOY_DIR_IMAGE}/ti/k3-am62-pocketbeagle2-techlab-cape.dtbo"
    fi

    fdtoverlay -i "$BASE" \
        -o ${DEPLOYDIR}/pb2-techlab.dtb "$OVERLAY"
}

do_install() {
    install -d ${D}${sysconfdir}/init.d
    install -m 0755 ${UNPACKDIR}/pb2-techlab-init \
        ${D}${sysconfdir}/init.d/pb2-techlab
}

addtask deploy after do_compile before do_build
