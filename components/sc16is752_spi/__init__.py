from esphome import pins
import esphome.codegen as cg
from esphome.components import sc16is, spi
import esphome.config_validation as cv
from esphome.const import CONF_ID
from esphome.cpp_generator import MockObj
from esphome.types import ConfigType

CODEOWNERS = ["@creepystefan"]
DEPENDENCIES = ["spi"]
AUTO_LOAD = ["sc16is", "sc16is_spi"]

DOMAIN = "sc16is752_spi"
MULTI_CONF = True
CONF_SC16IS752_SPI = "sc16is752_spi"

sc16is_ns = cg.esphome_ns.namespace("sc16is")
sc16is_spi_ns = cg.esphome_ns.namespace("sc16is_spi")
Sc16isComponentSPI = sc16is_spi_ns.class_(
    "Sc16isComponentSPI", sc16is.Sc16isComponent, spi.SPIDevice
)

Sc16isGPIOPin = sc16is_ns.class_(
    "Sc16isGPIOPin", cg.GPIOPin, cg.Parented.template(Sc16isComponentSPI)
)

CONFIG_SCHEMA = cv.All(
    sc16is.SC16ISBASE_SCHEMA.extend(
        {
            cv.GenerateID(): cv.declare_id(Sc16isComponentSPI),
        }
    ).extend(spi.spi_device_schema(cs_pin_required=True)),
    sc16is.check_channel_max_2,
)


async def to_code(config: ConfigType) -> None:
    var = cg.new_Pvariable(config[CONF_ID])
    cg.add(var.set_name(str(config[CONF_ID])))
    await sc16is.register_sc16is(var, config)
    await spi.register_spi_device(var, config)


SC16IS752_PIN_SCHEMA = cv.All(
    sc16is.SC16IS_PIN_SCHEMA.extend(
        {
            cv.GenerateID(): cv.declare_id(Sc16isGPIOPin),
            cv.Required(CONF_SC16IS752_SPI): cv.use_id(Sc16isComponentSPI),
        }
    ),
    sc16is.validate_pin_mode,
)


@pins.PIN_SCHEMA_REGISTRY.register(CONF_SC16IS752_SPI, SC16IS752_PIN_SCHEMA)
async def sc16is75x_pin_to_code(config: ConfigType) -> MockObj:
    return await pins.new_parented_pin(config, CONF_SC16IS752_SPI)
