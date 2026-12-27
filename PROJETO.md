# ADockChimas (base ADockChimas) — notas do projeto

## Paths
- Código-fonte: `~/.local/src/ADockChimas`
- Binário instalado: `~/.local/bin/ADockChimas`
- Estilo QSS: `~/.local/share/ADockChimas/style/dock.qss`
- Autostart watchdog: `~/.config/autostart/dock-autoselect.desktop` -> `~/.local/bin/dock-autoselect`
- Config do app: `~/.config/ADockChimas/` (QSettings/config do dock)
- Cache de launchers/ponte KWin: `~/.cache/adockchimas-kwin-bridge.js`, `~/.cache/ADockChimas/launcher-cache.json`
- Bloqueios de notificação: `~/.config/ADockChimas/notification-blocks.json`
- Helper de energia (máx/ignorar limites): `/tmp/opencode/power-helper.py` (efêmero, recriado quando necessário)
- Wrapper pkexec (root): `/tmp/opencode/bin/pksudo` (efêmero)

## Build / instalar / reiniciar
```bash
cd ~/.local/src/ADockChimas
make -j$(nproc)
cp -f ADockChimas ~/.local/bin/ADockChimas
pkill -x ADockChimas; sleep 2; pgrep -af ADockChimas
```
O watchdog (`dock-autoselect`) relança o dock se ele cair.

## Debug rápido
```bash
pgrep -af ADockChimas
qdbus6 --session org.kde.KWin /Scripting org.kde.kwin.Scripting.isScriptLoaded adockchimas-toolbar-bridge
journalctl --user -u plasma-kwin_wayland --since "10 min ago" --no-pager | grep -i adockchimas
journalctl --user --since "10 min ago" --no-pager | grep -i adockchimas
```

## Estrutura (arquivos importantes)
- `src/main.cpp` — UI principal/comportamento: barra, botões, launcher, menu de contexto, pin/fixação, previews, notificações, áudio, bluetooth, rede, energia, layout.
- `src/kwinbridge.cpp` — ponte DBus/KWin script (lista/estado de janelas, ativar/minimizar, atalhos).
- `src/icons.cpp` / `src/icons.h` — resolução de ícones/nomes `.desktop`, cache de apps instalados, localização pt_BR.
- `src/notificationserver.cpp/.h` — notificações (dedupe, bloqueio por app, toast, mídia).
- `src/audio_parser.cpp` — parse `pactl` (pt-BR).

## Convenções/comportamentos importantes
- Dock topo, largura total, sem painel Plasma visível (só ADockChimas).
- Apps lançados da dock sem herdar cwd da dock.
- Clique: app ativo (1 janela) minimiza; inativo ativa; 2+ janelas abre preview.
- Fixados ficam no grupo de fixados (mesmo abertos); abertos não-fixados vão à esquerda dos fixados.
- `launcherGapApp`/`launcherGapLauncher` controlam espaçamento perto do launcher.
- Menu de contexto do lançador (clique direito): fixar/desafixar e personalizar ícone/nome.
- Personalização por app (ícone/nome) salva via QSettings (`dock/customName/*`, `dock/customIcon/*`).

## Changelog (sessão 2026-12-26)
### Corrigido
- **Ponte KWin / clique em apps abertos não funcionava**: `/tmp` com `usrquota` estourada truncava scripts. 
  - `kwinbridge.cpp`: script da ponte gravado em local seguro (`~/.cache`/fallbacks), com `flush` + checagem de erro/tamanho; retry limitado se não ficar pronta.
  - `main.cpp` (`runWindowAction`): scripts de ação (ativar/minimizar/fechar) gravados em `~/.cache` (não `/tmp`) com checagem de escrita.
- **Lista de apps do lançador não atualizava**:
  - `DesktopIconResolver` ganhou `refresh()` e caches recarregáveis.
  - `LauncherMenu` ganhou `refreshApps()` (reconstrói só se assinatura mudou).
  - `QFileSystemWatcher` + debounce nos diretórios de aplicações para detectar instalação/remoção sem reiniciar.
- **Lentidão ao abrir o lançador (~1s)**: removido refresh pesado na abertura; abertura usa lista já em memória/cache. Atualização acontece só quando watcher detecta mudança (ou cache de disco mudou).
- **Nomes em inglês / nome genérico errado**: parsing `.desktop` aceita variantes `Name[pt_BR*]`/`Name[pt*]`. Regra de nome mudou para: `Name[pt_BR] -> Name[pt] -> Name original -> GenericName` (não usa mais GenericName quando existe Name original). Cache do launcher bumpado para `version=2` para invalidar nomes antigos.
- **Fixar pelo lançador**: adicionado menu de contexto no lançador (clique direito: fixar/desafixar, personalizar ícone/nome) com callbacks para o `OpenWindowsBar`.
- **Personalizar app sem entrada ativa**: diálogo de personalização não exige mais app já presente em `apps_` (salva por chave).
- **Janela aberta criava ícone duplicado (ex.: Legacy Launcher/Java)**: `addOrUpdateWindow` agora tenta casar janela com pin/grupo existente por desktopFileName, desktopId, exec/cmdline do PID e tokens (`findMatchingAppKey`), mesclando na mesma entrada. Exec vazio tenta fallback pelo cmdline (ignorando binários genéricos como java/python).

### Observações / pendências conhecidas
- `/tmp` do sistema continua com `usrquota` estourada (problema de ambiente); a dock não depende mais de `/tmp` para scripts.
- Confirmar em runtime: alguns apps podem continuar com nome/ícone em inglês se o `.desktop` não tiver tradução pt_BR/pt.
- Confirmar em runtime: ícone de app aberto ausente pode depender de `desktopFileName`/WMClass do app específico (Flatpak/Electron). Se houver caso, coletar `qdbus`/janela e ajustar mapeamento.
- Confirmar em runtime: fixação/lançamento de apps específicos (AppImage sem `.desktop`, apps com wrapper incomum). O lançador usa `Exec` do `.desktop`; dock usa resolução (`resolveAppExec`) com fallback.
- KWin/Wayland: reserva nativa de espaço no topo não foi respeitada anteriormente (workaround por mini-reveal); crashes KWin/Mesa (gallium) foram mitigados com env workaround, não eliminados.

## Regras do usuário
- Área de trabalho = `~/Área de trabalho`.
- Root: usar `/tmp/opencode/bin/pksudo` (pkexec GUI), nunca pedir senha sudo no chat.
- Cores primárias preferidas: vermelho, azul e roxo (e tonalidades).
