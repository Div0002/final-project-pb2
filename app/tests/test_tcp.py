#!/usr/bin/env python3

import os
import signal
import socket
import subprocess
import sys
import tempfile
import time

from contextlib import contextmanager
from pathlib import Path


def check(condition, message):
    if not condition:
        raise RuntimeError(message)


def free_port():
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as sock:
        sock.bind(("127.0.0.1", 0))
        return sock.getsockname()[1]


def request(address, *chunks, half_close=False):
    with socket.create_connection(address, timeout=3) as sock:
        for index, chunk in enumerate(chunks):
            if index:
                time.sleep(0.05)

            sock.sendall(chunk)

        if half_close:
            sock.shutdown(socket.SHUT_WR)

        response = b""

        while True:
            data = sock.recv(128)

            if not data:
                break

            response += data
            check(len(response) <= 128, "Oversized response")

        return response


def get_sample(address):
    response = request(address, b"GET\n")

    check(response.endswith(b"\n"), repr(response))

    fields = response.decode("ascii").strip().split(",")

    check(len(fields) == 6 and fields[0] == "OK", repr(response))

    sequence = int(fields[1])
    axes = tuple(float(value) for value in fields[2:5])
    motion = int(fields[5])

    check(sequence > 0, "Invalid sequence")
    check(motion in (0, 1), "Invalid motion status")

    return sequence, axes, motion


def wait_sample(address, predicate):
    deadline = time.monotonic() + 3

    while time.monotonic() < deadline:
        sample = get_sample(address)

        if predicate(sample):
            return sample

        time.sleep(0.05)

    raise RuntimeError("Expected measurement was not published")


@contextmanager
def start_server(binary, env, root, name):
    port = free_port()
    address = ("127.0.0.1", port)
    log = root / f"{name}.log"

    command = [
        str(binary),
        "--bind", address[0],
        "--port", str(address[1]),
    ]

    with log.open("w") as stream:
        process = subprocess.Popen(
            command,
            env=env,
            stdout=stream,
            stderr=subprocess.STDOUT,
        )

        try:
            deadline = time.monotonic() + 5

            while time.monotonic() < deadline:
                output = log.read_text()

                if ("TCP server worker started" in output
                        and "\n1: " in output):
                    break

                check(process.poll() is None, output)
                time.sleep(0.05)
            else:
                raise RuntimeError("TCP server startup timeout")

            yield address, process, log

        finally:
            if process.poll() is None:
                process.terminate()

                try:
                    process.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait()


def main():
    binary = Path(sys.argv[1]).resolve()

    with tempfile.TemporaryDirectory(prefix="pb2-tcp-") as tmp:
        root = Path(tmp)
        iio = root / "iio"
        sensor = iio / "iio:device7"
        led = root / "led"

        sensor.mkdir(parents=True)
        led.mkdir()

        for name, value in {
            "name": "mma8453",
            "in_accel_scale": "0.038307",
            "in_accel_x_raw": "2",
            "in_accel_y_raw": "-5",
            "in_accel_z_raw": "262",
        }.items():
            (sensor / name).write_text(value + "\n")

        for name, value in {
            "multi_index": "blue green red",
            "max_brightness": "255",
            "trigger": "[none] timer",
            "brightness": "0",
            "multi_intensity": "0 0 0",
        }.items():
            (led / name).write_text(value + "\n")

        env = os.environ.copy()
        env["PB2_IIO_ROOT"] = str(iio)
        env["PB2_LED_PATH"] = str(led)

        with start_server(binary, env, root, "normal") as (
            address, process, log
        ):
            status = Path(f"/proc/{process.pid}/status").read_text()
            threads = next(
                line for line in status.splitlines()
                if line.startswith("Threads:")
            )

            check(int(threads.split()[1]) == 3, threads)

            print("PASS: Three POSIX threads")

            sequence, axes, motion = get_sample(address)

            check(axes == (0.077, -0.192, 10.036), str(axes))
            check(motion == 0, "Unexpected motion")

            print("PASS: TCP measurement response")

            client = Path(__file__).resolve().parents[2] / "client/pb2_monitor.py"

            result = subprocess.run(
                [sys.executable, str(client),
                 "--host", address[0],
                 "--port", str(address[1]),
                 "--count", "2",
                 "--interval", "0.1"],
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                text=True,
                timeout=5,
            )

            check(result.returncode == 0, result.stdout)
            check(
                len([line for line in result.stdout.splitlines()
                     if line.startswith("SEQ=")]) == 2,
                result.stdout,
            )
            check("state=STATIONARY" in result.stdout, result.stdout)

            print("PASS: Python monitoring client")


            response = request(address, b"G", b"E", b"T\n")
            check(response.startswith(b"OK,"), repr(response))

            print("PASS: Fragmented TCP request")

            check(request(address, b"SET\n") ==
                  b"ERR,BAD_REQUEST\n", "Invalid request accepted")

            check(request(address, b"X" * 64) ==
                  b"ERR,BAD_REQUEST\n", "Oversized request accepted")

            check(request(address, b"GE", half_close=True) ==
                  b"ERR,BAD_REQUEST\n", "Incomplete request accepted")

            print("PASS: Malformed and oversized requests")

            # Change simulated sensor data without exposing a partial file.
            replacement = sensor / "replacement"
            replacement.write_text("100\n")
            replacement.replace(sensor / "in_accel_x_raw")

            moving = wait_sample(
                address,
                lambda sample: sample[2] == 1
            )

            check(moving[0] > sequence, "Sequence did not increase")
            check(moving[1][0] == 3.831, str(moving))

            wait_sample(address, lambda sample: sample[2] == 0)

            print("PASS: Remote motion detection and hold")

            with socket.create_connection(address, timeout=4) as sock:
                started = time.monotonic()

                sock.sendall(b"G")
                time.sleep(1.3)
                sock.sendall(b"E")

                check(sock.recv(1) == b"", "Timeout did not close client")

                elapsed = time.monotonic() - started

                check(1.5 <= elapsed < 3.2,
                      f"Unexpected timeout: {elapsed:.3f}s")

            print(f"PASS: Slow-client timeout ({elapsed:.3f}s)")

            # An unexpected client disconnect must not stop the server.
            with socket.create_connection(address, timeout=3) as sock:
                sock.sendall(b"GE")

            get_sample(address)

            print("PASS: Client disconnect recovery")

            # A second instance must fail before accessing the hardware.
            conflict = subprocess.run(
                [str(binary), "--bind", address[0],
                 "--port", str(address[1])],
                env=env,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                text=True,
                timeout=5,
            )

            check(conflict.returncode == 1, conflict.stdout)
            check("TCP listener initialization" in conflict.stdout,
                  conflict.stdout)

            print("PASS: TCP bind conflict handling")

            # Verify shutdown even while a client is waiting.
            with socket.create_connection(address, timeout=3) as sock:
                sock.sendall(b"G")
                time.sleep(0.1)

                process.send_signal(signal.SIGTERM)

                check(process.wait(timeout=5) == 0, log.read_text())

            output = log.read_text()

            check("Main: sensor thread joined" in output, output)
            check("Main: TCP server thread joined" in output, output)
            check((led / "brightness").read_text().strip() == "0",
                  "LED not switched off")

            with socket.socket() as sock:
                sock.settimeout(1)

                check(sock.connect_ex(address) != 0,
                      "TCP listener still accessible")

            print("PASS: Graceful shutdown with waiting client")

        # Verify that a real sensor acquisition failure reaches TCP.
        with start_server(binary, env, root, "failure") as (
            address, process, log
        ):
            (sensor / "in_accel_x_raw").unlink()

            deadline = time.monotonic() + 1.5

            while time.monotonic() < deadline:
                response = request(address, b"GET\n")

                if response == b"ERR,DEVICE\n":
                    break

                time.sleep(0.05)
            else:
                raise RuntimeError("Device error not reported via TCP")

            check(process.wait(timeout=5) == 1, log.read_text())
            check("Main: TCP server thread joined" in log.read_text(),
                  log.read_text())
            check((led / "brightness").read_text().strip() == "0",
                  "LED not switched off")

            print("PASS: Remote sensor failure propagation")

    print("PASS: All TCP integration tests")


if __name__ == "__main__":
    main()
