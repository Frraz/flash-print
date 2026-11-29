<p align="center">
  <img src="resources/io.github.flashprint.FlashPrint.svg" width="96" alt="Logo do Flash Print">
</p>

<h1 align="center">Flash Print</h1>

<p align="center">
  <b>Aperte <kbd>Print Screen</kbd>. Selecione. Anote. Cole.</b><br>
  Uma ferramenta de print rápida e bonita, com anotações que continuam editáveis,<br>
  print estendido (com rolagem) e suporte de verdade ao Wayland. Para Linux, Windows e macOS.
</p>

<p align="center">
  <a href="https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-Windows-x64-Setup.exe"><img alt="Baixar para Windows 10 e 11" src="https://img.shields.io/badge/Windows-10%20%7C%2011-0078D4?style=for-the-badge&logo=data:image/svg%2bxml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAyNCAyNCI+PHBhdGggZmlsbD0id2hpdGUiIGQ9Ik0zIDNoOC41djguNUgzek0xMi41IDNIMjF2OC41aC04LjV6TTMgMTIuNWg4LjVWMjFIM3pNMTIuNSAxMi41SDIxVjIxaC04LjV6Ii8+PC9zdmc+"></a>
  <a href="https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-macOS.dmg"><img alt="Baixar para macOS" src="https://img.shields.io/badge/macOS-12%2B-111111?style=for-the-badge&logo=apple&logoColor=white"></a>
  <a href="https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-x86_64.AppImage"><img alt="Baixar o AppImage para Linux" src="https://img.shields.io/badge/Linux-AppImage-F5A623?style=for-the-badge&logo=linux&logoColor=white"></a>
  <a href="https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-amd64.deb"><img alt="Baixar para Ubuntu e Debian" src="https://img.shields.io/badge/Ubuntu%20%2F%20Debian-.deb-E95420?style=for-the-badge&logo=ubuntu&logoColor=white"></a>
</p>

<p align="center">
  <a href="https://github.com/Frraz/flash-print/releases/latest"><img alt="Versão mais recente" src="https://img.shields.io/github/v/release/Frraz/flash-print?display_name=tag&sort=semver&label=vers%C3%A3o&color=6366F1"></a>
  <a href="https://github.com/Frraz/flash-print/actions/workflows/ci.yml"><img alt="CI" src="https://github.com/Frraz/flash-print/actions/workflows/ci.yml/badge.svg"></a>
  <a href="LICENSE"><img alt="Licença MIT" src="https://img.shields.io/github/license/Frraz/flash-print?label=licen%C3%A7a&color=6366F1"></a>
  <img alt="10 idiomas" src="https://img.shields.io/badge/idiomas-10-6366F1">
</p>

<p align="center">
  <a href="README.md">English</a> ·
  <a href="docs/installation.md">Instalação</a> ·
  <a href="docs/README.md">Documentação (em inglês)</a> ·
  <a href="CHANGELOG.md">Novidades</a>
</p>

<p align="center">
  <img src="docs/images/hero-pt-BR.png" width="900" alt="Flash Print editando o print de um painel: um número destacado, seta com texto contornado, passos numerados, e-mails pixelizados e a barra de ferramentas">
</p>

## Por que o Flash Print

<table>
  <tr>
    <td width="50%" valign="top">
      <h3>Anotações que continuam editáveis</h3>
      Setas, linhas, texto com contorno contrastante, formas, caneta, marca-texto, passos numerados e pixelização. Clique em qualquer uma depois para mover, redimensionar, mudar a cor ou reescrever, até a hora de copiar.
    </td>
    <td width="50%" valign="top">
      <h3>Print estendido</h3>
      Selecione uma área, aperte <kbd>S</kbd> e role: a página, a conversa ou o documento inteiro vira uma imagem comprida. Cabeçalhos fixos aparecem uma vez só.
    </td>
  </tr>
  <tr>
    <td valign="top">
      <h3>Feito para o Wayland</h3>
      Usa os portais de captura e de compartilhamento de tela do próprio sistema, o jeito oficial no GNOME e no KDE com Wayland. Funciona também no X11, Windows e macOS.
    </td>
    <td valign="top">
      <h3>Rápido e leve</h3>
      C++ e Qt nativos, sem navegador embutido. Abre na hora pela bandeja, redesenha só o que muda e continua fluido em telas 4K e em computadores mais antigos.
    </td>
  </tr>
  <tr>
    <td valign="top">
      <h3>Só as ferramentas que você usa</h3>
      A barra vem enxuta. Adicione, oculte e reordene os botões nas Configurações, com prévia ao vivo.
    </td>
    <td valign="top">
      <h3>Privacidade de verdade</h3>
      A pixelização usa os pixels originais, então o que foi escondido não pode ser recuperado. Nada sai do seu computador.
    </td>
  </tr>
</table>

## Veja de perto

<table>
  <tr>
    <td width="50%"><img src="docs/images/scrolling-capture-pt-BR.png" alt="Print estendido: moldura em volta de uma página e um painel com a prévia ao vivo da imagem comprida"></td>
    <td width="50%"><img src="docs/images/toolbar-settings-pt-BR.png" alt="Configurações, página Barra de ferramentas: prévia ao vivo e um botão para ligar e desligar cada ferramenta"></td>
  </tr>
  <tr>
    <td align="center"><b>Print estendido</b> com prévia ao vivo</td>
    <td align="center"><b>Sua barra</b>: mostre, oculte e reordene</td>
  </tr>
  <tr>
    <td><img src="docs/images/tool-options.png" alt="Opções do retângulo: preenchimento, cantos arredondados, tracejado e sombra"></td>
    <td><img src="docs/images/editor-light.png" alt="A barra fica escura sobre um print claro"></td>
  </tr>
  <tr>
    <td align="center"><b>Mais opções</b>: duplo clique em qualquer ferramenta</td>
    <td align="center"><b>Combina com tudo</b>: clara ou escura, sozinha</td>
  </tr>
</table>

## Baixar

| Sistema | Arquivo | Observações |
| --- | --- | --- |
| **Windows** 10 / 11 | [FlashPrint-Windows-x64-Setup.exe](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-Windows-x64-Setup.exe) | Instala só para o seu usuário, sem precisar de administrador. |
| **macOS** 12+ | [FlashPrint-macOS.dmg](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-macOS.dmg) | Apple Silicon e Intel. |
| **Linux** (qualquer distribuição) | [FlashPrint-x86_64.AppImage](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-x86_64.AppImage) | Dê permissão de execução e abra. |
| **Ubuntu / Debian** | [FlashPrint-amd64.deb](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-amd64.deb) | Ubuntu 25.10+ / Debian 13+. |

### Instalação rápida

**Linux (AppImage)**
```sh
chmod +x FlashPrint-x86_64.AppImage
./FlashPrint-x86_64.AppImage
```

**Ubuntu / Debian (.deb)**
```sh
sudo apt install ./FlashPrint-amd64.deb
```

**Windows**: abra o instalador. Se aparecer "O Windows protegeu o computador", clique em **Mais informações → Executar assim mesmo** (o app ainda não tem assinatura digital paga).

**macOS**: abra o `.dmg` e arraste o **Flash Print** para **Aplicativos**. Na primeira vez, clique com o botão direito no app → **Abrir**. Depois permita em **Ajustes do Sistema → Privacidade e Segurança → Gravação de Tela**.

**Compilando do código-fonte (Linux)**
```sh
git clone https://github.com/Frraz/flash-print.git
cd flash-print
./scripts/install.sh
```

Todas as versões e as somas de verificação estão na [página de versões](https://github.com/Frraz/flash-print/releases). Detalhes de cada sistema no [guia de instalação](docs/installation.md).

## Teclas para lembrar

| Teclas | Ação |
| --- | --- |
| <kbd>Print Screen</kbd> | Selecionar uma área |
| <kbd>Shift</kbd>+<kbd>Print Screen</kbd> | Tela inteira, direto para a área de transferência |
| <kbd>Alt</kbd>+<kbd>Print Screen</kbd> | Uma janela |
| <kbd>A</kbd> <kbd>L</kbd> <kbd>T</kbd> <kbd>P</kbd> <kbd>B</kbd> | Seta, linha, texto, caneta, pixelizar ([todas](docs/keyboard-shortcuts.md)) |
| <kbd>S</kbd> | Print estendido |
| <kbd>Ctrl</kbd>+<kbd>C</kbd> / <kbd>Ctrl</kbd>+<kbd>S</kbd> | Copiar / salvar |

## Desinstalar

Abra **Configurações → Sobre → Desinstalar o Flash Print**. Ele devolve as teclas de print ao sistema, para de iniciar com a sessão, apaga suas configurações (se você marcar) e remove o programa. Outras formas estão em [docs/uninstall.md](docs/uninstall.md).

## Idiomas

English, Português (Brasil), Español, Français, Deutsch, Italiano, Русский, 简体中文, 日本語 e 한국어. O Flash Print segue o idioma do sistema, e você pode trocar nas Configurações sem reiniciar. [Ajude a traduzir](docs/translating.md).

## Contribuindo

Relatos de bugs, ideias e pull requests são bem-vindos. Comece pelo [CONTRIBUTING.md](CONTRIBUTING.md) e leia o [Código de Conduta](CODE_OF_CONDUCT.md).

## Licença

O Flash Print é software livre sob a [licença MIT](LICENSE).
