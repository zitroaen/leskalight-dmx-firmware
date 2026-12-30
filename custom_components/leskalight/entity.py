"""Gemeinsame Grundlage."""

from __future__ import annotations

from typing import Any

from homeassistant.helpers.update_coordinator import CoordinatorEntity

from .zentrale import Zentrale


class LeskaEntity(CoordinatorEntity[Zentrale]):
    """Eine Entität des Geräts."""

    _attr_has_entity_name = True

    def __init__(self, z: Zentrale, schluessel: str) -> None:
        super().__init__(z)
        self._attr_unique_id = f"{z.config_entry.unique_id}_{schluessel}"
        self._attr_translation_key = schluessel
        self._attr_device_info = z.device_info

    @property
    def live(self) -> dict[str, Any]:
        """Letzter Stand vom Gerät."""
        return self.coordinator.data
