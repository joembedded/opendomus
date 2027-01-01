// OpenDomus 8-channel 1-Wire node for Seeeduino XIAO (SAMD21) - MIT License
#include <Arduino.h>
#include "OdNode.h"
#include "BusStandby.h"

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
    node.measurements.begin();
    Serial1.begin(baud, SERIAL_8N1);
    // The core ISR silently discards framing errors. Read status and data
    // together in loop(). D7 wakes the CPU from standalone standby.
    NVIC_DisableIRQ(SERCOM4_IRQn);
    PM->SLEEP.reg = PM_SLEEP_IDLE_CPU;
    SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk;
    NVMCTRL->CTRLB.bit.SLEEPPRM = NVMCTRL_CTRLB_SLEEPPRM_DISABLED_Val;
    lastActivity = micros();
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
}

void receiveByte() {
    const bool bad = sercom4.isUARTError();
    const int c = sercom4.availableDataUART() ? sercom4.readDataUART() : -1;
    if (bad) clearUartError();
    lastActivity = micros();
    if (bad || c < 0) {
        node.reset();
    } else if (pending == OdNode::Silent) {
        pending = node.accept(c);
        if (pending != OdNode::Silent) requestEnd = lastActivity;
    }
}

void loop() {
    if (sercom4.availableDataUART() || sercom4.isUARTError()) receiveByte();
    uint32_t now = micros();
    bool automatic = false;
    if (pending == OdNode::Silent) {
        if (now - lastActivity >= idleUs) node.reset();
        if (node.measurements.busy()) {
            pending = node.poll(now - lastActivity >= dataGapUs);
            if (pending == OdNode::Silent) return;
            automatic = true;
        } else {
            // Stay available for USB uploads. Without a host, wake on D7.
            static bool standalone = false;
            if (now - lastActivity >= idleUs && (standalone ||
                (millis() >= 5000 && !USBDevice.configured()))) {
                if (!standalone) BusStandby::disconnectUsb();
                standalone = true;
                BusStandby::waitForRx();
                lastActivity = micros();
            }
            return;
        }
    }
    if (!automatic && now - requestEnd < turnaroundUs) return;
    if (pending == OdNode::Pulse) {
        sendPulse();
    } else {
        for (const char *p = node.reply; *p; ++p) {
            sercom4.writeDataUART(*p);
            if (sercom4.availableDataUART()) sercom4.readDataUART();
        }
        while (!SERCOM4->USART.INTFLAG.bit.TXC) {}
        if (automatic) node.measurements.sent();
    }
    pending = OdNode::Silent;
    lastActivity = micros();
}

