# Islet: especificação visual (DESIGN.md)

Guia de design para o Claude Code aplicar na interface do Islet (QML). Vale como fonte da verdade visual: se o código e este arquivo divergirem, este arquivo vence, a não ser que o Dylan diga o contrário.

Referência visual com os estados principais, os estados adicionais, o painel de configurações, os tokens e um protótipo clicável do morph (abrir no navegador):
https://claude.ai/artifact/VxtpwZ2QKmKbpbivXduout

## Direção

Visual "meio Apple": ilha preta, cantos concêntricos, movimento com mola, tipografia enxuta. Não mudar o comportamento (ver `docs/behavior.md`) nem a identidade do disco girando.

## Regras que não mudam

- A UI não decide nada. Nenhuma regra de negócio nova no QML (ver `CLAUDE.md`).
- O disco continua sendo um disco (círculo com anel branco e furo preto), não uma capa quadrada.
- A prioridade, a fila e os tempos de cada estado seguem o `docs/behavior.md`.
- A janela continua colada em `y = 0` (a borda ativa precisa do pixel 0). Os 8 px de folga no topo são espaço interno da janela, não margem do layer-shell.

## Tokens (adicionar ao `qml/Theme.qml`)

```qml
// Superfície
readonly property color surface: "#000000"        // era cinza 93%
readonly property color surfaceInner: "#1C1C1E"   // cartões e chips dentro da ilha
readonly property color surfaceInner2: "#2C2C2E"  // botões dentro de cartões
readonly property color trackColor: "#3A3A3C"     // trilho da barra de progresso
readonly property color textSecondary: "#A1A1A6"  // 7:1 sobre preto
readonly property color textBody: "#E5E5EA"

// Raios (regra: raio interno = raio externo - espaçamento)
readonly property int radiusIsland: 32   // expandida (player, home)
readonly property int radiusCard: 28     // notificação e chamada
readonly property int radiusPill: 18     // compacta (altura 36 / 2)
readonly property int radiusInner: 16    // cartão interno (32 - 16)
readonly property int radiusIcon: 14     // ícone do app na notificação (28 - 14)

// Espaçamento (grade de 4)
readonly property int space1: 4
readonly property int space2: 8
readonly property int space3: 12
readonly property int space4: 16
readonly property int space6: 24

// Tipografia (fonte: Inter, com fallback para a do sistema)
readonly property int fontClock: 32      // 600, letter-spacing -0.5
readonly property int fontTitle: 17      // 600
readonly property int fontBody: 14
readonly property int fontSecondary: 13
readonly property int fontCaption: 11    // números sempre tabulares
```

As cores de destaque (`orange`, `green`, `red`, `blue`) e os tempos de movimento já existentes continuam. Detalhe de contraste: texto branco sobre `#0A84FF` dá só ~3,7:1; para o botão "Responder" use `#0071E3` (~4,7:1).

Para números (timer, horas, duração da faixa) usar `font.features` com números tabulares, para não tremer.

## Sombra

Sombra da ilha: `0 10px 30px rgba(0,0,0,.35)` + `0 2px 6px rgba(0,0,0,.25)`. No Qt 6.5+ usar `MultiEffect` (`import QtQuick.Effects`) com `shadowEnabled`. Atenção: a janela precisa ser maior que a pílula (cerca de 40 px de folga em volta) para a sombra não ser cortada, e a `InputMask` já existente continua deixando o clique passar fora da pílula. Verificar isso antes de seguir.

## Estados (medidas em px)

Todos usam `surface` como fundo e texto branco. A ilha fica centralizada, a 8 px do topo da janela.

| Estado | Largura × altura | Raio | Padding |
|---|---|---|---|
| Compacta (música ou timer) | 232 × 36 | 18 | 0 14 0 6 |
| Notificação | 400 × 76 | 28 | 14 |
| Chamada | 400 × 76 | 28 | 14 |
| Player expandido | 408 × 165 | 32 | 16 |
| Home | 408 × 180 | 32 | 16 |

### Compacta · música

Disco de 24 px (gradiente da capa, anel branco 1,5 px a 6 px da borda, furo preto a 10 px), título 13/500 com reticências, barras verdes (`green`) à direita (3 barras de 3 px, 16 × 14). Espaço de 10 px entre os itens.

### Compacta · timer

Igual à música, mas o tempo restante (13/600, `orange`, tabular) no lugar das barras, e um anel laranja de 2 px em volta da pílula que esvazia conforme o tempo passa (hoje já existe em `Ring.qml`).

### Notificação

Ícone do app 48 × 48 com raio 14 (usar o ícone real; só cair no sino se não houver). Texto em coluna: legenda 11/500 `textSecondary` ("App · agora"), título 15/600, corpo 13 `textBody` com reticências. À direita: botão "Responder" (altura 32, padding 14, raio 16, fundo `#0071E3`, 13/600) quando houver resposta, e botão ✕ de 32 px (fundo `surfaceInner2`). Hoje a resposta é o ↩; passar a mostrar o botão com texto.

### Chamada

Avatar circular de 48 px (fundo `#3A3A3C`, inicial 17/600). Texto: "CHAMADA RECEBIDA" 11/600 `red` com letter-spacing .4, nome 17/600, número 13 `textSecondary` tabular. À direita, círculo vermelho de 40 px com ícone de telefone branco. É só aviso: o KDE Connect não atende nem recusa.

### Player expandido

Linha de cima: disco de 96 px à esquerda (anel branco de 3 px a 26 px da borda, furo preto a 42 px), e à direita título 17/600 e artista 14 `textSecondary`. Controles abaixo do texto, alinhados à esquerda: anterior (36), pausar/tocar (44, círculo branco, ícone preto), próxima (36), espaço flexível, volume (36, ícone `textSecondary`). Gap 6 entre botões.

Embaixo: barra de progresso de 4 px (trilho `trackColor`, preenchimento branco) e, abaixo, os tempos 11 tabular (`0:40` e `−2:40`). Espaço de 14 px entre o bloco de cima e a barra.

Bateria do celular e engrenagem saem do player (ficam na Home). Se hoje a engrenagem é a única entrada do painel de configurações, o painel continua acessível pela Home e por `islet --settings`.

### Home

Linha do topo: relógio 32/600 e data 13 `textSecondary` ao lado; à direita, bateria (ícone 14 + `77%`, 13 `textSecondary`) e engrenagem (círculo de 32, fundo `surfaceInner`, ícone 16).

Cartão "tocando agora": padding 10, raio 16, fundo `surfaceInner`, com disco de 40 px, título 14/600, artista 12, botão pausar (círculo de 36, fundo `surfaceInner2`).

Chips de timer: altura 32, padding 14, raio 16 (cápsula), fundo `surfaceInner`, 13/500: "5 min", "10 min", "25 min" e "+ outro" (este com texto `textSecondary`). Gap 8. Espaço de 12 px entre os blocos.

## Estados adicionais

Mesma linguagem: fundo `surface`, texto branco, ícones de aviso em quadrado de 48 px com raio 14 (cartões) ou 32 px com raio 10 (listas).

### Responder mensagem

Ilha de 408 px, padding 16, raio 32. Cabeçalho: ícone do app 32 (raio 10), nome 15/600, legenda 11 ("Chat · agora"), ✕ de 32 à direita. Mensagem inteira num cartão (padding 12, raio 16, `surfaceInner`, 14/1.4 `textBody`), rolável se for longa. Campo de resposta: altura 40, raio 20, `surfaceInner`, texto 14, padding 0 16, anel de foco azul de 2 px por dentro. Botão enviar: círculo de 40, `#0071E3`, seta para cima branca. Dica "Enter envia · Esc cancela" 11 centralizada. Só neste estado a ilha pede teclado (`layerControl.setKeyboardFocus`). A altura varia com o tamanho da mensagem (~217 px com duas linhas).

### Lista de recentes

408 px, padding 16, raio 32. Cabeçalho: "Recentes" 13/600 `textSecondary` e "toque para dispensar" 11. Até 5 linhas de padding 8 8 8 12, raio 16, `surfaceInner`, gap 6: ícone 32 (raio 10), título 14/600, texto 12 `textSecondary` com reticências, e o tempo ("agora", "3 min") 11 à direita.

### Só o sino

Cápsula de 72 × 36 (raio 18): sino vermelho de 16 e o contador 13/600 tabular em branco, gap 6. Aparece quando não há música mas há avisos guardados.

### Compacta com sino

A pílula compacta de música cresce para 264 px e ganha, antes das barras, um sino vermelho de 14 com o contador (12/600, `red`, tabular). É o estado de Não Perturbe: a ilha não abre, mas o sino avisa.

### Bateria baixa

Cartão de 400 × 76 (raio 28, padding 14). Ícone de 48 (raio 14) com fundo `red` aos 10% e `orange` aos 20%, bateria branca. Legenda "Celular · agora", título "Bateria baixa" 15/600, texto "10% restante" 13 tabular. ✕ de 32.

### Chamada perdida

Igual ao cartão de chamada, com a legenda "CHAMADA PERDIDA" em `red` (11/600), nome 17/600 e "número · hora" em 13 `textSecondary` tabular. ✕ de 32.

### Timer acabou

Cartão de 400 × 76 com anel laranja completo de 2 px em volta (inset 1). Ícone de timer laranja num círculo de 48 (`surfaceInner2`). "Acabou" 17/600 e "Massa · 10 min" 13 `textSecondary`. Dois botões de altura 32 e raio 16: "+5 min" (`surfaceInner2`, texto branco) e "Parar" (fundo `orange`, texto preto). Permanece até dispensar; toca o som de alarme.

### Home com timer rodando

O cartão do timer substitui os chips de atalho: padding 10, raio 16, `surfaceInner`. Anel de 40 px (traço 3, trilho `trackColor`, arco `orange`), tempo restante 20/600 `orange` tabular, e abaixo "Massa · toca às 21:50" 12 `textSecondary`. Botões de 36 (círculos `surfaceInner2`): pausar e cancelar. Altura total da Home ≈ 208 px.

### Timer personalizado ("+ outro")

No lugar dos chips: campo de altura 40 e raio 20 (`surfaceInner`, anel de foco laranja de 2 px) e botão "Iniciar" (altura 40, padding 0 18, raio 20, fundo `orange`, texto preto 13/600). Dica abaixo, 11 centralizada: "Exemplos: 7 · 90s · 1h30 · 25:00". Enter inicia, Esc volta aos atalhos.

### Player com volume

No lugar dos botões de controle (linha de 44 px): ícone de volume 20, controle deslizante (trilho de 6 px `trackColor`, preenchimento branco, bolinha branca de 16 com sombra leve) e a porcentagem 13/600 tabular (largura 36, alinhada à direita). O resto do player não muda.

## Painel de configurações (`SettingsWindow.qml`)

Janela normal (não é layer-shell). Largura de 520, fundo `windowBackground` (`#1C1C1E`), conteúdo com padding 20 e grupos separados por 20.

- Título do grupo: 12/600, caixa alta, letter-spacing .4, `textSecondary`.
- Cartão do grupo: fundo `surfaceInner2`, raio 12; linhas com padding 12 16, 14, divisor de 1 px `#3A3A3C`.
- Interruptor: 44 × 26, raio 13, ligado `green`, desligado `#48484A`, bolinha branca de 22.
- Segmentado ("Como abrir o Home"): fundo `surfaceInner`, raio 10, padding 3; itens de 30 de altura, raio 8; selecionado `#48484A` 13/600.
- Etiquetas (apps e títulos ignorados): altura 28, raio 14, `surfaceInner`, 13, com ✕; botão "+ Adicionar" com borda tracejada `#636366`.
- Botões de teste: altura 40, raio 12, `surfaceInner2`, 13/600.

Grupos e campos (os mesmos que já existem no `islet.conf`):

1. **Início:** como abrir (Borda ativa, Pílula de repouso, Só comando), Relógio, Bateria do celular, Tocando agora, Atalhos de timer.
2. **Filtro:** Apps ignorados, Títulos ignorados.
3. **Tela:** Monitor, Mostrar sobre vídeos e jogos em tela cheia, Reduzir movimento.
4. **Sessão:** Iniciar com a sessão.
5. **Testar:** Abrir Home, Notificação de teste, Timer de 10 s.

## O disco

Círculo com o gradiente da capa (ou a cor extraída dela). Anel branco e furo preto no centro. Girando devagar (uma volta a cada 10 s) no player e na Home, parado na compacta. Borda lisa: ligar `antialiasing` e mascarar com círculo perfeito, pois hoje a borda aparece serrilhada. Com movimento reduzido (`Reduce`), o disco para.

## Movimento (morph com mola)

A ilha é uma única forma que cresce e encolhe, sem trocar de janela. Largura, altura e raio animam juntos.

- Duração do morph: 520 ms.
- Curva: mola com overshoot leve. No Qt: `Easing.OutBack` (`easing.overshoot` entre 1.2 e 1.6), ou `SpringAnimation`. Equivalente CSS usado no protótipo: `cubic-bezier(0.34, 1.56, 0.64, 1)`.
- Conteúdo que sai: some em 140 ms (fade + blur de 10 px), sem atraso.
- Conteúdo que entra: aparece em 260 ms (fade, desfoque saindo), com atraso de 30% da duração do morph (~160 ms). O conteúdo fica centralizado enquanto a forma muda.
- Conteúdo invisível não recebe clique nem foco (`visible: false` ao terminar a saída).
- Blur com `MultiEffect` (Qt 6.5+). É opcional: se pesar, usar só fade.
- Com `Reduce=true` ou animações do Plasma desligadas (`config.reduceMotion`): trocar o morph por fade curto, sem mola, sem blur, sem disco girando. Escalar os tempos com `config.motionScale`, como já é feito hoje.

## Acessibilidade

- Texto secundário a `#A1A1A6` sobre preto: ~7:1. Não usar tons mais escuros para texto lido.
- Botão com texto branco precisa de ≥ 4,5:1 (por isso `#0071E3`, e não `#0A84FF`).
- Alvos clicáveis: pelo menos 32 px de altura em botões pequenos dentro da ilha.

## Ordem de implementação (um passo por commit)

1. Tokens novos no `Theme.qml` (sem mudar nenhuma tela ainda).
2. Superfície preta e sombra (verificar o tamanho da janela e a `InputMask`).
3. Raios concêntricos e espaçamentos em todos os estados.
4. Notificação: ícone real e botão "Responder".
5. Player: layout novo, disco liso, bateria e engrenagem saem dele.
6. Home: cartão interno e chips conforme a tabela.
7. Morph com mola e a troca de conteúdo (fade + blur).
8. Estados adicionais: responder, recentes, sino, bateria baixa, chamada perdida, timer acabou, Home com timer, timer personalizado, volume.
9. Painel de configurações.
10. Revisão de movimento reduzido e contraste.

Depois de cada passo: compilar, rodar com `python3 tools/fake_player.py cover.png` e `notify-send` para ver os estados, e comparar com a referência visual.

## Critério de pronto

- Os estados principais, os adicionais e o painel de configurações batem com a referência visual em medidas e cores.
- Nenhum `if` de regra de negócio novo no QML.
- Movimento reduzido funciona (sem mola, blur ou disco girando).
- A borda ativa do topo continua funcionando e o clique passa fora da pílula.
