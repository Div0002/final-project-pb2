#!/usr/bin/env python3

import argparse
import ipaddress
import math
import socket
import sys
import time

DEFAULT_HOST = "192.168.7.2"
DEFAULT_PORT = 9000
MAX_RESPONSE = 128


class ServerError(Exception):
    pass


def parse_response(response):
    if not response.endswith(b"\n") or len(response) > MAX_RESPONSE:
        raise ValueError("Invalid response framing")

    fields = response[:-1].decode("ascii").split(",")

    if len(fields) == 2 and fields[0] == "ERR":
        if fields[1] not in ("NO_DATA", "DEVICE", "BAD_REQUEST"):
            raise ValueError("Unknown server error")

        raise ServerError(fields[1])

    if len(fields) != 6 or fields[0] != "OK":
        raise ValueError("Invalid response format")

    if not fields[1].isdigit():
        raise ValueError("Invalid sequence number")

    sequence = int(fields[1])

    if not 1 <= sequence <= 2**64 - 1:
        raise ValueError("Sequence number out of range")

    x, y, z = (float(value) for value in fields[2:5])

    if not all(math.isfinite(value) for value in (x, y, z)):
        raise ValueError("Invalid acceleration value")

    if fields[5] not in ("0", "1"):
        raise ValueError("Invalid motion status")

    motion = int(fields[5])

    return sequence, x, y, z, motion


def get_measurement(host, port, timeout):
    deadline = time.monotonic() + timeout

    def remaining():
        seconds = deadline - time.monotonic()

        if seconds <= 0:
            raise TimeoutError("Response timeout")

        return seconds

    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as sock:
        sock.settimeout(remaining())
        sock.connect((host, port))

        sock.settimeout(remaining())
        sock.sendall(b"GET\n")

        response = b""

        while b"\n" not in response:
            sock.settimeout(remaining())

            data = sock.recv(MAX_RESPONSE + 1 - len(response))

            if not data:
                raise ValueError("Incomplete response")

            response += data

            if len(response) > MAX_RESPONSE:
                raise ValueError("Response too long")

    return parse_response(response)


def ipv4_address(value):
    try:
        return str(ipaddress.IPv4Address(value))
    except ValueError as exc:
        raise argparse.ArgumentTypeError("Invalid IPv4 address") from exc


def positive_float(value):
    number = float(value)

    if not math.isfinite(number) or not 0 < number <= 3600:
        raise argparse.ArgumentTypeError("Invalid positive number")

    return number


def port_number(value):
    number = int(value)

    if not 1 <= number <= 65535:
        raise argparse.ArgumentTypeError("Port must be 1-65535")

    return number


def sample_count(value):
    number = int(value)

    if number < 0:
        raise argparse.ArgumentTypeError("Count must be nonnegative")

    return number


def main():
    parser = argparse.ArgumentParser(
        description="PocketBeagle 2 remote motion monitor"
    )

    parser.add_argument("--host", type=ipv4_address, default=DEFAULT_HOST)
    parser.add_argument("--port", type=port_number, default=DEFAULT_PORT)
    parser.add_argument("--interval", type=positive_float, default=0.5)
    parser.add_argument("--timeout", type=positive_float, default=3.0)
    parser.add_argument("--count", type=sample_count, default=0,
                        help="Number of measurements; 0 = continuous")

    args = parser.parse_args()

    print(f"PB2 remote monitor: {args.host}:{args.port}", flush=True)

    count = 0

    try:
        while args.count == 0 or count < args.count:
            try:
                sequence, x, y, z, motion = get_measurement(
                    args.host, args.port, args.timeout
                )

                state = "MOTION" if motion else "STATIONARY"

                print(
                    f"SEQ={sequence:06d} "
                    f"X={x:7.3f} Y={y:7.3f} Z={z:7.3f} "
                    f"motion={motion} state={state}",
                    flush=True,
                )

                count += 1

            except ServerError as exc:
                if str(exc) != "NO_DATA" or args.count != 0:
                    print(f"ERROR: Server returned {exc}", file=sys.stderr)
                    return 1

                print("Waiting for sensor data...", file=sys.stderr)

            except (OSError, ValueError) as exc:
                print(f"ERROR: {exc}", file=sys.stderr)
                return 1

            if args.count == 0 or count < args.count:
                time.sleep(args.interval)

    except KeyboardInterrupt:
        print("\nMonitoring stopped.")

    return 0


if __name__ == "__main__":
    sys.exit(main())
