/*
 * test_od_term.c - Run offline tests for the OpenDomus terminal.
 * Check addresses, BLAKE2s tags, UART echoes and simulated MAC discovery.
 * No COM port or bus hardware is required.
 *
 * Usage: .\test_od_term.exe (no arguments, build with assertions enabled)
 * A successful run ends with "Offline tests passed."
 *
 * (C) 2026 https://OpenDomus.de - MIT License
 * SPDX-License-Identifier: MIT
 */
#include <assert.h>
#define main od_term_main
#include "od_term.c"
#undef main

static const uint64_t devices[] = {
    0, 1, 0x0123456789abcdefULL, INT64_MAX, (uint64_t)INT64_MAX + 1, UINT64_MAX};

static int simulate(uint64_t low, uint64_t high)
{
    for (size_t i = 0; i < sizeof devices / sizeof *devices; ++i)
        if (devices[i] >= low && devices[i] <= high)
            return 1;
    return 0;
}

static void test_manual_echo(void)
{
    ManualEcho check = {0};
    Batch silence = {0}, prefix = {"\0\0\0$?", 5, 0};
    Batch reply = {"I\r>3I0\r", 7, 0};
    Batch wrong = {"\0\0\0$?X\r", 7, 0};
    Batch zero = {{0}, 1, 0};
    Batch tagged = {"\0\0\0$?I@+Ey/\r", 12, 0};
    for (int partial = 0; partial <= 1; ++partial)
    {
        expect_echo(&check, "$?I\r", 0);
        assert(!check_echo(&check, partial ? &prefix : &silence, 10));
        assert(!check_echo(&check, &silence, check.deadline - 1));
        assert(strcmp(check_echo(&check, &silence, check.deadline),
                      "[***ECHO-TIMEOUT***]") == 0);
        assert(!check_echo(&check, &silence, 2000));
    }
    expect_echo(&check, "$?I\r", 0);
    assert(!check_echo(&check, &prefix, 10));
    assert(!check_echo(&check, &reply, 20) && !check.echo.next);
    expect_echo(&check, "$?I\r", 0);
    assert(strcmp(check_echo(&check, &wrong, 10), "[***ECHO-ERROR***]") == 0);
    assert(!check_echo(&check, &silence, 2000));
    expect_echo(&check, "$?I\r", 0);
    for (int i = 0; i < WAKE_BYTES; ++i)
        assert(!check_echo(&check, &zero, 10));
    assert(strcmp(check_echo(&check, &zero, 11), "[***ECHO-ERROR***]") == 0);
    expect_echo(&check, "$?I\r", 0);
    Batch missing = {"\0\0$?I\r", 6, 0};
    assert(strcmp(check_echo(&check, &missing, 12), "[***ECHO-ERROR***]") == 0);
    expect_echo(&check, "$?I@+Ey/\r", 0);
    assert(!check_echo(&check, &tagged, 10) && !check.echo.next);
    assert(!check_echo(&check, &silence, 2000));
    tagged.data[10] = 'X';
    expect_echo(&check, "$?I@+Ey/\r", 0);
    assert(strcmp(check_echo(&check, &tagged, 10), "[***ECHO-ERROR***]") == 0);
}

static void test_measurements(void)
{
    check_reply("$0M", "M", 3);
    assert(!matches_reply("W,,900") && !matches_reply("W,8,abc"));
    assert(!matches_reply("W,11,100") && !matches_reply("W,0,100"));
    assert(!matches_reply("W,1,010") && matches_reply("W,10,0"));
    assert(matches_reply("W,8,900"));
    check_reply(">0W,8,900", "W,8,900", 3);
    assert(interval_ms == 900);
    assert(!matches_reply("W,8,900") && matches_reply("D,1"));
    check_reply(">0D,1", "D,1", 3);
    assert(!pending);
    check_reply("$0M9", "M9", 3);
    assert(matches_reply("D,1") && !matches_reply("D0,1"));
    check_reply("$?S2", "S2", 3);
    assert(!pending);
    check_reply("$0D", "D", 3);
    assert(matches_reply("D,") && !matches_reply("D0,"));
    check_reply("$0D0", "D0", 3);
    assert(matches_reply("D0,") && !matches_reply("D,"));
    check_reply("$0D2", "D2", 3);
    assert(matches_reply("E,2") && !matches_reply("D2,"));
    check_reply("$0R2,999", "R2,999", 3);
    assert(!matches_reply("D999,1"));
    check_reply(">0W,8,900", "W,8,900", 3);
    for (int i = 999; i >= 0; --i)
    {
        char data[32];
        snprintf(data, sizeof data, ">0D%d,1", i);
        assert(pending == 'R' && matches_reply(data + 2));
        check_reply(data, data + 2, 3);
    }
    assert(!pending);
    check_reply("$0U0,123", "U0,123", 12);
    assert(new_address == 123 && target == 0);
    check_reply(">123U0,123", "U0,123", 12);
    assert(!pending);
    check_reply("$?U3,123", "U3,123", 12);
    assert(pending == 'U' && target == -1 && matches_reply("U3,123"));
    check_reply(">9U3,123", "U3,123", 12);
    assert(!pending);
    check_reply("$?U0,42", "U0,42", 12);
    assert(pending == 'U' && target == -1 && new_address == 42);
    check_reply(">42U0,42", "U0,42", 12);
    assert(!pending);
    check_reply("$0D1", "D1", 3);
    check_reply(">0E,2", "E,2", 3);
    assert(!pending);
    assert(strcmp(node_error(2), node_error(20)) != 0);
    assert(field_error("Err22,,18.000") == OD_LINE_LOW);
    assert(field_error("Err23") == OD_NO_RESPONSE);
    assert(field_error("Err12") == OD_INVALID_PARAMETER);
    assert(!field_error(",Err22") && !field_error("ErrSensor"));
    assert(!field_error("Err0") && !field_error("Err01") && !field_error("Err24a"));
    assert(!field_error("Err2147483648"));
    for (int code = 22; code <= 35; ++code)
        assert(strcmp(node_error(code), "Unknown node error") != 0);
    check_reply("$0X,3,63", "X,3,63", 12);
    assert(pending == 'X' && matches_reply("X,3,63"));
    check_reply(">0X,3,63", "X,3,63", 12);
    assert(!pending);
    check_reply("$?X,3,63", "X,3,63", 12);
    assert(pending == 'X' && matches_reply("E,2"));
    check_reply(">0E,2", "E,2", 12);
    assert(!pending);
    check_reply("$?A,0000000000000000,ffffffffffffffff", "A,0000000000000000,ffffffffffffffff", 0);
    assert(!pending && reserved_until);
    reserved_until = 0;
    check_reply("$0K", "K", 0);
    assert(pending == 'K' && matches_reply("E,1"));
    check_reply(">0E,1", "E,1", 0);
    assert(!pending);
}

static void test_takeover(void)
{
    last_activity = 100;
    assert(!can_send(115) && can_send(116));
    check_reply("$0I", "I", 0);
    assert(!can_send(116) && can_send(225));
    check_reply(">0I0,A,V0.3", "I0,A,V0.3", 0);
    assert(can_send(116));

    char request[] = "$#0123456789abcdefR9,3";
    check_reply(request, request + 18, 3);
    assert(!can_send(116)); /* R always starts with W. */
    check_reply(">12W,8,100", "W,8,100", 3);
    assert(addresses_job("#0123456789abcdefT") && addresses_job("12XServo1=63"));
    assert(addresses_job("?T") && !addresses_job("1T") && !addresses_job("123I"));
    assert(!addresses_job("#0123456789abcde0T"));
    assert(!can_send(115) && can_send(116) && can_send(125) && !can_send(190));
    check_reply("$12T", "T", 3);
    assert(pending == 'T' && !measuring());
    assert(!matches_reply("T1") && !matches_reply("E,0") && !matches_reply("E"));
    assert(matches_reply("T") && matches_reply("E,12"));
    check_reply(">12T", "T", 3);
    assert(!pending);
    check_reply("$?S2", "S2", 3);
    assert(!pending && !strcmp(job_address, "?"));
    check_reply("$?T", "T", 3);
    assert(pending == 'T' && matches_reply("T"));
    check_reply(">0T", "T", 3);
    assert(!pending);
    check_reply("$0XServo1=63", "XServo1=63", 3);
    assert(matches_reply("XServo1=63"));
    check_reply(">0XServo1=63", "XServo1=63", 3);
    assert(!pending);
    check_reply("$0M9", "M9", 3);
    assert(!can_send(116) && can_send(125) && !can_send(131));
    check_reply(">0D,42", "D,42", 3);
    assert(!pending);
}

int main(void)
{
    puts(OD_BANNER);
    test_manual_echo();
    test_measurements();
    test_takeover();
    char frame[FRAME_CAP];
    encode(frame, "?I");
    assert(strcmp(frame, "$?I\r") == 0);
    for (tag_bytes = 2; tag_bytes <= 16; ++tag_bytes)
    {
        encode(frame, "?I");
        if (tag_bytes == 3)
            assert(strcmp(frame, "$?I@+Ey/\r") == 0);
        frame[strlen(frame) - 1] = '\0';
        assert(check_tag(frame, frame + 3) == (int)tag_bytes);
    }
    const char *vectors[] = {">3I0,Test-Sensor-ODB,V0.3@onLZ", ">1D0,21.4,42.1@Bzo1",
                             "$1D0@YSIj", "$1D0@", "$1D0@YSIi=", "$1D0@AA", "$1D0@@YSIi"};
    for (size_t i = 0; i < sizeof vectors / sizeof *vectors; ++i)
    {
        const char *s = vectors[i];
        assert(check_tag(s, strchr(s, '@')) == (i < 2 ? 3 : -1));
    }
    assert(parse_address("#0123456789abcdefI", 1));
    assert(!parse_address("#0123456789ABCDEFI", 1));
    assert(!parse_address("?I", 0));
    assert(!parse_address("00I", 1));
    assert(!parse_address("256I", 0));
    assert(parse_address("255I", 0));

    Echo e = {"$?I\r", 0, WAKE_BYTES};
    Batch wake = {{0}, 2, 0}, a = {"\0$?", 3, 0}, b = {"I\r", 2, 0};
    assert(consume(&e, &wake) && e.wake_left == 1 && !e.hit);
    assert(consume(&e, &a) && *e.next && !e.hit);
    assert(consume(&e, &b) && !*e.next && !e.hit);
    b.length = 0;
    b.errors = CE_BREAK;
    assert(consume(&e, &b) && e.hit);
    for (int i = 0; i < 3; ++i)
    {
        Echo combined = {"I\r", 0, 0};
        b.length = i == 2 ? 2 : 3;
        b.data[2] = i == 0 ? 0 : 'X';
        b.errors = i == 2 ? CE_FRAME : 0;
        assert(consume(&combined, &b) && combined.hit);
    }
    Echo wrong = {"$?A\r", 0, WAKE_BYTES};
    assert(!consume(&wrong, &b));
    assert(scan_range(0, UINT64_MAX, simulate));
    assert(count == sizeof devices / sizeof *devices);
    assert(memcmp(nodes, devices, sizeof devices) == 0);
    free(nodes);
    puts("Offline tests passed.");
    return 0;
}
