

#include "sc16is.h"

#include <algorithm>

#include "esphome/core/helpers.h"
#include "esphome/core/progmem.h"

namespace esphome::sc16is {

ESPHOME_LOG_TAG(TAG, "sc16is");

Sc16isRegister &Sc16isRegister::operator=(uint8_t value) {
  this->write_reg(value);
  return *this;
}

Sc16isRegister &Sc16isRegister::operator&=(uint8_t value) {
  this->write_reg(this->read_reg() & value);
  return *this;
}

Sc16isRegister &Sc16isRegister::operator|=(uint8_t value) {
  this->write_reg(this->read_reg() | value);
  return *this;
}


void Sc16isComponent::loop() {
    // Eingangs-Zustände einmal pro Loop-Durchlauf pollen (reduziert I2C-Traffic)
  // Nur lesen, wenn mindestens ein Pin als Input (Bit = 0 in pin_config_) genutzt wird
  if (this->pin_config_ != 0xFF) {
    this->input_state_ = this->reg(reg::iostate, 0);
  }

}


bool Sc16isComponent::read_pin_val_(uint8_t pin) {
    uint8_t mask = 1 << pin;
  // Bei Output-Pins den gepufferten Ausgangszustand zurückgeben, bei Inputs den aktuellen Wert lesen
  if (this->pin_config_ & mask) {
    return (this->output_state_ & mask) != 0;
  }
  this->input_state_ = this->reg(reg::iostate, 0);
  return (this->input_state_ & mask) != 0;
}

void Sc16isComponent::write_pin_val_(uint8_t pin, bool value) {
    uint8_t mask = 1 << pin;
  if (value) {
    this->output_state_ |= mask;
  } else {
    this->output_state_ &= ~mask;
  }
  this->reg(reg::iostate, 0) = this->output_state_;
}

void Sc16isComponent::set_pin_direction_(uint8_t pin, gpio::Flags flags) {
    uint8_t mask = 1 << pin;
  if (flags & gpio::FLAG_OUTPUT) {
    this->pin_config_ |= mask;   // Bit = 1 -> Output
  } else {
    this->pin_config_ &= ~mask;  // Bit = 0 -> Input
  }
  this->reg(reg::iodir, 0) = this->pin_config_;
}

void Sc16isGPIOPin::setup() {
  this->pin_mode(this->flags_);
}

void Sc16isGPIOPin::setup() {
 
 }


size_t Sc16isGPIOPin::dump_summary(char *buffer, size_t len) const {
   return snprintf(buffer, len, "GPIO%u on %s", this->pin_, this->parent_->get_name());
}


void Sc16isChannel::setup_channel() {
  if (!this->check_channel_down_()) {
    this->parent_->mark_failed();
    return;
  }
  this->receive_buffer_.clear();
  this->current_tx_bit9_ = false;
  this->set_line_param_();
  this->set_baudrate_();
  this->set_efcr_();
  this->reset_fifo_();
}


void Sc16isChannel::set_9bit_tx_bit_(bool bit9) {
  if (this->current_tx_bit9_ == bit9) {
    return;
  }
    // Warten, bis TX-FIFO und Shift-Register komplett leer sind (TEMT)
  uint32_t start_time = millis();
  while ((this->reg(reg::lsr) & lsr::tx_empty) == 0) {
    if (millis() - start_time > 100) {
      ESP_LOGW(TAG, "Channel %u: TX empty timeout before switching 9th bit", this->channel_);
      break;
    }
    delay(1);
  }

  uint8_t lcr_val = this->reg(reg::lcr);
  lcr_val &= ~(lcr::parity_en | lcr::parity_even | lcr::parity_force);

  if (bit9) {
    // 9. Bit = 1 (Forced 1 -> parity_en + parity_force, parity_even = 0)
    lcr_val |= (lcr::parity_en | lcr::parity_force);
  } else {
    // 9. Bit = 0 (Forced 0 -> parity_en + parity_even + parity_force)
    lcr_val |= (lcr::parity_en | lcr::parity_even | lcr::parity_force);
  }

  this->reg(reg::lcr) = lcr_val;
  this->current_tx_bit9_ = bit9;
}

void Sc16isChannel::dump_channel() {
   if (this->efcr_mode_) {
    ESP_LOGCONFIG(TAG,
                "  UART %s (Channel %u):\n"
                "    Baud rate: %" PRIu32 " Bd\n"
                "    Data bits: %u\n"
                "    Stop bits: %u\n"
                "    Parity: %s\n"
                "    EFCR - RS485 9 bit Mode: True",
                this->get_channel_name(), this->channel_, this->baud_rate_, this->data_bits_, this->stop_bits_,
                LOG_STR_ARG(uart::parity_to_str(this->parity_)));
  } else {
      
    ESP_LOGCONFIG(TAG,
                "  UART %s (Channel %u):\n"
                "    Baud rate: %" PRIu32 " Bd\n"
                "    Data bits: %u\n"
                "    Stop bits: %u\n"
                "    Parity: %s",
                this->get_channel_name(), this->channel_, this->baud_rate_, this->data_bits_, this->stop_bits_,
                LOG_STR_ARG(uart::parity_to_str(this->parity_)));
    } 
 }

void Sc16isChannel::reset_fifo_() {
   // FIFOs aktivieren (Bit 0) sowie RX-FIFO (Bit 1) und TX-FIFO (Bit 2) leeren
  this->reg(reg::fcr) = fcr::enable | fcr::rx_reset | fcr::tx_reset;

  // Kurze Wartezeit, bis der interne FIFO-Reset abgeschlossen ist
  delay(1);

  ESP_LOGD(TAG, "Channel %u: RX/TX FIFOs enabled and reset", this->channel_);
}

void Sc16isChannel::set_efcr_() {
  uint8_t efcr_val = this->reg(reg::efcr);
  if (this->efcr_mode_) {
    efcr_val |= efcr::mode_9bit;
    this->reg(reg::efcr) = efcr_val;

    // Parität auf Forced 0 setzen, damit LSR[2] (Parity Error) == 1 das 9. Bit (1) anzeigt
    uint8_t lcr_val = this->reg(reg::lcr);
    lcr_val |= (lcr::parity_en | lcr::parity_even | lcr::parity_force);
    this->reg(reg::lcr) = lcr_val;
  } else {
    efcr_val &= ~efcr::mode_9bit;
    this->reg(reg::efcr) = efcr_val;
  }
}


void Sc16isChannel::set_line_param_() {
   uint8_t lcr_val = 0;

  // 1. Datenbits festlegen
  switch (this->data_bits_) {
    case 5:
      lcr_val |= lcr::word_len_5;
      break;
    case 6:
      lcr_val |= lcr::word_len_6;
      break;
    case 7:
      lcr_val |= lcr::word_len_7;
      break;
    case 8:
    default:
      lcr_val |= lcr::word_len_8;
      break;
  }

    // 2. Stoppbits festlegen
  if (this->stop_bits_ == 2) {
    lcr_val |= lcr::stop_bits_2;
  } else {
    lcr_val |= lcr::stop_bits_1;
  }
    // 3. Parität festlegen
  switch (this->parity_) {
    case uart::UART_CONFIG_PARITY_EVEN:
      lcr_val |= lcr::parity_en | lcr::parity_even;
      break;
    case uart::UART_CONFIG_PARITY_ODD:
      lcr_val |= lcr::parity_en;
      break;
    case uart::UART_CONFIG_PARITY_NONE:
    default:
      break;
  }

  // Wert in das LCR-Register schreiben (Bit 7 / div_latch bleibt dabei 0)
  
  ESP_LOGD(TAG, "Channel %u: Line parameters set (LCR=0x%02X)", this->channel_, lcr_val);
  this->reg(reg::lcr) = lcr_val;
}

void Sc16isChannel::set_baudrate_() {
  if (this->baud_rate_ > this->parent_->crystal_ / 16) {
    this->baud_rate_ = this->parent_->crystal_ / 16;
    ESP_LOGD(TAG, "Requested baudrate too high for crystal=%" PRIu32 " Hz. Has been reduced to %" PRIu32 " Bd",
             this->parent_->crystal_, this->baud_rate_);
  }

  uint16_t divisor = (this->parent_->crystal_ + (this->baud_rate_ * 8)) / (this->baud_rate_ * 16);
  if (divisor == 0) {
    divisor = 1;
  }

  uint8_t dll = divisor & 0xFF;
  uint8_t dlh = (divisor >> 8) & 0xFF;

  ESP_LOGD(TAG, "Channel %u: crystal=%" PRIu32 ", baud=%" PRIu32 " -> divisor=%u (DLH=0x%02X, DLL=0x%02X)",
           this->channel_, this->parent_->crystal_, this->baud_rate_, divisor, dlh, dll);

  uint8_t current_lcr = this->reg(reg::lcr);
  this->reg(reg::lcr) = current_lcr | lcr::div_latch;

  this->reg(reg::dll) = dll;
  this->reg(reg::dlh) = dlh;

  this->reg(reg::lcr) = current_lcr & ~lcr::div_latch;
}


size_t Sc16isChannel::tx_in_fifo_() {
    // TXLVL gibt den FREIEN Platz im TX-FIFO zurück (64 = leer, 0 = voll)
  uint8_t free_space = this->reg(reg::txlvl);
  if (free_space > FIFO_SIZE) {
    return 0;
  }
  return FIFO_SIZE - free_space;
}

size_t Sc16isChannel::rx_in_fifo_() {
    // Anzahl der empfangenen Bytes im RX-FIFO (0 bis 64)
  return this->reg(reg::rxlvl);
}

bool Sc16isChannel::check_channel_down_() {
  constexpr uint8_t TEST_VAL_1 = 0x55;
  constexpr uint8_t TEST_VAL_2 = 0xAA;

  // Sicherstellen, dass wir im General Register Set sind (LCR != 0xBF, da 0x07 sonst TLR ist)
  uint8_t saved_lcr = this->reg(reg::lcr);
  if (saved_lcr == lcr::enhanced) {
    this->reg(reg::lcr) = 0x00;
  }

  // Test 1: 0x55 ins Scratchpad-Register schreiben und zurücklesen
  this->reg(reg::spr) = TEST_VAL_1;
  uint8_t read_back_1 = this->reg(reg::spr);

  // Test 2: 0xAA ins Scratchpad-Register schreiben und zurücklesen
  this->reg(reg::spr) = TEST_VAL_2;
  uint8_t read_back_2 = this->reg(reg::spr);

  // Vorheriges LCR wiederherstellen, falls nötig
  if (saved_lcr == lcr::enhanced) {
    this->reg(reg::lcr) = saved_lcr;
  }

  if (read_back_1 != TEST_VAL_1 || read_back_2 != TEST_VAL_2) {
    ESP_LOGE(TAG, "Channel %u communication check failed (wrote 0x%02X/0x%02X, read 0x%02X/0x%02X)",
             this->channel_, TEST_VAL_1, TEST_VAL_2, read_back_1, read_back_2);
    return false;
  }

  ESP_LOGV(TAG, "Channel %u communication check passed", this->channel_);
  return true;
}


bool Sc16isChannel::peek_byte(uint8_t *buffer) {
  if (this->available() == 0) {
    return false;
  }
  *buffer = this->receive_buffer_.front();
  return true;
}

size_t Sc16isChannel::available() {
  size_t min_free = this->efcr_mode_ ? 2 : 1;
  if ((RING_BUFFER_SIZE - this->receive_buffer_.size()) >= min_free) {
    this->xfer_fifo_to_buffer_();
  }
  return this->receive_buffer_.size();
}


bool Sc16isChannel::read_array(uint8_t *buffer, size_t length) {
  if (this->efcr_mode_ && (length % 2 != 0)) {
    ESP_LOGW(TAG, "Channel %u: 9-bit read_array expects even byte length (Big-Endian 16-bit words), got %zu",
             this->channel_, length);
  }

  if (this->available() < length) {
    return false;
  }
  for (size_t i = 0; i < length; i++) {
    buffer[i] = this->receive_buffer_.front();
    this->receive_buffer_.pop();
  }
  return true;
}


void Sc16isChannel::write_array(const uint8_t *buffer, size_t length) {
  // --- 9-BIT MODUS (Big-Endian: [High-Byte (Bit 9), Low-Byte (Daten)]) ---
  if (this->efcr_mode_) {
    if (length % 2 != 0) {
      ESP_LOGW(TAG, "Channel %u: 9-bit write_array requires even byte length (Big-Endian 16-bit words), got %zu",
               this->channel_, length);
    }

    size_t word_count = length / 2;
    for (size_t i = 0; i < word_count; i++) {
      uint8_t high_byte = buffer[i * 2];      // MSB: enthält Bit 8 (9. Bit)
      uint8_t low_byte  = buffer[i * 2 + 1];  // LSB: 8-Bit Nutzdaten

      bool bit9 = (high_byte & 0x01) != 0;
      this->set_9bit_tx_bit_(bit9);

      // Einzelnes Datenbyte in den TX-FIFO schreiben
      uint32_t start_time = millis();
      while (this->reg(reg::txlvl) == 0) {
        if (millis() - start_time > 100) {
          ESP_LOGW(TAG, "Channel %u: TX FIFO timeout while writing 9-bit byte", this->channel_);
          return;
        }
        delay(1);
      }
      this->reg(reg::thr).write_fifo(&low_byte, 1);
    }
    // Nach dem Senden wieder auf Forced 0 zurückstellen, damit Empfangen (LSR[2]) korrekt funktioniert
    if (this->current_tx_bit9_) {
      this->set_9bit_tx_bit_(false);
    }
    return;
  }

  // --- STANDARD 8-BIT MODUS ---
  size_t offset = 0;
  uint32_t start_time = millis();

  while (offset < length) {
    uint8_t free_space = this->reg(reg::txlvl);
    if (free_space > 0) {
      size_t chunk = std::min<size_t>(free_space, length - offset);
      this->reg(reg::thr).write_fifo(const_cast<uint8_t *>(buffer + offset), chunk);
      offset += chunk;
      start_time = millis();
    } else {
      if (millis() - start_time > 100) {
        ESP_LOGW(TAG, "Channel %u: TX FIFO timeout while writing", this->channel_);
        break;
      }
      delay(1);
    }
  }
}


uart::UARTFlushResult Sc16isChannel::flush() {
  uint32_t start_time = millis();
  // Warten, bis TX-FIFO komplett leer ist (txlvl == 64)
  while (this->reg(reg::txlvl) < FIFO_SIZE) {
    if (millis() - start_time > 100) {
      ESP_LOGW(TAG, "Channel %u: TX FIFO flush timeout", this->channel_);
      return uart::UARTFlushResult::UART_FLUSH_RESULT_FAILED;
    }
    delay(1);
  }
  return uart::UARTFlushResult::UART_FLUSH_RESULT_SUCCESS;
}

size_t Sc16isChannel::xfer_fifo_to_buffer_() {
  size_t rx_count = this->rx_in_fifo_();
  if (rx_count == 0) {
    return 0;
  }

  // --- 9-BIT MODUS (Big-Endian: [High-Byte (Bit 9), Low-Byte (Daten)]) ---
  if (this->efcr_mode_) {
    size_t free_bytes = RING_BUFFER_SIZE - this->receive_buffer_.size();
    size_t max_words = free_bytes / 2;  // Jedes 9-Bit-Wort benötigt 2 Bytes im Ringpuffer
    size_t to_read = std::min(rx_count, max_words);

    size_t bytes_pushed = 0;
    for (size_t i = 0; i < to_read; i++) {
      // 1. LSR zuerst lesen (gilt für das aktuelle Top-Byte im FIFO)
      uint8_t lsr_val = this->reg(reg::lsr);
      // 2. Datenbyte aus RHR lesen (rückt das FIFO um 1 weiter)
      uint8_t data_byte = this->reg(reg::rhr);

      // High-Byte (MSB): 0x01 bei 9. Bit = 1 (Parity Error in Forced-0), sonst 0x00
      uint8_t high_byte = (lsr_val & lsr::parity_err) ? 0x01 : 0x00;

      this->receive_buffer_.push(high_byte);
      this->receive_buffer_.push(data_byte);
      bytes_pushed += 2;
    }
    return bytes_pushed;
  }

  // --- STANDARD 8-BIT MODUS ---
  size_t free_ring = RING_BUFFER_SIZE - this->receive_buffer_.size();
  size_t to_read = std::min(rx_count, free_ring);
  if (to_read == 0) {
    return 0;
  }

  uint8_t temp_buf[FIFO_SIZE];
  this->reg(reg::rhr).read_fifo(temp_buf, to_read);

  for (size_t i = 0; i < to_read; i++) {
    this->receive_buffer_.push(temp_buf[i]);
  }
  return to_read;
}



}  // namespace esphome::sc16is
