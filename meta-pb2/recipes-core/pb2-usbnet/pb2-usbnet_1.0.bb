FILESEXTRAPATHS:prepend := "${TOPDIR}/conf:"
SUMMARY = "PocketBeagle 2 USB Ethernet and SSH configuration"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

S = "${UNPACKDIR}"

SRC_URI = "file://pb2-usbnet \
           file://pb2-ssh.pub \
           file://00-pb2.conf"

inherit update-rc.d

INITSCRIPT_NAME = "pb2-usbnet"
INITSCRIPT_PARAMS = "defaults 15 85"

RDEPENDS:${PN} += "kernel-module-g-ether iproute2 kmod"

do_install() {
    install -d ${D}${sysconfdir}/init.d
    install -m 0755 ${UNPACKDIR}/pb2-usbnet \
        ${D}${sysconfdir}/init.d/pb2-usbnet

    install -d -m 0700 ${D}${ROOT_HOME}/.ssh
    install -m 0600 ${UNPACKDIR}/pb2-ssh.pub \
        ${D}${ROOT_HOME}/.ssh/authorized_keys

    install -d ${D}${sysconfdir}/ssh/sshd_config.d
    install -m 0644 ${UNPACKDIR}/00-pb2.conf \
        ${D}${sysconfdir}/ssh/sshd_config.d/
}

FILES:${PN} += "${ROOT_HOME}/.ssh"
