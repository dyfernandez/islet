# Islet: roadmap da V2

Plano único para o Claude Code. Junta três documentos:

- `CLAUDE.md`: regras de código (POO, camadas, antes de dar por pronto).
- `docs/DESIGN.md`: especificação visual.
- Este arquivo: o que entra em cada versão e em que ordem.

Quando houver conflito, vale esta ordem: pedido do Dylan na conversa, este roadmap, `DESIGN.md`, `CLAUDE.md`.

## Como trabalhar com este roadmap

- Uma versão por vez. Cada versão termina com o programa funcionando e algo novo que dá pra ver rodando.
- Um item por commit, em passos pequenos. Depois de cada passo: compilar sem warnings, rodar os testes e conferir na tela (`islet --demo`, `notify-send`).
- Antes de começar um item: ler o item aqui, a seção correspondente do `DESIGN.md` e o `docs/behavior.md`.
- Ao terminar: marcar a caixinha, atualizar `docs/behavior.md` se o comportamento mudou e resumir em linguagem simples quais classes foram tocadas.
- Dificuldade (palpite da conversa, a confirmar no código): 🟢 fácil, 🟡 médio, 🔴 difícil ou depende de algo fora do projeto.

## Princípios de escopo

1. **Núcleo sem rede.** O README promete "sem código de rede" e o Islet lê notificações, então isso é ponto de confiança. Tudo que precisa de rede (letra, resumo por IA, sugestão de resposta) fica como plugin opcional, desligado por padrão e avisando o que envia.
2. **Tudo que for lido do celular ou do PC é opt-in.** Pastas de fotos, capturas, Downloads, área de transferência: cada fonte tem interruptor próprio, desligado por padrão, nas configurações. Nada de ler pasta que o usuário não escolheu.
3. **Uma fonte nova = uma classe nova.** Depois da V2.2, adicionar uma fonte é implementar o contrato `ActivitySource` (ver o guia de POO) e registrar no `Application`. O `IslandCoordinator` não muda.
4. **O que dá pra fazer de fora, fica de fora.** Integrações pessoais (Claude Code, servidor, Home Assistant, GitHub) viram scripts pequenos que falam com a API do Islet, não código dentro dele.
5. **Só Linux.** KDE Plasma 6 em Wayland. Windows e macOS estão fora do escopo (PR é bem-vindo, mas não é meta do projeto).
6. **Cortar é permitido.** Se um item custar mais do que vale, vai para "Adiado" com o motivo.

---

## V2.0: base e cara nova

Meta: o projeto arrumado em POO, com testes e CI, e a nova aparência (preto, cantos concêntricos, morph com mola) nos estados principais.

### Base (guia de POO, passos 1 a 6)

- [x] Warnings no CMake (`-Wall -Wextra`), `tests/` com o primeiro teste (`Countdown::parseSeconds`) e GitHub Actions rodando build e testes.
- [x] 🟢 **`islet --demo`:** simula todos os estados, um atrás do outro (música, notificação, chamada, timer, bateria, sino...). Serve para conferir cada passo seguinte, tirar prints e gravar o GIF do README. Substitui o `tools/fake_player.py` (já removido). Fazer logo depois do CI. **Feito** em dois passos; a música é a que o usuário estiver tocando (a demo não controla o player).
- [x] Mover arquivos para as pastas novas (`app/`, `sources/`, `core/`, `features/`, `settings/`, `ui/`), só com ajustes no CMake. Feito: `app/`, `sources/`, `features/`, `settings/` e `ui/`; a `core/` nasce quando sair a primeira regra do QML.
- [x] Esvaziar o `main.cpp`: extrair `ScreenPicker`, `LayerWindow`, `IpcService` e `CommandLine`. Feito, mais o `Application` e o `SettingsPanel`: o `main.cpp` tem 9 linhas. Teste de unidade só nas três que dá (`ScreenPicker`, `CommandLine`, `IpcService`); a troca de monitor ao bloquear a tela do `LayerWindow` fica para o teste visual automático.
- [x] Partir o `Config` em `Config`, `Autostart` e `MotionPreferences`. No QML, `config.autostart` virou `autostart.enabled` e `config.reduceMotion`/`motionScale` viraram `motion.reduce`/`motion.scale`.
- [x] Tirar a lógica do `Main.qml`, uma peça por vez e com teste: `PriorityQueue`, `TimeFormat`, `History`, `PhoneBattery`, `CallTracker`, `ReplySession` e `NotificationFlow` (fila, aviso na tela e tempos), todas em `src/core/`. O que sobrou (`homeOpen`, `expanded`, "espiar" quando a faixa muda) vira o `IslandCoordinator` no item seguinte, porque só fica claro o que cada view precisa ao separá-las.
- [ ] Quebrar o `Main.qml` em views (`Pill`, `PlayerView`, `NotificationView`, `CallView`, `TimerView`, `HomeView`, `ReplyField`, `HistoryList`). Junto com isso, extrair o `IslandCoordinator` (estado `homeOpen`/`expanded`/espiar), com teste. **Em andamento:** prontas `ReplyField`, `HistoryList`, `NotificationView` (serve também para a chamada), `TimerView`, `TimerAlert`, `HomePane`, `HomeTimers`, `PlayerCompact` e `PlayerExpanded` (o `Main.qml` caiu de 1700 para 599 linhas); faltam `Pill` e o `IslandCoordinator`.
- [ ] 🟡 **Teste visual automático:** o CI renderiza cada estado do `--demo` em imagem (QML fora da tela) e compara com a referência; falha se o layout mudar. É a revisão que não depende de saber C++.

### Visual (`DESIGN.md`, passos 1 a 7)

- [ ] Tokens novos no `Theme.qml`.
- [ ] Superfície preta e sombra (conferir tamanho da janela e `InputMask`).
- [ ] Raios concêntricos e espaçamentos nos estados principais.
- [ ] Notificação: ícone real e botão "Responder".
- [ ] Player: disco com borda lisa, controles novos, bateria e engrenagem saem dele.
- [ ] Home: cartão interno e chips.
- [ ] Morph com mola e troca de conteúdo (fade e blur opcional).

### Release e empacotamento (só Linux)

Fazer por último na V2.0, com o CI verde. O objetivo é instalar com um comando em cada distribuição.

- [ ] Versão `2.0.0` no CMake e tag `v2.0.0` no Git, com changelog.
- [ ] Ícone do app e `org.islet.Islet.metainfo.xml`, para aparecer na loja do KDE (Discover).
- [ ] Instalar o serviço do systemd no caminho padrão das distribuições (`lib/systemd/user`) e conferir que o `islet.service` aponta para o executável certo.
- [ ] Aviso de boas-vindas na primeira execução ("Islet está rodando; passe o mouse no topo"), porque a pílula fica escondida sem nada tocando.
- [ ] Release no GitHub com o tarball e instruções de instalação.
- [ ] **Fedora:** `islet.spec` em `packaging/` e repositório no COPR (compila direto do GitHub a cada tag). Instalação: `dnf copr enable dyfernandez/islet && dnf install islet`.
- [ ] **Arch:** `PKGBUILD` e publicação no AUR.
- [ ] **Debian, Ubuntu e Kubuntu:** pasta `debian/` e pacote `.deb` (PPA ou OBS). Só funciona em versões com **Plasma 6** (por exemplo, Kubuntu recente); o Ubuntu 24.04 padrão tem Plasma 5, então fica fora. Conferir a disponibilidade do `layer-shell-qt` em cada versão.
- [ ] **openSUSE (Tumbleweed):** spec reaproveitada, compilada pelo OBS.
- [ ] CI gera o RPM e o `.deb` de teste a cada tag, para testar o pacote antes de publicar.
- [ ] 🟢 **`islet doctor`:** diagnostica a instalação (sessão Wayland, `busctl`, layer-shell, KDE Connect pareado, permissões) e diz o que falta. Reduz pergunta de suporte.
- [ ] Atualizar o README (instalação por distribuição) e tirar o item "Packaging" do roadmap antigo.

Flatpak e AppImage ficam adiados: o Islet precisa ver as chamadas de notificação no barramento da sessão e usar o layer-shell, e isso briga com a sandbox.

**Pronto quando:** CI verde, `Main.qml` só compõe views, nenhuma regra de negócio no QML, os estados principais batem com a referência visual, a borda ativa do topo continua funcionando e o Islet instala com um comando no Fedora e no Arch (Debian e Ubuntu quando houver Plasma 6 disponível).

---

## V2.1: o que dá pra fazer só com o que já recebemos

Meta: utilidade nova sem nenhuma fonte nova. Tudo usa as notificações, o timer e a fila que já existem.

### Interface que sobrou (`DESIGN.md`, passos 8 e 9)

- [ ] Estados adicionais: responder, recentes, só o sino, compacta com sino, bateria baixa, chamada perdida, timer acabou, Home com timer, timer personalizado, volume.
- [ ] Painel de configurações redesenhado.

### Ideias

- [ ] 🟢 **Copiar código de verificação** com um clique (extrair o código do texto da notificação).
- [ ] 🟢 **Adiar notificação** ("lembrar em 1 h"), guardada só na ilha.
- [ ] 🟢 **Pessoas importantes (VIP):** contatos que sempre abrem a ilha, mesmo em foco ou Não Perturbe (filtro por nome, nas configurações).
- [ ] 🟢 **Respostas rápidas editáveis** ("já te respondo", "👍"), usando o envio de resposta que já existe.
- [ ] 🟢 **Abrir link no PC:** link numa notificação do celular abre no navegador.
- [ ] 🟢 **Número desconhecido:** botão para pesquisar o número no navegador.
- [ ] 🟢 **Timer liga o modo foco:** durante o pomodoro só chamadas e VIPs passam (usa o timer e a fila).
- [ ] 🟢 **Cor do álbum no contorno do player.**
- [ ] 🟢 **Gestos:** rolar sobre a ilha muda o volume, clique do meio pausa, arrastar para baixo expande.
- [ ] 🟢 **Home como central de controle:** botões configuráveis que rodam comandos (modo escuro, Night Light, Não Perturbe, bloquear tela, mutar microfone, tirar print).
- [ ] 🟢 **Lembretes de hábito** em cima do timer (água, alongar, regra 20-20-20 para os olhos) e "foco de hoje: 3h40", com os dados só em arquivo local.
- [ ] 🟢 **Cor de destaque do Plasma** nos botões e anéis, lida do `kdeglobals` (que o Islet já lê).

**Pronto quando:** cada ideia tem interruptor nas configurações (quando fizer sentido), teste de unidade da regra e item em `docs/behavior.md`.

---

## V2.2: atividades e API

Meta: o contrato `ActivitySource`, a API para scripts e as primeiras fontes do sistema.

### Fundação

- [ ] Contrato `ActivitySource` e `Activity` (id, prioridade, título, ícone, progresso) no `core/`, e o `IslandCoordinator` escutando só esse contrato.
- [ ] API para scripts: `islet --activity "Backup" --progress 40 --icon nome`, mais métodos D-Bus equivalentes em `org.islet.Islet`. Documentar em `docs/api.md`.
- [ ] Cada ação da ilha com comando de linha (`--toggle`, `--timer`, `--settings` já existem; completar). Assim **atalhos globais** viram "associar o comando a um atalho do KDE", sem código novo.
- [ ] 🟡 **Atividades por regra:** o usuário define "app X + padrão no texto" e a notificação do celular (Uber, iFood, entrega) vira um cartão fixo que se atualiza ("chega em 3 min"). Usa só o KDE Connect e o `ActivitySource`.

### Integrações pessoais (scripts, em `tools/examples/`, usando a API)

- [ ] 🟢 **Claude Code:** "está esperando você", "terminou", "deu erro" (a partir dos scripts de aviso que já existem).
- [ ] 🟡 **Servidor de casa:** aviso se um serviço cair ou o disco encher (SSH ou webhook).
- [ ] 🟡 **Home Assistant:** alertas e botões (campainha, portão).
- [ ] 🟡 **GitHub:** "o build passou", "deram estrela no Islet" (via `gh`).
- [ ] 🟢 **Aviso de comando longo no terminal:** gancho de zsh e bash que manda "terminou" ou "deu erro" para a ilha quando um comando passa de 30 s (script em `tools/examples/`).

### Fontes do sistema (uma classe cada, em `sources/`)

- [ ] 🟡 Progresso de cópia e download (D-Bus do KDE, `JobViewServer`).
- [ ] 🟢 Volume e brilho como indicador na ilha.
- [ ] 🟢 Alertas do PC: temperatura, atualização do sistema, bateria do notebook (UPower).
- [ ] 🟡 Microfone ou câmera em uso (PipeWire), o ponto laranja/verde.
- [ ] 🟡 Visualizador de áudio real no lugar das barrinhas (PipeWire).
- [ ] 🟡 Próxima reunião: "daqui a 10 min" com botão para entrar (agenda do Plasma).
- [ ] 🟡 **Em reunião (sem vídeo):** detecta a reunião (microfone ou câmera em uso mais a janela do Meet, Zoom ou Teams, por um pequeno script do KWin) e mostra a pílula "Em reunião 12:34" com botões: mutar o microfone do sistema (PipeWire, funciona com qualquer app) e voltar para a janela da reunião. É o primeiro passo da ideia de vídeo na ilha (ver V3).
- [ ] 🟡 **Modo privacidade:** quando a tela está sendo compartilhada ou gravada, ou durante uma reunião, a ilha esconde o texto das mensagens ("Ana: nova mensagem"). Depende de detectar compartilhamento de tela (portal e PipeWire).
- [ ] 🟡 **Resumo "enquanto você estava fora":** ao desbloquear a tela ou voltar ao PC, mostra "12 avisos, 3 de pessoas importantes" (sinal de bloqueio da sessão no logind).
- [ ] 🟢 Bateria de periféricos (mouse, teclado, controle, fone) e aviso ao conectar um fone Bluetooth, com a bateria dele (UPower e BlueZ).
- [ ] 🟢 Animação ao plugar o carregador do notebook, com a porcentagem (UPower).

**Pronto quando:** um script de exemplo consegue mostrar uma atividade com progresso na ilha, e as fontes novas aparecem com a mesma prioridade e aparência das notificações.

---

## V2.3: celular (arquivos e KDE Connect)

Meta: a ilha como ponte com o celular, sem app nosso no Android. Usa o acesso a arquivos do celular pelo KDE Connect (a técnica já provada na sessão do Claude Code).

### Arquivos do celular (cada fonte opt-in, em `sources/phone_files/`)

- [ ] 🟢 Foto ou captura de tela nova aparece na ilha, com um clique que copia ou arrasta para o PC ("AirDrop do Linux"). **Começar por aqui** como prova de conceito.
- [ ] 🟢 Arquivo novo em Downloads do celular vira aviso com "abrir no PC".
- [ ] 🟢 Gravação de tela do celular aparece pronta para pegar.
- [ ] 🟡 Documentos do WhatsApp ("contrato.pdf" com botão para abrir no PC), casando pelo horário.
- [ ] 🟡 Imagens do WhatsApp dentro do mini chat: "📷 Foto" vira a foto de verdade.
- [ ] 🟡 Prateleira de arquivos: arrastar um arquivo para a ilha, ele fica guardado; soltar no celular envia (e arrastar do PC para uma pasta do celular).

Telegram e Discord ficam de fora: guardam mídia em pastas que o Android não deixa ler.

### Mais do KDE Connect

- [ ] 🟡 SMS completo: conversas com histórico e envio (plugin de SMS).
- [ ] 🟢 Sinal e tipo de rede (plugin de conectividade).
- [ ] 🟢 Comandos: rodar no PC a partir do celular e o contrário.
- [ ] 🟡 Tirar uma foto pelo celular e receber no PC (a confirmar se o plugin existe e funciona).
- [ ] 🟢 Encontrar meu celular (faz o celular tocar) e enviar um link para o celular, ambos pelo KDE Connect.

**Pronto quando:** as fontes de arquivo são opt-in, escolhem a pasta nas configurações, e o app não lê nada fora delas.

---

## V3 e experimentos (só depois de testar)

Cada item abaixo começa com um **spike**: um teste curto (um dia) para saber se é possível, antes de entrar no plano.

### Telefone e chamadas por Bluetooth (HFP)

**Spike primeiro.** Pergunta: o PC consegue atuar como "viva-voz" do celular, e dá para controlar a chamada (recusar, discar, silenciar) por D-Bus? Pelo que sei, o Linux não expõe esse controle de forma simples (o PipeWire cuida do áudio; controle de chamada costuma exigir oFono ou algo parecido). Se o spike falhar, o grupo todo sai do roadmap.

- [ ] 🟡? Recusar com mensagem ("te ligo já"): HFP recusa, SMS pelo KDE Connect.
- [ ] 🟡? Chamada perdida com "Retornar".
- [ ] 🟡? Ligar do PC: selecionar um número e discar pela ilha.
- [ ] 🟡? Contexto da ligação ("última chamada com a Ana: ontem, 4 min"), com histórico local.
- [ ] 🟡? Silenciar o toque sem recusar.

### Presença e contexto

- [ ] 🟡 Celular por perto: pausa a música e bloqueia a tela ao se afastar (BlueZ). Spike para ver se o sinal é confiável.
- [ ] 🔴 "Chegou em casa / saiu": exige app no celular. Fora do escopo.

### Reunião com vídeo na ilha (PiP)

Ideia do Dylan: ao trocar de janela durante uma reunião (Meet, Zoom), o vídeo fica na ilha, no lugar do disco, com botões ao lado (microfone, câmera, sair). Começa pelo item "Em reunião (sem vídeo)" da V2.2; o vídeo só depois dele, e **depois de um spike de 1 a 2 dias** que responde:

1. **Dá para pegar o vídeo?** Caminho: o portal de captura de tela (ScreenCast) pede permissão ao usuário (uma vez por reunião, com token para lembrar) e entrega os quadros pelo PipeWire. Para mostrar no QML é preciso uma ponte (GStreamer `pipewiresrc` para `QVideoSink`), o que adiciona uma dependência e gasta CPU. 🔴
2. **Alternativa mais barata:** em vez de capturar, "encaixar" a janela PiP que o próprio navegador ou o Zoom já cria logo abaixo da ilha, com um script do KWin (sempre no topo, posição e tamanho fixos), e deixar só os botões na ilha. Não é vídeo "dentro" da ilha, mas parece e custa muito menos. 🟡
3. **Botões:** mutar o microfone (nível do sistema) e voltar para a janela são viáveis 🟢. Câmera e "sair" dependem do app e não têm API estável no Linux; simular atalhos pelo portal RemoteDesktop é frágil. Provavelmente ficam de fora.

**Privacidade:** capturar uma janela é captura de tela. Sempre pedir permissão, mostrar um indicador visível, não gravar nada em disco, e respeitar o modo privacidade.

### Plugins

- [ ] 🟡 Plugins em QML: qualquer pessoa cria um cartão novo numa pasta. Só depois que o `ActivitySource` e a API estiverem estáveis.

### Com rede ou IA (plugins opcionais, desligados por padrão)

- [ ] 🟡 Letra de música sincronizada (serviço de letras).
- [ ] 🟡 Resumo de grupo barulhento ("87 mensagens, 3 assuntos").
- [ ] 🟡 Sugestão de resposta.
- [ ] 🟡 Gravação de voz do celular vira texto (transcrição local, pesada, opcional).

### Depende de outros projetos do Dylan

- [ ] 🟡 Pauta: anotação rápida e "próxima tarefa com prazo" (escrever `.md` na inbox).
- [ ] 🟡 Timer ligado a uma tarefa do Pauta.

### Cuidado com privacidade

- [ ] 🟡 Histórico da área de transferência numa faixa da ilha: fica por último, opt-in, com limpeza automática e sem gravar em disco. Senhas e códigos passam pela área de transferência.
- [ ] 🟡 Música do celular tocando no PC (ler a biblioteca de músicas do celular).

---

## Tabela mestra

| Ideia | Versão | Dificuldade |
|---|---|---|
| Copiar código de verificação | V2.1 | 🟢 |
| Adiar notificação | V2.1 | 🟢 |
| Pessoas importantes (VIP) | V2.1 | 🟢 |
| Respostas rápidas editáveis | V2.1 | 🟢 |
| Abrir link no PC | V2.1 | 🟢 |
| Número desconhecido: pesquisar | V2.1 | 🟢 |
| Timer liga o modo foco | V2.1 | 🟢 |
| Cor do álbum no contorno | V2.1 | 🟢 |
| Gestos | V2.1 | 🟢 |
| Home como central de controle | V2.1 | 🟢 |
| Lembretes de hábito e foco do dia | V2.1 | 🟢 |
| Cor de destaque do Plasma | V2.1 | 🟢 |
| `islet --demo` | V2.0 | 🟢 |
| Teste visual automático | V2.0 | 🟡 |
| `islet doctor` | V2.0 | 🟢 |
| Atividades por regra | V2.2 | 🟡 |
| Aviso de comando longo no terminal | V2.2 | 🟢 |
| Em reunião (sem vídeo) | V2.2 | 🟡 |
| Modo privacidade | V2.2 | 🟡 |
| Resumo "enquanto você estava fora" | V2.2 | 🟡 |
| Bateria de periféricos e fone Bluetooth | V2.2 | 🟢 |
| Animação do carregador do notebook | V2.2 | 🟢 |
| Encontrar celular e enviar link | V2.3 | 🟢 |
| Reunião com vídeo na ilha (PiP) | V3, depende de spike | 🔴 |
| Atalhos globais (via comandos) | V2.2 | 🟡 |
| Claude Code na ilha | V2.2 | 🟢 |
| Servidor de casa | V2.2 | 🟡 |
| Home Assistant | V2.2 | 🟡 |
| GitHub | V2.2 | 🟡 |
| Progresso de cópia e download | V2.2 | 🟡 |
| Volume e brilho | V2.2 | 🟢 |
| Alertas do PC | V2.2 | 🟢 |
| Microfone ou câmera em uso | V2.2 | 🟡 |
| Visualizador de áudio | V2.2 | 🟡 |
| Próxima reunião | V2.2 | 🟡 |
| Foto ou captura nova | V2.3 | 🟢 |
| Downloads novo do celular | V2.3 | 🟢 |
| Gravação de tela do celular | V2.3 | 🟢 |
| Documentos do WhatsApp | V2.3 | 🟡 |
| Imagens do WhatsApp | V2.3 | 🟡 |
| Prateleira de arquivos | V2.3 | 🟡 |
| SMS completo | V2.3 | 🟡 |
| Sinal e tipo de rede | V2.3 | 🟢 |
| Comandos PC e celular | V2.3 | 🟢 |
| Foto pelo celular | V2.3 | 🟡 |
| Chamadas por Bluetooth (5 ideias) | V3, depende de spike | 🟡? |
| Celular por perto | V3, depende de spike | 🟡 |
| Plugins em QML | V3 | 🟡 |
| Letra, resumo, sugestão de resposta | V3, plugin opcional | 🟡 |
| Voz do celular vira texto | V3, opcional | 🟡 |
| Pauta e timer por tarefa | V3, depende do Pauta | 🟡 |
| Histórico da área de transferência | V3, privacidade | 🟡 |
| Música do celular no PC | V3 | 🟡 |
| Chegou em casa / saiu | Fora do escopo | 🔴 |

## Adiado ou fora do escopo

- Windows e macOS: o Islet é do KDE Plasma em Wayland e depende de MPRIS, do D-Bus, do layer-shell e do KDE Connect.
- Flatpak e AppImage: sandbox e layer-shell atrapalham. Reavaliar só se alguém pedir muito.
- Telegram e Discord no mini chat: o Android não deixa ler as pastas de mídia deles.
- "Chegou em casa / saiu": exige app próprio no celular.
- Sombra com blur, blur no morph e squircle: só entram se sobrar tempo, o visual já funciona sem eles.

## Como pedir ao Claude Code

Exemplo de pedido, versão por versão:

> Leia `CLAUDE.md`, `docs/DESIGN.md` e `ROADMAP.md`. Vamos fazer o primeiro item de "Base" da V2.0: warnings no CMake, o primeiro teste e o CI. Faça só esse item, rode os testes, resuma o que mudou em linguagem simples e espere minha revisão antes de seguir.
