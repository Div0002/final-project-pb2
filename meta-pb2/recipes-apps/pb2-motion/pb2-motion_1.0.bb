SUMMARY = "PocketBeagle 2 embedded motion monitoring application"
DESCRIPTION = "Multithreaded accelerometer, RGB LED and TCP monitoring application"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=8ed1a118f474eea5e159b560c339329b"

FILESEXTRAPATHS:prepend := "${THISDIR}/../../../app:${THISDIR}/../../../app/src:${THISDIR}/../../../app/include:${THISDIR}/../../..:"

SRC_URI = " \
    file://LICENSE \
    file://Makefile \
    file://main.c;subdir=src \
    file://accel.c;subdir=src \
    file://motion.c;subdir=src \
    file://led.c;subdir=src \
    file://monitor_state.c;subdir=src \
    file://sensor_worker.c;subdir=src \
    file://protocol.c;subdir=src \
    file://tcp_server.c;subdir=src \
    file://accel.h;subdir=include \
    file://motion.h;subdir=include \
    file://led.h;subdir=include \
    file://monitor_state.h;subdir=include \
    file://sensor_worker.h;subdir=include \
    file://protocol.h;subdir=include \
    file://tcp_server.h;subdir=include \
"

S = "${UNPACKDIR}"
B = "${S}"

do_compile() {
    oe_runmake \
        BUILD_DIR=build/yocto \
        CC="${CC}" \
        CPPFLAGS="${CPPFLAGS} -Iinclude -D_POSIX_C_SOURCE=200809L" \
        CFLAGS="${CFLAGS} -std=c11 -Wall -Wextra -Wpedantic" \
        LDFLAGS="${LDFLAGS}"
}

do_install() {
    install -d ${D}${bindir}
    install -m 0755 ${B}/build/yocto/pb2-motion \
        ${D}${bindir}/pb2-motion
}

SRC_URI += "file://pb2-motion-init"

inherit update-rc.d

INITSCRIPT_NAME = "pb2-motion"
INITSCRIPT_PARAMS = "defaults 30 70"

RDEPENDS:${PN} += "pb2-usbnet pb2-techlab-boot"

do_install:append() {
    install -d ${D}${sysconfdir}/init.d
    install -m 0755 ${UNPACKDIR}/pb2-motion-init \
        ${D}${sysconfdir}/init.d/pb2-motion
}
