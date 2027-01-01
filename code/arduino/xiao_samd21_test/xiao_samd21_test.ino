// OpenDomus test node for Seeeduino XIAO (SAMD21) - MIT License
#include <Arduino.h>
#include <stdarg.h>
#include "OdNode.h"
#include "BusStandby.h"

#ifndef OD_SIMULATE_SLEEP
#define OD_SIMULATE_SLEEP 1  // Set to 0 for repeated RX-only standby even with USB power.
#endif

#ifndef SEEED_XIAO_M0
#error Select Seeeduino XIAO with the Arduino USB stack and SERCOM4 USART.
#endif

constexpr uint32_t baud = 9600;
constexpr uint32_t idleUs = (30UL * 10000000 + baud - 1) / baud;
constexpr uint32_t turnaroundUs = 5500; // Includes stop bit sampling margin.
// Allow 30 ms for master priority plus margin for USB buffering and scheduling.
constexpr uint32_t dataGapUs = 50000;
constexpr uint32_t pulseUs = 30000;
OdNode node;
OdNode::Action pending = OdNode::Silent;
uint32_t lastActivity, requestEnd;
uint32_t wakes, replies, pulses, errors;
bool sleeping;
bool simulateSleep = true;
bool production = !OD_SIMULATE_SLEEP;
bool usbOffline, standbyTest, traceEnabled;
uint32_t standbyArmTime, standbyWakes, wakeTime;
bool wakeLogPending;
bool automaticData;
bool commandLog = true;
uint32_t commandTime;
char userMessage[48];
uint32_t userMessageTime;

void setup() {
    // Same four words and byte order as the XIAO USB serial number.
    const uintptr_t words[] = {0x0080A00C, 0x0080A040, 0x0080A044, 0x0080A048};
    uint8_t uid[16];
    for (unsigned i = 0; i < 4; ++i) {
        uint32_t word = *reinterpret_cast<const volatile uint32_t *>(words[i]);
        for (unsigned j = 0; j < 4; ++j) uid[4*i+j] = word >> (24 - 8*j);
    }
    node.setId(uid);
    settings.begin();
    randomSeed(micros() ^ load32_le(uid));
    Serial.begin(115200);
    beginActuators();
    UserSensors::begin();
    Serial1.begin(baud, SERIAL_8N1);
    // The core ISR silently discards framing errors. Read status and data
    // together in loop(), using the IRQ only to wake the sleeping CPU.
    NVIC_DisableIRQ(SERCOM4_IRQn);
    PM->SLEEP.reg = PM_SLEEP_IDLE_CPU;
    SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk;
    NVMCTRL->CTRLB.bit.SLEEPPRM = NVMCTRL_CTRLB_SLEEPPRM_DISABLED_Val;
    lastActivity = micros();
}

const char *sleepMode() {
    if (UserSensors::needsClock()) return "awake";
    if (production || standbyTest) return "standby";
    return simulateSleep ? "simulated" : "idle";
}

bool loggingActive() {
    return traceEnabled && !production && !usbOffline && Serial.dtr();
}

void logEvent(const char *format, ...) {
    if (!loggingActive()) return;
    va_list args;
    va_start(args, format);
    vsnprintf(userMessage, sizeof userMessage, format, args);
    va_end(args);
    userMessageTime = millis();
}

void printEvent(const char *event, uint32_t when, bool sleepEvent) {
    if (!loggingActive()) return;
    char line[88];
    if (sleepEvent) snprintf(line, sizeof line, "[%lu ms] %s (%s)\r\n", when, event, sleepMode());
    else snprintf(line, sizeof line, "[%lu ms] %s\r\n", when, event);
    Serial.print(line);
}

void serviceUsb() {
    if (usbOffline || production) return;
    // Let the host finish opening the monitor. Skip the greeting if a client
    // sends a command immediately and expects its response on the first line.
    static bool connected, greet;
    static uint32_t opened;
    const bool dtr = Serial.dtr();
    if (dtr != connected) {
        connected = dtr;
        greet = connected;
        opened = millis();
    }
    if (!Serial.available()) {
        if (greet && (!simulateSleep || millis() - opened >= 150)) {
            greet = false;
            Serial.println("OpenDomus XIAO ready. Press h for help or ? for status.");
        }
        return;
    }
    int key = Serial.read();
    if (key < 0 || key == '\r' || key == '\n') return;
    greet = false;
    switch (key) {
        case 'h':
            Serial.print("h help | ? status | ! restart\r\n"
                         "v toggle log (RX, application events, sleep and wake)\r\n"
                         "c show or hide RX while logging\r\n"
                         "d simulate | s IDLE | t one STANDBY (USB disconnects, wake via D7)\r\n");
            return;
        case '!': NVIC_SystemReset(); return;
        case 's': standbyTest = false; simulateSleep = false; break;
        case 'd': standbyTest = false; simulateSleep = true; break;
        case 'v': traceEnabled = !traceEnabled; break;
        case 'c':
            if (!traceEnabled) {
                Serial.println("Log is off. Press v to enable logging first.");
                return;
            }
            commandLog = !commandLog;
            break;
        case 't':
            if (UserSensors::needsClock()) {
                Serial.println("STANDBY disabled while counting pulses.");
                return;
            }
            standbyTest = true;
            standbyArmTime = millis();
            Serial.println("STANDBY in 250 ms. Wake via OD-Bus, then reopen USB.");
            return;
        case '?': break;
        default: {
            char info[64];
            if (key >= 32 && key <= 126)
                snprintf(info, sizeof info, "Unknown key '%c' (0x%02X). Press h for help.", key, unsigned(key));
            else
                snprintf(info, sizeof info, "Unknown key 0x%02X. Press h for help.", unsigned(key));
            Serial.println(info);
            return;
        }
    }
    char status[180];
    snprintf(status, sizeof status,
             "MAC=%s sleep=%s wakes=%lu replies=%lu pulses=%lu errors=%lu standbyWakes=%lu rx=%s log=%s\r\n",
             node.mac, sleepMode(), wakes, replies, pulses, errors, standbyWakes,
             traceEnabled && commandLog ? "on" : "off", traceEnabled ? "on" : "off");
    Serial.print(status);
}

void waitForBus() {
    // Standalone boards automatically switch to standby after USB discovery.
    static bool usbChecked = false;
    if (!usbChecked && millis() >= 5000) {
        usbChecked = true;
        if (!usbOffline && !USBDevice.configured()) production = true;
    }
    if (usbOffline && !production) {
        BusStandby::reconnectUsb();
        usbOffline = false;
    }
    serviceUsb();
    if (production || (standbyTest && millis() - standbyArmTime >= 250)) {
        if (!usbOffline) {
            BusStandby::disconnectUsb();
            usbOffline = true;
        }
        BusStandby::waitForRx();
        ++standbyWakes;
        ++wakes;
        lastActivity = micros();
        sleeping = false;
        standbyTest = false;
        return;
    }
    if (simulateSleep || standbyTest) return;
    // PRIMASK lets a pending IRQ wake WFI without entering the core ISR.
    // Suspend the tick only during IDLE. No protocol deadline is pending.
    __disable_irq();
    SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;
    NVIC_ClearPendingIRQ(SERCOM4_IRQn);
    NVIC_EnableIRQ(SERCOM4_IRQn);
    if (!sercom4.availableDataUART() && !sercom4.isUARTError()) {
        __DSB();
        __WFI();
    }
    NVIC_DisableIRQ(SERCOM4_IRQn);
    SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;
    __enable_irq();
}

void clearUartError() {
    SERCOM4->USART.STATUS.reg = SERCOM_USART_STATUS_FERR |
        SERCOM_USART_STATUS_PERR | SERCOM_USART_STATUS_BUFOVF;
    SERCOM4->USART.INTFLAG.reg = SERCOM_USART_INTFLAG_ERROR;
}

void sendPulse() {
    // D6 = PB08. Preload LOW before switching TX from SERCOM4 to GPIO.
    auto &port = PORT->Group[PORTB];
    port.OUTCLR.reg = 1u << 8;
    port.DIRSET.reg = 1u << 8;
    port.PINCFG[8].bit.PMUXEN = 0;
    const uint32_t start = micros();
    while (micros() - start < pulseUs) {}
    port.PINCFG[8].bit.PMUXEN = 1;
    // Our own BREAK loops back through the transceiver as a framing error.
    while (sercom4.availableDataUART()) sercom4.readDataUART();
    clearUartError();
    ++pulses;
}

void receiveByte() {
    const bool bad = sercom4.isUARTError();
    const int c = sercom4.availableDataUART() ? sercom4.readDataUART() : -1;
    if (bad) clearUartError();
    lastActivity = micros();
    if (sleeping) {
        sleeping = false;
        ++wakes;
        wakeTime = millis();
        wakeLogPending = true;
    }
    if (bad || c < 0) {
        ++errors;
        node.reset();
    } else if (pending == OdNode::Silent) {
        // Timestamp the request before dispatch. Our own reply also echoes a CR.
        const bool endOfRequest = c == '\r' && node.receiving();
        if (endOfRequest) commandTime = millis();
        pending = node.accept(c);
        if (endOfRequest && (!commandLog || !loggingActive()))
            node.clearAcceptedFrame();
        if (pending != OdNode::Silent) requestEnd = lastActivity;
    }
}

void loop() {
    if (sercom4.availableDataUART() || sercom4.isUARTError()) receiveByte();
    uint32_t now = micros();
    // Defer work until a gap between frames. Do not mix USB and bus output.
    if (pending == OdNode::Silent && now - lastActivity >= turnaroundUs) {
        if (wakeLogPending && (node.acceptedFrame() || userMessage[0] || now - lastActivity >= idleUs)) {
            if (traceEnabled) printEvent("WAKE D7", wakeTime, true);
            wakeLogPending = false;
        }
        if (const char *request = node.acceptedFrame()) {
            if (commandLog && loggingActive()) {
                char line[256]; // Timestamp, RX, up to 223 request bytes, CRLF and NUL.
                snprintf(line, sizeof line, "[%lu ms] RX %s\r\n", commandTime, request);
                Serial.print(line);
            }
            node.clearAcceptedFrame();
        }
        if (userMessage[0]) {
            printEvent(userMessage, userMessageTime, false);
            userMessage[0] = 0;
        }
        if (node.measurements.silent() && !node.receiving()) node.poll();
    }
    if (pending == OdNode::Silent && node.measurements.busy()) {
        // Keep SysTick active while a conversion is pending, including S.
        // The bus remains available for individually addressed reads.
        if (now - lastActivity >= idleUs) {
            node.reset();
            serviceUsb();
        }
        // Re-arm the gap on every received byte, including wake bytes, foreign
        // traffic and our own final stop bit. Keep listening throughout.
        if (!node.measurements.silent() && now - lastActivity >= dataGapUs &&
            node.poll() == OdNode::Reply) {
            automaticData = true;
            pending = OdNode::Reply;
        }
        if (pending == OdNode::Silent) return;
    }
    if (pending != OdNode::Silent) {
        if (!automaticData && now - requestEnd < turnaroundUs) return;
        if (pending == OdNode::Pulse) {
            sendPulse();
        } else {
            // Read back our own echo while the UART shifts out the reply.
            for (const char *p = node.reply; *p; ++p) {
                sercom4.writeDataUART(*p);
                if (sercom4.availableDataUART()) sercom4.readDataUART();
            }
            while (!SERCOM4->USART.INTFLAG.bit.TXC) {}
            if (automaticData) node.measurements.sent();
            ++replies;
        }
        automaticData = false;
        pending = OdNode::Silent;
        lastActivity = micros();
    } else if (sleeping || now - lastActivity >= idleUs) {
        node.reset();
        if (UserSensors::needsClock()) {
            serviceUsb();
            return;
        }
        if (!sleeping && traceEnabled) printEvent("SLEEP", millis(), true);
        sleeping = true;
        waitForBus();
    }
}
