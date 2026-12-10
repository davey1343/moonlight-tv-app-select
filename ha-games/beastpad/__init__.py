"""BEAST touchpad relay.

The Games card's touchpad talks to beast-touchpad.ps1 on the PC over a WebSocket. Phones open Home Assistant on
its secure (https) address, and a secure page isn't allowed a plain ws:// connection to the PC, so the card
connects here instead (wss on Home Assistant's own address, signed with auth/sign_path) and this relays every
message to the PC on the home network.

configuration.yaml:
  beastpad:
    host: 192.168.1.105
    port: 9876
    key: !secret beastpad_key
"""
from __future__ import annotations

import asyncio
import logging
from urllib.parse import quote

import aiohttp
from aiohttp import web
import voluptuous as vol

from homeassistant.components.http import HomeAssistantView
from homeassistant.core import HomeAssistant
from homeassistant.helpers import config_validation as cv
from homeassistant.helpers.aiohttp_client import async_get_clientsession
from homeassistant.helpers.typing import ConfigType

DOMAIN = "beastpad"
_LOGGER = logging.getLogger(__name__)

CONFIG_SCHEMA = vol.Schema(
    {
        DOMAIN: vol.Schema(
            {
                vol.Required("host"): cv.string,
                vol.Optional("port", default=9876): cv.port,
                vol.Required("key"): cv.string,
            }
        )
    },
    extra=vol.ALLOW_EXTRA,
)


async def async_setup(hass: HomeAssistant, config: ConfigType) -> bool:
    conf = config[DOMAIN]
    hass.http.register_view(BeastPadView(hass, conf["host"], conf["port"], conf["key"]))
    return True


class BeastPadView(HomeAssistantView):
    """wss://<home assistant>/api/beastpad?authSig=... <-> ws://<PC>:9876/?k=<key>"""

    url = "/api/beastpad"
    name = "api:beastpad"
    requires_auth = True

    def __init__(self, hass: HomeAssistant, host: str, port: int, key: str) -> None:
        self.hass = hass
        self.target = f"ws://{host}:{port}/?k={quote(key)}"

    async def get(self, request: web.Request) -> web.StreamResponse:
        phone = web.WebSocketResponse(heartbeat=30)
        await phone.prepare(request)
        session = async_get_clientsession(self.hass)
        try:
            async with session.ws_connect(self.target, heartbeat=30) as pc:

                async def pc_to_phone() -> None:
                    async for msg in pc:
                        if msg.type == aiohttp.WSMsgType.TEXT:
                            await phone.send_str(msg.data)
                        elif msg.type in (aiohttp.WSMsgType.CLOSE, aiohttp.WSMsgType.ERROR):
                            break
                    await phone.close()

                task = asyncio.create_task(pc_to_phone())
                try:
                    async for msg in phone:
                        if msg.type == aiohttp.WSMsgType.TEXT:
                            await pc.send_str(msg.data)
                        elif msg.type in (aiohttp.WSMsgType.CLOSE, aiohttp.WSMsgType.ERROR):
                            break
                finally:
                    task.cancel()
        except (aiohttp.ClientError, asyncio.TimeoutError, OSError) as err:
            _LOGGER.debug("Can't reach the touchpad on the PC: %s", err)
            await phone.close(code=1011, message=b"PC unreachable")
        return phone
