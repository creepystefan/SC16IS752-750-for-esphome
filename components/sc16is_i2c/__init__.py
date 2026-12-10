import esphome.config_validation as cv

CODEOWNERS = ["@creepystefan"]
DOMAIN = "sc16is_i2c"
DEPENDENCIES = ["i2c"]
AUTO_LOAD = ["sc16is"]

CONFIG_SCHEMA = cv.Schema({})