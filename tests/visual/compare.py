#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Compara os quadros de `islet --snapshot` com as imagens de referência.

Uso: compare.py <pasta com os quadros novos> <pasta de referência> [--update]

Falha (código 1) se faltar quadro, se sobrar quadro sem referência ou se um quadro diferir mais
que a tolerância. Para cada quadro que difere, grava <nome>-diff.png (esperado | obtido | diferença)
na pasta dos quadros novos. Com --update, troca as referências pelos quadros novos.
"""
import shutil
import sys
from pathlib import Path

from PIL import Image, ImageChops

# Um pixel só conta como diferente se algum canal variar mais que isto (ruído de antialiasing).
PIXEL_TOLERANCE = 16
# Fração máxima de pixels diferentes. Mudança de verdade (texto, cor, tamanho) passa muito disso.
MAX_DIFFERENT_FRACTION = 0.001


def different_fraction(expected: Image.Image, actual: Image.Image) -> float:
    if expected.size != actual.size:
        return 1.0
    diff = ImageChops.difference(expected, actual)
    # Um pixel difere se o maior canal (inclusive o alfa) passa da tolerância.
    channels = diff.split()
    biggest = channels[0]
    for channel in channels[1:]:
        biggest = ImageChops.lighter(biggest, channel)
    different = biggest.point(lambda v: 255 if v > PIXEL_TOLERANCE else 0).histogram()[255]
    return different / (expected.width * expected.height)


def save_diff(expected: Image.Image, actual: Image.Image, path: Path) -> None:
    width, height = max(expected.width, actual.width), max(expected.height, actual.height)
    sheet = Image.new("RGBA", (width * 3, height), (120, 160, 210, 255))
    sheet.alpha_composite(expected, (0, 0))
    sheet.alpha_composite(actual, (width, 0))
    if expected.size == actual.size:
        marks = ImageChops.difference(expected, actual).convert("L").point(lambda v: 255 if v > PIXEL_TOLERANCE else 0)
        red = Image.new("RGBA", expected.size, (255, 0, 0, 255))
        sheet.paste(red, (width * 2, 0), marks)
    sheet.save(path)


def main() -> int:
    if len(sys.argv) < 3:
        print(__doc__)
        return 2
    new_dir, ref_dir = Path(sys.argv[1]), Path(sys.argv[2])
    new = {p.name: p for p in new_dir.glob("[0-9]*.png")}

    if "--update" in sys.argv:
        ref_dir.mkdir(parents=True, exist_ok=True)
        for old in ref_dir.glob("*.png"):
            old.unlink()
        for name, path in sorted(new.items()):
            shutil.copy(path, ref_dir / name)
        print(f"{len(new)} referências atualizadas em {ref_dir}")
        return 0

    ref = {p.name: p for p in ref_dir.glob("*.png")}
    failures = []
    for name in sorted(ref.keys() - new.keys()):
        failures.append(f"{name}: o quadro não foi gerado")
    for name in sorted(new.keys() - ref.keys()):
        failures.append(f"{name}: quadro novo sem referência (rode com --update se for de propósito)")
    for name in sorted(ref.keys() & new.keys()):
        expected = Image.open(ref[name]).convert("RGBA")
        actual = Image.open(new[name]).convert("RGBA")
        fraction = different_fraction(expected, actual)
        if fraction > MAX_DIFFERENT_FRACTION:
            diff_path = new_dir / (Path(name).stem + "-diff.png")
            save_diff(expected, actual, diff_path)
            failures.append(f"{name}: {fraction * 100:.2f}% dos pixels diferem (limite {MAX_DIFFERENT_FRACTION * 100:.2f}%); veja {diff_path.name}")
    if failures:
        print("Teste visual falhou:")
        for line in failures:
            print("  -", line)
        return 1
    print(f"Teste visual: {len(ref)} quadros iguais às referências")
    return 0


if __name__ == "__main__":
    sys.exit(main())
