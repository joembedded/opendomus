// OpenDomus test node - MIT License
#pragma once

#include <blake2s.h>
#include <opendomus_version.h>
#include "Settings.h"
#include "UserX.h"
#include "Measurements.h"
#include <stdio.h>
#include <string.h>

class OdNode {
public:
    enum Action { Silent, Reply, Pulse };
    char mac[17];
    char reply[224];
    Measurements measurements;

    Action poll() {
        int countdown;
        size_t bytes;
        if (!measurements.poll(countdown, bytes)) return Silent;
        return countdown < 0 ? respond(bytes, "D,%s", measurements.read())
                             : respond(bytes, "D%d,%s", countdown, measurements.read());
    }

    void setId(const uint8_t uid[16]) {
        uint8_t digest[8];
        hash(uid, 16, digest, sizeof digest);
        for (size_t i = 0; i < sizeof digest; ++i) {
            mac[2 * i] = hex()[digest[i] >> 4];
            mac[2 * i + 1] = hex()[digest[i] & 15];
        }
        mac[16] = '\0';
    }

    void reset() { used = 0; }

    // The original request remains in the RX buffer until the next '$'.
    bool receiving() const { return used != 0; }
    const char *acceptedFrame() const { return accepted ? frame : nullptr; }
    void clearAcceptedFrame() { accepted = false; }

    Action accept(uint8_t c) {
        if (c == '$') {
            accepted = false;
            frame[0] = '$';
            used = 1;
            return Silent;
        }
        if (!used) return Silent;
        if (c == '\r') {
            frame[used] = '\0';
            reset();
            return evaluate();
        }
        if (c < ' ' || c > '~' || c == '>' || used >= sizeof frame - 1) {
            reset();
            return Silent;
        }

        // Match the address incrementally, including multi-digit short IDs.
        if (used == 1 && (c == '#' || c == '?')) {
            addressLength = c == '#' ? 17 : 1;
        } else if (used == 1) {
            addressLength = strlen(settings.read(0));
            if (c != settings.read(0)[0]) reset();
        } else if (used <= addressLength) {
            char expected = frame[1] == '#' ? mac[used - 2] : settings.read(0)[used - 1];
            if (c != expected) reset();
        } else if (used == addressLength + 1 && (c < 'A' || c > 'Z')) {
            reset();
        }
        if (used) frame[used++] = c;
        return Silent;
    }

private:
    char frame[224]; // Up to 223 bytes from '$' through the tag, plus NUL.
    size_t used = 0, addressLength = 0;
    static const char *hex() { return "0123456789abcdef"; }

    static void hash(const void *p, size_t n, uint8_t *digest, size_t bytes) {
        blake2s_ctx ctx;
        blake2s_init(&ctx, bytes);
        blake2s_update(&ctx, p, n);
        blake2s_final(&ctx, digest);
    }

    static void tag(const char *text, size_t bytes, char *out) {
        uint8_t digest[16];
        hash(text, strlen(text), digest, bytes);
        base64_unpadded(digest, bytes, out);
    }

    // Validate unpadded Base64 before choosing the length of an error tag.
    static size_t tagSize(const char *s) {
        static const char alphabet[] =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        size_t n = strlen(s);
        if (n < 3 || n > 22 || n % 4 == 1 || strspn(s, alphabet) != n) return 0;
        size_t last = strchr(alphabet, s[n - 1]) - alphabet;
        if ((n % 4 == 2 && (last & 15)) || (n % 4 == 3 && (last & 3))) return 0;
        return n * 3 / 4;
    }

    template<typename... Args>
    Action respond(size_t bytes, const char *format, Args... args) {
        int start = snprintf(reply, sizeof reply, ">%s", settings.read(0));
        int count = snprintf(reply + start, sizeof reply - start, format, args...);
        if (count < 0) return Silent;
        size_t n = start + count;
        size_t suffix = bytes ? 1 + (bytes * 4 + 2) / 3 : 0;
        if (n + suffix + 2 > sizeof reply) return Silent;
        if (bytes) {
            tag(reply, bytes, reply + n + 1);
            reply[n] = '@';
            n += suffix;
        }
        reply[n++] = '\r';
        reply[n] = '\0';
        return Reply;
    }

    Action error(unsigned code, size_t bytes) {
        accepted = false;
        return quiet ? Silent : respond(bytes, "E,%u", code);
    }

    Action user(char *parameter, size_t bytes) {
        char *value = strchr(parameter, ',');
        if (value) *value++ = '\0';
        int index = decimal(parameter, 65535);
        if (value) value[-1] = ',';
        if (index < 0) return error(12, bytes);
        if (size_t(index) >= Settings::Count) return error(2, bytes);
        if (value) {
            Settings::Result result = settings.write(index, value);
            if (result != Settings::Ok)
                return error(result == Settings::Invalid ? 12 : 13, bytes);
            if (quiet) return Silent;
        }
        return respond(bytes, "U%d,%s", index, settings.read(index));
    }

    Action measure(const char *cmd, size_t bytes) {
        char mode = *cmd++;
        bool explicitIndex = *cmd >= '0' && *cmd <= '9';
        unsigned index = explicitIndex ? *cmd++ - '0' : 0;
        int repeat = 0;
        if (mode == 'R') {
            if (*cmd != ',' || (repeat = decimal(cmd + 1, 65535)) < 0)
                return error(12, bytes);
        } else if (*cmd) return error(12, bytes);
        if (mode == 'D') {
            if (index != 0) return error(2, bytes);
            const char *data = measurements.read();
            if (!data) return error(20, bytes);
            return explicitIndex ? respond(bytes, "D0,%s", data)
                                 : respond(bytes, "D,%s", data);
        }
        if (!measurements.start(mode, index, repeat, bytes)) return error(2, bytes);
        if (!measurements.announce()) return Silent;
        return respond(bytes, "W,%u,%u", measurements.count(), measurements.duration());
    }

    bool quiet = false, accepted = false;
    Action evaluate() {
        const bool broadcast = frame[1] == '?';
        const size_t start = addressLength + 1;
        if (strlen(frame) <= start) return Silent;
        char *cmd = frame + start;
        quiet = broadcast || *cmd == 'S';
        size_t bytes = 0;
        char *at = strchr(frame, '@');
        if (at) {
            *at++ = '\0';
            if (!*at || strchr(at, '@')) return Silent;
            bytes = tagSize(at);
            char expected[23];
            if (bytes) tag(frame, bytes, expected);
            if (!bytes || strcmp(at, expected)) return error(10, bytes ? bytes : 3);
        }

        // A complete, addressed frame with a valid optional tag takes over.
        // A bare '$', a partial address or a corrupt frame cannot cancel a job.
        measurements.cancel();
        accepted = true;
        Action action = dispatch(cmd, broadcast, bytes);
        if (at) at[-1] = '@';
        return action;
    }

    Action dispatch(char *cmd, bool broadcast, size_t bytes) {
        if (*cmd == 'T') {
            if (cmd[1]) return error(12, bytes);
            return broadcast ? Silent : respond(bytes, "T");
        }
        if (*cmd == 'U') {
            if (bytes < size_t(atoi(settings.read(2))) ||
                (!bytes && strchr(cmd, ',')))
                return error(11, bytes);
            return user(cmd + 1, bytes);
        }
        if (*cmd == 'X') {
            // Reserve >255X, @ plus 22 Base64 characters, CR and a terminator.
            char payload[sizeof reply - 5 - 23 - 1] = {};
            unsigned code = handleX(bytes, cmd + 1, broadcast, payload, sizeof payload);
            if (code == XSilent) return Silent;
            if (code) return error(code, bytes);
            if (broadcast) return Silent;
            for (char c : payload) {
                if (!c) return respond(bytes, "X%s", payload);
                if (c < ' ' || c > '~' || strchr("$>@", c)) return error(12, bytes);
            }
            return error(12, bytes);
        }
        if (strchr("MRSD", *cmd)) {
            if (bytes < size_t(atoi(settings.read(1)))) return error(11, bytes);
            return measure(cmd, bytes);
        }
        if (broadcast && !strncmp(cmd, "A,", 2) && strlen(cmd) == 35) {
            const char *low = cmd + 2;
            const char *high = cmd + 19;
            if (low[16] == ',' && strspn(low, hex()) == 16 &&
                strspn(high, hex()) == 16 && strncmp(low, mac, 16) <= 0 &&
                strcmp(mac, high) <= 0) return Pulse;
            accepted = false;
            return Silent;
        }
        if (!strcmp(cmd, "I") || !strcmp(cmd, "I0"))
            return respond(bytes, "I0,XIAO-SAMD21-ODB," OD_VERSION);
        if (!strcmp(cmd, "I1")) return respond(bytes, "I1,%s,P0.3", mac);
        if (!strcmp(cmd, "I2"))
            return respond(bytes, "I2,%s,%s", settings.read(1), settings.read(2));
        if (*cmd == 'I')
            return error(cmd[1] >= '3' && cmd[1] <= '9' && !cmd[2] ? 2 : 12, bytes);
        return error(1, bytes);
    }
};
