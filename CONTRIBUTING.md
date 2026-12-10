# Contributing

Bug reports and pull requests are welcome.

## Build for development

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/islet
```

The dependencies are in the [README](README.md#install). Logs of an installed copy:
`journalctl --user -u islet.service`.

## Testing without real music or a phone

```bash
sudo dnf install python3-dbus-next
python3 tools/fake_player.py /path/to/a/cover.png   # fake MPRIS player
notify-send -a Chat "Ana" "Lunch at noon?"           # desktop notification
./build/islet --timer 20s                            # timer
```

## Layout

- `src/`: C++ (D-Bus, KDE Connect, timer, layer-shell setup).
- `qml/`: the interface. `Main.qml` is the pill; `Theme.qml` has the colors and motion curves.
- `assets/icons/`: Phosphor icons (MIT), embedded in the executable.
- `docs/behavior.md`: how each part behaves.

## Please keep in mind

- The island never takes the keyboard except while the reply field or the custom-timer field is open.
- Anything that touches notifications or sends text must stay opt-in and visible.
- Say in the pull request how you tested it; there is no automated test suite yet.
