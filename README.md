# ADockChimas

<p align="center">
  <a href="README.md"><img alt="PT-BR" src="https://img.shields.io/badge/README-PT--BR-green?style=for-the-badge" /></a>
  <a href="README.en.md"><img alt="English" src="https://img.shields.io/badge/README-English-blue?style=for-the-badge" /></a>
</p>

**ADockChimas** (`v1.beta-exp`) é uma dock/barra de aplicativos para **KDE Plasma no Wayland**, focada em visual limpo, controle rápido e integração com o desktop.

Baseada no projeto original **4ztexDock** (de *furkann-ahmet*), com modificações, correções e personalizações por **TheChimas.Alice**.

> **Fork explícito:** este projeto é um fork/derivação do 4ztexDock e tem apenas o intuito de disponibilizar uma segunda versão da dock original, com minhas adaptações e ajustes pessoais.

> **Idioma:** por enquanto a ADockChimas está completamente em **PT-BR**; em breve terá suporte a vários idiomas.

## Descrição

A ADockChimas funciona como uma barra superior full-width (estilo dock/painel) para o Plasma Wayland. Ela reúne launcher, apps fixados, janelas abertas, relógio e controles do sistema em uma interface compacta e prática.

## Recursos

- Barra superior full-width no Plasma Wayland
- Launcher com busca, apps usados/frequentes e menu de contexto
- Fixar/desafixar apps pela dock ou pelo launcher
- Personalização por app (nome e ícone)
- Controle de janelas (ativar/minimizar/focar/preview)
- Relógio e data em pt-BR
- Controles rápidos (áudio/rede/bluetooth/notificações/energia, conforme sistema)
- Atualização automática da lista de apps ao instalar/remover `.desktop`
- Matching melhor de janelas (desktopId/cmdline) para evitar ícones duplicados

## Tutorial de instalação

### 1) Dependências (exemplo Ubuntu/Debian/KDE)

Instale as dependências de build do Qt/KDE/Wayland (os nomes podem variar):

```bash
sudo apt update
sudo apt install -y build-essential qt6-base-dev qt6-tools-dev qt6-tools-dev-tools \
  liblayershellqtinterface-dev libxkbcommon-dev
```

> Se faltar algum pacote na sua distro, use o `qmake6`/erros de compilação para identificar o nome correto.

### 2) Clonar o repositório

```bash
git clone https://github.com/MalvxOfficial/ADockChimas.git
cd ADockChimas
```

### 3) Compilar

```bash
qmake6 ADockChimas.pro
make -j$(nproc)
```

### 4) Executar

```bash
./ADockChimas
```

### 5) Instalar (usuário local)

```bash
mkdir -p ~/.local/bin
cp -f ADockChimas ~/.local/bin/ADockChimas
```

### 6) (Opcional) Autostart

Crie um `.desktop` em `~/.config/autostart/` apontando para `~/.local/bin/ADockChimas`.

## Como ocultar definitivamente a dock/painel do KDE Plasma

Arquivos prontos no repositório: [`scripts/dock-autoselect`](scripts/dock-autoselect) e [`scripts/dock-autoselect.desktop`](scripts/dock-autoselect.desktop) (opcional: [`scripts/plasmashell-watchdog.sh`](scripts/plasmashell-watchdog.sh) + [`scripts/plasmashell-watchdog.desktop`](scripts/plasmashell-watchdog.desktop)).

> A opção “Ocultar automaticamente (Auto Hide)” do painel do Plasma **não funciona** bem para este caso. A solução definitiva é remover os painéis do Plasma no login e manter a ADockChimas rodando.

Crie o script `~/.local/bin/dock-autoselect`:

```bash
mkdir -p ~/.local/bin
cat > ~/.local/bin/dock-autoselect << 'SCRIPT'
#!/usr/bin/env bash
set -u

# Watchdog: reinicia ADockChimas se cair (ex.: conexão Wayland quebrar).
# Evita múltiplas instâncias.

LOCKDIR="${XDG_RUNTIME_DIR:-/tmp}/adockchimas-watchdog.lock"
exec 9>"$LOCKDIR"
if ! flock -n 9; then
  exit 0
fi

log(){ printf '%s %s
' "$(date -Is)" "$*" >> "${TMPDIR:-/tmp}/adockchimas-watchdog.log"; }

hide_plasma_panels() {
  local qdbus=""
  qdbus="$(command -v qdbus6 || command -v qdbus-qt6 || command -v qdbus || true)"
  [[ -n "$qdbus" ]] || return 0
  for _ in $(seq 1 20); do
    if "$qdbus" org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript 'print("ok")' >/dev/null 2>&1; then
      break
    fi
    sleep 1
  done
  "$qdbus" org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript '
    var ps = panels();
    for (var i = ps.length - 1; i >= 0; i--) { ps[i].remove(); }
    print("removed");
  ' >/dev/null 2>&1 || true
}

hide_plasma_panels &

cd "$HOME" || exit 1
while true; do
  $HOME/.local/bin/ADockChimas "$@" >>"${TMPDIR:-/tmp}/adockchimas-watchdog.out" 2>>"${TMPDIR:-/tmp}/adockchimas-watchdog.err"
  code=$?
  log "ADockChimas exited code=$code; restarting in 2s"
  sleep 2
done
SCRIPT
chmod +x ~/.local/bin/dock-autoselect
```

Depois crie o autostart `~/.config/autostart/dock-autoselect.desktop`:

```bash
mkdir -p ~/.config/autostart
cat > ~/.config/autostart/dock-autoselect.desktop << 'DESK'
[Desktop Entry]
Type=Application
Name=Dock (ADockChimas + ocultar Plasma)
Comment=Inicia ADockChimas e oculta painéis do Plasma
Exec=sh -c '$HOME/.local/bin/dock-autoselect'
Icon=preferences-desktop-icons
Terminal=false
OnlyShowIn=KDE;
X-GNOME-Autostart-enabled=true
DESK
```

Esse script oculta/remove os painéis do Plasma e mantém a ADockChimas aberta (reinicia automaticamente se cair).

## Instruções de uso

- **Clique no ícone do app**: ativa/minimiza (conforme estado/janelas).
- **2+ janelas do mesmo app**: abre preview para seleção.
- **Clique direito no app**: menu de contexto (fixar/desafixar, personalizar, etc.).
- **Launcher**: clique no botão para abrir; busca filtra por nome original/personalizado.
- **Apps usados**: clique direito para remover dos usados ou personalizar.
- **Renomear/ícone**: pelo menu de contexto (launcher/apps).

## Problemas conhecidos (v1.beta-exp)

- A tecla **Win/Super/Meta** ainda **não ativa** o menu lançador da ADockChimas (será corrigido em breve).
- Em alguns casos o **KWin/Plasma** pode dar crash. Se você usar o script de watchdog (`dock-autoselect`), a ADockChimas já reinicia automaticamente; para o Plasma, você pode usar um watchdog de `plasmashell` (opcional) para reiniciar quando travar.

### (Opcional) Watchdog do plasmashell

```bash
mkdir -p ~/.local/bin
cat > ~/.local/bin/plasmashell-watchdog.sh << 'SCRIPT'
#!/bin/bash
# Watchdog do plasmashell: reinicia se sumir ou travar (sem resposta no DBus).
INTERVAL=3
PING_TIMEOUT=5
FAIL_LIMIT=3
DSTATE_LIMIT=5
BOOT_GRACE=45
LOG_FILE="${XDG_STATE_HOME:-$HOME/.local/state}/plasmashell-watchdog.log"
fails=0
d_fails=0
grace_until=$(( $(date +%s) + BOOT_GRACE ))
mkdir -p "$(dirname "$LOG_FILE")"
log() { local msg="$(date '+%F %T') $*"; echo "$msg" >> "$LOG_FILE"; logger -t plasmashell-watchdog "$*"; }
start_plasma() { log "iniciando plasmashell"; nohup plasmashell --replace >/dev/null 2>&1 & disown; fails=0; d_fails=0; grace_until=$(( $(date +%s) + BOOT_GRACE )); }
dbus_ping() {
  if command -v qdbus6 >/dev/null 2>&1; then timeout "$PING_TIMEOUT" qdbus6 org.kde.plasmashell /PlasmaShell org.freedesktop.DBus.Peer.Ping >/dev/null 2>&1
  elif command -v qdbus >/dev/null 2>&1; then timeout "$PING_TIMEOUT" qdbus org.kde.plasmashell /PlasmaShell org.freedesktop.DBus.Peer.Ping >/dev/null 2>&1
  elif command -v gdbus >/dev/null 2>&1; then timeout "$PING_TIMEOUT" gdbus call --session --dest org.kde.plasmashell --object-path /PlasmaShell --method org.freedesktop.DBus.Peer.Ping >/dev/null 2>&1
  else return 0; fi
}
kill_plasma() { local pid="$1" reason="$2"; log "matando plasmashell (pid=$pid motivo=$reason)"; kill -KILL "$pid" 2>/dev/null; killall -9 plasmashell 2>/dev/null; }
while true; do
  pid=$(pgrep -x -n plasmashell)
  if [ -z "$pid" ]; then log "plasmashell não está rodando"; start_plasma; sleep "$INTERVAL"; continue; fi
  state=$(ps -o stat= -p "$pid" 2>/dev/null | tr -d ' ')
  wchan=$(ps -o wchan= -p "$pid" 2>/dev/null | tr -d ' ')
  if [[ "$state" == Z* ]]; then kill_plasma "$pid" "zumbi state=$state"; start_plasma; sleep "$INTERVAL"; continue; fi
  if [[ "$state" == D* ]]; then d_fails=$((d_fails + 1)); log "plasmashell em D-state ($d_fails/$DSTATE_LIMIT state=$state wchan=$wchan pid=$pid)"; if [ "$d_fails" -ge "$DSTATE_LIMIT" ]; then kill_plasma "$pid" "D-state persistente state=$state wchan=$wchan"; start_plasma; fi; sleep "$INTERVAL"; continue; else d_fails=0; fi
  if [ "$(date +%s)" -lt "$grace_until" ]; then sleep "$INTERVAL"; continue; fi
  if dbus_ping; then fails=0; else fails=$((fails + 1)); log "plasmashell sem resposta DBus ($fails/$FAIL_LIMIT state=$state wchan=$wchan pid=$pid)"; if [ "$fails" -ge "$FAIL_LIMIT" ]; then kill_plasma "$pid" "sem resposta DBus"; start_plasma; fi; fi
  sleep "$INTERVAL"
done
SCRIPT
chmod +x ~/.local/bin/plasmashell-watchdog.sh
```

Autostart `~/.config/autostart/plasmashell-watchdog.desktop`:

```ini
[Desktop Entry]
Type=Application
Name=Plasmashell Watchdog
Exec=sh -c '$HOME/.local/bin/plasmashell-watchdog.sh'
Terminal=false
X-GNOME-Autostart-enabled=true
```

## Changelog

Veja o changelog completo em [CHANGELOG.md](CHANGELOG.md).

### Resumo recente (ADockChimas v1.beta-exp)

- Rebranding completo para **ADockChimas** (binário/config/serviços/caminhos).
- Correção da ponte KWin/ações (sem dependência de `/tmp` com cota; scripts em `~/.cache`).
- Launcher com atualização automática e abertura instantânea.
- Dedupe de apps e melhorias de matching de janelas (desktopId/cmdline).
- Menus de contexto no launcher e em “Apps usados”.
- Prioridade de nome: `Name[pt_BR]` → `Name[pt]` → `Name` original.
- Menu “Sobre” com créditos.

## Créditos

- **Projeto original / base:** [furkann-ahmet/4ztexDock](https://github.com/furkann-ahmet/4ztexDock)
- **Modificações, correções e personalizações:** **TheChimas.Alice** (ADockChimas)

## Licença

GPL-3.0 (mesma licença do projeto base). Veja [LICENSE](LICENSE).
