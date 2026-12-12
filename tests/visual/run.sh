#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Teste visual: desenha cada estado da demo (islet --snapshot) numa tela virtual e compara com
# tests/visual/reference. Uso: tests/visual/run.sh [--update] [pasta dos quadros novos]
#
# As referências são geradas no ambiente da CI (Fedora 45 com as fontes do workflow visual.yml),
# porque o desenho depende das fontes e do Mesa instalados. Para atualizá-las depois de uma mudança
# visual de propósito, rode este script nesse mesmo ambiente com --update, ou baixe os quadros do
# artefato da CI que falhou (veja CONTRIBUTING.md).
set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
bin="${ISLET_BIN:-$here/../../build/islet}"
update=()
out=""
for arg in "$@"; do
    if [ "$arg" = "--update" ]; then update=(--update); else out="$arg"; fi
done
[ -n "$out" ] || out="$(mktemp -d)"
mkdir -p "$out"

# QT_QPA_PLATFORM=xcb sob Xvfb: o Qt desenha com Mesa por software, sombras incluídas (o
# plataforma "offscreen" cai no renderizador por software, que não faz a sombra).
xvfb-run -a -s "-screen 0 1280x800x24" env QT_QPA_PLATFORM=xcb QT_FORCE_STDERR_LOGGING=1 \
    "$bin" --snapshot "$out" > "$out/snapshot.log" 2>&1 || { cat "$out/snapshot.log"; exit 1; }

python3 "$here/compare.py" "$out" "$here/reference" "${update[@]}"
