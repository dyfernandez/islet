# Islet

> *Interactive Status Layer for Events and Tracks.*

A "dynamic island" for **KDE Plasma (Wayland)**: a floating pill at the top of the screen
that gathers what is happening on your computer and your phone. It stays small when
everything is calm and expands when something needs your attention.

**Status: phase 3 (prototype).** It shows the current media player (a cover shaped like a
spinning disc, scrolling title, artist, time, progress, controls and volume), the desktop
notifications and the phone's notifications (through KDE Connect), and lets you **reply to
chat messages from the island**.

## Behavior

- **Shows up when something is playing** and hides after 2 minutes of being paused. Players
  that were already paused when Islet started stay hidden until someone hits play.
- New track: it opens by itself for 4 seconds. **Hovering for 1 second expands it**; a click
  toggles it; moving the mouse away collapses it after 1 second.
- Several players: the one that is playing wins (the one that started last). If nothing is
  playing, the one already on screen stays.
- It appears on the KDE primary monitor. `--screen NAME` forces another one (names:
  `kscreen-doctor -o`).
- If a player does not send a title (this happens with Elisa on network files), the file
  name is used instead.
- A title that does not fit scrolls in a loop (only while it is visible, so it costs no CPU
  when paused or collapsed).

### Notifications

- Each desktop notification opens the island for about 5 seconds (a bit longer for long
  text; it stays open while the mouse is over it) with the app icon, name, title and body.
  Several in a row wait in a queue. A click dismisses it.
- Low-urgency notifications are ignored. With **Do Not Disturb** on, the island does not
  open, but the notification still goes to the recent list and the bell counter.
- Browsers: web notifications (for example a WhatsApp web app) show the site name, not the
  browser's.
- The most recent ones (up to 5, for 30 minutes) stay under the player when it is expanded,
  as a one-line card with a `+N` badge. Clicking it opens the list; clicking a line
  dismisses it. When collapsed, a red bell with a counter shows up next to the bars.
- With **no player**, the island is hidden unless there are saved notifications: then a small
  pill with the bell and the counter stays on screen, and hovering opens just the list. So a
  notification that came with Do Not Disturb on (or while you were away) never goes unnoticed.
- Islet **only listens**: Plasma still owns the notification service (history, popups and
  Do Not Disturb are untouched), so you still get Plasma's own popup too.

### Phone notifications and replying

- Islet talks to the KDE Connect daemon directly, so phone notifications arrive with their
  app icon and, for chat apps (WhatsApp, Telegram...), a way to reply.
- A chat message shows a **↩** button. Clicking the message (or ↩) opens a text field at the
  bottom of the island; **Enter** sends the reply through the phone, **Esc** (or clicking
  another window) cancels. Only the **✕** dismisses a message you can reply to.
- Only while the field is open does the island ask for keyboard focus; the rest of the time
  it never takes the keyboard.
- Opening a reply shows the **whole message** above the text field (scrollable when long), since
  the list line cuts it with "...".
- Several messages of one chat collapse into the last one (with the sender's name in groups).
  The same message arriving from the phone and from a browser is shown once.
- Notifications already on the phone when Islet starts only go to the recent list, they do
  not open the island.
- **WhatsApp: turn off "App lock"** (or its option that hides notification content). With it
  on, Android hides the content and the reply button, and there is nothing to reply to.
- You need KDE Connect paired with the phone and its **Notifications** permission on.
- A reply is sent for real, as you. Islet never sends anything by itself: only text you type
  and confirm.

### Phone battery

- The expanded island shows the phone's charge in the top corner (`📱 48%`, with `⚡` while
  charging; it turns red at 15% or less, when not charging).
- A **"Low battery"** notification shows up when it drops to **20%** and again at **10%**
  (only when not charging). It re-arms after the phone is charged back above 30%.
- Starting Islet with the battery already low does not raise an alert, it only records the level.

### Priority

When several things want the island at once, the order is:

1. an **incoming call** (it cuts in front of whatever is showing);
2. a **chat message you can reply to**, and **missed calls**;
3. **low battery** and notifications the app marked as **critical**;
4. any other notification;
5. the "peek" when a new track starts, which never opens over a notification, a call or a
   reply in progress.

Nothing interrupts what is already on screen except a call. Waiting items go by level, and by
arrival order within the same level. The queue holds 5: when it is full the lowest level (and
the newest of those) is dropped. Dropped ones still go to the recent list.

### Calls

- When the phone rings, the island opens with **who is calling** (the contact name and the
  number, or "Unknown number" when it is hidden) and stays while it rings. It goes away when
  you answer, reject or the call drops. KDE Connect sends no event for that, so Islet watches
  for KDE Connect closing its own "incoming call" notification in Plasma (a 45 s limit is the
  fallback). A call goes in front of any notification, which waits in the queue.
- When it stops ringing without being answered, it becomes a **"Missed call"** entry in the
  recent list and the bell counter.
- **You cannot answer or reject from the island.** KDE Connect only reports the call; it has
  no way to control it (and Android does not allow a remote app to).
- It uses the KDE Connect **telephony** plugin (needs the phone and contacts permissions on
  the phone). The Android Phone app's own notifications for calls are hidden, so a call is not
  shown twice. Only the phone line is covered: WhatsApp calls arrive as normal notifications.

### Home

A small panel that opens even with no music and no notifications: time and date, phone battery,
the settings gear and, when something is playing, a "now playing" row (click it to open the full
player). Choose how to open it in the settings panel:

- **Active edge** (default): rest the mouse on the top center of the screen (a 200 x 4 px strip,
  250 ms) and it opens; it closes 1 s after the mouse leaves.
- **Resting pill**: the active edge, plus a small capsule that stays visible when there is nothing
  else to show.
- **Command only**: `islet --toggle`, which you can bind to a KDE shortcut (System Settings >
  Shortcuts > Add Command). Opened this way with the mouse elsewhere, it closes by itself in 5 s.

The strip takes the top 4 px of the screen away from windows underneath it. Which parts show
(clock, battery, now playing) is also set in the panel; it is saved in `islet.conf` under `[Home]`
(`Trigger=edge|rest|command`, `Clock`, `Battery`, `NowPlaying`).

### Timer

One timer at a time, shown as an orange ring around the island that empties as time runs out
(next to the music, the time takes the place of the bars). Start it from the Home (5, 10, 25 min
or "+ outro", which accepts `7`, `90s`, `1h30`, `25:00`) or from the command line:

    islet --timer 10m massa

When it ends the ring stays full, the island shows "Acabou" with **+5 min** and **Parar**, and
the sound `alarm-clock-elapsed` plays (also in Do Not Disturb: it is an alarm you asked for).
It stays until dismissed. The end time is saved in `~/.local/share/islet/timer.json`, so
restarting the island does not lose it (a timer that ended more than 10 min ago is dropped).

### Ignoring apps and titles

Some apps are noisy (for example the Home Assistant companion app on the phone posts
"Updating sensors" all the time). Create `~/.config/islet/islet.conf`:

```ini
[Filter]
IgnoredApps=Home Assistant, Another App
IgnoredTitles=Updating sensors
```

- `IgnoredApps` matches the whole app name (as shown on the island); `IgnoredTitles` matches
  any part of the title. Case does not matter. Separate several entries with commas.
- It applies to desktop and phone notifications, and ignored ones do not enter the history or
  the bell counter. Calls and the battery warning are never filtered.
- The file is read again on every notification, so there is no need to restart Islet.
- While the reply field is open, **Esc** closes it and collapses the island.

## Roadmap

- [x] **1. Media** (MPRIS): any player that follows the standard (Spotify, browsers, mpv, VLC...)
- [x] **2. Desktop notifications** (listens to `org.freedesktop.Notifications`)
- [x] **3. Android phone through KDE Connect**: notifications, with replies to chats (battery and calls: not yet)
- [x] **4a. Priority between events**: call > message > battery/critical > normal notification
- [ ] 4b. Timer, and a few polish items
- [x] Automatic primary monitor, and autostart through a systemd service
- [ ] Behavior with fullscreen video (not tested yet)
- [ ] Packaging (RPM / Flatpak)

## How it works

```
MPRIS players ─┐
notifications ─┼─► core (C++/Qt, D-Bus) ─► pill (QML, layer-shell)
KDE Connect ───┘
```

- **Core** in C++ with Qt 6: talks to the session D-Bus and decides what to show.
- **Interface** in QML: the pill and its animations.
- **Window** through `layer-shell` (Wayland): floats above other windows, borderless, and
  never steals focus. Only the pill area accepts clicks; the rest of the window lets
  clicks pass through.

## Build and install

Tested on Fedora KDE with Plasma 6 and Qt 6.11.

```bash
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtdeclarative-devel \
                 qt6-qtwayland-devel layer-shell-qt-devel
cmake -B build -G Ninja -DCMAKE_INSTALL_PREFIX="$HOME/.local"
cmake --build build
./build/islet                      # run without installing
```

It only works in a **Wayland** session. Notifications are read through `busctl` (part of
systemd), which must be installed.

The icons are [Phosphor](https://phosphoricons.com) (MIT, license in `assets/icons/`), embedded in the
executable and drawn through Qt's SVG image plugin (`qt6-qtsvg` at run time, installed with Plasma).
Colors and sizes are described in `design/sistema.md`.

### Start automatically at login

The install prefix above must be given **at configure time** (`cmake -B build`), because the
program path is written into the service file.

```bash
cmake --install build
systemctl --user daemon-reload
systemctl --user enable --now islet.service
```

To see what it is doing: `journalctl --user -u islet.service`. After rebuilding, run
`cmake --install build` and `systemctl --user restart islet.service`.

### Testing without real music

```bash
sudo dnf install python3-dbus-next
python3 tools/fake_player.py /path/to/a/cover.png   # fake MPRIS player
```

## Notice about the use of AI

**This project was written with substantial help from AI** (Claude, by Anthropic). The
author came up with the idea, defined the scope and directs the development, but **most of
the code was generated by AI**, and the author is still learning C++.

What this means in practice:

- The code may contain bugs, questionable choices, or parts that look right and are not.
  Read it before trusting it, especially anything that touches personal notifications.
- Each phase goes through review before it is called done, but **review is not a guarantee**.
- Bug reports and pull requests are welcome. If you find something odd, open an issue.

We state this explicitly because we believe people who use or contribute to a project
deserve to know how its code was made.

## License

GPL-3.0-or-later. See [LICENSE](LICENSE).
