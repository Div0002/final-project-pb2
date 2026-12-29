#!/usr/bin/env python3

import os
import re
import signal
import subprocess
import sys
import tempfile
import time
from pathlib import Path


def check(condition, message):
    if not condition:
        raise RuntimeError(message)


def run_application(binary, env, *args):
    return subprocess.run(
        [str(binary), *args],
        env=env,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        timeout=10,
    )


def test_shutdown(binary, env, led, root, sig):
    log = root / f"{sig.name}.log"

    with log.open("w") as stream:
        process = subprocess.Popen(
            [str(binary), "--no-server"],
            env=env,
            stdout=stream,
            stderr=subprocess.STDOUT,
        )

        try:
            deadline = time.monotonic() + 5

            while time.monotonic() < deadline:
                output = log.read_text()

                if "\n1: " in output:
                    break

                check(process.poll() is None, output)
                time.sleep(0.05)
            else:
                raise RuntimeError("Sensor worker did not start")

            process.send_signal(sig)
            status = process.wait(timeout=5)

            output = log.read_text()

            check(status == 0, output)
            check(f"shutdown requested ({sig.name})" in output, output)
            check("Sensor worker stopped:" in output, output)
            check("Main: sensor thread joined" in output, output)
            check("Application exit status: 0" in output, output)
            check((led / "brightness").read_text().strip() == "0",
                  "LED was not switched off")

            print(f"PASS: Continuous operation and {sig.name} shutdown")

        finally:
            if process.poll() is None:
                process.kill()
                process.wait()


def main():
    binary = Path(sys.argv[1]).resolve()

    with tempfile.TemporaryDirectory(prefix="pb2-lifecycle-") as tmp:
        root = Path(tmp)
        iio = root / "iio"
        sensor = iio / "iio:device7"
        led = root / "led"

        sensor.mkdir(parents=True)
        led.mkdir()

        sensor_attributes = {
            "name": "mma8453",
            "in_accel_scale": "0.038307",
            "in_accel_x_raw": "2",
            "in_accel_y_raw": "-5",
            "in_accel_z_raw": "262",
        }

        led_attributes = {
            "multi_index": "blue green red",
            "max_brightness": "255",
            "trigger": "[none] timer",
            "brightness": "0",
            "multi_intensity": "0 0 0",
        }

        for name, value in sensor_attributes.items():
            (sensor / name).write_text(value + "\n")

        for name, value in led_attributes.items():
            (led / name).write_text(value + "\n")

        env = os.environ.copy()
        env["PB2_IIO_ROOT"] = str(iio)
        env["PB2_LED_PATH"] = str(led)

        result = run_application(binary, env, "--samples", "5")

        check(result.returncode == 0, result.stdout)
        check(len(re.findall(r"(?m)^\d+: ", result.stdout)) == 5,
              result.stdout)
        check("Published measurements: 5" in result.stdout, result.stdout)
        check("Main: sensor thread joined" in result.stdout, result.stdout)
        check((led / "brightness").read_text().strip() == "0",
              "LED was not switched off")

        print("PASS: Finite threaded execution")

        test_shutdown(binary, env, led, root, signal.SIGTERM)
        test_shutdown(binary, env, led, root, signal.SIGINT)

        error_env = env.copy()
        error_env["PB2_IIO_ROOT"] = str(root / "missing")

        result = run_application(binary, error_env, "--samples", "5")

        check(result.returncode == 1, result.stdout)
        check("LED=RED" in result.stdout, result.stdout)
        check("LED=OFF" in result.stdout, result.stdout)
        check("Main: sensor thread joined" in result.stdout, result.stdout)
        check("Published measurements: 0" in result.stdout, result.stdout)

        print("PASS: Sensor failure propagation and cleanup")

        for option, value in [
            ("--samples", "0"),
            ("--threshold", "0"),
            ("--threshold", "nan"),
        ]:
            result = run_application(binary, env, option, value)
            check(result.returncode == 1, result.stdout)

        print("PASS: Invalid command-line arguments")

    print("PASS: All application lifecycle tests")


if __name__ == "__main__":
    main()
