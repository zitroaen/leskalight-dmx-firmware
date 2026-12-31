"""LeskaLight DMX in Home Assistant."""

from __future__ import annotations

import voluptuous as vol
from homeassistant.const import CONF_HOST
from homeassistant.core import HomeAssistant, ServiceCall
from homeassistant.exceptions import ConfigEntryNotReady, HomeAssistantError, ServiceValidationError
from homeassistant.helpers import config_validation as cv

from .const import DOMAIN, PLATFORMS
from .geraet import GeraetFehler
from .panel import melde_an
from .zentrale import LeskaEintrag, Zentrale

CONFIG_SCHEMA = cv.config_entry_only_config_schema(DOMAIN)


async def async_setup(hass: HomeAssistant, config: dict) -> bool:
    """Aktionen und das Lichtpult anmelden."""
    await melde_an(hass)

    def zentrale() -> Zentrale:
        for eintrag in hass.config_entries.async_loaded_entries(DOMAIN):
            return eintrag.runtime_data
        raise ServiceValidationError("LeskaLight ist nicht eingerichtet oder nicht erreichbar")

    async def szene(call: ServiceCall) -> None:
        await zentrale().befehl(scene=call.data["look"], beats=call.data["beats"])

    async def erstelle(call: ServiceCall) -> None:
        await zentrale().erstelle_show(call.data["name"], call.data["description"], call.data.get("ai_task"))

    async def speichere(call: ServiceCall) -> None:
        z = zentrale()
        try:
            await z.geraet.speichere_show(call.data["show"])
            await z.lade_stammdaten()
        except GeraetFehler as err:
            raise HomeAssistantError(str(err)) from err
        await z.async_request_refresh()

    async def loesche(call: ServiceCall) -> None:
        z = zentrale()
        try:
            await z.geraet.loesche_show(call.data["name"])
            await z.lade_stammdaten()
        except GeraetFehler as err:
            raise HomeAssistantError(str(err)) from err
        await z.async_request_refresh()

    name = vol.All(cv.string, vol.Length(min=1, max=31))
    hass.services.async_register(
        DOMAIN, "play_scene", szene, vol.Schema({vol.Required("look"): cv.string, vol.Optional("beats", default=8): vol.All(vol.Coerce(int), vol.Range(1, 64))})
    )
    hass.services.async_register(
        DOMAIN,
        "create_show",
        erstelle,
        vol.Schema({vol.Required("name"): name, vol.Required("description"): cv.string, vol.Optional("ai_task"): cv.entity_id}),
    )
    hass.services.async_register(DOMAIN, "save_show", speichere, vol.Schema({vol.Required("show"): dict}))
    hass.services.async_register(DOMAIN, "delete_show", loesche, vol.Schema({vol.Required("name"): name}))
    return True


async def async_setup_entry(hass: HomeAssistant, eintrag: LeskaEintrag) -> bool:
    """Gerät einrichten."""
    z = Zentrale(hass, eintrag, eintrag.data[CONF_HOST])
    try:
        await z.starte()
    except (GeraetFehler, OSError) as err:
        await z.stoppe()
        raise ConfigEntryNotReady(str(err)) from err
    try:
        await z.async_config_entry_first_refresh()
    except ConfigEntryNotReady:
        await z.stoppe()
        raise
    eintrag.runtime_data = z
    await hass.config_entries.async_forward_entry_setups(eintrag, PLATFORMS)
    return True


async def async_unload_entry(hass: HomeAssistant, eintrag: LeskaEintrag) -> bool:
    """Gerät entfernen."""
    if gut := await hass.config_entries.async_unload_platforms(eintrag, PLATFORMS):
        await eintrag.runtime_data.stoppe()
    return gut
