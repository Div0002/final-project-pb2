IMAGE_INSTALL:append = " pb2-techlab-boot"

do_rootfs[depends] += "pb2-techlab-boot:do_deploy"

ROOTFS_POSTPROCESS_COMMAND:append = " pb2_install_techlab_dtb;"

pb2_install_techlab_dtb() {
    DT="${IMAGE_ROOTFS}/boot/dtb/ti/k3-am62-pocketbeagle2.dtb"

    install -m 0644 "$DT" "$DT.stock"
    install -m 0644 "${DEPLOY_DIR_IMAGE}/pb2-techlab.dtb" "$DT"
}

IMAGE_INSTALL:append = " pb2-motion"
