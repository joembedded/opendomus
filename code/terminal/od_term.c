/*
 * od_term.c - Interactive OpenDomus master for Windows (9600 baud, 8N1).
 * Send commands, check UART echoes and BLAKE2s tags, and display bus traffic.
 *
 * Usage: od_term <COM number> [BLAKE2s bytes]
 * Example: od_term 8 3 opens COM8 with 3-byte tags. Use 2-16 bytes or
 * omit the second argument (or use 0) to send commands without a tag.
 * Type ?I without a leading $ and press Enter to request identification.
 * Tab scans for nodes, F2 lists their MACs, Esc cancels a scan or exits.
 *
 * (C) 2026 https://OpenDomus.de - MIT License
 * SPDX-License-Identifier: MIT
 */
#define WIN32_LEAN_AND_MEAN
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#include <windows.h>
#include <conio.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../blake2s.h"
#include "../opendomus_version.h"

enum
{
    LINE_MAX_OD = 1024,
    FRAME_CAP = LINE_MAX_OD + 26,
    WAKE_BYTES = 3,
    WAKE_GAP_US = 10000,
    ECHO_MS = 500,
    PULSE_MS = 65,
    GAP_MS = 48
};

static HANDLE port;
static size_t tag_bytes;
static uint64_t *nodes;
static size_t count, capacity;

static void make_tag(const char *data, size_t length, size_t bytes, char *out)
{
    blake2s_ctx ctx;
    uint8_t digest[16];
    blake2s_init(&ctx, bytes);
    blake2s_update(&ctx, data, length);
    blake2s_final(&ctx, digest);
    base64_unpadded(digest, bytes, out);
}

/* Caller supplies at most LINE_MAX_OD command characters and FRAME_CAP space. */
static void encode(char *frame, const char *command)
{
    size_t n = strlen(command) + 1;
    frame[0] = '$';
    memcpy(frame + 1, command, n - 1);
    if (tag_bytes)
    {
        frame[n] = '@';
        make_tag(frame, n, tag_bytes, frame + n + 1);
        n += 1 + strlen(frame + n + 1);
    }
    frame[n++] = '\r';
    frame[n] = '\0';
}

/* Comparing canonical text also rejects padding and nonzero unused bits. */
static int check_tag(const char *frame, const char *at)
{
    if (!at)
        return 0;
    size_t n = strlen(at + 1);
    size_t bytes = n * 3 / 4;
    char expected[23];
    if (bytes < 2 || bytes > 16 || n % 4 == 1)
        return -1;
    make_tag(frame, (size_t)(at - frame), bytes, expected);
    return strcmp(expected, at + 1) == 0 ? (int)bytes : -1;
}

/* Return the command letter following a valid address. */
static const char *parse_address(const char *p, int master)
{
    if (master && *p == '?')
    {
        ++p;
    }
    else if (master && *p == '#')
    {
        if (strspn(++p, "0123456789abcdef") != 16)
            return NULL;
        p += 16;
    }
    else
    {
        size_t digits = strspn(p, "0123456789");
        if (!digits || digits > 3 || (digits > 1 && *p == '0') ||
            (digits == 3 && strncmp(p, "255", 3) > 0))
            return NULL;
        p += digits;
    }
    return *p >= 'A' && *p <= 'Z' ? p : NULL;
}

/* Track the most recent valid request seen on the wire, including our echo. */
static char pending;
static int target, required, new_address;
static int remaining, announced;
static char data_index;
static ULONGLONG measurement_deadline, interval_ms;
static int number(const char *s, int limit);

static int wait_duration(const char *cmd)
{
    if (strncmp(cmd, "W,", 2))
        return -1;
    const char *comma = cmd + 2 + strspn(cmd + 2, "0123456789");
    if (comma == cmd + 2 || *comma != ',')
        return -1;
    return number(comma + 1, INT_MAX);
}

/* Reads use D or D0. Only an R series can return a positive countdown. */
static int matches_reply(const char *cmd)
{
    if (*cmd == 'E')
        return 1;
    if (pending == 'M' || pending == 'R')
    {
        if (*cmd == 'W')
            return !announced && wait_duration(cmd) >= 0;
        if (pending == 'M')
            return !strncmp(cmd, "D,", 2);
        char prefix[16];
        snprintf(prefix, sizeof prefix, "D%d,", remaining);
        return announced && remaining >= 0 && !strncmp(cmd, prefix, strlen(prefix));
    }
    if (pending == 'D')
        return data_index == '0' ? !strncmp(cmd, "D0,", 3)
                                 : !data_index && !strncmp(cmd, "D,", 2);
    return *cmd == pending;
}

static void check_reply(const char *frame, const char *cmd, int bytes)
{
    if (*frame == '$')
    {
        pending = 0;
        if (!cmd || bytes < 0 || *cmd == 'S' ||
            (frame[1] == '?' && (strchr("AKQX", *cmd) || (*cmd == 'U' && strchr(cmd, ',')))))
            return;
        pending = *cmd;
        measurement_deadline = GetTickCount64() + 300 + ECHO_MS;
        announced = 0;
        data_index = cmd[1];
        const char *comma = strchr(cmd, ',');
        remaining = *cmd == 'R' && comma ? number(comma + 1, 65535) : -1;
        required = bytes;
        target = frame[1] == '?' || frame[1] == '#' ? -1 : atoi(frame + 1);
        new_address = strncmp(cmd, "U0,", 3) == 0 ? number(cmd + 3, 255) : target;
    }
    else if (pending && cmd && bytes >= 0)
    {
        int address = *cmd == 'E' ? target : new_address;
        if (bytes < required || (!required && bytes))
        {
            printf(" [***B2S-ERROR***] [unexpected tag length]");
        }
        else if (!matches_reply(cmd) ||
                 (address >= 0 && address != atoi(frame + 1)))
        {
            printf(" [unexpected reply]");
        }
        else
        {
            if (*cmd == 'W')
            {
                announced = 1;
                interval_ms = (ULONGLONG)wait_duration(cmd);
                measurement_deadline = GetTickCount64() + interval_ms + ECHO_MS;
                new_address = target = atoi(frame + 1);
            }
            else if (pending == 'R' && *cmd == 'D' && remaining > 0)
            {
                --remaining;
                measurement_deadline = GetTickCount64() + interval_ms + ECHO_MS;
            }
            else
                pending = 0;
        }
    }
}

static const char *node_error(const char *code)
{
    switch (number(code, INT_MAX))
    {
    case 1: return "Unknown command";
    case 2: return "Unsupported subcommand, program or index";
    case 10: return "Invalid checksum";
    case 11: return "Checksum missing or too short";
    case 12: return "Invalid syntax or value";
    case 13: return "Storage failure";
    case 20: return "No measurement stored";
    case 21: return "Measurement in progress";
    default: return "Unknown node error";
    }
}

static void display(char *frame, int bad_echo)
{
    char *at = strchr(frame, '@');
    int bytes = check_tag(frame, at);
    printf("%s", frame);
    if (at)
        *at = '\0';
    const char *cmd = parse_address(frame + 1, frame[0] == '$');
    if (cmd)
    {
        printf("  [%s %.*s] [cmd %c]", frame[0] == '$' ? "to" : "from",
               (int)(cmd - frame - 1), frame + 1, *cmd);
        if (cmd[1])
            printf(" [data %s]", cmd + 1);
        if (*frame == '>' && bytes >= 0 && !strncmp(cmd, "E,", 2))
            printf(" [Node error: %s]", node_error(cmd + 2));
    }
    else
    {
        printf(" [***FRAME-ERROR***]");
    }
    if (bytes < 0)
        printf(" [***B2S-ERROR***]");
    else if (bytes)
        printf(" [B2S %d OK]", bytes);
    if (!bad_echo)
        check_reply(frame, cmd, bytes);
    putchar('\n');
}

static void io_error(const char *operation)
{
    DWORD error = GetLastError();
    fprintf(stderr, "%s failed (Windows error %lu).\n", operation, error);
    exit(EXIT_FAILURE);
}

static void open_port(int number)
{
    char name[32];
    DCB dcb = {0};
    COMMTIMEOUTS timeouts = {MAXDWORD, 0, 0, 0, 3000};
    snprintf(name, sizeof name, "\\\\.\\COM%d", number);
    port = CreateFileA(name, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                       OPEN_EXISTING, 0, NULL);
    if (port == INVALID_HANDLE_VALUE)
        io_error(name);
    dcb.DCBlength = sizeof dcb;
    if (!GetCommState(port, &dcb))
        io_error("GetCommState");
    dcb.BaudRate = CBR_9600;
    dcb.ByteSize = 8;
    dcb.Parity = NOPARITY;
    dcb.StopBits = ONESTOPBIT;
    dcb.fBinary = TRUE;
    dcb.fDtrControl = DTR_CONTROL_ENABLE;
    dcb.fRtsControl = RTS_CONTROL_ENABLE;
    dcb.fOutxCtsFlow = dcb.fOutxDsrFlow = dcb.fDsrSensitivity = FALSE;
    dcb.fInX = dcb.fOutX = dcb.fParity = FALSE;
    dcb.fNull = dcb.fErrorChar = dcb.fAbortOnError = FALSE;
    if (!SetCommState(port, &dcb))
        io_error("SetCommState");
    if (!SetCommTimeouts(port, &timeouts))
        io_error("SetCommTimeouts");
}

static void write_bytes(const void *data, DWORD length)
{
    DWORD sent;
    if (!WriteFile(port, data, length, &sent, NULL))
        io_error("WriteFile");
    if (sent != length)
    {
        fprintf(stderr, "Incomplete serial write (%lu/%lu).\n", sent, length);
        exit(EXIT_FAILURE);
    }
}

static void transmit(const char *frame)
{
    static const unsigned char wake[WAKE_BYTES] = {0};
    /* A USB write can return before the three 8N1 characters leave TX.
       Include their wire time, without waiting for the USB echo packet. */
    const int delay_us = WAKE_GAP_US + (WAKE_BYTES * 10000000 + 9599) / 9600;
    static HANDLE timer;
    if (!timer)
    {
        timer = CreateWaitableTimerExW(NULL, NULL, 0x2 /* high resolution */,
                                       TIMER_MODIFY_STATE | SYNCHRONIZE);
        if (!timer)
            timer = CreateWaitableTimerW(NULL, FALSE, NULL);
        if (!timer)
            io_error("CreateWaitableTimer");
    }
    LARGE_INTEGER due;
    due.QuadPart = -10LL * delay_us;
    write_bytes(wake, sizeof wake);
    if (!SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE) ||
        WaitForSingleObject(timer, INFINITE) != WAIT_OBJECT_0)
        io_error("Wake timer");
    write_bytes(frame, (DWORD)strlen(frame));
}

typedef struct
{
    unsigned char data[256];
    DWORD length, errors;
} Batch;

static Batch receive(void)
{
    Batch b;
    if (!ClearCommError(port, &b.errors, NULL))
        io_error("ClearCommError");
    if (!ReadFile(port, b.data, sizeof b.data, &b.length, NULL))
        io_error("ReadFile");
    return b;
}

typedef struct
{
    const char *next;
    int hit;
    unsigned wake_left;
} Echo;

/* The driver may report BREAK together with the last chunk of the echo. */
static int consume(Echo *echo, const Batch *b)
{
    if (b->errors & ~(DWORD)(CE_BREAK | CE_FRAME | CE_RXPARITY))
        return 0;
    for (DWORD i = 0; i < b->length; ++i)
    {
        if (echo->wake_left)
        {
            if (b->data[i] != 0)
                return 0;
            --echo->wake_left;
        }
        else if (*echo->next)
        {
            if (b->data[i] != (unsigned char)*echo->next)
                return 0;
            ++echo->next;
        }
        else
        {
            echo->hit = 1;
        }
    }
    if (b->errors && !*echo->next)
        echo->hit = 1;
    return 1;
}

typedef struct
{
    Echo echo;
    ULONGLONG deadline;
} ManualEcho;

static void expect_echo(ManualEcho *check, const char *sent, ULONGLONG now)
{
    check->echo.next = sent;
    check->echo.hit = 0;
    check->echo.wake_left = WAKE_BYTES;
    /* A buffered write can finish before the UART has sent all 8N1 bits. */
    check->deadline = now + ECHO_MS + (strlen(sent) * 10000 + 9599) / 9600;
}

static const char *check_echo(ManualEcho *check, const Batch *b, ULONGLONG now)
{
    if (!check->echo.next)
        return NULL;
    const char *error = NULL;
    if (!consume(&check->echo, b))
    {
        error = "[***ECHO-ERROR***]";
    }
    else if (*check->echo.next)
    {
        if (now < check->deadline)
            return NULL;
        error = "[***ECHO-TIMEOUT***]";
    }
    check->echo.next = NULL;
    return error;
}

static int read_key(void)
{
    int key = _getch();
    if (key == 0 || key == 224)
        return 256 + _getch();
    return key;
}

static int probe(uint64_t low, uint64_t high)
{
    char command[40], frame[FRAME_CAP];
    snprintf(command, sizeof command, "?A,%016" PRIx64 ",%016" PRIx64, low, high);
    encode(frame, command);
    Echo echo = {frame, 0, WAKE_BYTES};
    transmit(frame);
    ULONGLONG deadline = GetTickCount64() + ECHO_MS;
    for (;;)
    {
        if (_kbhit() && read_key() == 27)
            return -1;
        Batch b = receive();
        int waiting = *echo.next != '\0';
        if (!consume(&echo, &b))
        {
            puts("Scan error: echo mismatch or UART overflow.");
            return -1;
        }
        ULONGLONG now = GetTickCount64();
        if (waiting && !*echo.next)
            deadline = now + PULSE_MS;
        if (now >= deadline)
        {
            if (!*echo.next)
                return echo.hit;
            puts("Scan error: missing or incomplete UART echo.");
            return -1;
        }
        Sleep(1);
    }
}

static int scan_range(uint64_t low, uint64_t high,
                      int (*query)(uint64_t, uint64_t))
{
    int hit = query(low, high);
    if (hit <= 0)
        return hit == 0;
    if (low != high)
    {
        uint64_t mid = low + (high - low) / 2;
        return scan_range(low, mid, query) && scan_range(mid + 1, high, query);
    }
    if (count == capacity)
    {
        if (capacity > SIZE_MAX / 2 / sizeof *nodes)
            return 0;
        size_t next = capacity ? 2 * capacity : 16;
        uint64_t *tmp = realloc(nodes, next * sizeof *nodes);
        if (!tmp)
        {
            puts("Cannot grow MAC list.");
            return 0;
        }
        nodes = tmp;
        capacity = next;
    }
    nodes[count++] = low;
    printf("Found #%016" PRIx64 "\n", low);
    return 1;
}

static int number(const char *s, int limit)
{
    if (!*s || s[strspn(s, "0123456789")])
        return -1;
    long n = strtol(s, NULL, 10);
    return n <= limit ? (int)n : -1;
}

static void terminal(void)
{
    char line[LINE_MAX_OD + 1] = {0}, frame[FRAME_CAP];
    char sent[FRAME_CAP];
    ManualEcho check = {0};
    size_t used = 0, rx = 0;
    int overflow = 0, bad_echo = 0;
    ULONGLONG last = 0;
    printf("od> ");
    for (;;)
    {
        Batch b = receive();
        ULONGLONG now = GetTickCount64();
        const char *error = check_echo(&check, &b, now);
        if (error)
        {
            bad_echo = 1;
            printf("\n%s\nod> %s", error, line);
        }
        if (rx && now - last >= GAP_MS)
            rx = 0;
        if (b.errors)
        {
            rx = 0;
            printf("\n[UART status 0x%lx]\nod> %s", b.errors, line);
        }
        if (b.length)
            last = now;
        for (DWORD i = 0; i < b.length; ++i)
        {
            unsigned char c = b.data[i];
            if (c == '$' || c == '>')
            {
                bad_echo = error != NULL && c == '$';
                frame[0] = (char)c;
                rx = 1;
            }
            else if (rx && c == '\r')
            {
                frame[rx] = '\0';
                putchar('\n');
                display(frame, bad_echo && frame[0] == '$');
                bad_echo = 0;
                printf("od> %s", line);
                rx = 0;
            }
            else if (rx && c >= 32 && c <= 126 && rx < sizeof frame - 1)
            {
                frame[rx++] = (char)c;
            }
            else
            {
                rx = 0;
            }
        }
        if (!rx && (pending == 'M' || pending == 'R') && now >= measurement_deadline)
        {
            pending = 0;
            printf("\nMeasurement timeout.\nod> %s", line);
        }
        if (!_kbhit())
        {
            if (!b.length)
                Sleep(1);
            continue;
        }
        int key = read_key();
        if (key == 27)
            break;
        if (key == '\b' && used)
        {
            line[--used] = '\0';
            printf("\b \b");
        }
        else if (key == '\t' || key == '\r')
        {
            if (check.echo.next)
            {
                printf("\nWaiting for UART echo. Try again.\nod> %s", line);
                continue;
            }
            if (rx)
            {
                printf("\nReceiving frame. Try again.\nod> %s", line);
                continue;
            }
            if (pending == 'M' || pending == 'R')
            {
                printf("\nWaiting for measurement data. Try again.\nod> %s", line);
                continue;
            }
            putchar('\n');
            if (key == '\t')
            {
                puts("Scanning... ESC cancels.");
                pending = 0;
                count = 0;
                int ok = scan_range(0, UINT64_MAX, probe);
                printf("Scan %s: %zu node(s).\n", ok ? "complete" : "stopped", count);
            }
            else if (used)
            {
                if (overflow)
                {
                    puts("Line too long. Command discarded.");
                }
                else if (strpbrk(line, "$>@") || !parse_address(line, 1))
                {
                    puts("Enter address and command without $, > or @.");
                }
                else
                {
                    pending = 0;
                    bad_echo = 0;
                    encode(sent, line);
                    transmit(sent);
                    expect_echo(&check, sent, GetTickCount64());
                }
                used = 0;
                line[0] = '\0';
            }
            if (key == '\r')
                overflow = 0;
            printf("od> %s", line);
        }
        else if (key == 256 + 60)
        {
            printf("\n%zu stored MAC(s)\n", count);
            for (size_t i = 0; i < count; ++i)
                printf("#%016" PRIx64 "\n", nodes[i]);
            printf("od> %s", line);
        }
        else if (key >= 32 && key <= 126)
        {
            if (used == LINE_MAX_OD)
            {
                overflow = 1;
                putchar('\a');
                continue;
            }
            line[used++] = (char)key;
            line[used] = '\0';
            putchar(key);
        }
    }
    putchar('\n');
}

int main(int argc, char **argv)
{
    int com = argc >= 2 ? number(argv[1], 65535) : -1;
    int bytes = argc >= 3 ? number(argv[2], 16) : 0;
    if (argc > 3 || com < 1 || bytes < 0 || bytes == 1)
    {
        fprintf(stderr, OD_BANNER "\nUsage: od_term <COM number> [BLAKE2s bytes: 0 or 2-16]\n");
        return 1;
    }
    tag_bytes = (size_t)bytes;
    setvbuf(stdout, NULL, _IONBF, 0);
    puts(OD_BANNER);
    open_port(com);
    printf("OpenDomus COM%d 9600 8N1, BLAKE2s: %d bytes\n", com, bytes);
    printf("Wake: %d zero bytes, %d ms gap\n", WAKE_BYTES, WAKE_GAP_US / 1000);
    puts("Enter command without $ | TAB scan | F2 list | ESC exit");
    terminal();
    free(nodes);
    CloseHandle(port);
    return 0;
}
