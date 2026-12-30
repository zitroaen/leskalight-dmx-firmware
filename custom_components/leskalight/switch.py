"""Schalter."""

from __future__ import annotations

from typing import Any

from homeassistant.components.switch import SwitchEntity
from homeassistant.core import HomeAssistant
from homeassistant.helpers.entity import EntityCategory

from .entity import LeskaEntity
from .zentrale import LeskaEintrag, Zentrale


async def async_setup_entry(hass: HomeAssistant, eintrag: LeskaEintrag, add) -> None:
    """Schalter anlegen."""
    z = eintrag.runtime_data
    add([Blackout(z, "blackout"), Einstellung(z, "strobe"), Einstellung(z, "fog"), Songtexte(z, "lyrics")])


class Blackout(LeskaEntity, SwitchEntity):
    """Alles dunkel, die Show läuft im Hintergrund weiter."""

    _attr_icon = "mdi:lightbulb-group-off"

    @property
    def is_on(self) -> bool:
        return self.live["blackout"]

    async def async_turn_on(self, **kwargs: Any) -> None:
        await self.coordinator.befehl(blackout=True)

    async def async_turn_off(self, **kwargs: Any) -> None:
        await self.coordinator.befehl(blackout=False)


class Einstellung(LeskaEntity, SwitchEntity):
    """Einstellung am Gerät."""

    _attr_entity_category = EntityCategory.CONFIG

    def __init__(self, z: Zentrale, feld: str) -> None:
        super().__init__(z, feld)
        self._feld = feld

    @property
    def is_on(self) -> bool:
        return self.live["set"][self._feld]

    async def async_turn_on(self, **kwargs: Any) -> None:
        await self.coordinator.befehl(set={self._feld: True})

    async def async_turn_off(self, **kwargs: Any) -> None:
        await self.coordinator.befehl(set={self._feld: False})


class Songtexte(LeskaEntity, SwitchEntity):
    """Szenen zu Wörtern im Songtext."""

    _attr_entity_category = EntityCategory.CONFIG

    @property
    def is_on(self) -> bool:
        return self.coordinator.merk["songtexte"]

    async def async_turn_on(self, **kwargs: Any) -> None:
        await self.coordinator.merke(songtexte=True)

    async def async_turn_off(self, **kwargs: Any) -> None:
        await self.coordinator.merke(songtexte=False)
