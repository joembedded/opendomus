/*
 * od_term.c - Interactive OpenDomus master for Windows (9600 baud, 8N1).
 * Send commands, check UART echoes and BLAKE2s tags, and display bus traffic.
 *
 * Usage: od_term <COM number> [BLAKE2s bytes]
 * Example: od_term 8 3 opens COM8 with 3-byte tags. Use 2-16 bytes or
 * omit the second argument (or use 0) to send commands without a tag.
 * Type ?I without a leading $ and press Enter to request identification.
 * Press $ at an empty prompt to stop the last measurement target.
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
#include "../opendomus_errors.h"

enum
{
    LINE_MAX_OD = 1024,
    FRAME_CAP = LINE_MAX_OD + 26,
    WAKE_BYTES = 3,
    WAKE_GAP_US = 10000,
    ECHO_MS = 500,
    PULSE_MS = 65,
    GAP_MS = 48,
    MASTER_MS = 16,
    RESPONSE_MS = 125,
    EARLY_GAP_MS = 25,
    /* Allow for W wire time (up to 50 ms), USB delivery and scheduling. */
    DATA_MARGIN_MS = 80
};

static HANDLE port;
static size_t tag_bytes;
static uint64_t *nodes;
static size_t count, capacity;

/* GetTickCount64 can advance by an entire scheduler tick in under 1 ms. */
static ULONGLONG clock_ms(void)
{
    static LARGE_INTEGER frequency;
    LARGE_INTEGER ticks;
    if (!frequency.QuadPart)
        QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&ticks);
    return (ULONGLONG)(ticks.QuadPart * 1000 / frequency.QuadPart);
}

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
static char job_address[18]; /* Keep the original target even after W from a MAC. */
static ULONGLONG last_activity, reserved_until;
static int target, required, new_address;
static int remaining, announced;
static char data_index;
static ULONGLONG measurement_deadline, interval_ms;
static int number(const char *s, int limit);

static int wait_duration(const char *cmd)
{
    if (strncmp(cmd, "W,", 2))
        return -1;
    /* A valid W announces one through ten fields. Do not schedule a
       takeover from the timing of a malformed announcement. */
    const char *comma = cmd + 2;
    if (!strncmp(comma, "10,", 3))
        comma += 2;
    else if (*comma >= '1' && *comma <= '9')
        ++comma;
    if (*comma != ',' || comma == cmd + 2 || (comma[1] == '0' && comma[2]))
        return -1;
    return number(comma + 1, INT_MAX);
}

/* Reads use D or D0. Only an R series can return a positive countdown. */
static int matches_reply(const char *cmd)
{
    if (*cmd == 'E')
        return cmd[1] == ',' && cmd[2] != '0' && number(cmd + 2, INT_MAX) > 0;
    if (pending == 'T')
        return !strcmp(cmd, "T");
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
        if (!cmd || bytes < 0)
            return;
        if (strchr("MRS", *cmd))
        {
            size_t length = strcspn(frame + 1, "ABCDEFGHIJKLMNOPQRSTUVWXYZ");
            snprintf(job_address, sizeof job_address, "%.*s", (int)length, frame + 1);
        }
        if (frame[1] == '?' && strchr("AK", *cmd))
            reserved_until = clock_ms() + RESPONSE_MS;
        if (*cmd == 'S' ||
            (frame[1] == '?' && (strchr("AKQXT", *cmd) || (*cmd == 'U' && strchr(cmd, ',')))))
            return;
        pending = *cmd;
        measurement_deadline = clock_ms() + 300 + ECHO_MS;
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
                measurement_deadline = clock_ms() + interval_ms + ECHO_MS;
                new_address = target = atoi(frame + 1);
            }
            else if (pending == 'R' && *cmd == 'D' && remaining > 0)
            {
                --remaining;
                measurement_deadline = clock_ms() + interval_ms + ECHO_MS;
            }
            else
                pending = 0;
        }
    }
}

static const char *node_error(int code)
{
    switch (code)
    {
    case OD_UNKNOWN_COMMAND: return "Unknown command";
    case OD_UNSUPPORTED: return "Unsupported subcommand, program or index";
    case OD_INVALID_TAG: return "Invalid checksum";
    case OD_MISSING_TAG: return "Checksum missing or too short";
    case OD_INVALID_PARAMETER: return "Invalid syntax or value";
    case OD_STORAGE_FAILURE: return "Storage failure";
    case OD_NO_RESULT: return "No measurement stored";
    case OD_BUSY: return "Measurement in progress";
    case OD_LINE_LOW: return "Line stuck LOW (possible short)";
    case OD_NO_RESPONSE: return "No sensor response";
    case OD_VALUE_HIGH: return "Value above range";
    case OD_VALUE_LOW: return "Value below range";
    case OD_TIMEOUT: return "Measurement timeout";
    case OD_SENSOR_CHECKSUM: return "Sensor checksum mismatch";
    case OD_DRIVER_FAILURE: return "Driver failure";
    case OD_SENSOR_TYPE: return "Unexpected sensor type";
    case OD_INVALID_DATA: return "Invalid sensor data";
    case OD_SENSOR_CONFIG: return "Unsupported sensor configuration";
    case OD_SUPPLY_FAILURE: return "Supply voltage out of range";
    case OD_CALIBRATION: return "Missing or invalid calibration";
    case OD_SENSOR_FAILURE: return "Internal sensor failure";
    case OD_STALE_DATA: return "Stale measurement";
    default: return "Unknown node error";
    }
}

/* A field ends at the next comma or the end of the untagged payload. */
static int field_error(const char *field)
{
    if (strncmp(field, "Err", 3) || field[3] < '1' || field[3] > '9') return 0;
    int code = 0;
    for (const char *p = field + 3; *p && *p != ','; ++p)
    {
        int digit = *p - '0';
        if (digit < 0 || digit > 9 || code > (INT_MAX - digit) / 10) return 0;
        code = code * 10 + digit;
    }
    return code;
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
        size_t length = *cmd == 'X' ? strlen(cmd) : strcspn(cmd, ",");
        printf("  [%s %.*s] [cmd %.*s]", frame[0] == '$' ? "to" : "from",
               (int)(cmd - frame - 1), frame + 1, (int)length, cmd);
        if (cmd[length])
            printf(" [data %s]", cmd + length + 1);
        if (*frame == '>' && bytes >= 0 && !strncmp(cmd, "E,", 2))
            printf(" [Node error: %s]", node_error(number(cmd + 2, INT_MAX)));
        if (*frame == '>' && bytes >= 0 && *cmd == 'D')
        {
            unsigned index = 0;
            const char *comma = cmd + length;
            while (comma && *comma)
            {
                ++index;
                int code = field_error(comma + 1);
                if (code) printf(" [Field %u: %s]", index, node_error(code));
                comma = strchr(comma + 1, ',');
            }
        }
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

static void delay_us(int us)
{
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
    due.QuadPart = -10LL * us;
    if (!SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE) ||
        WaitForSingleObject(timer, INFINITE) != WAIT_OBJECT_0)
        io_error("Timer");
}

static void transmit(const char *frame, int wake)
{
    if (wake)
    {
        static const unsigned char zeros[WAKE_BYTES] = {0};
        write_bytes(zeros, sizeof zeros);
        /* Include wire time even if the driver buffers the write. */
        delay_us(WAKE_GAP_US + (WAKE_BYTES * 10000000 + 9599) / 9600);
    }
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
    if (b.length || b.errors)
        last_activity = clock_ms();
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
    while (clock_ms() - last_activity < MASTER_MS)
        delay_us(1000);
    transmit(frame, 1);
    int cancelled = 0;
    ULONGLONG deadline = clock_ms() + ECHO_MS;
    for (;;)
    {
        if (_kbhit() && read_key() == 27)
            cancelled = 1; /* Finish the current echo and pulse window. */
        Batch b = receive();
        int waiting = *echo.next != '\0';
        if (!consume(&echo, &b))
        {
            puts("Scan error: echo mismatch or UART overflow.");
            return -1;
        }
        ULONGLONG now = clock_ms();
        if (waiting && !*echo.next)
            deadline = now + PULSE_MS;
        if (now >= deadline)
        {
            if (!*echo.next)
                return cancelled ? -1 : echo.hit;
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

static int measuring(void)
{
    return pending == 'M' || pending == 'R';
}

/* Only take over the active measurement. Do not lose track of a different
   node's automatic data or start a scan in the middle of a series. */
static int addresses_job(const char *line)
{
    const char *cmd = parse_address(line, 1);
    return cmd && (line[0] == '?' ||
        (strlen(job_address) == (size_t)(cmd - line) &&
         !strncmp(line, job_address, (size_t)(cmd - line))) ||
        (target >= 0 && line[0] != '#' && atoi(line) == target));
}

static int can_send(ULONGLONG now)
{
    ULONGLONG gap = now - last_activity;
    if (now < reserved_until || gap < MASTER_MS)
        return 0;
    if (!measuring())
        return !pending || gap >= RESPONSE_MS;
    if (!announced)
        /* R always sends W. On the XIAO, allow time to see the start
           of W before interrupting an M with a delayed direct reply. */
        return pending == 'M' && gap >= EARLY_GAP_MS && gap <= 30;
    /* A late keystroke must not race the next D. Wait for its CR if the
       estimated conversion is nearly done. Always use the early gap. */
    return gap <= EARLY_GAP_MS || gap + DATA_MARGIN_MS < interval_ms;
}

static void terminal(void)
{
    char line[LINE_MAX_OD + 1] = {0}, frame[FRAME_CAP];
    char sent[FRAME_CAP];
    ManualEcho check = {0};
    size_t used = 0, rx = 0;
    int overflow = 0, bad_echo = 0;
    int queued = 0;
    last_activity = clock_ms();
    printf("od> ");
    for (;;)
    {
        ULONGLONG previous = last_activity;
        Batch b = receive();
        ULONGLONG now = clock_ms();
        const char *error = check_echo(&check, &b, now);
        if (error)
        {
            job_address[0] = '\0';
            bad_echo = 1;
            printf("\n%s\nod> %s", error, line);
        }
        if (rx && now - previous >= GAP_MS)
            rx = 0;
        if (b.errors)
        {
            rx = 0;
            printf("\n[UART status 0x%lx]\nod> %s", b.errors, line);
        }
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
                if (!queued)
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
        if (!rx && measuring() && now >= measurement_deadline)
        {
            pending = 0;
            printf("\nMeasurement timeout.\nod> %s", line);
        }
        if (queued)
        {
            if (rx || check.echo.next || b.length || b.errors || !can_send(now))
            {
                if (!b.length)
                    delay_us(1000);
                continue;
            }
            int key = queued;
            queued = 0;
            if (key == '$')
            {
                if (!*job_address)
                {
                    printf("No measurement target. Enter an address and T.\nod> %s", line);
                    continue;
                }
                snprintf(line, sizeof line, "%sT", job_address);
                printf("Stop %s\n", job_address);
            }
            if (measuring() && (key == '\t' || !addresses_job(line)))
            {
                if (key != '\t')
                {
                    used = 0;
                    line[0] = '\0';
                }
                printf("Stop the measurement first ($).\nod> %s", line);
                continue;
            }
            if (key == '\t')
            {
                puts("Scanning... ESC cancels.");
                pending = 0;
                count = 0;
                int ok = scan_range(0, UINT64_MAX, probe);
                printf("Scan %s: %zu node(s).\n", ok ? "complete" : "stopped", count);
            }
            else
            {
                /* The measuring node is listening. Send '$' in the gap
                   without adding the normal 13 ms wake sequence. */
                int wake = !measuring() || line[0] == '?';
                pending = 0;
                bad_echo = 0;
                encode(sent, line);
                transmit(sent, wake);
                expect_echo(&check, sent, clock_ms());
                if (!wake)
                    check.echo.wake_left = 0;
                used = 0;
                line[0] = '\0';
            }
            printf("od> %s", line);
            continue;
        }
        if (!_kbhit())
        {
            if (!b.length)
            {
                if (measuring() || check.echo.next)
                    delay_us(1000);
                else
                    Sleep(1);
            }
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
        else if (key == '\t' || key == '\r' || (key == '$' && !used && !overflow))
        {
            putchar('\n');
            if (key != '\r')
                queued = key;
            else if (overflow || strpbrk(line, "$>@") || (used && !parse_address(line, 1)))
            {
                puts(overflow ? "Line too long. Command discarded." :
                                "Enter address and command without $, > or @.");
                used = 0;
                overflow = 0;
                line[0] = '\0';
            }
            else if (used)
                queued = key;
            if (!queued)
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
    puts("Enter command without $ | $ stop last measurement | TAB scan | F2 list | ESC exit");
    terminal();
    free(nodes);
    CloseHandle(port);
    return 0;
}
