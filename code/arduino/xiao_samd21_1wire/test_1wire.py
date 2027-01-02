"""Exercise a single node with one Dallas sensor on OW5 (D10)."""

import argparse
from pathlib import Path
import re
import sys
import time

import serial

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "xiao_samd21_test"))
from test_bus import exchange, frame, send


def sample(bus, address, mask, prefix="D", mismatch=False):
    response = bus.read_until(b"\r", 224)
    body = response.split(b"@")[0].decode("ascii")
    if response != frame(body, 3):
        raise AssertionError(f"Bad frame or tag: {response!r}")
    head, *fields = body.split(",")
    if head != f">{address}{prefix}" or len(fields) != mask.bit_length():
        raise AssertionError(body)
    for i, value in enumerate(fields):
        if not mask & (1 << i):
            valid = value == ""
        elif i != 4:
            # Empty input with or without a pull-up on the test fixture.
            valid = value in ("Err22", "Err23")
        elif mismatch:
            valid = value == "Err29"
        else:
            valid = re.fullmatch(r"-?\d+\.\d{3}", value) and -55 <= float(value) <= 125
        if not valid:
            raise AssertionError(f"Unexpected OW{i+1} value in {body}")
    print(body)
    return body.split(",", 1)[1]


def test_d10(bus, address, settings):
    def check(cmd, expected, size=3):
        exchange(bus, frame(f"${address}{cmd}", size), frame(f">{address}{expected}", size))

    def broadcast(cmd, expected, size=12):
        exchange(bus, frame(f"$?{cmd}", size), frame(f">{address}{expected}", size))

    check("I", "I0,XIAO-SAMD21-1Wire8Chan,V0.3", 0)
    check("I2", "I2,3,12", 0)
    reply = exchange(bus, frame(f"${address}U3", 12), None)
    mask = int(reply.split(b"@")[0].split(b",")[1])
    if not 1 <= mask <= 255 or reply != frame(f">{address}U3,{mask}", 12):
        raise AssertionError(reply)
    check("U4", "U4,0", 12)
    check("U3", "E,11")
    check("M1", "E,2")
    broadcast("I3", "E,2", 0)
    broadcast("M1", "E,2", 3)
    broadcast("R", "E,12", 3)
    broadcast("D0", "E,11", 0)
    broadcast("T1", "E,12", 0)
    broadcast("T", "T", 0)
    broadcast("U3", f"U3,{mask}")
    broadcast("U3,123", "E,11", 0)
    broadcast("U3,0", "E,12")
    broadcast("U3", f"U3,{mask}")
    wait = f"W,{mask.bit_length()},900"
    check("M", wait)
    values = sample(bus, address, mask)
    check("D0", "D0," + values)
    check("R,1", wait)
    sample(bus, address, mask, "D1")
    sample(bus, address, mask, "D0")
    check("M0", wait)
    check("T", "T")
    for cmd in ("?S", f"{address}S0"):
        send(bus, frame("$" + cmd, 3))
        time.sleep(1)
        if bus.in_waiting:
            raise AssertionError(f"Unexpected data after {cmd}: {bus.read_all()!r}")
        send(bus, frame(f"${address}D", 3))
        sample(bus, address, mask)
    if settings:
        try:
            broadcast("U3,123", "U3,123")
            broadcast("U3", "U3,123")
            broadcast("U3,123", "U3,123")
            for bad in ("3,0", "3,256", "4,-1", "4,01", "4,256", "3,"):
                check("U" + bad, "E,12", 12)
            check("U3,16", "U3,16", 12)
            check("U4,16", "U4,16", 12)
            send(bus, frame(f"${address}M", 3))
            sample(bus, address, 16, mismatch=True)
            check("U4,0", "U4,0", 12)
            send(bus, frame(f"${address}S", 3))
            time.sleep(1)
            send(bus, frame(f"${address}D", 3))
            sample(bus, address, 16)
            for test_mask in (1, 17, 128, 144, 255):
                check(f"U3,{test_mask}", f"U3,{test_mask}", 12)
                check("M", f"W,{test_mask.bit_length()},900")
                sample(bus, address, test_mask)
        finally:
            check("U4,0", "U4,0", 12)
            check(f"U3,{mask}", f"U3,{mask}", 12)
        check("M", wait)
        sample(bus, address, mask)
    print("OW5 bus tests passed.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", nargs="?", default="COM8")
    parser.add_argument("--address", type=int, default=0, help="node short address")
    parser.add_argument("--settings", action="store_true", help="write and restore U3/U4")
    options = parser.parse_args()
    with serial.Serial(options.port, 9600, timeout=1.5) as adapter:
        test_d10(adapter, options.address, options.settings)
