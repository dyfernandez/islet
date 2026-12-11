# Changelog

All notable changes to Islet. The format follows [Keep a Changelog](https://keepachangelog.com).

## [2.0.0] - 2026-12-11

### Changed
- **New look.** Black island with a soft shadow, concentric corners, new notification and call
  cards, a new player (96 px record with a white ring and smooth edge), a new Home (big clock,
  inner card, timer chips) and a redesigned settings panel.
- **Spring motion.** The island is one shape that grows and shrinks (520 ms, light overshoot);
  content fades out fast and fades in after the shape grows. With *Reduce motion* on, it is a
  short fade, with no spring and no spinning record.
- **Icons.** An own icon set (`qml/icons/`, outline and fill) replaces Phosphor. Icons animate only
  where they ask for attention: a ringing call swings, a low phone battery pulses, a charging
  phone fills up, a finished timer shakes.
- Low-battery warning is orange at 20% and red at 10%.
- The phone battery and the settings gear moved from the expanded player to the Home.
- The recent list has a header and 48 px rows when open.

### Internal
- Decision logic left `Main.qml` for tested C++ classes in `src/core/` (`IslandCoordinator`,
  `NotificationFlow`, `ReplySession`, `History`, `PriorityQueue`, `PhoneBattery`, `CallTracker`,
  `TimeFormat`); `Main.qml` only composes the QML views.
- `islet --demo` plays every state in sequence, for screenshots and manual checks.
- Packaging files: app icon, AppStream metadata and the systemd user unit in the distribution path.
