"""Firmware-Update des Geräts. Die Firmware steckt im Paket dieser Integration."""

from __future__ import annotations

from typing import Any

from homeassistant.components.update import UpdateDeviceClass, UpdateEntity, UpdateEntityFeature
from homeassistant.core import HomeAssistant

from .entity import LeskaEntity
from .zentrale import LeskaEintrag, Zentrale


async def async_setup_entry(hass: HomeAssistant, eintrag: LeskaEintrag, add) -> None:
    """Update-Entität anlegen."""
    add([Firmware(eintrag.runtime_data)])


class Firmware(LeskaEntity, UpdateEntity):
    """Installieren überträgt die Firmware im Heimnetz. Währenddessen steht das Licht kurz still."""

    _attr_device_class = UpdateDeviceClass.FIRMWARE
    _attr_supported_features = UpdateEntityFeature.INSTALL | UpdateEntityFeature.PROGRESS
    _attr_title = "LeskaLight Firmware"

    def __init__(self, z: Zentrale) -> None:
        super().__init__(z, "firmware")

    @property
    def installed_version(self) -> str | None:
        return self.coordinator.status.get("version")

    @property
    def latest_version(self) -> str | None:
        z = self.coordinator
        return z.firmware["version"] if z.firmware_neu else self.installed_version

    @property
    def in_progress(self) -> bool:
        return self.coordinator.installiert

    async def async_install(self, version: str | None, backup: bool, **kwargs: Any) -> None:
        await self.coordinator.installiere_firmware()
