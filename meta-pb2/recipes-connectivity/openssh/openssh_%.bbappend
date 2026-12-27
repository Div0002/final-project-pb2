do_install:append() {
    config="${D}${sysconfdir}/ssh/sshd_config"
    if ! grep -q '^Include /etc/ssh/sshd_config.d/\*\.conf' "$config"; then
        sed -i '1i Include /etc/ssh/sshd_config.d/*.conf' "$config"
    fi
}
