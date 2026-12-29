# ADockChimas

<p align="center">
  <a href="README.md"><img alt="PT-BR" src="https://img.shields.io/badge/README-PT--BR-green?style=for-the-badge" /></a>
  <a href="README.en.md"><img alt="English" src="https://img.shields.io/badge/README-English-blue?style=for-the-badge" /></a>
</p>

**ADockChimas** (`v1.beta-exp`) é uma dock/barra de aplicativos para **KDE Plasma no Wayland**, focada em visual limpo, controle rápido e integração com o desktop.

Baseada no projeto original **4ztexDock** (de *furkann-ahmet*), com modificações, correções e personalizações por **TheChimas.Alice**.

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

## Como esconder a dock/painel padrão do KDE Plasma

Para usar a ADockChimas como barra principal, esconda o painel padrão do Plasma:

1. Clique com o botão direito no painel do Plasma.
2. Selecione **Entrar no modo de edição** / **Edit Panel**.
3. Abra **Mais opções** / **More Options**.
4. Em **Visibilidade** / **Visibility**, escolha **Ocultar automaticamente** (Auto Hide) ou, se preferir, remova o painel.
5. Saia do modo de edição.

**Dica:** se você quiser manter só a ADockChimas, remover o painel padrão evita sobreposição.

## Instruções de uso

- **Clique no ícone do app**: ativa/minimiza (conforme estado/janelas).
- **2+ janelas do mesmo app**: abre preview para seleção.
- **Clique direito no app**: menu de contexto (fixar/desafixar, personalizar, etc.).
- **Launcher**: clique no botão para abrir; busca filtra por nome original/personalizado.
- **Apps usados**: clique direito para remover dos usados ou personalizar.
- **Renomear/ícone**: pelo menu de contexto (launcher/apps).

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
