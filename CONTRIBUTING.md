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
systemctl --user stop islet                          # --demo needs the installed copy stopped
./build/islet --demo                                 # fake notification, message, call, battery, Home, player, timer (real notifications are ignored meanwhile)
notify-send -a Chat "Ana" "Lunch at noon?"           # a single desktop notification
./build/islet --timer 20s                            # timer
```

## Visual test

Every state of the `--demo` sequence is drawn off-screen and compared with a reference image
in `tests/visual/reference/`, so a change that alters how the island looks cannot slip in
unnoticed. CI runs it (`Visual` workflow) on every push and pull request.

```bash
./build/islet --snapshot /tmp/frames     # for developers: writes one PNG per demo state (no Wayland needed)
tests/visual/run.sh                      # draws the states on a virtual screen and compares (needs xvfb-run and python3-pillow)
```

The drawing depends on the installed fonts and Mesa, so the references come from the CI
environment (Fedora 45, see `.github/workflows/visual.yml`), not from your own desktop; running the
script locally may report small differences that CI does not. If you changed the look **on
purpose**: let CI fail once, download the `visual-quadros` artifact (it holds the new frames and
a `*-diff.png` for each one that changed: expected, got, difference), check that the change is
what you meant, copy the new `NN-name.png` frames into `tests/visual/reference/` and commit them.
To produce them yourself, run `tests/visual/run.sh --update` inside the same environment.

`-DISLET_VISUAL_TESTS=ON` adds the same check to `ctest` (off by default).

## Layout

- `src/app/`: `main.cpp` (starts everything, layer-shell setup).
- `src/sources/`: inputs that only emit signals: MPRIS, desktop notifications, KDE Connect.
- `src/features/`: the timer and the `--demo` mode.
- `src/settings/`: the configuration file.
- `src/ui/`: icon providers and the click mask.
- `tests/`: unit tests (`ctest --test-dir build`).
- `qml/`: the interface. `Main.qml` is the pill; `Theme.qml` has the colors and motion curves.
- `qml/icons/`: the icon set (`outline/` and `fill/`, drawing rules in `ICONS.md`), embedded in the executable. In QML, use only `Icon { name: "bell"; filled: true }` (`qml/components/Icon.qml`); never build an SVG path by hand.
- `docs/behavior.md`: how each part behaves.

## Please keep in mind

- The island never takes the keyboard except while the reply field or the custom-timer field is open.
- Anything that touches notifications or sends text must stay opt-in and visible.
- Say in the pull request how you tested it. Run `ctest --test-dir build` first; the test suite is still small.
