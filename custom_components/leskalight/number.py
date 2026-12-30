"""Zahlen."""

from __future__ import annotations

from homeassistant.components.number import NumberEntity, NumberMode
from homeassistant.const import UnitOfTime
from homeassistant.core import HomeAssistant
from homeassistant.helpers.entity import EntityCategory

from .entity import LeskaEntity
from .zentrale import LeskaEintrag, Zentrale


async def async_setup_entry(hass: HomeAssistant, eintrag: LeskaEintrag, add) -> None:
    """Zahlen anlegen."""
    add([Vorlauf(eintrag.runtime_data)])


class Vorlauf(LeskaEntity, NumberEntity):
    """So viel früher kommt das Licht."""

    _attr_native_min_value, _attr_native_max_value, _attr_native_step = -300, 300, 5
    _attr_native_unit_of_measurement = UnitOfTime.MILLISECONDS
    _attr_mode = NumberMode.BOX
    _attr_entity_category = EntityCategory.CONFIG
    _attr_icon = "mdi:timer-sync-outline"

    def __init__(self, z: Zentrale) -> None:
        super().__init__(z, "lead")

    @property
    def native_value(self) -> float:
        return self.live["set"]["lead"]

    async def async_set_native_value(self, value: float) -> None:
        await self.coordinator.befehl(set={"lead": int(value)})
