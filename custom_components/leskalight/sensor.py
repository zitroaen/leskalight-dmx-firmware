"""Anzeigen."""

from __future__ import annotations

from typing import Any

from homeassistant.components.sensor import SensorDeviceClass, SensorEntity
from homeassistant.core import HomeAssistant
from homeassistant.helpers.entity import EntityCategory

from .entity import LeskaEntity
from .zentrale import LeskaEintrag


async def async_setup_entry(hass: HomeAssistant, eintrag: LeskaEintrag, add) -> None:
    """Sensoren anlegen."""
    z = eintrag.runtime_data
    add([Tempo(z, "bpm"), Musikteil(z, "part"), Taktgeber(z, "beat_source"), Verbunden(z, "ma_status"), Titel(z, "track")])


class Tempo(LeskaEntity, SensorEntity):
    """Schläge pro Minute."""

    _attr_native_unit_of_measurement = "BPM"
    _attr_icon = "mdi:metronome"

    @property
    def native_value(self) -> int:
        return round(self.live["bpm"])


class Musikteil(LeskaEntity, SensorEntity):
    """Was die Musik gerade macht."""

    _attr_device_class = SensorDeviceClass.ENUM
    _attr_options = ["silence", "calm", "groove", "build", "drop"]

    @property
    def native_value(self) -> str:
        return self.live["part"]


class Taktgeber(LeskaEntity, SensorEntity):
    """Woher der Takt gerade kommt."""

    _attr_device_class = SensorDeviceClass.ENUM
    _attr_options = ["ma", "ma_mic", "ma_tempo", "mic", "tempo"]

    @property
    def native_value(self) -> str:
        d = self.live
        if d["src"] == "ma" and not d["maBeat"]:
            return "ma_mic" if d["music"] else "ma_tempo"
        return d["src"]


class Titel(LeskaEntity, SensorEntity):
    """Laufender Titel."""

    _attr_icon = "mdi:music"

    @property
    def native_value(self) -> str | None:
        t = self.coordinator.titel
        return " – ".join(x for x in (t.get("artist"), t.get("title")) if x)[:250] or None

    @property
    def extra_state_attributes(self) -> dict[str, Any]:
        return {"szenen_im_text": self.coordinator.textstellen, "eigener_stil": self.coordinator.hat_titelstil}


class Verbunden(LeskaEntity, SensorEntity):
    """Verbindung zu Music Assistant."""

    _attr_device_class = SensorDeviceClass.ENUM
    _attr_entity_category = EntityCategory.DIAGNOSTIC
    _attr_options = ["kein_music_assistant", "getrennt", "wartet_auf_freigabe", "nicht_gruppiert", "verbunden"]

    @property
    def native_value(self) -> str:
        v = self.coordinator.verbindung
        if v is None:
            return "kein_music_assistant"
        if v.zustand == "verbunden" and self.coordinator.gruppenfehler:
            return "nicht_gruppiert"
        return v.zustand

    @property
    def extra_state_attributes(self) -> dict[str, Any]:
        z = self.coordinator
        namen = z.spieler()
        return {
            "folgt": namen.get(z.folgt or "", None),
            "fehler": z.gruppenfehler or (z.verbindung.fehler if z.verbindung else None),
            "laufzeit_ms": round(x, 1) if z.zeit and (x := z.zeit.laufzeit) is not None else None,
        }
