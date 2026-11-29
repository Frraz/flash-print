<p align="center">
  <img src="resources/io.github.flashprint.FlashPrint.svg" width="88" alt="Logo do Flash Print">
</p>

<h1 align="center">Flash Print</h1>

<p align="center">
  Aperte <kbd>Print Screen</kbd>, selecione, anote, cole.<br>
  Uma ferramenta de print rápida, com anotações que continuam editáveis — para Linux (inclusive Wayland), Windows e macOS.
</p>

<p align="center">
  <a href="README.md">English</a> ·
  <a href="docs/README.md">Documentação (em inglês)</a> ·
  <a href="https://github.com/Frraz/flash-print/releases/latest">Versões</a> ·
  <a href="CHANGELOG.md">Novidades</a>
</p>

<p align="center">
  <img src="docs/images/editor-pt-BR.png" width="860" alt="Flash Print editando um print: seta, texto com contorno, etiqueta, passos numerados e a barra de ferramentas">
</p>

## Baixar

| Sistema | Download | Observações |
| --- | --- | --- |
| **Linux** (qualquer distro) | [**FlashPrint-x86_64.AppImage**](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-x86_64.AppImage) | Dê permissão de execução e abra. |
| **Ubuntu / Debian** | [**FlashPrint-amd64.deb**](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-amd64.deb) | Ubuntu 25.10+ / Debian 13+ (precisa do Qt 6.9 ou mais novo). |
| **Windows** 10 / 11 | [**FlashPrint-Windows-x64-Setup.exe**](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-Windows-x64-Setup.exe) | Instala só para o seu usuário, sem precisar de administrador. |
| **macOS** 12+ | [**FlashPrint-macOS.dmg**](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-macOS.dmg) | Apple Silicon e Intel. |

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

Detalhes de cada sistema estão no [guia de instalação](docs/installation.md).

## O que ele faz

- **Três modos de captura**, cada um com seu atalho: selecionar uma área (<kbd>Print Screen</kbd>), copiar a tela inteira (<kbd>Shift</kbd>+<kbd>Print Screen</kbd>) ou capturar uma janela (<kbd>Alt</kbd>+<kbd>Print Screen</kbd>).
- **Qualquer formato**: retângulo, elipse, laço livre ou polígono. A área continua ajustável depois de desenhada.
- **Anotações sempre editáveis**: setas, texto, retângulos, elipses, caneta, marca-texto, pixelização/desfoque e passos numerados. Clique para selecionar, arraste para mover, duplo clique no texto para reescrever.
- **Texto nítido e legível**: desenhado em vetor na resolução nativa, com contorno automático contrastante ou fundo de etiqueta.
- **Mais opções quando precisar**: duplo clique em qualquer ferramenta mostra pontas da seta, preenchimento, tracejado, sombra no texto, negrito, itálico, intensidade do desfoque e mais.
- **Copiar ou salvar com uma tecla**: <kbd>Ctrl</kbd>+<kbd>C</kbd> copia; <kbd>Ctrl</kbd>+<kbd>S</kbd> abre a janela "Salvar como" do seu sistema, já com um nome pronto.
- **Combina com tudo**: a barra fica clara ou escura conforme o fundo, e a interface está em 10 idiomas.
- **Sai sem deixar rastro**: desinstale pelas Configurações, junto com seus dados e os atalhos que ele registrou.

## Desinstalar

Abra **Configurações → Sobre → Desinstalar o Flash Print**. Ele devolve as teclas de print ao sistema, para de iniciar com a sessão, apaga suas configurações (se você marcar) e remove o programa. Outras formas estão em [docs/uninstall.md](docs/uninstall.md).

## Idiomas

English, Português (Brasil), Español, Français, Deutsch, Italiano, Русский, 简体中文, 日本語 e 한국어. O Flash Print segue o idioma do sistema, e você pode trocar nas Configurações sem reiniciar. [Ajude a traduzir](docs/translating.md).

## Contribuindo

Relatos de bugs, ideias e pull requests são bem-vindos. Comece pelo [CONTRIBUTING.md](CONTRIBUTING.md) e leia o [Código de Conduta](CODE_OF_CONDUCT.md).

## Licença

O Flash Print é software livre sob a [licença MIT](LICENSE).
