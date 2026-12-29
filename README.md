# ADockChimas

**ADockChimas** (v1.beta-exp) é uma dock/barra de aplicativos para **KDE Plasma (Wayland)**, com foco em visual limpo, controle rápido e integração com o desktop.

> Baseada no projeto original **4ztexDock** (furkann-ahmet/4ztexDock), com modificações e correções feitas por **TheChimas.Alice**.

## Apresentação

A ADockChimas fica no topo da tela como uma barra full-width, com área central para apps/janelas, launcher, relógio e controles do sistema. Ela foi adaptada para uso diário no Plasma Wayland, com ajustes de comportamento, compatibilidade e personalização.

## Principais recursos

- **Barra superior full-width** (estilo dock/painel) com visual escuro.
- **Launcher de apps** com busca, apps usados/frequentes e menu de contexto.
- **Fixar/desafixar apps** na dock (inclusive pelo menu do lançador).
- **Personalização por app**: nome e ícone customizados.
- **Controle de janelas** (KWin/Wayland): ativar, minimizar, focar, preview quando há múltiplas janelas.
- **Menu de contexto** para apps/janelas (incluindo ações úteis de controle).
- **Relógio/data** com formato pt-BR.
- **Controles rápidos**: áudio, rede, bluetooth, notificações e energia (conforme suporte do sistema).
- **Atualização automática da lista de apps** quando `.desktop` é instalado/removido (sem reiniciar).
- **Correções de compatibilidade** para casos como apps Java/wrappers (matching por desktopId/cmdline).

## Modificações e alterações (TheChimas.Alice)

Esta versão inclui customizações locais e correções, entre elas:

- Rebranding para **ADockChimas** (`v1.beta-exp`).
- Ajustes de layout/UX da barra (topo, alinhamento, espaçamento, launcher/relógio/controles).
- Correção crítica da ponte KWin/ações (evita depender de `/tmp` com cota; escrita segura em `~/.cache`).
- Abertura instantânea do lançador (cache em memória) + refresh automático por watcher.
- Remoção de duplicados na lista de apps.
- Menu de contexto no lançador e em “Apps usados” (fixar/desafixar, personalizar ícone/nome, remover dos usados).
- Regra de nome de app: `Name[pt_BR]` → `Name[pt]` → `Name` original → `GenericName`.
- Busca do lançador incluindo nome original, nome personalizado e desktopId.
- Matching de janelas por `desktopId`/`cmdline` para evitar ícones duplicados/pins quebrados (ex.: apps Java).
- Menu “Sobre” com créditos e changelog.

## Créditos

- **Projeto original/base:** [furkann-ahmet/4ztexDock](https://github.com/furkann-ahmet/4ztexDock)
- **Modificações, correções e manutenção local:** **TheChimas.Alice** (ADockChimas)

## Requisitos (geral)

- KDE Plasma (Wayland)
- Qt 6 / ferramentas de build Qt
- Dependências do projeto (LayerShellQt, DBus, etc. — conforme ambiente)

> Os nomes de pacotes variam por distro.

## Build

```bash
qmake6 ADockChimas.pro
make -j$(nproc)
```

## Executar (local)

```bash
./ADockChimas
```

## Instalação (manual/local)

```bash
cp -f ADockChimas ~/.local/bin/ADockChimas
```

## Estrutura (resumo)

- `src/` — código-fonte principal (UI, KWin bridge, ícones, notificações, áudio, etc.)
- `style/` — estilos/QSS
- `icons/` — ícones do projeto
- `translations/` — traduções
- `scripts/` / `packaging/` — utilitários/empacotamento

## Observações

- Projeto em evolução (`v1.beta-exp`).
- Alguns comportamentos dependem do ambiente KDE/Wayland e dos serviços do sistema.

## Licença

Este projeto mantém a licença do projeto base (GPL-3.0). Veja `LICENSE`.
