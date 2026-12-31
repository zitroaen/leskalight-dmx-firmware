"""Auswahlen."""

from __future__ import annotations

from homeassistant.components.select import SelectEntity
from homeassistant.core import HomeAssistant
from homeassistant.exceptions import ServiceValidationError
from homeassistant.helpers.entity import EntityCategory

from .entity import LeskaEntity
from .zentrale import AUS, AUTO, LeskaEintrag, Zentrale

# Wert am Gerät -> Auswahl (übersetzt in translations)
FEST = {
    "energy": {"calm": "calm", "auto": "auto", "full": "full", "fixed": "fixed"},
    "change": {16: "often", 32: "normal", 64: "rarely", 0: "hold"},
    "source": {"auto": "auto", "ma": "ma", "mic": "mic", "tempo": "tempo"},
}


async def async_setup_entry(hass: HomeAssistant, eintrag: LeskaEintrag, add) -> None:
    """Auswahlen anlegen."""
    z = eintrag.runtime_data
    add([Fest(z, "energy"), Fest(z, "change"), Fest(z, "source"), Look(z), Farben(z), Show(z), Folgen(z)])


class Fest(LeskaEntity, SelectEntity):
    """Einstellung mit festen Werten."""

    def __init__(self, z: Zentrale, feld: str) -> None:
        super().__init__(z, feld)
        self._feld = feld
        self._attr_options = list(FEST[feld].values())
        if feld == "source":
            self._attr_entity_category = EntityCategory.CONFIG

    @property
    def current_option(self) -> str | None:
        return FEST[self._feld].get(self.live["set"][self._feld])

    async def async_select_option(self, option: str) -> None:
        wert = next(k for k, v in FEST[self._feld].items() if v == option)
        await self.coordinator.befehl(set={self._feld: wert})


class Look(LeskaEntity, SelectEntity):
    """Der laufende Look. Auswählen startet ihn sofort."""

    def __init__(self, z: Zentrale) -> None:
        super().__init__(z, "look")

    @property
    def options(self) -> list[str]:
        return self.coordinator.show["cues"]

    @property
    def current_option(self) -> str | None:
        return self.live["cue"] or None

    async def async_select_option(self, option: str) -> None:
        await self.coordinator.befehl(cue=option)


class Farben(LeskaEntity, SelectEntity):
    """Farbpalette. Automatisch heißt: Farben vom Cover, sonst wechselnd."""

    ALLEIN = "Automatisch"

    def __init__(self, z: Zentrale) -> None:
        super().__init__(z, "palette")

    @property
    def options(self) -> list[str]:
        return [self.ALLEIN, *(p["name"] for p in self.coordinator.show["palettes"])]

    @property
    def current_option(self) -> str:
        return self.live["set"]["palette"] or self.ALLEIN

    async def async_select_option(self, option: str) -> None:
        await self.coordinator.befehl(set={"palette": "" if option == self.ALLEIN else option})


class Show(LeskaEntity, SelectEntity):
    """Welche gespeicherte Show läuft."""

    def __init__(self, z: Zentrale) -> None:
        super().__init__(z, "show_file")

    @property
    def options(self) -> list[str]:
        return self.coordinator.show["shows"]

    @property
    def current_option(self) -> str:
        return self.live["set"]["show"]

    async def async_select_option(self, option: str) -> None:
        await self.coordinator.befehl(show=option)
        await self.coordinator.lade_stammdaten()
        self.coordinator.async_update_listeners()


class Folgen(LeskaEntity, SelectEntity):
    """Zu welchem Player in Music Assistant die Show läuft."""

    _attr_icon = "mdi:speaker-multiple"
    AUTO, AUS = "Automatisch", "Aus"

    def __init__(self, z: Zentrale) -> None:
        super().__init__(z, "follow")

    def _namen(self) -> dict[str, str]:
        namen = {AUTO: self.AUTO, AUS: self.AUS}
        for i, n in sorted(self.coordinator.spieler().items(), key=lambda x: x[1]):
            namen[i] = n if n not in namen.values() else f"{n} ({i[-4:]})"
        return namen

    @property
    def options(self) -> list[str]:
        namen = self._namen()
        return list(namen.values()) + ([] if self.coordinator.merk["folgen"] in namen else [self.coordinator.merk["folgen"]])

    @property
    def current_option(self) -> str:
        wahl = self.coordinator.merk["folgen"]
        return self._namen().get(wahl, wahl)

    async def async_select_option(self, option: str) -> None:
        for i, n in self._namen().items():
            if n == option:
                await self.coordinator.merke(folgen=i)
                return
        raise ServiceValidationError(f"{option} gibt es nicht mehr")
