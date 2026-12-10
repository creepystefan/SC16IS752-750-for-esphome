from esphome import pins
import esphome.codegen as cg
from esphome.components import i2c, sc16is
import esphome.config_validation as cv
from esphome.const import CONF_ADDRESS, CONF_ID
from esphome.cpp_generator import MockObj
from esphome.types import ConfigType

CODEOWNERS = ["@creepystefan"]
DEPENDENCIES = ["i2c"]
AUTO_LOAD = ["sc16is", "sc16is_i2c"]

DOMAIN = "sc16is750_i2c"
MULTI_CONF = True
CONF_SC16IS750_I2C = "sc16is750_i2c"

sc16is_ns = cg.esphome_ns.namespace("sc16is")
sc16is_i2c_ns = cg.esphome_ns.namespace("sc16is_i2c")
Sc16isComponentI2C = sc16is_i2c_ns.class_(
    "Sc16isComponentI2C", sc16is.Sc16isComponent, i2c.I2CDevice
)

Sc16isGPIOPin = sc16is_ns.class_(
    "Sc16isGPIOPin", cg.GPIOPin, cg.Parented.template(Sc16isComponentI2C)
)

CONFIG_SCHEMA = cv.All(
    sc16is.SC16ISBASE_SCHEMA.extend(
        {
            cv.GenerateID(): cv.declare_id(Sc16isComponentI2C),
        }
    )
    .extend(i2c.i2c_device_schema(0x48))
    .extend(
        {
            cv.Optional(CONF_ADDRESS, default=0x48): cv.All(
                cv.i2c_address,
                cv.int_range(min=0x48, max=0x57),
            ),
        }
    ),
    sc16is.check_channel_max_1,
)


async def to_code(config: ConfigType) -> None:
    var = cg.new_Pvariable(config[CONF_ID])
    cg.add(var.set_name(str(config[CONF_ID])))
    await sc16is.register_sc16is(var, config)
    await i2c.register_i2c_device(var, config)


SC16IS750_PIN_SCHEMA = cv.All(
    sc16is.SC16IS_PIN_SCHEMA.extend(
        {
            cv.GenerateID(): cv.declare_id(Sc16isGPIOPin),
            cv.Required(CONF_SC16IS750_I2C): cv.use_id(Sc16isComponentI2C),
        }
    ),
    sc16is.validate_pin_mode,
)


@pins.PIN_SCHEMA_REGISTRY.register(CONF_SC16IS750_I2C, SC16IS750_PIN_SCHEMA)
async def sc16is75x_pin_to_code(config: ConfigType) -> MockObj:
    return await pins.new_parented_pin(config, CONF_SC16IS750_I2C)
