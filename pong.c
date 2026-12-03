#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "bibtela.h"

#define ALTURA_RAQUETE   4
#define COL_RAQUETE_P1   2
#define COL_RAQUETE_P2   (MAX_COLS - 3)
#define PONTOS_VITORIA   5
#define PASSO_RAQUETE    1

/* Tipos de Power-Ups (fator inovador) */
#define PU_NENHUM         0
#define PU_RAQUETE_GRANDE 1
#define PU_BOLA_TURBO     2
#define PU_ENCOLHE_RIVAL  3

static void reiniciar_bola(int *bx, int *by, int *vx, int *vy, int direcao_col) {
    *bx = MAX_LINHAS / 2;
    *by = MAX_COLS / 2;
    *vx = (rand() % 2 == 0) ? 1 : -1;
    if (direcao_col == 0) {
        *vy = (rand() % 2 == 0) ? 1 : -1;
    } else {
        *vy = direcao_col;
    }
}

static int jogar_partida(int modo_cpu) {
    int score1 = 0, score2 = 0;
    int h_p1 = ALTURA_RAQUETE;
    int h_p2 = ALTURA_RAQUETE;
    int rx1 = (MAX_LINHAS - h_p1) / 2;
    int rx2 = (MAX_LINHAS - h_p2) / 2;
    int bx, by, vx, vy;

    /* Rastro da bola e controle dos power-ups */
    int rastro1_x = -1, rastro1_y = -1;
    int rastro2_x = -1, rastro2_y = -1;
    int pu_ativo = 0, pu_x = 0, pu_y = 0, pu_tipo = PU_NENHUM;
    int pu_spawn_timer = 200;
    int efeito_ativo = PU_NENHUM;
    int efeito_timer = 0;
    int efeito_dono = 1;
    int ultimo_batedor = 1;

    int pausado = 0;
    int ticks = 0;
    int intervalo_bola = 3; /* ~40% mais rapido */
    int rebatidas = 0;
    int tecla;
    char status_hud[40];

    reiniciar_bola(&bx, &by, &vx, &vy, 0);
    ultimo_batedor = (vy > 0) ? 1 : 2;
    configurar_leitura_nao_bloqueante(1);

    while (1) {
        while ((tecla = ler_tecla()) != TECLA_NENHUMA) {
            if (tecla == 'q' || tecla == 'Q' || tecla == TECLA_ESC) {
                return 0;
            } else if (tecla == 'r' || tecla == 'R') {
                return 1;
            } else if (tecla == 'p' || tecla == 'P') {
                pausado = !pausado;
            } else if (!pausado) {
                if (tecla == 'w' || tecla == 'W') {
                    mover_raquete(&rx1, -PASSO_RAQUETE, h_p1);
                } else if (tecla == 's' || tecla == 'S') {
                    mover_raquete(&rx1, PASSO_RAQUETE, h_p1);
                } else if (!modo_cpu && tecla == TECLA_CIMA) {
                    mover_raquete(&rx2, -PASSO_RAQUETE, h_p2);
                } else if (!modo_cpu && tecla == TECLA_BAIXO) {
                    mover_raquete(&rx2, PASSO_RAQUETE, h_p2);
                }
            }
        }

        if (!pausado) {
            int passo_bola;
            ticks++;

            /* Temporizador dos power-ups */
            if (efeito_timer > 0) {
                efeito_timer--;
                if (efeito_timer == 0) {
                    h_p1 = ALTURA_RAQUETE;
                    h_p2 = ALTURA_RAQUETE;
                    mover_raquete(&rx1, 0, h_p1);
                    mover_raquete(&rx2, 0, h_p2);
                    efeito_ativo = PU_NENHUM;
                }
            }

            if (!pu_ativo) {
                pu_spawn_timer--;
                if (pu_spawn_timer <= 0) {
                    pu_ativo = 1;
                    pu_x = 3 + (rand() % (MAX_LINHAS - 6));
                    pu_y = 14 + (rand() % (MAX_COLS - 28));
                    pu_tipo = 1 + (rand() % 3);
                }
            }

            /* Movimento da CPU */
            if (modo_cpu && (ticks % 3 == 0) && vy > 0) {
                int centro_cpu = rx2 + h_p2 / 2;
                if (bx < centro_cpu) {
                    mover_raquete(&rx2, -1, h_p2);
                } else if (bx > centro_cpu) {
                    mover_raquete(&rx2, 1, h_p2);
                }
            }

            passo_bola = (efeito_ativo == PU_BOLA_TURBO) ? 1 : intervalo_bola;

            if (ticks % passo_bola == 0) {
                rastro2_x = rastro1_x;
                rastro2_y = rastro1_y;
                rastro1_x = bx;
                rastro1_y = by;

                bx += vx;
                by += vy;

                /* Colisao da bola com o power-up */
                if (pu_ativo && abs(bx - pu_x) <= 1 && abs(by - pu_y) <= 1) {
                    h_p1 = ALTURA_RAQUETE;
                    h_p2 = ALTURA_RAQUETE;
                    efeito_ativo = pu_tipo;
                    efeito_dono = ultimo_batedor;
                    efeito_timer = 500; /* ~5 segundos */

                    if (efeito_ativo == PU_RAQUETE_GRANDE) {
                        if (efeito_dono == 1) h_p1 = 7;
                        else h_p2 = 7;
                    } else if (efeito_ativo == PU_ENCOLHE_RIVAL) {
                        if (efeito_dono == 1) h_p2 = 2;
                        else h_p1 = 2;
                    }

                    mover_raquete(&rx1, 0, h_p1);
                    mover_raquete(&rx2, 0, h_p2);
                    pu_ativo = 0;
                    pu_spawn_timer = 320;
                }

                /* Colisao com teto e chao */
                if (bx <= 1) {
                    bx = 1;
                    vx = 1;
                } else if (bx >= MAX_LINHAS - 2) {
                    bx = MAX_LINHAS - 2;
                    vx = -1;
                }

                /* Colisao com raquete P1 */
                if (vy < 0 && by == COL_RAQUETE_P1 + 1 &&
                    bx >= rx1 && bx < rx1 + h_p1) {
                    vy = 1;
                    vx = (bx < rx1 + h_p1 / 2) ? -1 : 1;
                    ultimo_batedor = 1;
                    rebatidas++;
                    if (rebatidas % 4 == 0 && intervalo_bola > 2) {
                        intervalo_bola--;
                    }
                }

                /* Colisao com raquete P2 / CPU */
                if (vy > 0 && by == COL_RAQUETE_P2 - 1 &&
                    bx >= rx2 && bx < rx2 + h_p2) {
                    vy = -1;
                    vx = (bx < rx2 + h_p2 / 2) ? -1 : 1;
                    ultimo_batedor = 2;
                    rebatidas++;
                    if (rebatidas % 4 == 0 && intervalo_bola > 2) {
                        intervalo_bola--;
                    }
                }

                /* Pontuacao */
                if (by <= 1) {
                    score2++;
                    rebatidas = 0;
                    intervalo_bola = 3;
                    rastro1_x = -1;
                    rastro2_x = -1;
                    if (score2 >= PONTOS_VITORIA) {
                        return exibir_tela_fim(2, score1, score2, modo_cpu);
                    }
                    reiniciar_bola(&bx, &by, &vx, &vy, 1);
                    ultimo_batedor = 1;
                    pausar_ms(250);
                } else if (by >= MAX_COLS - 2) {
                    score1++;
                    rebatidas = 0;
                    intervalo_bola = 3;
                    rastro1_x = -1;
                    rastro2_x = -1;
                    if (score1 >= PONTOS_VITORIA) {
                        return exibir_tela_fim(1, score1, score2, modo_cpu);
                    }
                    reiniciar_bola(&bx, &by, &vx, &vy, -1);
                    ultimo_batedor = 2;
                    pausar_ms(250);
                }
            }
        }

        limpar_matriz();
        desenhar_borda(1);
        desenhar_placar(score1, score2, modo_cpu, PONTOS_VITORIA);

        if (efeito_ativo == PU_RAQUETE_GRANDE) {
            sprintf(status_hud, "[+] Raquete+ (%s)", (efeito_dono == 1) ? "P1" : (modo_cpu ? "CPU" : "P2"));
        } else if (efeito_ativo == PU_BOLA_TURBO) {
            sprintf(status_hud, "[!] Turbo");
        } else if (efeito_ativo == PU_ENCOLHE_RIVAL) {
            sprintf(status_hud, "[-] Rival- (%s)", (efeito_dono == 1) ? "P1" : (modo_cpu ? "CPU" : "P2"));
        } else {
            sprintf(status_hud, "[+]Raq [!]Turbo [-]Rival");
        }
        desenhar_hud_inovacao(status_hud);

        if (pu_ativo) {
            char simb_pu = (pu_tipo == PU_RAQUETE_GRANDE) ? '+' : (pu_tipo == PU_BOLA_TURBO ? '!' : '-');
            int cor_pu = (pu_tipo == PU_RAQUETE_GRANDE) ? COR_P1 : (pu_tipo == PU_BOLA_TURBO ? COR_TURBO : COR_MENU);
            desenhar_powerup(pu_x, pu_y, simb_pu, cor_pu);
        }

        desenhar_raquete(rx1, COL_RAQUETE_P1, h_p1, '#', COR_P1);
        desenhar_raquete(rx2, COL_RAQUETE_P2, h_p2, '#', COR_P2);

        if (rastro2_x > 0) {
            desenhar_bola(rastro2_x, rastro2_y, '.', (efeito_ativo == PU_BOLA_TURBO) ? COR_TURBO : COR_PADRAO);
        }
        if (rastro1_x > 0) {
            desenhar_bola(rastro1_x, rastro1_y, '*', (efeito_ativo == PU_BOLA_TURBO) ? COR_TURBO : COR_BOLA);
        }
        desenhar_bola(bx, by, 'O', (efeito_ativo == PU_BOLA_TURBO) ? COR_TURBO : COR_BOLA);

        if (pausado) {
            desenhar_texto_centralizado(MAX_LINHAS / 2, " PAUSADO (P para voltar) ", COR_MENU);
        }

        atualizar_tela();
        pausar_ms(9);
    }
}

int main(void) {
    int opcao_menu;
    int acao;

    srand((unsigned int)time(NULL));
    iniciar_tela();

    while (1) {
        opcao_menu = exibir_menu_inicial();
        if (opcao_menu == 0) {
            break;
        }

        do {
            acao = jogar_partida(opcao_menu == 1);
        } while (acao == 1);

        if (acao == 0) {
            break;
        }
    }

    encerrar_tela();
    return 0;
}