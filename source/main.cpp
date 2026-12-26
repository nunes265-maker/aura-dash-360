#include <stdio.h>
#include <stdint.h>

// Os headers do libxenon são C
extern "C" {
#include <xenos/xenos.h>
#include <console/console.h>
#include <input/input.h>
#include <usb/usbmain.h>
#include <time/time.h>
#include <ppc/timebase.h>
#include <xenon_smc/xenon_smc.h>
#include <xenon_soc/xenon_power.h>
}

enum Tela { MENU, INFO, CONTROLE };

static const char *const ITENS[] = {
    "Informacoes do sistema", "Testar controle", "Reiniciar", "Desligar"
};
static const int TOTAL = sizeof(ITENS) / sizeof(ITENS[0]);

static void desenhar(Tela tela, int sel, const controller_data_s &c, unsigned segundos)
{
    console_clrscr();
    printf("\n\n   === DASHBOARD 360 ===\n\n");

    if (tela == MENU) {
        for (int i = 0; i < TOTAL; i++)
            printf("   %s %s\n", i == sel ? ">" : " ", ITENS[i]);
        printf("\n   Direcional: mover   A: selecionar\n");
    } else if (tela == INFO) {
        printf("   CPU: Xenon (PowerPC, 3 nucleos)\n");
        printf("   Ligado nesta dashboard: %u s\n", segundos);
        printf("\n   B: voltar\n");
    } else {
        printf("   A:%d  B:%d  X:%d  Y:%d\n", c.a, c.b, c.x, c.y);
        printf("   Cima:%d  Baixo:%d  Esq:%d  Dir:%d\n", c.up, c.down, c.left, c.right);
        printf("   Start:%d  Back:%d\n", c.start, c.back);
        printf("\n   BACK + B: voltar\n");
    }
}

int main()
{
    xenon_make_it_faster(XENON_SPEED_FULL);
    xenos_init(VIDEO_MODE_AUTO);
    console_set_colors(CONSOLE_COLOR_BLACK, CONSOLE_COLOR_GREEN);
    console_init();
    usb_init();

    Tela tela = MENU;
    int sel = 0;
    controller_data_s atual = {}, antes = {};
    const uint64_t inicio = mftb();
    unsigned ultimoSegundo = 0;
    bool redesenhar = true;

    while (true) {
        usb_do_poll();
        controller_data_s novo;
        if (get_controller_data(&novo, 0))
            atual = novo;

// "apertou" = passou de solto para pressionado
#define APERTOU(b) (atual.b && !antes.b)

        if (tela == MENU) {
            if (APERTOU(up))   { sel = (sel + TOTAL - 1) % TOTAL; redesenhar = true; }
            if (APERTOU(down)) { sel = (sel + 1) % TOTAL; redesenhar = true; }
            if (APERTOU(a)) {
                if (sel == 0) tela = INFO;
                if (sel == 1) tela = CONTROLE;
                if (sel == 2) xenon_smc_power_reboot();
                if (sel == 3) xenon_smc_power_shutdown();
                redesenhar = true;
            }
        } else if (tela == INFO) {
            if (APERTOU(b)) { tela = MENU; redesenhar = true; }
        } else {
            if (atual.back && APERTOU(b)) { tela = MENU; redesenhar = true; }
            if (APERTOU(a) || APERTOU(b) || APERTOU(x) || APERTOU(y) ||
                APERTOU(up) || APERTOU(down) || APERTOU(left) || APERTOU(right) ||
                APERTOU(start) || APERTOU(back))
                redesenhar = true;
            if ((!atual.a && antes.a) || (!atual.b && antes.b) ||
                (!atual.x && antes.x) || (!atual.y && antes.y) ||
                (!atual.up && antes.up) || (!atual.down && antes.down) ||
                (!atual.left && antes.left) || (!atual.right && antes.right) ||
                (!atual.start && antes.start) || (!atual.back && antes.back))
                redesenhar = true;
        }

        const unsigned segundos = (unsigned)((mftb() - inicio) / PPC_TIMEBASE_FREQ);
        if (tela == INFO && segundos != ultimoSegundo) redesenhar = true;
        ultimoSegundo = segundos;

        if (redesenhar) {
            desenhar(tela, sel, atual, segundos);
            redesenhar = false;
        }
        antes = atual;
        mdelay(16);
    }
    return 0;
}
