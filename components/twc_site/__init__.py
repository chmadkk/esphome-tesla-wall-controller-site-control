"""Load the FC100 controller and its protocol/policy headers as one unit."""

import esphome.codegen as cg
import esphome.config_validation as cv

CONFIG_SCHEMA = cv.Schema({})


async def to_code(config):
    cg.add_global(cg.RawStatement('#include "esphome/components/twc_site/site_controller_control.h"'))
