"""Die Show als Lampe und jede einzelne Lampe von Hand."""

from __future__ import annotations

from typing import Any

from homeassistant.components.light import ATTR_BRIGHTNESS, ATTR_EFFECT, ATTR_RGB_COLOR, ColorMode, LightEntity, LightEntityFeature
from homeassistant.core import HomeAssistant

from .entity import LeskaEntity
from .zentrale import LeskaEintrag, Zentrale

FARBEN = {"red", "green", "blue", "white", "amber"}


async def async_setup_entry(hass: HomeAssistant, eintrag: LeskaEintrag, add) -> None:
    """Lampen anlegen."""
    z = eintrag.runtime_data
    typen = {t["id"]: t for t in z.rig["types"]}
    lampen = [Lampe(z, f, typen[f["type"]]) for f in z.rig["fixtures"] if typen[f["type"]]["role"] != "fog"]
    add([ShowLicht(z), *lampen])


class ShowLicht(LeskaEntity, LightEntity):
    """An: Die Automatik läuft. Helligkeit: alles zusammen. Effekt: Look."""

    _attr_color_mode = ColorMode.BRIGHTNESS
    _attr_supported_color_modes = {ColorMode.BRIGHTNESS}
    _attr_supported_features = LightEntityFeature.EFFECT
    _attr_icon = "mdi:spotlight-beam"

    def __init__(self, z: Zentrale) -> None:
        super().__init__(z, "show")

    @property
    def is_on(self) -> bool:
        return self.live["mode"] == "auto"

    @property
    def brightness(self) -> int:
        return round(self.live["set"]["master"] * 255)

    @property
    def effect_list(self) -> list[str]:
        return self.coordinator.show["cues"]

    @property
    def effect(self) -> str | None:
        return self.live["cue"] or None

    async def async_turn_on(self, **kwargs: Any) -> None:
        daten: dict[str, Any] = {"mode": "auto"}
        if ATTR_BRIGHTNESS in kwargs:
            daten["set"] = {"master": round(kwargs[ATTR_BRIGHTNESS] / 255, 3)}
        if ATTR_EFFECT in kwargs:
            daten["cue"] = kwargs[ATTR_EFFECT]
        await self.coordinator.befehl(**daten)

    async def async_turn_off(self, **kwargs: Any) -> None:
        await self.coordinator.befehl(mode="off")


class Lampe(LeskaEntity, LightEntity):
    """Eine Lampe direkt steuern. Das beendet die Automatik."""

    _attr_translation_key = None

    def __init__(self, z: Zentrale, fixture: dict[str, Any], typ: dict[str, Any]) -> None:
        super().__init__(z, f"fixture_{fixture['id']}")
        self._id = fixture["id"]
        self._attr_translation_key = None
        self._attr_name = fixture["name"]
        kanaele = {"red"} if typ.get("wled") else {c["f"] for c in typ["modes"][fixture.get("mode", 0)]["channels"]}
        self._attr_color_mode = ColorMode.RGB if kanaele & FARBEN else ColorMode.BRIGHTNESS
        self._attr_supported_color_modes = {self._attr_color_mode}

    @property
    def _stand(self) -> list[float]:
        return next((x for x in self.live["out"] if x[0] == self._id), [self._id] + [0] * 9)

    @property
    def is_on(self) -> bool:
        return self._stand[1] > 0 and not self.live["blackout"]

    @property
    def brightness(self) -> int:
        return round(min(1, self._stand[1]) * 255)

    @property
    def rgb_color(self) -> tuple[int, int, int]:
        return tuple(round(min(1, c) * 255) for c in self._stand[2:5])  # type: ignore[return-value]

    async def async_turn_on(self, **kwargs: Any) -> None:
        dim = kwargs[ATTR_BRIGHTNESS] / 255 if ATTR_BRIGHTNESS in kwargs else self._stand[1] or 1
        farbe = kwargs.get(ATTR_RGB_COLOR) or (self.rgb_color if any(self._stand[2:5]) else (255, 255, 255))
        await self.coordinator.befehl(ids=[self._id], dim=round(dim, 3), **{k: round(c / 255, 3) for k, c in zip("rgb", farbe, strict=True)})

    async def async_turn_off(self, **kwargs: Any) -> None:
        await self.coordinator.befehl(ids=[self._id], dim=0)
