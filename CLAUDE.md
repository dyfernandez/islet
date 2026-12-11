# Islet: regras para o Claude Code

## O que é
Dynamic island para KDE Plasma 6 (Wayland). C++20 + Qt 6 + QML.

## Documentos
- `ROADMAP.md`: o que entra em cada versão e em que ordem.
- `docs/DESIGN.md`: especificação visual (medidas, cores, movimento).
- `docs/behavior.md`: comportamento esperado de cada estado.

Antes de começar um item, leia o item no roadmap, a parte correspondente do DESIGN.md e o behavior.md.

## Arquitetura (3 camadas, fluxo em um sentido)
- src/sources/: entradas (D-Bus, KDE Connect). Só emitem sinais. Não conhecem a UI.
- src/core/: regras e estado. Sem Qt Quick, sem D-Bus direto.
- qml/: só desenha. Nenhuma decisão de negócio no QML.
- main.cpp só cria o Application e roda.

## Regras de código
- Um par .h/.cpp por classe; o nome do arquivo é o nome da classe.
- Uma responsabilidade por classe, dita em uma frase no topo do .h.
- Dependências entram pelo construtor (nada de criar a fonte dentro do Core).
- Todo objeto tem dono: parent do QObject ou std::unique_ptr. Sem new solto.
- Composição antes de herança.
- Arquivo acima de ~300 linhas: parar e propor divisão.
- Comentários em português explicando o porquê, como no restante do repo.

## Antes de dizer que terminou
1. Compila sem warnings.
2. Testes passam (cmake --build build && ctest --test-dir build).
3. Atualizar docs/behavior.md se o comportamento mudou.
4. Resumir em linguagem simples o que mudou e quais classes foram tocadas.

## Como trabalhar
- Um item do roadmap por vez, em passos pequenos, um commit por passo.
- Parar e esperar a revisão do Dylan antes de seguir para o próximo item.
- Se o pedido for grande, propor a divisão em passos antes de escrever código.

## Não fazer
- Não colocar regra de negócio no QML.
- Não adicionar código de rede no núcleo (o README promete que não existe). O que precisar de rede só entra como plugin opcional, desligado por padrão.
- Não ler pastas ou dados do celular ou do PC que o usuário não tenha ativado nas configurações.
- Não refatorar além do pedido; propor primeiro.
