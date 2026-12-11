# Ícones do Islet

128 ícones desenhados para o Islet, prontos para trocar o Phosphor. Pasta destino: `qml/icons/`.

## Regras do desenho (não quebrar ao criar novos)
- Grade 24x24, área útil 20x20 (2 px de margem).
- Traço 1.75, pontas e quinas arredondadas.
- Cantos de formas: raio 2 a 3,5. Nada de ponta viva.
- Cada ícone tem versão `outline/` (contorno) e, quando faz sentido, `fill/` (cheio, para estado ativo ou selecionado).
- Arquivos em branco. A cor vem do QML (`Theme.qml`), nunca do SVG.
- Nome em minúsculas com hífen. O nome é o contrato: `bell`, `phone-missed`.

## Como usar no QML
Uma classe só, `Icon.qml` em `qml/components/`, com `name`, `filled`, `size` e `color`. O resto do QML nunca monta caminho de arquivo na mão.

```qml
Icon { name: "bell"; filled: ativo; size: 20; color: Theme.textSecondary }
```

Tamanhos permitidos: 16 (chips), 20 (botões), 24 (cabeçalhos), 32 (destaque). Cor pelo `Theme`: branco `#FFFFFF`, cinza `Theme.textSecondary`, azul só em ação principal.

## Mapa dos ícones por funcionalidade

**Player:** play, pause, next, previous, shuffle, repeat, volume-low, volume-high, volume-mute, music-note, disc, queue, lyrics, audio-output, heart, headphones.

**Notificações e mensagens:** bell, bell-off, bell-badge (sino com ponto), message, message-text, reply, send, check, check-double, close, snooze, star (VIP), pin, mail, copy (copiar código), link, external-link (abrir no PC), verification-code, bookmark.

**Chamadas e reunião:** phone, phone-incoming, phone-outgoing, phone-missed, phone-end, mic, mic-off, video, video-off, voicemail, pip (vídeo da reunião na ilha), screen-share, users, user.

**Celular e KDE Connect:** smartphone, battery-empty/low/half/full/charging, plug, bolt, bluetooth, find-phone, camera, screenshot, folder, file, image, download, upload, share, clipboard, signal, wifi, wifi-off.

**Sistema do PC:** laptop, monitor, keyboard, mouse, gamepad, cpu, memory, hard-drive, thermometer, power, brightness, moon (foco), do-not-disturb, eye / eye-off (modo privacidade), lock, shield, shield-check, droplet (cor de destaque), cloud, server, terminal, code, git-branch, globe.

**Tempo e foco:** clock, timer, alarm, hourglass, calendar, checklist, target, flame (sequência de hábitos), history ("enquanto você estava fora"), home.

**Interface:** settings, search, filter, plus, minus, more, chevron-up/down/left/right, arrow-right, refresh, trash, edit, info, warning, error, check-circle, record (câmera ou mic em uso), sparkles (IA), puzzle (plugins), shortcut (atalhos).

## Bateria
Quatro níveis desenhados (`battery-low` 1 barra, `half` 3, `full` 5, `empty` sem barra). Cor pelo estado, no QML: laranja a 20%, vermelho a 10%.

## Animação dos ícones

Os ícones são vetoriais, então a animação é feita no QML, por cima do SVG. Nada de WebP, GIF ou Lottie: bitmap perde nitidez, não muda de cor e não respeita "reduzir movimento".

O `Icon.qml` ganha a propriedade `animation` (padrão `"none"`). Quem usa só escreve:

```qml
Icon { name: "phone"; animation: "ring" }
```

| Valor | Efeito | Parâmetros | Usar em |
|---|---|---|---|
| `none` | parado | | todo o resto |
| `pulse` | opacidade 100% → 55% → 100%, em loop | 1200 ms, `Easing.InOutSine` | `battery-low`, `bluetooth` conectando |
| `ring` | rotação ±12° (balança), 2 balanços e pausa, em loop | 1500 ms no ciclo, pivô no centro | `phone-incoming` tocando |
| `shake` | rotação ±10° rápida, 3 vezes, uma vez só | 450 ms | `timer` / `alarm` quando acaba |
| `pop` | escala 0 → 1.15 → 1, uma vez só | 320 ms, `Easing.OutBack` | `bolt` ao conectar o carregador, `check` ao concluir |
| `fillup` | barras da bateria acendem uma a uma, de baixo pra cima | 140 ms entre barras, uma vez | `battery-charging` |
| `blink` | aparece e some (opacidade 0 ↔ 100%) | 800 ms, loop | `record` (mic/câmera em uso) |

## Regras de uso
- Movimento só onde pede atenção: no máximo **um** ícone animado por vez na ilha.
- Loop só enquanto o estado existe (ligação tocando, bateria baixa). Ao sair do estado, a animação para.
- Animações de uma vez (`pop`, `shake`, `fillup`) não repetem sozinhas.
- Se `Theme.reduceMotion` estiver ligado, `animation` vira `none`. A cor continua mudando pelo estado.
- Cor sempre pelo estado, nunca pela animação: bateria laranja a 20%, vermelha a 10%.
- Sem `Behavior` solto espalhado pelo QML: toda animação de ícone mora dentro do `Icon.qml`.

## Critério de aceite
- Com `animation: "none"` o ícone é idêntico ao estático.
- Nenhuma animação passa de 1500 ms por ciclo.
- Testar com "reduzir movimento" ligado: nada se mexe.

## Ao pedir um ícone novo
Peça ao Claude Code para seguir as regras de desenho acima e colocar o arquivo em `outline/` (e `fill/` se couber). Nunca baixar outra biblioteca para um ícone só.
