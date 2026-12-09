# Islet

> *Interactive Status Layer for Events and Tracks.*

Uma "ilha dinâmica" para o **KDE Plasma (Wayland)**: uma pílula flutuante no topo
da tela que junta o que está acontecendo no computador e no celular. Fica pequena
quando está tudo calmo e se expande quando algo pede atenção.

**Status: fase 1 (protótipo).** Hoje ela mostra o player de mídia atual: capa em forma de
disco (gira enquanto toca), título, artista, tempo, progresso, controles e volume do player.
O resto está no roteiro abaixo.

## Como se comporta

- **Aparece quando algo toca** e some depois de 2 minutos pausado. Players que já estavam
  pausados quando a ilha abriu não aparecem até alguém dar play.
- Faixa nova: abre sozinha por 4 segundos. **Mouse em cima por 1 segundo expande**; clique
  alterna; ao tirar o mouse, recolhe em 1 segundo.
- Vários players: vale o que está tocando (o que começou por último); se ninguém toca, fica o
  que já estava na tela.
- Aparece no monitor principal do KDE. `--screen NOME` força outro (nomes: `kscreen-doctor -o`).
- Se o player não manda título (acontece com o Elisa em arquivos de rede), usa o nome do arquivo.

## Roteiro

- [x] **1. Mídia** (MPRIS): qualquer player que siga o padrão (Spotify, navegadores, mpv, VLC...)
- [ ] 2. Notificações do desktop
- [ ] 3. Celular Android via KDE Connect (notificações, bateria, ligações)
- [ ] 4. Prioridade entre eventos (ligação > mensagem > música), timer, volume, polimento
- [x] Monitor principal automático, e autostart por serviço do systemd
- [ ] Comportamento com vídeo em tela cheia (ainda não testado)
- [ ] Empacotamento (RPM / Flatpak)

## Como funciona

```
players MPRIS ─┐
notificações ──┼─► núcleo (C++/Qt, D-Bus) ─► pílula (QML, layer-shell)
KDE Connect ───┘
```

- **Núcleo** em C++ com Qt 6: conversa com o D-Bus de sessão e decide o que mostrar.
- **Interface** em QML: a pílula e suas animações.
- **Janela** via `layer-shell` (Wayland): flutua sobre as outras, sem borda e sem roubar foco.
  Só a área da pílula aceita cliques; o resto da janela deixa o clique passar.

## Compilar e instalar

Testado no Fedora KDE com Plasma 6 e Qt 6.11.

```bash
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtdeclarative-devel \
                 qt6-qtwayland-devel layer-shell-qt-devel
cmake -B build -G Ninja -DCMAKE_INSTALL_PREFIX="$HOME/.local"
cmake --build build
./build/islet                      # rodar sem instalar
```

Só funciona em sessão **Wayland**.

### Subir sozinha no login

O prefixo acima precisa ser passado **na configuração** (`cmake -B build`), porque o caminho do
programa é gravado dentro do arquivo do serviço.

```bash
cmake --install build
systemctl --user daemon-reload
systemctl --user enable --now islet.service
```

Para ver o que ela está fazendo: `journalctl --user -u islet.service`. Depois de recompilar,
rode `cmake --install build` e `systemctl --user restart islet.service`.

### Testar sem música de verdade

```bash
sudo dnf install python3-dbus-next
python3 tools/fake_player.py /caminho/para/uma/capa.png   # player MPRIS falso
```

## Aviso sobre o uso de IA

**Este projeto foi escrito com ajuda substancial de IA** (Claude, da Anthropic). O autor
concebeu a ideia, definiu o escopo e dirige o desenvolvimento, mas **a maior parte do código
foi gerada por IA**, e o autor ainda está aprendendo C++.

O que isso significa na prática:

- O código pode ter erros, escolhas questionáveis ou trechos que parecem certos e não são.
  Leia antes de confiar, principalmente em qualquer coisa que toque em notificações pessoais.
- Cada fase passa por revisão antes de ser dada como pronta, mas **revisão não é garantia**.
- Relatos de problema e pull requests são bem-vindos. Se você achar algo estranho, abra uma issue.

Publicamos isso de forma explícita porque achamos que quem usa ou contribui merece saber
como o código foi feito.

## Licença

GPL-3.0-or-later. Veja [LICENSE](LICENSE).
