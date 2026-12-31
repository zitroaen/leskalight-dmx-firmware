"""Diagnose zum Herunterladen: Gerätestatus und die letzten zwei Minuten Musikdaten (kein Ton) für die Taktsuche."""

from __future__ import annotations

from typing import Any

from homeassistant.core import HomeAssistant

from .zentrale import LeskaEintrag


async def async_get_config_entry_diagnostics(hass: HomeAssistant, entry: LeskaEintrag) -> dict[str, Any]:
    """Daten sammeln."""
    z = entry.runtime_data
    s = z.plan.suche
    return {
        "geraet": {k: z.status.get(k) for k in ("version", "build", "rssi", "uptime", "heap")},
        "verbindung": z.verbindung.zustand if z.verbindung else None,
        "takt": {"laenge": s.laenge, "nullpunkt": s.nullpunkt, "sicher": s.sicher, "fest": s.fest, "schlaege": list(s.schlaege)[-300:]},
        "schlaege_ma": list(z.plan.schlaege)[-300:],
        "spektrum": list(z.plan.mitschnitt),
    }
