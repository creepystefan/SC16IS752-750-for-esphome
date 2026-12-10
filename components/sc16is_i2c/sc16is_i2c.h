#pragma once
#include <bitset>
#include <memory>
#include "esphome/core/component.h"
#include "esphome/components/uart/uart.h"
#include "esphome/components/i2c/i2c.h"
#include "esphome/components/sc16is/sc16is.h"

namespace esphome::sc16is_i2c {

class Sc16isComponentI2C;

// using namespace sc16is;

class Sc16isRegisterI2C : public sc16is::Sc16isRegister {
 public:
  uint8_t read_reg() const override;
  void write_reg(uint8_t value) override;
  void read_fifo(uint8_t *data, size_t length) const override;
  void write_fifo(uint8_t *data, size_t length) override;

 protected:
  friend Sc16isComponentI2C;
  Sc16isRegisterI2C(sc16is::Sc16isComponent *const comp, uint8_t reg, uint8_t channel)
      : sc16is::Sc16isRegister(comp, reg, channel) {}
};


class Sc16isComponentI2C final : public sc16is::Sc16isComponent, public i2c::I2CDevice {
 public:
  sc16is::Sc16isRegister &reg(uint8_t reg, uint8_t channel) override {
    reg_i2c_.register_ = reg;
    reg_i2c_.channel_ = channel;
    return reg_i2c_;
  }

  
  void setup() override;
  void dump_config() override;

  uint8_t base_address_;                   ///< base address of I2C device
  Sc16isRegisterI2C reg_i2c_{this, 0, 0};  ///< init to this component
};

}  // namespace esphome::sc16is_i2c
