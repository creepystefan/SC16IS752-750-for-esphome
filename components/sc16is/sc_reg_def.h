
#ifndef SC16IS_REG_H_
#define SC16IS_REG_H_

#pragma once

namespace esphome::sc16is {


// ============================================================================
// REGISTER OFFSETS
// ============================================================================

// 1. General Register Set (LCR[7] == 0)
namespace reg {
    constexpr uint8_t rhr         = 0x00; // R: Receive Holding Register
    constexpr uint8_t thr         = 0x00; // W: Transmit Holding Register
    constexpr uint8_t ier         = 0x01; // R/W: Interrupt Enable Register
    constexpr uint8_t iir         = 0x02; // R: Interrupt Identification Register
    constexpr uint8_t fcr         = 0x02; // W: FIFO Control Register
    constexpr uint8_t lcr         = 0x03; // R/W: Line Control Register
    constexpr uint8_t mcr         = 0x04; // R/W: Modem Control Register
    constexpr uint8_t lsr         = 0x05; // R: Line Status Register
    constexpr uint8_t msr         = 0x06; // R: Modem Status Register
    constexpr uint8_t tcr         = 0x06; // R/W: Transmission Control Register 
    constexpr uint8_t spr         = 0x07; // R/W: Scratchpad Register
    constexpr uint8_t tlr         = 0x07; // R/W: Trigger Level Register

    // 2. Special Register Set (LCR[7] == 1, LCR != 0xBF)
    constexpr uint8_t dll         = 0x00; // R/W: Divisor Latch Low Byte
    constexpr uint8_t dlh         = 0x01; // R/W: Divisor Latch High Byte

    // 3. Enhanced Register Set (LCR == 0xBF)
    constexpr uint8_t efr         = 0x02; // R/W: Enhanced Features Register
    constexpr uint8_t xon1        = 0x04; // R/W: XON1 Word
    constexpr uint8_t xon2        = 0x05; // R/W: XON2 Word
    constexpr uint8_t xoff1       = 0x06; // R/W: XOFF1 Word
    constexpr uint8_t xoff2       = 0x07; // R/W: XOFF2 Word

    // 4. Extra/GPIO Register Set (Immer zugänglich)
    constexpr uint8_t txlvl       = 0x08; // R: Transmitter FIFO Level Register
    constexpr uint8_t rxlvl       = 0x09; // R: Receiver FIFO Level Register
    constexpr uint8_t iodir       = 0x0A; // R/W: I/O Pin Direction Register
    constexpr uint8_t iostate     = 0x0B; // R: I/O Pin State Register
    constexpr uint8_t iointena    = 0x0C; // R/W: I/O Interrupt Enable Register
    constexpr uint8_t iocontrol   = 0x0E; // R/W: I/O Control Register
    constexpr uint8_t efcr        = 0x0F; // R/W: Extra Features Control Register       9 bit Mode RS485 Address or Data
}

// ============================================================================
// REGISTER BIT DEFINITIONS
// ============================================================================

// IER (Interrupt Enable Register) Bits
namespace ier {
    constexpr uint8_t rhr         = 1 << 0; // Enable Receiver Holding Register Interrupt
    constexpr uint8_t thr         = 1 << 1; // Enable Transmitter Holding Register Empty Interrupt
    constexpr uint8_t lsr         = 1 << 2; // Enable Receiver Line Status Interrupt
    constexpr uint8_t msr         = 1 << 3; // Enable Modem Status Interrupt
    constexpr uint8_t sleep       = 1 << 4; // Enable Sleep Mode (requires EFR[4] == 1)
    constexpr uint8_t xoff        = 1 << 5; // Enable XOFF Interrupt
    constexpr uint8_t rts         = 1 << 6; // Enable RTS Interrupt
    constexpr uint8_t cts         = 1 << 7; // Enable CTS Interrupt
}

// FCR (FIFO Control Register) Bits
namespace fcr {
    constexpr uint8_t enable      = 1 << 0; // Enable RX/TX FIFOs
    constexpr uint8_t rx_reset    = 1 << 1; // Reset RX FIFO pointer
    constexpr uint8_t tx_reset    = 1 << 2; // Reset TX FIFO pointer
    constexpr uint8_t rx_trig_8   = 0x0 << 6; // RX Trigger Level 8 bytes
    constexpr uint8_t rx_trig_16  = 0x1 << 6; // RX Trigger Level 16 bytes
    constexpr uint8_t rx_trig_56  = 0x2 << 6; // RX Trigger Level 56 bytes
    constexpr uint8_t rx_trig_60  = 0x3 << 6; // RX Trigger Level 60 bytes
}

// LCR (Line Control Register) Bits
namespace lcr {
    constexpr uint8_t word_len_5  = 0x0 << 0;
    constexpr uint8_t word_len_6  = 0x1 << 0;
    constexpr uint8_t word_len_7  = 0x2 << 0;
    constexpr uint8_t word_len_8  = 0x3 << 0;
    constexpr uint8_t stop_bits_1 = 0x0 << 2;
    constexpr uint8_t stop_bits_2 = 1 << 2;
    constexpr uint8_t parity_en   = 1 << 3;
    constexpr uint8_t parity_even = 1 << 4;
    constexpr uint8_t div_latch   = 1 << 7; // Enable access to DLL/DLH
    constexpr uint8_t enhanced    = 0xBF;   // Mode to access Enhanced registers
}

// EFR (Enhanced Features Register) Bits
namespace efr {
    constexpr uint8_t enable      = 1 << 4; // Enhanced Functions Enable
    constexpr uint8_t auto_rts    = 1 << 6; // Auto-RTS Flow Control Enable
    constexpr uint8_t auto_cts    = 1 << 7; // Auto-CTS Flow Control Enable
}

// IOCONTROL (I/O Control Register) Bits
namespace iocontrol {
    constexpr uint8_t reset       = 1 << 3; // Software Reset
}

} // namespace sc16is

#endif // SC16IS_REG_H_

