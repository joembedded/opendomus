// OpenDomus test node - MIT License
#pragma once

// Main loop only. Queue a short USB message without writing during bus RX.
void logEvent(const char *format, ...) __attribute__((format(printf, 1, 2)));
