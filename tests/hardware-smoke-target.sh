#!/bin/sh
set -eu

fail() {
    echo "FAIL: $*" >&2
    exit 1
}

restore_led=0

cleanup() {
    rc=$?
    trap - 0

    if [ "$restore_led" -eq 1 ]; then
        printf '0\n' > "$LED/brightness" || rc=1
        printf '%s\n' "$old_intensity" > "$LED/multi_intensity" || rc=1
        printf '%s\n' "$old_brightness" > "$LED/brightness" || rc=1
    fi

    if [ "$rc" -eq 0 ]; then
        echo "PASS: Target hardware checks"
    else
        echo "FAIL: Target hardware checks"
    fi

    exit "$rc"
}

trap cleanup 0
trap 'exit 130' INT
trap 'exit 143' TERM HUP

echo "=== Platform ==="
model="$(tr -d '\000' < /proc/device-tree/model)"
echo "$model"
case "$model" in
    *PocketBeagle2*|*"PocketBeagle 2"*) ;;
    *) fail "Unexpected board model" ;;
esac

uname -rm
[ "$(uname -m)" = "aarch64" ] || fail "Architecture"

echo "=== USB Ethernet ==="
ip -br addr show usb0
ip -br addr show usb0 | grep -q '192.168.7.2/24' ||
    fail "USB Ethernet address"

echo "=== Kernel modules ==="
for module in g_ether mma8452 industrialio leds_pwm_multicolor led_class_multicolor; do
    grep -q "^$module " /proc/modules ||
        fail "Module not loaded: $module"
    echo "PASS: $module"
done

echo "=== Accelerometer ==="
SENSOR=""

for dev in /sys/bus/iio/devices/iio:device*; do
    [ -r "$dev/name" ] || continue
    if [ "$(cat "$dev/name")" = "mma8453" ]; then
        SENSOR="$dev"
        break
    fi
done

[ -n "$SENSOR" ] || fail "MMA8453 not found"

read_axes() {
    x="$(cat "$SENSOR/in_accel_x_raw")"
    y="$(cat "$SENSOR/in_accel_y_raw")"
    z="$(cat "$SENSOR/in_accel_z_raw")"

    for value in "$x" "$y" "$z"; do
        printf '%s\n' "$value" | grep -Eq '^-?[0-9]+$' ||
            fail "Invalid accelerometer value"
    done
}

read_axes
bx="$x"
by="$y"
bz="$z"

echo "Scale: $(cat "$SENSOR/in_accel_scale")"
echo "Baseline: X=$bx Y=$by Z=$bz"

echo "Move the PocketBeagle 2 gently now."

motion=0
i=0

while [ "$i" -lt 12 ]; do
    sleep 1
    read_axes

    echo "X=$x Y=$y Z=$z"

    dx=$((x-bx))
    dy=$((y-by))
    dz=$((z-bz))

    [ "$dx" -ge 0 ] || dx=$((-dx))
    [ "$dy" -ge 0 ] || dy=$((-dy))
    [ "$dz" -ge 0 ] || dz=$((-dz))

    if [ "$dx" -ge 15 ] || [ "$dy" -ge 15 ] || [ "$dz" -ge 15 ]; then
        motion=1
        break
    fi

    i=$((i+1))
done

[ "$motion" -eq 1 ] || fail "No acceleration change detected"
echo "PASS: Accelerometer responds to movement"

echo "=== RGB LED ==="
LED=/sys/class/leds/rgb:

[ -d "$LED" ] || fail "TechLab RGB LED not found"
[ "$(cat "$LED/multi_index")" = "blue green red" ] ||
    fail "Unexpected RGB channel order"

grep -q '\[none\]' "$LED/trigger" ||
    fail "Unexpected LED trigger"

old_brightness="$(cat "$LED/brightness")"
old_intensity="$(cat "$LED/multi_intensity")"
restore_led=1

echo 128 > "$LED/brightness"

for color in "255 0 0" "0 255 0" "0 0 255"; do
    echo "$color" > "$LED/multi_intensity"
    [ "$(cat "$LED/multi_intensity")" = "$color" ] ||
        fail "RGB intensity readback"
    echo "RGB channel values: $color"
    sleep 2
done

echo "PASS: RGB LED control and readback"
