"""Einrichtung: gefunden im Netz oder Adresse von Hand."""

from __future__ import annotations

from typing import Any

import voluptuous as vol
from homeassistant.config_entries import ConfigEntry, ConfigFlow, ConfigFlowResult, OptionsFlowWithReload
from homeassistant.const import CONF_HOST
from homeassistant.core import callback
from homeassistant.helpers.aiohttp_client import async_get_clientsession
from homeassistant.helpers.service_info.zeroconf import ZeroconfServiceInfo

from .const import CONF_IDENTITY, CONF_SENDSPIN_HOST, DOMAIN
from .geraet import AlteFirmware, Geraet, GeraetFehler
from .sendspin import neue_identitaet


class LeskaFlow(ConfigFlow, domain=DOMAIN):
    """Ein Gerät hinzufügen."""

    VERSION = 1
    _host: str
    _grund = "cannot_connect"

    async def _pruefe(self, host: str) -> str | None:
        """Kennung des Geräts. Bei None steht der Grund in self._grund."""
        try:
            return (await Geraet(async_get_clientsession(self.hass), host).lies("status"))["id"]
        except (AlteFirmware, KeyError):
            self._grund = "old_firmware"
        except (GeraetFehler, TypeError):
            self._grund = "cannot_connect"
        return None

    def _fertig(self) -> ConfigFlowResult:
        return self.async_create_entry(title="LeskaLight", data={CONF_HOST: self._host, CONF_IDENTITY: neue_identitaet()})

    async def async_step_user(self, eingabe: dict[str, Any] | None = None) -> ConfigFlowResult:
        """Adresse eingeben."""
        fehler = {}
        if eingabe is not None:
            self._host = eingabe[CONF_HOST].strip().removeprefix("http://").rstrip("/")
            if kennung := await self._pruefe(self._host):
                await self.async_set_unique_id(kennung)
                self._abort_if_unique_id_configured(updates={CONF_HOST: self._host})
                return self._fertig()
            fehler["base"] = self._grund
        return self.async_show_form(
            step_id="user",
            data_schema=vol.Schema({vol.Required(CONF_HOST, default=(eingabe or {}).get(CONF_HOST, "leskalight.local")): str}),
            errors=fehler,
        )

    async def async_step_zeroconf(self, info: ZeroconfServiceInfo) -> ConfigFlowResult:
        """Im Netz gefunden."""
        self._host = info.host if info.port in (None, 80) else f"{info.host}:{info.port}"
        if not (kennung := await self._pruefe(self._host)):
            return self.async_abort(reason=self._grund)
        await self.async_set_unique_id(kennung)
        self._abort_if_unique_id_configured(updates={CONF_HOST: self._host})
        self.context["title_placeholders"] = {"name": f"LeskaLight ({self._host})"}
        return await self.async_step_confirm()

    async def async_step_confirm(self, eingabe: dict[str, Any] | None = None) -> ConfigFlowResult:
        """Gefundenes Gerät bestätigen."""
        if eingabe is not None:
            return self._fertig()
        self._set_confirm_only()
        return self.async_show_form(step_id="confirm", description_placeholders={"host": self._host})

    @staticmethod
    @callback
    def async_get_options_flow(config_entry: ConfigEntry) -> Optionen:
        """Optionen."""
        return Optionen()


class Optionen(OptionsFlowWithReload):
    """Adresse von Music Assistant, falls sie nicht von selbst gefunden wird."""

    async def async_step_init(self, eingabe: dict[str, Any] | None = None) -> ConfigFlowResult:
        """Einziger Schritt."""
        if eingabe is not None:
            return self.async_create_entry(data={k: v.strip() for k, v in eingabe.items() if v.strip()})
        return self.async_show_form(
            step_id="init",
            data_schema=vol.Schema(
                {vol.Optional(CONF_SENDSPIN_HOST, description={"suggested_value": self.config_entry.options.get(CONF_SENDSPIN_HOST, "")}): str}
            ),
        )
