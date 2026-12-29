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

log() {
  local msg="$(date '+%F %T') $*"
  echo "$msg" >> "$LOG_FILE"
  logger -t plasmashell-watchdog "$*"
}

start_plasma() {
  log "iniciando plasmashell"
  nohup plasmashell --replace >/dev/null 2>&1 &
  disown
  fails=0
  d_fails=0
  grace_until=$(( $(date +%s) + BOOT_GRACE ))
}

dbus_ping() {
  if command -v qdbus6 >/dev/null 2>&1; then
    timeout "$PING_TIMEOUT" qdbus6 org.kde.plasmashell /PlasmaShell org.freedesktop.DBus.Peer.Ping >/dev/null 2>&1
  elif command -v qdbus >/dev/null 2>&1; then
    timeout "$PING_TIMEOUT" qdbus org.kde.plasmashell /PlasmaShell org.freedesktop.DBus.Peer.Ping >/dev/null 2>&1
  elif command -v gdbus >/dev/null 2>&1; then
    timeout "$PING_TIMEOUT" gdbus call --session --dest org.kde.plasmashell --object-path /PlasmaShell --method org.freedesktop.DBus.Peer.Ping >/dev/null 2>&1
  else
    return 0
  fi
}

kill_plasma() {
  local pid="$1" reason="$2"
  log "matando plasmashell (pid=$pid motivo=$reason)"
  kill -KILL "$pid" 2>/dev/null
  killall -9 plasmashell 2>/dev/null
}

while true; do
  pid=$(pgrep -x -n plasmashell)
  if [ -z "$pid" ]; then
    log "plasmashell não está rodando"
    start_plasma
    sleep "$INTERVAL"
    continue
  fi
  state=$(ps -o stat= -p "$pid" 2>/dev/null | tr -d ' ')
  wchan=$(ps -o wchan= -p "$pid" 2>/dev/null | tr -d ' ')
  if [[ "$state" == Z* ]]; then
    kill_plasma "$pid" "zumbi state=$state"
    start_plasma
    sleep "$INTERVAL"
    continue
  fi
  if [[ "$state" == D* ]]; then
    d_fails=$((d_fails + 1))
    log "plasmashell em D-state ($d_fails/$DSTATE_LIMIT state=$state wchan=$wchan pid=$pid)"
    if [ "$d_fails" -ge "$DSTATE_LIMIT" ]; then
      kill_plasma "$pid" "D-state persistente state=$state wchan=$wchan"
      start_plasma
    fi
    sleep "$INTERVAL"
    continue
  else
    d_fails=0
  fi
  if [ "$(date +%s)" -lt "$grace_until" ]; then
    sleep "$INTERVAL"
    continue
  fi
  if dbus_ping; then
    fails=0
  else
    fails=$((fails + 1))
    log "plasmashell sem resposta DBus ($fails/$FAIL_LIMIT state=$state wchan=$wchan pid=$pid)"
    if [ "$fails" -ge "$FAIL_LIMIT" ]; then
      kill_plasma "$pid" "sem resposta DBus"
      start_plasma
    fi
  fi
  sleep "$INTERVAL"
done
