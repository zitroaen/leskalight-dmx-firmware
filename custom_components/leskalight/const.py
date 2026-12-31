"""Feste Werte."""

from homeassistant.const import Platform

DOMAIN = "leskalight"
VERSION = "0.4.0"
CONF_IDENTITY = "identity"
CONF_SENDSPIN_HOST = "sendspin_host"
SENDSPIN_PORT = 8927
UDP_PORT = 4210
PLATFORMS = [Platform.BUTTON, Platform.LIGHT, Platform.NUMBER, Platform.SELECT, Platform.SENSOR, Platform.SWITCH, Platform.UPDATE]
SPEKTRUM = {"n_disp_bins": 16, "scale": "mel", "f_min": 30, "f_max": 12000}
BASS_BINS = 2  # bis etwa 260 Hz
