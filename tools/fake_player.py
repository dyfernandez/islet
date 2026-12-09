#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Player MPRIS falso, só para testar a ilha sem precisar de música de verdade.

Uso:  python3 tools/fake_player.py [capa.png]
Aparece no D-Bus como org.mpris.MediaPlayer2.fake. Aceita PlayPause, Next e
Previous (a faixa muda a cada chamada) e avança a posição enquanto "toca".
Requer: python3-dbus-next.
"""
import asyncio
import sys
import time

from dbus_next import Variant
from dbus_next.aio import MessageBus
from dbus_next.service import ServiceInterface, dbus_property, method, signal
from dbus_next.constants import PropertyAccess

TRACKS = [
    ("Blinding Lights", "The Weeknd", 200_000_000),
    ("Bohemian Rhapsody — versão remasterizada de 2011", "Queen", 354_000_000),
    ("Gerudo Valley", "Koji Kondo", 150_000_000),
]
ART = sys.argv[1] if len(sys.argv) > 1 else ""


class Root(ServiceInterface):
    def __init__(self):
        super().__init__("org.mpris.MediaPlayer2")

    @dbus_property(access=PropertyAccess.READ)
    def Identity(self) -> "s":
        return "Player falso"

    @dbus_property(access=PropertyAccess.READ)
    def CanQuit(self) -> "b":
        return False


class Player(ServiceInterface):
    def __init__(self):
        super().__init__("org.mpris.MediaPlayer2.Player")
        self.status = "Playing"
        self.index = 0
        self.volume = 0.8
        self._pos_base = 0.0      # microssegundos já tocados
        self._since = time.monotonic()

    def _position(self):
        if self.status == "Playing":
            return int(self._pos_base + (time.monotonic() - self._since) * 1e6)
        return int(self._pos_base)

    def _metadata(self):
        title, artist, length = TRACKS[self.index]
        md = {
            "mpris:trackid": Variant("o", f"/fake/{self.index}"),
            "mpris:length": Variant("x", length),
            "xesam:title": Variant("s", title),
            "xesam:artist": Variant("as", [artist]),
        }
        if ART:
            md["mpris:artUrl"] = Variant("s", "file://" + ART)
        return md

    @dbus_property(access=PropertyAccess.READ)
    def PlaybackStatus(self) -> "s":
        return self.status

    @dbus_property(access=PropertyAccess.READ)
    def Metadata(self) -> "a{sv}":
        return self._metadata()

    @dbus_property(access=PropertyAccess.READ)
    def Position(self) -> "x":
        return self._position()

    @dbus_property()
    def Volume(self) -> "d":
        return self.volume

    @Volume.setter
    def Volume(self, value: "d"):
        self.volume = value
        print(f"volume -> {value:.2f}", flush=True)
        # Players de verdade avisam quando o volume muda; o dbus_next não faz isso sozinho.
        self.emit_properties_changed({"Volume": value})

    @dbus_property(access=PropertyAccess.READ)
    def CanControl(self) -> "b":
        return True

    def _set_track(self, delta):
        self.index = (self.index + delta) % len(TRACKS)
        self._pos_base, self._since = 0.0, time.monotonic()
        self.emit_properties_changed({"Metadata": self._metadata()})

    @method()
    def PlayPause(self):
        self._pos_base = self._position()
        self._since = time.monotonic()
        self.status = "Paused" if self.status == "Playing" else "Playing"
        self.emit_properties_changed({"PlaybackStatus": self.status})

    @method()
    def Next(self):
        self._set_track(+1)

    @method()
    def Previous(self):
        self._set_track(-1)


async def main():
    bus = await MessageBus().connect()
    for iface in (Root(), Player()):
        bus.export("/org/mpris/MediaPlayer2", iface)
    await bus.request_name("org.mpris.MediaPlayer2.fake")
    print("player falso no ar (Ctrl+C para sair)", flush=True)
    await asyncio.Event().wait()


asyncio.run(main())
