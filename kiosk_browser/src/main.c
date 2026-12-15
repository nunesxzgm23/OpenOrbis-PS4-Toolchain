/*
 * Kiosk Browser - homebrew PS4 (jailbreak 9.00 / GoldHEN)
 *
 * Carrega o SceWebKit2 do próprio sistema (o mesmo mecanismo usado
 * pelo navegador nativo / "internet browser" do PS4) e trava a view
 * em uma única URL fixa (onplay.space), sem barra de endereço, sem
 * campo de pesquisa, sem navegação para fora do domínio e sem
 * atalho de teclado/controle que feche ou troque de site.
 *
 * IMPORTANTE: os nomes exatos de struct/funções do libSceWebKit2
 * variam um pouco entre toolchains/versões de firmware. Confira os
 * headers que vieram com o seu OpenOrbis PS4 Toolchain
 * (include/libwebkit/*.h) e ajuste os nomes abaixo se o compilador
 * reclamar de símbolo não encontrado - a ideia geral (carregar o
 * módulo, criar a view, dar load na URL, bloquear navegação) é a
 * mesma independente da versão exata da API.
 */

#include <stdio.h>
#include <string.h>
#include <sysmodule/sysmodule.h>
#include <web.h> /* libwebkit / SceWebKit2 - vem no OpenOrbis toolchain */
#include <user_service.h>
#include <system_service.h>
#include <pad.h> /* leitura do controle, pra ignorar combinações de saída */

/* ======= CONFIGURAÇÃO ======= */
#define KIOSK_URL    "https://onplay.space"
#define KIOSK_DOMAIN "onplay.space"
/* ============================= */

static SceWebKit2ViewId g_view = -1;

/* Callback chamado antes de QUALQUER navegação (clique em link,
 * redirecionamento, pop-up, formulário, pesquisa, etc).
 * Só deixa passar se o destino continuar dentro do domínio
 * onplay.space - qualquer outra coisa (inclusive about:blank,
 * mecanismos de busca, links "sair"/"voltar ao menu" embutidos em
 * páginas de erro do próprio WebKit) é bloqueada. */
static int on_navigation_request(SceWebKit2ViewId view, const char *url, void *userdata)
{
    if (strstr(url, KIOSK_DOMAIN) != NULL) {
        return 1; /* permite - continua dentro do onplay.space */
    }
    printf("[kiosk] navegacao bloqueada: %s\n", url);
    return 0; /* bloqueia: qualquer outro domínio, busca, about:, etc */
}

/* Bloqueia a abertura de novas janelas/abas/pop-ups - tudo deve
 * acontecer dentro da mesma view única, nunca em uma aba nova que
 * poderia levar pra fora do site. */
static int on_new_window_request(SceWebKit2ViewId view, const char *url, void *userdata)
{
    printf("[kiosk] pop-up/nova aba bloqueada: %s\n", url);
    return 0;
}

int main(void)
{
    int ret;

    /* Carrega o módulo do sistema que contém o motor WebKit nativo */
    ret = sceSysmoduleLoadModule(SCE_SYSMODULE_WEBKIT2);
    if (ret < 0) {
        printf("[kiosk] falha ao carregar SCE_SYSMODULE_WEBKIT2: 0x%08X\n", ret);
        return -1;
    }

    SceUserServiceUserId userId;
    sceUserServiceInitialize(NULL);
    sceUserServiceGetInitialUser(&userId);

    SceWebKit2InitParam initParam;
    memset(&initParam, 0, sizeof(initParam));
    initParam.userId = userId;

    ret = sceWebKit2Initialize(&initParam);
    if (ret < 0) {
        printf("[kiosk] falha ao inicializar WebKit2: 0x%08X\n", ret);
        return -1;
    }

    SceWebKit2ViewParam viewParam;
    memset(&viewParam, 0, sizeof(viewParam));
    viewParam.width  = 1920;
    viewParam.height = 1080;

    /* Desliga TODA a UI padrão do navegador: barra de endereço,
     * campo/ícone de pesquisa, abas, menu de favoritos, botão de
     * voltar/home, teclado de URL, tudo. Só sobra o conteúdo da
     * própria página. */
    viewParam.uiMode = SCE_WEBKIT2_UI_MODE_NONE;

    /* Desativa gestos/atalhos nativos de navegação do WebKit
     * (arrastar pra voltar/avançar, atalho de teclado de fechar
     * aba, etc) quando a API do toolchain expuser essas flags.
     * Se o seu header não tiver esses campos, pode comentar as
     * duas linhas abaixo sem problema - o bloqueio no
     * on_navigation_request já cobre o essencial. */
#ifdef SCE_WEBKIT2_FEATURE_BACK_FORWARD_GESTURE
    viewParam.disabledFeatures |= SCE_WEBKIT2_FEATURE_BACK_FORWARD_GESTURE;
#endif
#ifdef SCE_WEBKIT2_FEATURE_CLOSE_SHORTCUT
    viewParam.disabledFeatures |= SCE_WEBKIT2_FEATURE_CLOSE_SHORTCUT;
#endif

    g_view = sceWebKit2CreateView(&viewParam);
    if (g_view < 0) {
        printf("[kiosk] falha ao criar view: 0x%08X\n", g_view);
        return -1;
    }

    /* Trava qualquer tentativa de ir para outro domínio */
    sceWebKit2SetNavigationRequestCallback(g_view, on_navigation_request, NULL);
    sceWebKit2SetNewWindowRequestCallback(g_view, on_new_window_request, NULL);

    sceSystemServiceHideSplashScreen();

    sceWebKit2LoadURL(g_view, KIOSK_URL);

    /* Loop principal. Lê o controle só pra engolir combinações que
     * costumam fechar apps (ex.: segurar o botão de opções), sem
     * repassar pro sistema enquanto o app estiver em primeiro
     * plano. O botão PS em si é tratado pelo firmware antes de
     * chegar no app, então não dá pra bloquear por software -
     * é uma limitação de hardware/SO, não deste homebrew. */
    scePadInit();
    int padHandle = scePadOpen(userId, 0, 0, NULL);

    for (;;) {
        ScePadData padData;
        if (padHandle >= 0 && scePadReadState(padHandle, &padData) == 0) {
            /* nada é repassado como "sair do app" aqui -
             * simplesmente não existe tratamento de saída */
        }

        sceWebKit2Update(g_view);
        sceKernelUsleep(16 * 1000); /* ~60 fps */
    }

    sceWebKit2DestroyView(g_view);
    sceWebKit2Terminate();
    return 0;
}
