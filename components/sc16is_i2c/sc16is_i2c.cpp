#include "sc16is_i2c.h"
#include "esphome/core/log.h"

namespace esphome::sc16is_i2c {

ESPHOME_LOG_TAG(TAG, "sc16is_i2c");

using namespace sc16is;

enum RegType { REG = 0, FIFO = 1 };  ///< Register or FIFO

inline uint8_t make_subaddress(uint8_t reg, uint8_t channel) {
  return ((reg & 0x0F) << 3) | ((channel & 0x03) << 1);
}

uint8_t Sc16isRegisterI2C::read_reg() const {
  auto *i2c_comp = static_cast<Sc16isComponentI2C *>(this->comp_);
  uint8_t subaddr = make_subaddress(this->register_, this->channel_);
  uint8_t value = 0;

  // Nutzt automatisch i2c_comp->address_
  if (!i2c_comp->read_byte(subaddr, &value)) {
    ESP_LOGE(TAG, "failed to read register 0x%02X (Channel %u) an I2C-Address 0x%02X",
             this->register_, this->channel_, i2c_comp->get_i2c_address());
    return 0;
  }
  return value;

}

void Sc16isRegisterI2C::read_fifo(uint8_t *data, size_t length) const {
   if (length == 0) {
    return;
  }
  auto *i2c_comp = static_cast<Sc16isComponentI2C *>(this->comp_);
  uint8_t subaddr = make_subaddress(this->register_, this->channel_);

  // Liest 'length' Bytes am Stück aus dem FIFO-Register (0x00)
  if (!i2c_comp->read_bytes(subaddr, data, length)) {
    ESP_LOGE(TAG, "failed to read %zu Bytes of FIFO (Channel %u) an I2C-Address 0x%02X",
             length, this->channel_, i2c_comp->get_i2c_address());
  }
}

void Sc16isRegisterI2C::write_reg(uint8_t value) {
    auto *i2c_comp = static_cast<Sc16isComponentI2C *>(this->comp_);
  uint8_t subaddr = make_subaddress(this->register_, this->channel_);

  if (!i2c_comp->write_byte(subaddr, value)) {
    ESP_LOGE(TAG, "failed to write register 0x%02X (Kanal %u) an I2C-Adresse 0x%02X",
             this->register_, this->channel_, i2c_comp->get_i2c_address());
  }
 
}

void Sc16isRegisterI2C::write_fifo(uint8_t *data, size_t length) {
    if (length == 0) {
    return;
  }
  auto *i2c_comp = static_cast<Sc16isComponentI2C *>(this->comp_);
  uint8_t subaddr = make_subaddress(this->register_, this->channel_);

  // Schreibt 'length' Bytes am Stück in das FIFO-Register (0x00)
  if (!i2c_comp->write_bytes(subaddr, data, length)) {
    ESP_LOGE(TAG, "failed to write %zu Bytes on FIFO (Channel %u) an I2C-Address 0x%02X",
             length, this->channel_, i2c_comp->get_i2c_address());
  }
}


void Sc16isComponentI2C::setup() {
   ESP_LOGI(TAG, "Resetting %s chip...", this->get_name());
  
  // Software-Reset auslösen (Bit 3 in IOCONTROL setzen).
  // Das Bit setzt sich im Chip automatisch wieder auf 0 zurück.
  this->reg(reg::iocontrol, 0) = iocontrol::reset;
  
  // Kurze Pause (1-2 ms), damit der interne Oszillator und die Register sauber starten.
  delay(3);

  ESP_LOGI(TAG, "Setting up %s I2C (Adresse: 0x%02X)...",this->get_name(), this->address_);
  for (auto *child : this->children_) {
    child->setup_channel();
  }
}

void Sc16isComponentI2C::dump_config() {
  ESP_LOGCONFIG(TAG,
                "Initialization of %s with  UARTs completed\n"
                "  Crystal: %" PRIu32,
                this->get_name(), this->crystal_);

  //this->address_ = this->base_address_;  // we restore the base_address before display (less confusing)
  LOG_I2C_DEVICE(this);

  for (auto *child : this->children_) {
    child->dump_channel();
  }
}

}  // namespace esphome::sc16is_i2c
