// XIAO SAMD21 standby with asynchronous wake on D7 (PB09 / EXTINT9).
// OpenDomus test node - MIT License
#pragma once
#include <Arduino.h>
#include <wiring_private.h>

namespace BusStandby {
constexpr uint32_t rxMask = 1u << 9;

inline void disconnectUsb() {
    USBDevice.detach();
    USBDevice.end();
    USBDevice.standby();
    NVIC_DisableIRQ(USB_IRQn);
    NVIC_ClearPendingIRQ(USB_IRQn);
}

inline void reconnectUsb() {
    USBDevice.init();
    USBDevice.attach();
}

// The interrupt is used as a wake request only. PRIMASK stays set until
// the level interrupt has been disarmed, so the ISR cannot loop on LOW.
inline void wakeRequest() {}

inline void waitForRx() {
    __disable_irq();
    const uint32_t enabled = NVIC->ISER[0];
    const uint32_t tick = SysTick->CTRL;
    SysTick->CTRL = tick & ~SysTick_CTRL_TICKINT_Msk;
    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk;
    NVIC->ICER[0] = enabled;

    // Leave TX on SERCOM4 at its idle level. Only RX changes function.
    SERCOM4->USART.CTRLB.bit.RXEN = 0;
    while (SERCOM4->USART.SYNCBUSY.bit.CTRLB) {}
    attachInterrupt(PIN_SERIAL1_RX, wakeRequest, LOW);
    PORT->Group[PORTB].PINCFG[9].bit.INEN = 1;
    EIC->INTFLAG.reg = rxMask;
    NVIC_ClearPendingIRQ(EIC_IRQn);
    NVIC_EnableIRQ(EIC_IRQn);
    SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
    while (!(EIC->INTFLAG.reg & rxMask)) {
        __DSB();
        __WFI();
        __ISB();
    }
    SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk;
    detachInterrupt(PIN_SERIAL1_RX);
    EIC->INTFLAG.reg = rxMask;
    NVIC_DisableIRQ(EIC_IRQn);
    NVIC_ClearPendingIRQ(EIC_IRQn);
    NVIC->ISER[0] = enabled;
    SysTick->CTRL = tick;
    __enable_irq();

    // Discard the partial wake byte. Do not wait indefinitely on a stuck bus.
    const uint32_t start = micros();
    while (!(PORT->Group[PORTB].IN.reg & rxMask) && micros() - start < 1500) {}
    pinPeripheral(PIN_SERIAL1_RX, PIO_SERCOM_ALT);
    SERCOM4->USART.CTRLB.bit.RXEN = 1;
    while (SERCOM4->USART.SYNCBUSY.bit.CTRLB) {}
}
} // namespace BusStandby
