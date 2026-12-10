#pragma once
#include <memory>
#include "esphome/core/component.h"
#include "esphome/components/uart/uart.h"
#include "esphome/components/spi/spi.h"
#include "esphome/components/sc16is/sc16is.h"

namespace esphome::sc16is_spi {

class Sc16isComponentSPI;

class Sc16isRegisterSPI : public sc16is::Sc16isRegister {
 public:
  uint8_t read_reg() const override;
  void write_reg(uint8_t value) override;
  void read_fifo(uint8_t *data, size_t length) const override;
  void write_fifo(uint8_t *data, size_t length) override;

 protected:
  friend Sc16isComponentSPI;
  Sc16isRegisterSPI(sc16is::Sc16isComponent *const comp, uint8_t reg, uint8_t channel)
      : sc16is::Sc16isRegister(comp, reg, channel) {}
};

class Sc16isComponentSPI final
    : public sc16is::Sc16isComponent,
      public spi::SPIDevice<spi::BIT_ORDER_MSB_FIRST, spi::CLOCK_POLARITY_LOW, spi::CLOCK_PHASE_LEADING,
                            spi::DATA_RATE_4MHZ> {
 public:
  sc16is::Sc16isRegister &reg(uint8_t reg, uint8_t channel) override {
    reg_spi_.register_ = reg;
    reg_spi_.channel_ = channel;
    return reg_spi_;
  }

  void setup() override;
  void dump_config() override;

  Sc16isRegisterSPI reg_spi_{this, 0, 0};
};

}  // namespace esphome::sc16is_spi