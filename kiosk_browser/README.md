# Kiosk Browser — Homebrew PS4 (jailbreak 9.00 / GoldHEN)

Homebrew que abre direto em **onplay.space**, sem barra de
endereço, sem campo de pesquisa, sem abas e sem possibilidade de
navegar, pesquisar ou sair pra fora do site — se comporta como um
"port" dedicado daquele site, igual qualquer outro homebrew
instalado no PS4.

## Como funciona

Usa o próprio motor WebKit nativo do sistema (`SceWebKit2`, o mesmo
que o navegador de internet do PS4 usa por baixo dos panos), então
não precisamos portar nenhum navegador — só criamos uma "view" dele
sem nenhuma UI de navegação e já carregando a URL fixa.

## 1. Pré-requisitos

- PS4 em firmware **9.00** com **GoldHEN** instalado e funcionando
  (payload carregado no boot, FTP/explorador de arquivos
  acessível).
- No seu PC:
  - [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain)
    instalado, com a variável de ambiente `OO_PS4_TOOLCHAIN`
    apontando para a pasta onde ele foi clonado/instalado.
  - `clang`/`lld` (já vêm junto com o toolchain acima, normalmente
    via LLVM).
  - As ferramentas `create-fself`, `create-gp4` e `create-fpkg` (do
    próprio OpenOrbis ou do pacote `ps4-payload-sdk`) no PATH.

## 2. Site travado

Já está configurado em `src/main.c` pra abrir direto em
**onplay.space** e nada além disso:

```c
#define KIOSK_URL    "https://onplay.space"
#define KIOSK_DOMAIN "onplay.space"
```

O que esse bloqueio cobre:
- **Sem barra de endereço, sem campo/ícone de pesquisa, sem abas**
  (`SCE_WEBKIT2_UI_MODE_NONE` desliga toda a UI padrão do
  navegador).
- **Sem navegar pra fora do site**: qualquer link, redirecionamento
  ou formulário que tente ir pra um domínio diferente de
  `onplay.space` é bloqueado em `on_navigation_request` (só retorna
  `1`/permite se a URL contiver `onplay.space`).
- **Sem pop-up/nova aba**: `on_new_window_request` bloqueia
  qualquer tentativa do próprio site de abrir uma janela/aba nova
  (um jeito comum de "escapar" do domínio travado).
- **Sem gestos de voltar/avançar ou atalho de fechar**, quando o seu
  toolchain expõe essas flags (`SCE_WEBKIT2_FEATURE_*`).

Se quiser trocar o site depois, é só editar essas duas linhas e
recompilar.

**Limitação que não dá pra remover por software**: o botão **PS**
do controle é tratado pelo próprio firmware antes de chegar no seu
app — nenhum homebrew consegue interceptar isso, é proteção do
sistema. Então o usuário sempre vai conseguir sair do app pelo
botão PS normalmente (indo pra home do console); o que este
homebrew impede é sair *dentro* do site, navegando pra outro
endereço.

## 3. Compilar

### Opção A — pelo celular, sem PC (GitHub Actions)

Este projeto já vem com `.github/workflows/build.yml` configurado.
Com isso, quem compila é o GitHub, não o seu aparelho:

1. Crie uma conta no GitHub (se ainda não tiver) e um repositório
   novo e **privado** — pode ser feito direto pelo navegador do
   celular ou pelo app do GitHub.
2. Suba todos os arquivos deste projeto pro repositório (pelo app
   do GitHub dá pra fazer upload de arquivo/pasta direto da tela de
   "Add file"; se for mais fácil, peça pra eu te ajudar a subir via
   um link de upload).
3. Edite `src/main.c` pelo próprio app/site do GitHub (ele tem um
   editor de texto embutido) e troque `KIOSK_URL`/`KIOSK_DOMAIN`
   pro seu site.
4. Vá na aba **Actions** do repositório → workflow "Build Kiosk
   Browser (PS4 homebrew)" → botão **Run workflow**. Ele dispara
   sozinho também a cada vez que você salvar uma alteração.
5. Espere terminar (alguns minutos) e abra a execução concluída —
   lá embaixo tem o artefato **kiosk-browser-ps4-build** pra
   baixar, já com o `.pkg` pronto pra instalar no PS4.
6. Baixe o `.pkg` pelo celular, transfira pro pendrive (ou direto
   pro PS4 via rede/FTP) e instale como descrito na seção 4.

### Opção B — num PC/VPS com o toolchain instalado

```bash
export OO_PS4_TOOLCHAIN=/caminho/para/OpenOrbis-PS4-Toolchain
make
```

Isso gera:
- `build/kiosk_browser.elf` — o binário
- `build/eboot.bin` — o ELF assinado em fself (formato que o PS4
  aceita rodar)
- `build/kiosk_browser.pkg` — pacote instalável

## 4. Instalar no PS4

Duas formas, escolha uma:

**A) Como PKG (aparece na home do PS4 como um ícone normal):**
1. Copie `build/kiosk_browser.pkg` para um pendrive em
   `PS4/INSTALL/`.
2. No PS4, abra o instalador de pacotes do GoldHEN (geralmente via
   o próprio menu do sistema, "Instalar Pacotes") e instale o PKG.
3. O ícone "Kiosk Browser" aparece na sua lista de jogos/apps.

**B) Direto via payload (sem instalar, só pra testar rápido):**
1. Envie `build/kiosk_browser.elf` para o PS4 por FTP.
2. Use o `elf-loader`/`payload-sender` do GoldHEN para rodar o ELF
   direto, sem precisar empacotar em PKG.

## 5. Ícone / nome na home (sce_sys)

A pasta `sce_sys/` deve conter os arquivos que personalizam como o
app aparece na home do PS4:

- `sce_sys/icon0.png` — 512x512, o ícone do app (já incluído neste
  projeto, recortado/redimensionado a partir da imagem que você
  mandou)
- `sce_sys/param.sfo` — metadados (nome, app-id); gerado
  automaticamente pelo `create-gp4` a partir das flags do `Makefile`
  (`--name`, `--app-id`), não precisa editar à mão.

Se quiser trocar o ícone depois, é só substituir `sce_sys/icon0.png`
por outra imagem 512x512 antes de rodar `make`.

## Avisos importantes

- Os nomes exatos de algumas funções/structs do `SceWebKit2`
  (`sceWebKit2CreateView`, `SCE_WEBKIT2_UI_MODE_NONE`, etc.) podem
  variar ligeiramente conforme a versão dos headers do seu
  toolchain. Se o `make` reclamar de símbolo não encontrado, abra
  `$OO_PS4_TOOLCHAIN/include/libwebkit/web.h` e confira o nome real
  da função equivalente — a lógica do programa não muda, só o nome.
- Isso só funciona em consoles já destravados (jailbreak) com
  GoldHEN rodando; não contorna nenhuma proteção por si só, apenas
  usa a WebKit do sistema que o GoldHEN já libera para homebrews.
