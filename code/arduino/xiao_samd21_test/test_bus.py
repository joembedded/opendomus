"""Exercise a single XIAO node via an echoing OD-Bus adapter (pyserial)."""

import argparse
import base64
import hashlib
import re
import time

import serial


def frame(body, size=0):
    data = body.encode("ascii")
    if size:
        digest = hashlib.blake2s(data, digest_size=size).digest()
        data += b"@" + base64.b64encode(digest).rstrip(b"=")
    return data + b"\r"


def send(bus, request, awake=False):
    time.sleep(0.016)
    wake = b"" if awake else bytes(3)
    if wake:
        bus.write(wake)
        time.sleep(0.013125)
    bus.write(request)
    echo = bus.read(len(wake) + len(request))
    if echo != wake + request:
        raise AssertionError(f"Bad echo for {request!r}: {echo!r}")


def exchange(bus, request, expected, awake=False):
    send(bus, request, awake)
    response = bus.read_until(b"\r", 224)
    if expected is not None and response != expected:
        raise AssertionError(f"{request!r}: expected {expected!r}, got {response!r}")
    return response


def test_node(bus):
    response = exchange(bus, frame("$?I1"), None)
    match = re.fullmatch(rb">0I1,([0-9a-f]{16}),P0\.3\r", response)
    if not match:
        raise AssertionError(f"Invalid I1: {response!r}")
    mac = match[1].decode("ascii")
    print(f"Found #{mac}")
    ident = ">0I0,XIAO-SAMD21-ODB,V0.3"
    exchange(bus, frame("$?I"), frame(ident))
    exchange(bus, frame("$0I0") + b"\n", frame(ident))
    for size in [0, *range(2, 17)]:
        exchange(bus, frame(f"$#{mac}I2", size), frame(">0I2,3,12", size))
    for cmd in ["$1I", "$00I", "$0I@", "$0I@@bad",
                "$#FFFFFFFFFFFFFFFFI", "$?Z", "$?Q", "$?K", "$?A"]:
        exchange(bus, frame(cmd), b"")
    exchange(bus, frame("$?I@AAAA"), frame(">0E,10", 3))
    exchange(bus, frame("$?I3"), frame(">0E,2"))
    for cmd in ["$0Q", "$0K", "$0A", "$0Z", "$0Y,1"]:
        exchange(bus, frame(cmd), frame(">0E,1"))
    for index in range(3, 10):
        exchange(bus, frame(f"$0I{index}"), frame(">0E,2"))
    exchange(bus, frame("$0I10"), frame(">0E,12"))
    exchange(bus, frame(f"$#{mac}Z", 12), frame(">0E,1", 12))
    exchange(bus, frame("$0U20", 12), frame(">0E,2", 12))
    for bad in ["$0I@AAAA", "$0I@A=", "$0I@AAB"]:
        exchange(bus, frame(bad), frame(">0E,10", 3))
    exchange(bus, frame("$0I@bad$0I2"), frame(">0I2,3,12"))
    # A bad tag at the last usable byte must still produce an error.
    limit = "$0I" + "x" * 215 + "@AAAA"
    assert len(limit) == 223
    exchange(bus, frame(limit), frame(">0E,10", 3))
    exchange(bus, frame(limit + "A"), b"")
    exchange(bus, frame(limit + "A$0I2"), frame(">0I2,3,12"))
    address = int(mac, 16)
    other = f"{address ^ 1:016x}"
    exchange(bus, frame(f"$#{other}I1"), b"")
    exchange(bus, frame(f"$?A,{other},{other}"), b"")
    exchange(bus, frame(f"$?A,{mac},{mac}@AAAA"), b"")
    # This FTDI adapter reports a BREAK as one NUL byte.
    exchange(bus, frame(f"$?A,{mac},{mac}", 16), b"\0")
    time.sleep(0.5)
    exchange(bus, frame("$0I1", 3), frame(f">0I1,{mac},P0.3", 3))
    print("Identification and scan tests passed.")
    return mac


def test_x_demo(bus, mac):
    # Opt-in only. Do not run these commands against physical actuators.
    def check(cmd, reply, size=12):
        exchange(bus, frame("$" + cmd, size), frame(">0" + reply, size))

    check("0X,3,63", "X,3,63")
    check("0X 3", "X,3,63", 16)
    check(f"#{mac}X3", "X,3,63")
    check("0X,3,1", "E,11", 0)
    check("0X,3,1", "E,11", 11)
    exchange(bus, b"$0X,3,1@AAAA\r", frame(">0E,10", 3))
    exchange(bus, frame("$?X,3,1", 12), frame(">0E,2", 12))
    check("0X,FEED,123", "E,1")
    check("0X,4,50", "E,2")
    for value in ["", "-1", "101", "3,4"]:
        check("0X,3," + value, "E,12")
    check("0X3", "X,3,63")
    check("0X,3,100", "X,3,100")
    check("0X,3,0", "X,3,0")
    print("RAM-only X demo tests passed.")


def test_x_policy(bus):
    def ask(cmd, size, reply):
        exchange(bus, frame("$0X" + cmd, size), frame(">0" + reply, size))

    ask("LED=1", 0, "XLED=1")
    ask("LED=2", 0, "E,12")
    exchange(bus, b"$0XLED=0@AAAA\r", frame(">0E,10", 3))
    ask("LED", 2, "XLED=1")
    ask("LED=0", 0, "XLED=0")
    exchange(bus, frame("$?XServo1=63", 3), frame(">0XServo1=63", 3))
    ask("Servo1", 3, "XServo1=63")
    for size in (0, 2):
        ask("Servo1=1", size, "E,11")
    for suffix in ("=", "=-1", "=101", "=63 ", "=01", "=1,2"):
        ask("Servo1" + suffix, 3, "E,12")
    ask("Servo1", 16, "XServo1=63")
    ask("Servo1=0", 3, "XServo1=0")
    print("Per-command X policy and broadcast tests passed.")


def test_x_feedback(bus, mac, port):
    with serial.Serial(port, 115200, timeout=0.4) as usb:
        def key(value):
            usb.write(value)
            return usb.read(512)

        status = key(b"?")
        assert b"MAC=" + mac.encode() in status and b"rx=off log=off" in status, status
        assert b"Press v" in key(b"c")
        exchange(bus, frame("$0X,3,0", 12), frame(">0X,3,0", 12))
        assert not usb.read(512), "Unexpected USB output with logging disabled"
        assert b"rx=on log=on" in key(b"v")
        try:
            request = frame("$?XServo1=63", 3)
            exchange(bus, request, frame(">0XServo1=63", 3))
            lines = usb.read(512)
            assert b" RX " + request[:-1] in lines, lines
            assert b"Servo1=63 (simulated, B2S 3)" in lines, lines
            check_logged_commands(bus, mac, usb)
            assert b"rx=off log=on" in key(b"c")
            try:
                exchange(bus, frame("$0X,3,0", 12), frame(">0X,3,0", 12))
                lines = usb.read(512)
                assert b" RX " not in lines and b"Servo" in lines, lines
            finally:
                assert b"rx=on log=on" in key(b"c")
        finally:
            assert b"rx=off log=off" in key(b"v")
        exchange(bus, frame("$0I2"), frame(">0I2,3,12"))
        assert not usb.read(512)
    print("USB logging and servo feedback tests passed.")


def check_logged_commands(bus, mac, usb):
    test_x_demo(bus, mac)
    exchange(bus, frame("$0I2"), frame(">0I2,3,12"))
    exchange(bus, frame("$1I2"), b"")
    exchange(bus, frame("$0S9", 2), b"")
    exchange(bus, frame("$?S9", 3), b"")
    exchange(bus, frame("$0D0", 3), None)
    # A read or rejected command must not report a move.
    lines = usb.read(2048).splitlines()
    requests = [line.split(b" RX ", 1)[1] for line in lines if b" RX " in line]
    expected_rx = [frame(cmd, size)[:-1] for cmd, size in [
        ("$0X,3,63", 12), ("$0X 3", 16), (f"$#{mac}X3", 12), ("$0X3", 12),
        ("$0X,3,100", 12), ("$0X,3,0", 12), ("$0I2", 0), ("$?S9", 3), ("$0D0", 3)]]
    assert requests == expected_rx, requests
    # A reply echo must not move the RX timestamp past the actuator event.
    timings = [int(line[1:].split()[0]) for line in lines if b" RX " in line or b"Servo" in line]
    assert all((b - a) % (1 << 32) < (1 << 31) for a, b in zip(timings, timings[1:])), timings
    events = [line for line in lines if b"Servo" in line]
    assert len(events) == 3, events
    for line, percent in zip(events, (63, 100, 0)):
        expected = rf"\[\d+ ms\] Servo 3 \(simulated\) set to {percent}%"
        assert re.fullmatch(expected, line.decode()), line


def check_data(response, label, size):
    body = response.partition(b"@")[0].rstrip(b"\r").decode("ascii")
    assert frame(body, size) == response, response
    command, *values = body.split(",")
    assert command == ">0" + label and len(values) == 8, response
    for value in values:
        assert re.fullmatch(r"-?\d{1,2}\.\d{3}", value), value
        assert -20 <= float(value) <= 99.999
    return ",".join(values)


def test_access_levels(bus, minimum):
    """Check all four commands against a configured U1 of at least 3."""
    def ask(cmd, size, expected=None):
        return exchange(bus, frame("$" + cmd, size), expected)

    ask("0I2", 0, frame(f">0I2,{minimum},12"))
    for index, value in enumerate([0, minimum, 12]):
        for size in (0, minimum, 11):
            ask(f"0U{index}", size, frame(">0E,11", size))
        ask(f"0U{index}", 12, frame(f">0U{index},{value}", 12))

    # Start with a known, nonempty register. A rejected S must leave it intact.
    initial = check_data(ask("0M9", minimum), "D", minimum)
    stored = frame(">0D0," + initial, minimum)
    for size in (0, minimum - 1):
        for cmd in ("0M9", "0R9,0", "0D0"):
            ask(cmd, size, frame(">0E,11", size))
        for cmd in ("0S9", "?S9"):
            # The 350 ms read timeout exceeds the 100 ms conversion time.
            ask(cmd, size, b"")
            ask("0D0", minimum, stored)

    ask("0S9", minimum, b"")
    updated = check_data(ask("0D0", minimum), "D0", minimum)
    assert updated != initial, "Accepted S9 did not refresh the shared result"
    ask("0R9,0", minimum, frame(">0W,8,100", minimum))
    repeated = check_data(bus.read_until(b"\r", 224), "D0", minimum)
    ask("0D0", minimum, frame(">0D0," + repeated, minimum))
    print(f"Access tests passed: I2 untagged, MRSD minimum {minimum}, U minimum 12.")


def test_measurements(bus):
    def ask(cmd, size=3, expected=None):
        return exchange(bus, frame("$" + cmd, size), expected)

    ask("0M", 0, frame(">0E,11"))
    ask("0R2,1", 2, frame(">0E,11", 2))
    ask("0S", 0, b"")
    for bad in ["0M10", "0R", "0R2,-1", "0R1,01", "0R,65536", "0D10"]:
        ask(bad, 3, frame(">0E,12", 3))

    for cmd in ["M", *[f"M{i}" for i in range(10)]]:
        index = cmd[1:] or "0"
        size = 16 if index == "1" else 3
        start = time.monotonic()
        result = ask("0" + cmd, size)
        if index != "9":
            assert result == frame(">0W,8,900", size), result
            bus.timeout = 1.4
            result = bus.read_until(b"\r", 224)
            bus.timeout = 0.35
            assert 0.85 < time.monotonic() - start < 1.5
        else:
            assert time.monotonic() - start < 0.30
        data = check_data(result, "D", size)
        ask("0D0", 3, frame(">0D0," + data, 3))
        ask("0D", 3, frame(">0D," + data, 3))

    for index in range(1, 10):
        ask(f"0D{index}", 3, frame(">0E,2", 3))

    before = ask("0D0")
    ask("?S2", 3, b"")
    # Reading early cancels S and returns the previous sample.
    ask("0D0", 3, before)
    time.sleep(0.65)
    ask("0D0", 3, before)
    ask("?S2", 3, b"")
    time.sleep(0.65)
    assert not bus.in_waiting, "Unexpected automatic reply to S"
    after = ask("0D0")
    assert after != before
    data = check_data(after, "D0", 3)
    ask("0D", 3, frame(">0D," + data, 3))

    for cmd, count, duration in [("R2,2", 2, 900), ("R,0", 0, 900), ("R9,12", 12, 100)]:
        ask("0" + cmd, 12, frame(f">0W,8,{duration}", 12))
        bus.timeout = 1.5
        for n in range(count, -1, -1):
            data = check_data(bus.read_until(b"\r", 224), f"D{n}", 12)
        bus.timeout = 0.35
        ask("0D0", 3, frame(f">0D0,{data}", 3))
    print("Measurement tests passed.")


def test_interrupts(bus, mac):
    def start(cmd="0R9,12", duration=100):
        exchange(bus, frame("$" + cmd, 3), frame(f">0W,8,{duration}", 3))

    def stop(address):
        exchange(bus, frame("$" + address + "T", 3), frame(">0T", 3), awake=True)

    def quiet(seconds):
        time.sleep(seconds)
        assert not bus.in_waiting, bus.read_all()

    # Start a long direct-MAC request in the first gap. The next data
    # deadline must not cut through the frame.
    start()
    exchange(bus, frame(f"$#{mac}I" + "z" * 140, 3), frame(">0E,12", 3), awake=True)
    quiet(0.2)
    start()
    data = check_data(bus.read_until(b"\r", 224), "D12", 3)
    stop("#" + mac)
    quiet(0.25)
    exchange(bus, frame("$0D", 3), frame(">0D," + data, 3))

    # Foreign addresses, a truncated prefix and a broken tag cannot stop R.
    for request in (b"$", b"$01T\r", b"$1T\r", frame(f"$#{int(mac,16)^1:016x}T")):
        start()
        send(bus, request, awake=True)
        check_data(bus.read_until(b"\r", 224), "D12", 3)
        stop("0")
    start()
    exchange(bus, b"$0T@AAAA\r", frame(">0E,10", 3), awake=True)
    check_data(bus.read_until(b"\r", 224), "D12", 3)
    exchange(bus, frame("$?T"), frame(">0T"), awake=True)
    start("0M", 900)
    exchange(bus, frame("$0I2"), frame(">0I2,3,12"), awake=True)
    quiet(1)
    send(bus, frame("$0M9", 3))
    stop("0")
    quiet(0.2)
    send(bus, frame("$?S2", 3))
    stop("0")
    quiet(1)
    exchange(bus, frame("$0T1"), frame(">0E,12"))
    print("Interrupt, address filter and resume tests passed.")


def test_settings(bus, mac, x_demo):
    # Explicit opt-in only. Broadcast writes require a single factory-configured board.
    def query(command, reply, size=12, address=0):
        request = frame(f"$#{mac}{command}", size)
        exchange(bus, request, frame(f">{address}{reply}", size))

    for index, value in enumerate(["0", "3", "12"]):
        query(f"U{index}", f"U{index},{value}")
    for index in range(3, 20):
        query(f"U{index}", f"U{index},")
    query("U0,1", "E,11", 0)
    query("U19", "E,11", 3)
    query("U2,0", "E,11", 11)
    for cmd in ["U", "U0,256", "U00,1", "U0,01", "U1,-1", "U2,17",
                "U2,", "U19," + "x" * 33]:
        query(cmd, "E,12")
    text = "0123456789ABCDEF,-0.125 12345678"
    assert len(text) == 32
    try:
        exchange(bus, frame("$?U3,123", 12), frame(">0U3,123", 12))
        exchange(bus, frame("$?U3", 12), frame(">0U3,123", 12))
        exchange(bus, frame("$?U3,", 12), frame(">0U3,", 12))
        query("U1,6", "U1,6")
        test_access_levels(bus, 6)
        if x_demo:
            query("XServo1", "E,11", 3)
            query("XServo1", "XServo1=0", 6)
        query("U1,3", "U1,3")
        query("U19," + text, "U19," + text, 16)
        query("U19", "U19," + text)
        exchange(bus, frame("$?U0,255", 12), frame(">255U0,255", 12))
        exchange(bus, frame("$0I"), b"")
        exchange(bus, frame("$255I2"), frame(">255I2,3,12"))
        exchange(bus, frame("$255R9,1", 3), frame(">255W,8,100", 3))
        send(bus, frame("$25T"), awake=True)
        data = bus.read_until(b"\r", 224)
        assert data.startswith(b">255D1,"), data
        exchange(bus, frame("$255T"), frame(">255T"), awake=True)
        time.sleep(0.2)
        assert not bus.in_waiting
        query("U1,0", "U1,0", address=255)
        query("U2,0", "U2,0", address=255)
        query("I2", "I2,0,0", 0, 255)
        query("U19", "U19," + text, 0, 255)
        query("U0,1", "E,11", 0, 255)
        query("U2,16", "U2,16", 2, 255)
        query("U2,12", "E,11", 12, 255)
    finally:
        query("U0,0", "U0,0", 16)
        query("U1,3", "U1,3", 16)
        query("U2,12", "U2,12", 16)
        query("U3,", "U3,", 16)
        query("U19,", "U19,", 16)
    query("I2", "I2,3,12", 0)
    print("Settings tests passed. Factory values restored.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("port", nargs="?", default="COM8")
    parser.add_argument("--settings", action="store_true",
                        help="also write and restore settings on a single factory node")
    parser.add_argument("--x-demo", action="store_true",
                        help="test only the RAM demo, never a connected actuator")
    parser.add_argument("--usb", help="also check --x-demo feedback on the XIAO USB port")
    options = parser.parse_args()
    if options.usb and not options.x_demo:
        parser.error("--usb requires --x-demo")
    # Keep port settings fixed during traffic. A full buffer takes 234 ms.
    with serial.Serial(options.port,
                       baudrate=9600, timeout=0.35) as adapter:
        sensor = test_node(adapter)
        if options.usb:
            test_x_feedback(adapter, sensor, options.usb)
        elif options.x_demo:
            test_x_demo(adapter, sensor)
        if options.x_demo:
            test_x_policy(adapter)
        test_access_levels(adapter, 3)
        test_measurements(adapter)
        test_interrupts(adapter, sensor)
        if options.settings:
            test_settings(adapter, sensor, options.x_demo)
