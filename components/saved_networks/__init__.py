"""saved_networks: the panel remembers up to five Wi-Fi networks instead of
ESPHome's one, and tries the last one that worked first."""

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.const import CONF_ID

try:  # ESPHome 2026.12 sizes the station list at build time
    from esphome.components.wifi import request_wifi_network_slots
except ImportError:
    request_wifi_network_slots = None

CODEOWNERS = ["@ApolloAutomation"]
DEPENDENCIES = ["wifi"]

saved_networks_ns = cg.esphome_ns.namespace("saved_networks")
SavedNetworks = saved_networks_ns.class_("SavedNetworks", cg.Component)

# Same as MAX_NETWORKS in network_list.h
MAX_NETWORKS = 5

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(SavedNetworks),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    # Room for every saved network
    if request_wifi_network_slots is not None:
        request_wifi_network_slots(MAX_NETWORKS)
    # The gameday component serves the list over /gameday/wifi when this is built in.
    cg.add_define("USE_GAMEDAY_SAVED_NETWORKS")
