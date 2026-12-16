# Kiosk Browser Project — Homebrew PS4 (jailbreak 9.00 / GoldHEN)

Homebrew que abre o PS4 direto em **onplay.space**, usando o próprio
mecanismo de webview do sistema (Common Dialog), reaberto automaticamente
sempre que é fechado — na prática, o console fica preso naquele site.

## Como funciona de verdade (e o que isso significa)

O PS4 **não expõe o motor WebKit bruto** (`WKView`/`WKPage`) pra homebrew —
essa foi a primeira abordagem tentada aqui, e virou um beco sem saída: não
existe `libSceWebKit2.so` linkável em nenhum lugar do toolchain OpenOrbis
real, e o header que ele traz pra isso é só uma lista de nomes de função
sem tipo, sem parâmetro, sem documentação.

O que existe de verdade e é linkável é o **Common Dialog WebBrowserDialog**
da Sony (`libSceWebBrowserDialog.sprx`) — a mesma família de diálogo que
todo jogo de PS4 usa pra caixas de mensagem, prompts de save, tela de
login da PSN, etc., só que na variante de webview.

- `source/web_browser_dialog.h/.cpp` carrega esse módulo e abre o diálogo
  apontado pro `onplay.space`.
- `source/main.cpp` abre o diálogo e fica checando o status em loop — se
  o usuário fechar, reabre na hora, sempre na mesma URL.
- O layout exato da struct usada (`OrbisWebBrowserDialogParam`, 328 bytes)
  vem de documentação de terceiros (projeto SharpProspero) que fez
  engenharia reversa desse struct — **não foi confirmado em hardware real
  por mim**. Teste no seu console antes de confiar 100%.

**Limitação importante que não dá pra remover:** todo Common Dialog da
Sony sempre mantém uma forma mínima de fechamento controlada pelo próprio
sistema — não existe modo "zero interface nenhuma" pra essa família de
diálogo. O que este projeto garante: sem barra de endereço, sem campo de
busca, sem abas, sem jeito de navegar pra outro site *de dentro da
página*. Se o usuário conseguir fechar o diálogo pelo sistema, o app
reabre ele na mesma hora — na prática, trava no site, mesmo sem ser capaz
de eliminar 100% o botão de fechar do sistema.

## 1. Pré-requisitos

- PS4 em firmware **9.00** com **GoldHEN** instalado e funcionando.
- Pra compilar: ou o GitHub Actions deste repositório (ver abaixo, sem
  precisar de PC), ou um PC/VPS com o
  [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain)
  instalado e `OO_PS4_TOOLCHAIN` configurado.

## 2. Compilar pelo celular (GitHub Actions)

Este repositório já tem `.github/workflows/kiosk-browser-build.yml`
configurado, usando a imagem Docker oficial publicada pelo próprio
projeto OpenOrbis (`openorbisofficial/toolchain`), que já vem com o
toolchain pronto.

1. Na aba **Actions** do repositório, ache **"Build Kiosk Browser (PS4
   homebrew)"**
2. Toque em **"Run workflow"**
3. Espere terminar e baixe o artefato **kiosk-browser-ps4-build** — vem
   com o `.pkg` pronto pra instalar

## 3. Instalar no PS4

1. Copie o `.pkg` baixado pra um pendrive em `PS4/INSTALL/`
2. No PS4, abra o instalador de pacotes do GoldHEN e instale
3. O ícone **"Kiosk Browser Project"** aparece na sua lista de apps

## 4. Trocar o site depois

Edite a linha `kUrl` em `source/main.cpp`:

```cpp
const char* kUrl = "https://onplay.space";
```

## Avisos importantes

- O struct do `WebBrowserDialogParam` não foi confirmado por mim em
  hardware real — se o `sceWebBrowserDialogOpen` retornar um código de
  erro (aparece como fundo roxo na tela, ver `main.cpp`), pode ser
  necessário ajustar algum campo do struct.
- Este projeto depende de uma API que a Sony usa internamente pra
  diálogos do sistema; mudanças de firmware podem alterar o
  comportamento.
