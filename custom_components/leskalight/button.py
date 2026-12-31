"""Tasten."""

from __future__ import annotations

from collections.abc import Awaitable, Callable
from typing import Any

from homeassistant.components.button import ButtonEntity
from homeassistant.core import HomeAssistant
from homeassistant.helpers.entity import EntityCategory

from .entity import LeskaEntity
from .zentrale import LeskaEintrag, Zentrale

TASTEN: dict[str, tuple[str, Callable[[Zentrale], Awaitable[Any]]]] = {
    "next_look": ("mdi:skip-next", lambda z: z.befehl(next=True)),
    "flash": ("mdi:flash", lambda z: z.befehl(bump="flash", hold=400)),
    "strobe_bump": ("mdi:flash-alert", lambda z: z.befehl(bump="strobe", hold=3000)),
    "tap": ("mdi:gesture-tap", lambda z: z.geraet.live(tap=True)),
    "remember_track": ("mdi:heart-plus", lambda z: z.merke_titelstil()),
    "forget_track": ("mdi:heart-remove", lambda z: z.vergiss_titelstil()),
}


async def async_setup_entry(hass: HomeAssistant, eintrag: LeskaEintrag, add) -> None:
    """Tasten anlegen. Nebel nur, wenn eine Nebelmaschine im Patch ist."""
    z = eintrag.runtime_data
    tasten = dict(TASTEN)
    if any(t["role"] == "fog" and any(f["type"] == t["id"] for f in z.rig["fixtures"]) for t in z.rig["types"]):
        tasten["smoke"] = ("mdi:weather-fog", lambda z: z.befehl(smoke=3))
    add([*(Taste(z, k, *v) for k, v in tasten.items()), Suche(z), NochEinmal(z)])


class Taste(LeskaEntity, ButtonEntity):
    """Eine Taste."""

    def __init__(self, z: Zentrale, schluessel: str, icon: str, tut: Callable[[Zentrale], Awaitable[Any]]) -> None:
        super().__init__(z, schluessel)
        self._attr_icon = icon
        self._tut = tut

    async def async_press(self) -> None:
        await self._tut(self.coordinator)


class Suche(Taste):
    """Jetzt nach einer neuen Firmware sehen."""

    _attr_entity_category = EntityCategory.CONFIG

    def __init__(self, z: Zentrale) -> None:
        super().__init__(z, "firmware_check", "mdi:cloud-search-outline", lambda z: z.suche_update())


class NochEinmal(Taste):
    """Die mitgelieferte Firmware erneut übertragen, auch ohne neue Version."""

    _attr_entity_category = EntityCategory.CONFIG

    def __init__(self, z: Zentrale) -> None:
        super().__init__(z, "firmware_reinstall", "mdi:memory-arrow-down", lambda z: z.installiere_firmware())
