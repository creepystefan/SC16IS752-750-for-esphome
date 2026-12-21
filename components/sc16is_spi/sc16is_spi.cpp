#include "sc16is_spi.h"
#include "esphome/core/log.h"

namespace esphome::sc16is_spi {

ESPHOME_LOG_TAG(TAG, "sc16is_spi");

using namespace sc16is;

// Bit 7: 1 = Read, 0 = Write | Bits 6..3: Register | Bits 2..1: Channel | Bit 0: 0
inline uint8_t make_spi_subaddress(uint8_t reg, uint8_t channel, bool is_read) {
  uint8_t addr = ((reg & 0x0F) << 3) | ((channel & 0x03) << 1);
  if (is_read) {
    addr |= 0x80;
  }
  return addr;
}

uint8_t Sc16isRegisterSPI::read_reg() const {
  auto *spi_comp = static_cast<Sc16isComponentSPI *>(this->comp_);
  uint8_t subaddr = make_spi_subaddress(this->register_, this->channel_, true);

  spi_comp->enable();
  spi_comp->write_byte(subaddr);
  uint8_t value = spi_comp->read_byte();
  spi_comp->disable();

  return value;
}

void Sc16isRegisterSPI::read_fifo(uint8_t *data, size_t length) const {
  if (length == 0) {
    return;
  }
  auto *spi_comp = static_cast<Sc16isComponentSPI *>(this->comp_);
  uint8_t subaddr = make_spi_subaddress(this->register_, this->channel_, true);

  spi_comp->enable();
  spi_comp->write_byte(subaddr);
  spi_comp->read_array(data, length);
  spi_comp->disable();
}

void Sc16isRegisterSPI::write_reg(uint8_t value) {
  auto *spi_comp = static_cast<Sc16isComponentSPI *>(this->comp_);
  uint8_t subaddr = make_spi_subaddress(this->register_, this->channel_, false);

  spi_comp->enable();
  spi_comp->write_byte(subaddr);
  spi_comp->write_byte(value);
  spi_comp->disable();
}

void Sc16isRegisterSPI::write_fifo(uint8_t *data, size_t length) {
  if (length == 0) {
    return;
  }
  auto *spi_comp = static_cast<Sc16isComponentSPI *>(this->comp_);
  uint8_t subaddr = make_spi_subaddress(this->register_, this->channel_, false);

  spi_comp->enable();
  spi_comp->write_byte(subaddr);
  spi_comp->write_array(data, length);
  spi_comp->disable();
}

void Sc16isComponentSPI::setup() {
  ESP_LOGI(TAG, "Initializing SPI for %s chip...", this->get_name());
  this->spi_setup();

  ESP_LOGI(TAG, "Resetting %s chip...", this->get_name());
  // Software-Reset auslösen (Bit 3 in IOCONTROL setzen)
  this->reg(reg::iocontrol, 0) = iocontrol::reset;

  // Kurze Pause, damit der interne Oszillator und die Register sauber starten
  delay(3);

  // GPIO-Cache nach Hardware-Reset synchronisieren (alle Pins sind nach Reset Inputs)
  this->pin_config_ = 0x00;
  this->output_state_ = 0x00;
  this->input_state_ = this->reg(reg::iostate, 0);

  ESP_LOGI(TAG, "Setting up %s SPI...", this->get_name());
  for (auto *child : this->children_) {
    child->setup_channel();
  }
}

void Sc16isComponentSPI::dump_config() {
  ESP_LOGCONFIG(TAG,
                "Initialization of %s with UARTs completed\n"
                "  Crystal: %" PRIu32,
                this->get_name(), this->crystal_);

  LOG_PIN("  CS Pin: ", this->cs_);

  for (auto *child : this->children_) {
    child->dump_channel();
  }
}

}  // namespace esphome::sc16is_spi
