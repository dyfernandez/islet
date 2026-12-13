# Islet in detail

How each part behaves. For install and the short tour, see the [README](../README.md).

## Media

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

## First run

The very first time Islet starts, it shows one notification, "Islet está rodando — passe o mouse no
topo da tela para abrir o início", because the pill is hidden when nothing is playing. It is
shown once and never again (`Welcome/Shown=true` in `islet.conf`); it also goes to the recent list.

## Cover color outline

The expanded player gets a thin outline in the main color of the album cover (taken from what is
already on screen; nothing is downloaded again). Grey or very dark covers, or no cover, give no
outline, and the timer and focus ring take its place. Setting: "Contorno na cor da capa".

## Gestures

Over the compact island or the player (not over notifications, replies, the recent list or the
Home): **scroll** changes the player volume in 5% steps (the percentage shows for a second in the
compact island), **middle click** plays or pauses, and **dragging down** expands. If the player does
not report a volume, scrolling does nothing. Turn them all off with "Gestos" in the settings
(`Enabled=false` under `[Gestures]`).

## Notifications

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
- Islet **only listens**: Plasma still owns the notification service (history and popups are
  untouched), so you still get Plasma's own popup too. The one exception is the focus mode, which
  asks Plasma for Do Not Disturb while you work (see "Focus").

### Verification codes

When an ordinary notification (not a call or a battery warning) looks like it carries a
verification code, its card gets a **Copy** button with the code on it ("Copy 482913"). One click
puts only the digits on the clipboard and the button says "Copied" for a moment; the card stays
until it times out or you close it.

- A notification counts only if its text talks about a code, password, PIN, verification,
  authentication, login and the like (Portuguese or English) **and** has 4 to 8 digits. Prices,
  phone numbers, times, percentages and decimals are ignored; a year like 2026 is used only when
  nothing else fits.
- **Codes with letters** (`AB12CD`, `X7K9-2MQP`) work in two cases only, because loose letters in
  a text are just words: the standard "origin-bound" format, where the **last line** of the
  message is `@site.example #CODE` (no keyword needed), and a token that mixes letters and digits
  right after "code is" / "código é" (or right before "is your ... code"). Tracking numbers and
  other long identifiers (over 12 characters) are not offered.
- On a phone message you can also reply to, the button shrinks to just the icon so the text keeps
  its room.
- The island only writes to the clipboard when you click; it never reads it.

### Links

When an ordinary notification has no verification code but contains a web link, its card gets an
**Open** button: "Open" stays fixed and the real domain scrolls beside it like a long song title
(it stays still and whole when it fits, and when motion is off or reduced). A click opens the link
in your default browser; nothing is ever opened on its own.

- Only `http` and `https` links count (`www.` is treated as `https`). `file:`, `javascript:`,
  `mailto:` and the like are never offered, and neither are links with a user name before the
  domain (`https://bank.com@scam.example`) or without a real domain (`localhost`).
- Domains with look-alike letters outside the Latin alphabet show in their `xn--` form, so a fake
  `paypal.com` made with Cyrillic letters is visible as such.
- Punctuation stuck to the link in the sentence ("see https://a.com/x.") is not part of it.
- If the message also accepts a reply, the button shrinks to just the icon.
- The island does not visit the link or look anything up; there is no network code involved.

### Important people (VIP)

Names listed in the settings ("Pessoas importantes", `Names` under `[VIP]` in `islet.conf`) open the
island even with **Do Not Disturb** on. A name matches when it appears as a whole word in the title
("Ana" matches "Ana Souza", not "Mariana"; accents and case do not matter), or as the sender at the
start of a group message ("Ana: ..."). It does not override the ignored apps and titles, does not
interrupt an open reply, and notifications that were already on the phone when Islet started stay
quiet. Calls already go through.

### Snooze

An ordinary notification or message has a clock button while the mouse is over it: **remind me in 1 hour**. It leaves the
island and the recent list and comes back as a new notification (under Do Not Disturb, only to the
bell). If the phone clears it in the meantime, it is gone. Snoozed items live only in memory (no
message text is written to disk), so restarting Islet drops them; up to 10. A newer message in
the same phone notification replaces the snoozed one.

## Phone notifications and replying

- Islet talks to the KDE Connect daemon directly, so phone notifications arrive with their
  app icon and, for chat apps (WhatsApp, Telegram...), a way to reply.
- A chat message shows a **Reply** button. Clicking the message (or the button) opens a text field at the
  bottom of the island; **Enter** sends the reply through the phone, **Esc** (or clicking
  another window) cancels (the field closes and the island collapses). Only the **✕** dismisses a message you can reply to.
- Only while the field is open does the island ask for keyboard focus; the rest of the time
  it never takes the keyboard.
- Opening a reply shows the **whole message** above the text field (scrollable when long), since
  the list line cuts it with "...".
- If the message being answered contains a web link, the message card gets the same **Open**
  button (same rules as in "Links" above), because text in that card cannot be clicked. The
  notification card above it hides its own Open button meanwhile, so there is only one.
- Above the text bar there is a row of **quick replies** ("Já te respondo", "👍", "Falo depois"
  by default). One click sends that text, the same way Enter sends what you typed. They
  are edited in the settings window ("Respostas prontas"): up to 4, up to 60 characters, no
  commas, duplicates ignored. Emptying the list hides the row (it does not bring the defaults
  back); "Restaurar as originais" does. Saved in `islet.conf` under `[Replies]`.
- Replying from a line of the **recent list** hides the list while the reply is open (the whole
  message is already shown above the text field); closing the reply brings the list back. Stacking
  player, list and reply used to be taller than the island window and cut off the text bar.
- Several messages of one chat collapse into the last one (with the sender's name in groups).
  The same message arriving from the phone and from a browser is shown once.
- Notifications already on the phone when Islet starts only go to the recent list, they do
  not open the island.
- **WhatsApp: turn off "App lock"** (or its option that hides notification content). With it
  on, Android hides the content and the reply button, and there is nothing to reply to.
- You need KDE Connect paired with the phone and its **Notifications** permission on.
- A reply is sent for real, as you. Islet never sends anything by itself: only text you type
  and confirm.

## Phone battery

- The expanded island shows the phone's charge in the top corner (for example `48%` next to a phone
  icon, with a lightning bolt while charging; it turns red at 15% or less, when not charging).
  The phone battery and the settings gear are in the **Home**, not in the expanded player.
- A **"Low battery"** notification shows up when it drops to **20%** and again at **10%**
  (only when not charging). The icon box is **orange** at 20% and **red** at 10%. It re-arms after the phone is charged back above 30%.
- Starting Islet with the battery already low does not raise an alert, it only records the level.

## Priority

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

## Calls

- When the phone rings, the island opens with **who is calling** (the contact name and the
  number, or "Unknown number" when it is hidden) and stays while it rings. It goes away when
  you answer, reject or the call drops. KDE Connect sends no event for that, so Islet watches
  for KDE Connect closing its own "incoming call" notification in Plasma (a 45 s limit is the
  fallback). A call goes in front of any notification, which waits in the queue.
- When it stops ringing without being answered, it becomes a **"Missed call"** entry in the
  recent list and the bell counter.
- **You cannot answer or reject from the island.** KDE Connect only reports the call; it has
  no way to control it (and Android does not allow a remote app to).
- When the caller is **not in your contacts**, the card shows their number as the title and gets
  a **Search** button (on the ringing card and on the missed-call entry). One click opens a web
  search for that number (DuckDuckGo) in your default browser; nothing is searched on its own.
  Contacts shown by name, hidden numbers ("Unknown number") and numbers with fewer than 8 or more
  than 15 digits get no button.
- It uses the KDE Connect **telephony** plugin (needs the phone and contacts permissions on
  the phone). The Android Phone app's own notifications for calls are hidden, so a call is not
  shown twice. Only the phone line is covered: WhatsApp calls arrive as normal notifications.

## Home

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

## Timer

One timer at a time, shown as an orange ring around the island that empties as time runs out
(next to the music, the time takes the place of the bars). Start it from the Home (**Timer**
button, then 5, 10, 25 min or "+ outro", which accepts `7`, `90s`, `1h30`, `25:00`) or from the
command line:

    islet --timer 10m massa

The last duration used from the Home keeps an outline, so it is one click to repeat. When it ends
the ring stays full, the island shows "Acabou" ("Done") with **+5 min** and **Parar** ("Stop"), and
the sound `alarm-clock-elapsed` plays (also in Do Not Disturb: it is an alarm you asked for).
It stays until dismissed. The end time is saved in `~/.local/share/islet/timer.json`, so
restarting the island does not lose it (a timer that ended more than 10 min ago is dropped).

## Focus

Work and break cycles, started with the **Foco** button on the Home: `25 + 5`, `50 + 10`,
`90 + 15` or "+ outro" (`30+5`). The ring, the time and the icon are **blue**.

- work → break, four times; after the fourth work period comes a long break (10, 15 or 30 min, set
  in the settings) and the focus ends. Each change happens by itself, with a short card and the
  alarm sound. The card is not kept in the recent list.
- While working, Islet turns on Plasma's **Do Not Disturb**, so popups and notification sounds are
  silenced too. It is turned off in breaks, when paused and when cancelled. Islet only undoes its
  own request (a Do Not Disturb you turned on by hand stays), and Plasma releases it by itself if
  Islet dies.
- Still coming through: ringing and missed calls, and important people (VIP). The phone "low
  battery" card waits.
- A timer and a focus never run together: starting one cancels the other.
- The state is saved in `~/.local/share/islet/focus.json`. If the current period ran out while
  Islet was closed, or the computer slept more than a minute past its end, the focus just ends.

Turning off "Timer e foco" hides only the two buttons: while something is counting, the row with
pause and cancel stays on Home.

## Ignoring apps and titles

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

## Fullscreen

By default the island is drawn above fullscreen windows too (the layer-shell *overlay* layer),
so a timer, a call or the Home (mouse at the top edge) still show over a video. Turn it off in the
settings (**Show over fullscreen videos and games**, `OverFullscreen=false` under `[Display]`)
and the island stays below fullscreen windows. Tested with a fullscreen window; not yet with a
real video player or game.

## Accent color

The Reply button, the focus ring and the blue details follow Plasma's accent color (`AccentColor`
in `kdeglobals`), adjusted when needed so the text stays readable. Without one, or with "Cor de
destaque do Plasma" off, Islet's blue is used. It is read when Islet starts.

## Motion

- The island is one shape that grows and shrinks (width, height and corner radius together): 520 ms
  with a light spring (a small overshoot). Content that leaves fades out in 140 ms; content that
  enters waits 30% of the morph and fades in over 260 ms.
- Icons only move where they ask for attention, one at a time, and only while the state exists:
  a ringing call swings (`ring`), a low phone battery pulses (`pulse`), a charging phone fills up
  bar by bar (`fillup`), a finished timer shakes (`shake`). All of it lives in `qml/components/Icon.qml`.
- With **Reduce motion** on (in the settings, or animations off in Plasma): no spring, no icon
  animation, no spinning disc, no dancing bars; changes become a short fade (120 ms). Colors still
  change with the state.
