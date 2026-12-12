<div align="center">

# Islet

**A dynamic island for KDE Plasma.**
Music, notifications, phone calls and a timer in one small pill at the top of your screen.

<img src="assets/screenshots/islet.gif" alt="Islet cycling through music, a message, the home panel, the player, a timer, a call, low battery and a reply" width="560">

<sub>Demo data. The interface texts in these images are in Brazilian Portuguese ("Acabou" = Done, "Parar" = Stop); an English interface is on the roadmap.</sub>

[![License: GPL v3](https://img.shields.io/badge/license-GPL--3.0--or--later-blue.svg)](LICENSE)
![KDE Plasma 6](https://img.shields.io/badge/KDE%20Plasma-6-1d99f3)
![Wayland](https://img.shields.io/badge/Wayland-only-orange)
![Qt 6](https://img.shields.io/badge/Qt-6-41cd52)

</div>

**Islet** shows what is playing, your desktop notifications and, through KDE Connect, your
phone's messages (with inline reply), calls and battery, all in one small pill at the top of
the screen. Wayland only.

## Why

Plasma already has notification popups and a media widget, and KDE Connect already forwards your
phone's notifications. Islet puts the three in one place that takes no panel space, floats above
your windows and lets clicks through everywhere outside the pill. Its extras are the ones
Plasma does not give you: **replying to a phone chat from the pill**, who is calling, a priority
queue so a call always cuts in front, and a timer. It does not replace Plasma's own popups,
which still appear (it only listens), and it asks for the keyboard only while you type a reply
or a custom timer.

> Written with heavy AI assistance: see the [notice](#notice-about-the-use-of-ai).

## What it does

### Music

Any player that speaks MPRIS (Spotify, browsers, mpv, VLC...). The cover is a spinning record.
Hover for a second to open the player, with progress, controls and volume.

<p align="center">
  <img src="assets/screenshots/compact.png" alt="Compact pill with the track, notification count and equalizer" width="420"><br>
  <img src="assets/screenshots/player.png" alt="Expanded player" width="520">
</p>

### Notifications, and answering them

Notifications from the desktop and from your **Android phone** (through KDE Connect). Chat
messages can be **answered right there**, without leaving what you are doing. With Do Not Disturb
on, the island stays closed but the notification still goes to a recent list, so nothing is lost.

<p align="center">
  <img src="assets/screenshots/notification.png" alt="A chat message with a Reply button" width="520"><br>
  <img src="assets/screenshots/reply.png" alt="Replying to a chat message from the island" width="520">
</p>

### Calls and phone battery

Who is calling, with a button to decline, and a missed-call notice. A **low phone battery** warning
turns orange (and red when it is critical). A call always cuts in front of everything else.

<p align="center">
  <img src="assets/screenshots/call.png" alt="Incoming call" width="520"><br>
  <img src="assets/screenshots/battery.png" alt="Low phone battery" width="520">
</p>

### Home

A panel that opens with no music and no notifications: time, phone battery, quick timers and what
is playing. Rest the mouse at the top center of the screen, or run `islet --toggle`.

<p align="center">
  <img src="assets/screenshots/home.png" alt="Home panel" width="520">
</p>

### Timer

An orange ring that runs around the pill. When it ends you can add *+5 min* or *Stop*, with a
sound. Start one from any terminal: `islet --timer 10m pasta`.

<p align="center">
  <img src="assets/screenshots/timer.png" alt="Timer running around the player" width="520"><br>
  <img src="assets/screenshots/timer-done.png" alt="Timer finished" width="520">
</p>

Also: a **priority queue**, a **filter** for noisy apps, motion that respects *reduce motion*,
and a settings panel. Everything in detail is in [docs/behavior.md](docs/behavior.md).

## Install

Needs **Plasma 6** in a **Wayland** session. It is developed and tested on Fedora KDE
(Plasma 6.8, Qt 6.11). The packages below are built and tested (all unit tests run during the
build) in clean Fedora, openSUSE Tumbleweed, Arch and Debian 13 environments, but only the Fedora one has been used on
a real desktop.

### Packages

Packages are attached to each [release](https://github.com/dyfernandez/islet/releases) (built by
CI on every tag):

| Distribution | Install |
|---|---|
| **Fedora** | `sudo dnf install ./islet-*.rpm` |
| **openSUSE Tumbleweed** | `sudo zypper install ./islet-*.opensuse.x86_64.rpm` |
| **Debian 13, Kubuntu with Plasma 6** | `sudo apt install ./islet_*.deb` |
| **Arch** | `PKGBUILD` in [packaging/](packaging/): `makepkg -si` in a folder with it (an AUR package is planned) |

A COPR repository for Fedora is planned. Ubuntu 24.04 ships Plasma 5, so it is not supported.
After installing, enable it with `systemctl --user enable --now islet`, then run `islet doctor`
to check that everything it needs is in place.

### From source

```bash
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtdeclarative-devel \
                 qt6-qtsvg qt6-qtwayland-devel layer-shell-qt-devel
git clone https://github.com/dyfernandez/islet.git && cd islet
cmake -B build -G Ninja -DCMAKE_INSTALL_PREFIX="$HOME/.local"
cmake --build build
./build/islet                      # try it without installing
```

On other distributions, install the same things under your own package names: a C++20
compiler, CMake, Ninja, and the Qt 6 base, QML (declarative) and Wayland development files,
plus **LayerShellQt** (`layer-shell-qt`). Set the install prefix when you run `cmake -B build`,
because the program path is written into the service file.

At run time it also needs:

- `busctl` (part of systemd), which it uses to observe notifications;
- `qt6-qtsvg` (installed with Plasma), for the icons;
- `kscreen-doctor` (Plasma), to find the primary monitor (optional: without it, the default
  screen is used);
- `canberra-gtk-play` or `paplay`, for the timer sound (optional: without them the alarm is silent);
- **KDE Connect**, paired with the phone, with its *Notifications* permission (and *Telephony*,
  for calls), for the phone features (optional).

### First run

With nothing playing and nothing notifying the pill is hidden, so it can look as if nothing
happened. Rest the mouse at the top center of the screen to open the Home, or try it with fake
data: `islet --demo` (stop the installed copy first: `systemctl --user stop islet`) or
`notify-send -a Chat Ana "Lunch at noon?"`.

## Using it

| Command | What it does |
|---|---|
| `islet --toggle` | Opens or closes the Home. Bind it to a shortcut in System Settings > Shortcuts. |
| `islet --timer 10m pasta` | Starts a timer (`10`, `90s`, `1h30`, `25:00`...). The name is optional. |
| `islet --settings` | Opens the settings panel (also in the app menu as *Islet Settings*, or the gear on the island). |
| `islet --screen HDMI-A-1` | Forces a monitor. By default it follows the KDE primary one. |
| `islet doctor` | Checks the installation (Wayland session, notification service, KDE Connect, systemd service) and says what is missing. Changes nothing. |

Almost everything above also has a button in the settings panel, so you never have to type a
command to try it: start with the session, show over fullscreen windows, reduce motion, pick the
monitor, and a **Test** section (open the Home, send a test notification, start a 10 s timer).

The settings panel chooses how the Home opens (active edge, resting pill or command only),
which parts it shows, and which apps or titles to ignore. Everything is saved in
`~/.config/islet/islet.conf` (sections `[Home]`, `[Filter]`, `[Motion]` and `[Display]`), described in
[docs/behavior.md](docs/behavior.md).

## Start at login

(Use the same `-DCMAKE_INSTALL_PREFIX` as in the build above.) Once the service is installed,
the settings panel has a **Start with the session** switch that does the `enable` and `disable` for
you.

```bash
cmake --install build
systemctl --user daemon-reload
systemctl --user enable --now islet.service
```

Make sure `~/.local/bin` is in your `PATH`, so `islet --toggle` and the others work from a
terminal and a shortcut. Logs: `journalctl --user -u islet.service`. After rebuilding:
`cmake --install build` and `systemctl --user restart islet.service`.

To remove it: `systemctl --user disable --now islet.service`, then delete `~/.local/bin/islet`
and the files `cmake --install` put under `~/.local/share` (service, desktop entry).

## Troubleshooting

- **Nothing appears:** run `islet doctor` first, it checks the usual causes. Or check by hand that the session is Wayland (`echo $XDG_SESSION_TYPE`) and that the
  service is up (`systemctl --user status islet`). The pill only shows when something is playing,
  notifying or running; try `islet --toggle`.
- **No sound on the timer:** install `libcanberra` (`canberra-gtk-play`) or `paplay`.
- **Phone messages missing or empty:** check the KDE Connect permissions, and turn off WhatsApp's
  *App lock* (it hides the content and the reply button).
- **Notifications appear twice:** that is expected. Islet only listens, so Plasma still shows its
  own popup.

## How it works

```
MPRIS players ─┐
notifications ─┼─► core (C++/Qt, D-Bus) ─► pill (QML, layer-shell)
KDE Connect ───┘
```

- **Core** in C++ with Qt 6: talks to the session D-Bus and decides what to show.
- **Interface** in QML: the pill, its animations and the icons (an own set in `qml/icons/`, embedded).
- **Window** through `layer-shell`: floats above other windows, borderless, and never steals
  focus. Only the pill accepts clicks.
- Islet **only listens** to notifications: it observes the session bus with `busctl monitor` and
  never claims the notification service, so Plasma keeps the history, the popups and Do Not Disturb.
- Animations follow the Plasma animation speed (`AnimationDurationFactor` in `kdeglobals`). With
  animations off, or `Reduce=true` under `[Motion]` in `islet.conf`, the main transitions become
  short fades and the spinning record and the bars stop.

## Status and roadmap

**v2.0.** Media, notifications, phone (notifications, replies, calls, battery), the priority
queue, Home, timer, filter and settings work, with the new look and spring motion, and the author
uses them every day on one machine (Fedora KDE, one phone). It was tried with one phone and one
machine, so expect surprises elsewhere (other players, other phones, multiple monitors) and please
report what you see.

- [ ] Fullscreen: works over a fullscreen window (option in the settings); not tried with a real video player or a game
- [x] Packages: RPM (Fedora, openSUSE) and `.deb` on every release, `PKGBUILD` for Arch (a COPR repository and an AUR package are planned; Flatpak is not, because the sandbox gets in the way)
- [ ] Answer and reject phone calls from the island (needs Bluetooth; KDE Connect cannot do it)
- [ ] English interface and translations

## Notice about the use of AI

**Most of this code was written by AI** (Claude, by Anthropic), under the author's direction;
the author is still learning C++. Islet reads your notifications and can send replies from
your phone, so read the code before you trust it.

- It has **no network code** (`grep -r QNetwork src qml` finds nothing). It talks to the session
  D-Bus and to your phone through KDE Connect. It writes only `~/.config/islet/islet.conf` and
  `~/.local/share/islet/timer.json`, and reads `~/.config/kdeglobals` for the animation speed.
  Messages are kept in memory, not on disk.
- A reply is sent for real, as you, and only text you type and confirm. Islet never sends
  anything by itself.
- The code may contain bugs, questionable choices, or parts that look right and are not.
  Each phase was reviewed before it was called done, but **review is not a guarantee**.
- Bug reports and pull requests are welcome; see [CONTRIBUTING.md](CONTRIBUTING.md).

## License

GPL-3.0-or-later. See [LICENSE](LICENSE). Icons: drawn for Islet, same license.
