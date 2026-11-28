#include <stdlib.h>
#include <time.h>
#include "bibtela.h"

#define ALTURA_RAQUETE   4
#define COL_RAQUETE_P1   2
#define COL_RAQUETE_P2   (MAX_COLS - 3)
#define PONTOS_VITORIA   5
#define PASSO_RAQUETE    1

/* Reinicia a bola no centro da arena com direção aleatória */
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

/* Executa uma partida completa. Retorna: 1 = Nova Partida, 2 = Menu, 0 = Sair */
static int jogar_partida(int modo_cpu) {
    int score1 = 0, score2 = 0;
    int rx1 = (MAX_LINHAS - ALTURA_RAQUETE) / 2;
    int rx2 = (MAX_LINHAS - ALTURA_RAQUETE) / 2;
    int bx, by, vx, vy;

    int pausado = 0;
    int ticks = 0;
    int intervalo_bola = 4; /* Diminui conforme as rebatidas aumentam */
    int rebatidas = 0;
    int tecla;

    reiniciar_bola(&bx, &by, &vx, &vy, 0);
    configurar_leitura_nao_bloqueante(1);

    while (1) {
        /* 1. Leitura de todas as teclas pendentes no buffer */
        while ((tecla = ler_tecla()) != TECLA_NENHUMA) {
            if (tecla == 'q' || tecla == 'Q' || tecla == TECLA_ESC) {
                return 0;
            } else if (tecla == 'r' || tecla == 'R') {
                return 1;
            } else if (tecla == 'p' || tecla == 'P') {
                pausado = !pausado;
            } else if (!pausado) {
                /* Controles do Jogador 1 (W / S) */
                if (tecla == 'w' || tecla == 'W') {
                    mover_raquete(&rx1, -PASSO_RAQUETE, ALTURA_RAQUETE);
                } else if (tecla == 's' || tecla == 'S') {
                    mover_raquete(&rx1, PASSO_RAQUETE, ALTURA_RAQUETE);
                }
                /* Controles do Jogador 2 (Setas Cima / Baixo), se modo 2P */
                else if (!modo_cpu && tecla == TECLA_CIMA) {
                    mover_raquete(&rx2, -PASSO_RAQUETE, ALTURA_RAQUETE);
                } else if (!modo_cpu && tecla == TECLA_BAIXO) {
                    mover_raquete(&rx2, PASSO_RAQUETE, ALTURA_RAQUETE);
                }
            }
        }

        /* 2. Atualização da física e da IA (se não estiver pausado) */
        if (!pausado) {
            ticks++;

            /* Movimento da CPU no modo 1 Jogador */
            if (modo_cpu && (ticks % 4 == 0) && vy > 0) {
                int centro_cpu = rx2 + ALTURA_RAQUETE / 2;
                if (bx < centro_cpu) {
                    mover_raquete(&rx2, -1, ALTURA_RAQUETE);
                } else if (bx > centro_cpu) {
                    mover_raquete(&rx2, 1, ALTURA_RAQUETE);
                }
            }

            /* Movimento e colisões da bola */
            if (ticks % intervalo_bola == 0) {
                bx += vx;
                by += vy;

                /* Colisão com borda superior e inferior */
                if (bx <= 1) {
                    bx = 1;
                    vx = 1;
                } else if (bx >= MAX_LINHAS - 2) {
                    bx = MAX_LINHAS - 2;
                    vx = -1;
                }

                /* Colisão com a raquete esquerda (P1) */
                if (vy < 0 && by == COL_RAQUETE_P1 + 1 &&
                    bx >= rx1 && bx < rx1 + ALTURA_RAQUETE) {
                    vy = 1;
                    vx = (bx < rx1 + ALTURA_RAQUETE / 2) ? -1 : 1;
                    rebatidas++;
                    if (rebatidas % 4 == 0 && intervalo_bola > 2) {
                        intervalo_bola--;
                    }
                }

                /* Colisão com a raquete direita (P2 / CPU) */
                if (vy > 0 && by == COL_RAQUETE_P2 - 1 &&
                    bx >= rx2 && bx < rx2 + ALTURA_RAQUETE) {
                    vy = -1;
                    vx = (bx < rx2 + ALTURA_RAQUETE / 2) ? -1 : 1;
                    rebatidas++;
                    if (rebatidas % 4 == 0 && intervalo_bola > 2) {
                        intervalo_bola--;
                    }
                }

                /* Verificação de pontuação */
                if (by <= 1) {
                    score2++;
                    rebatidas = 0;
                    intervalo_bola = 4;
                    if (score2 >= PONTOS_VITORIA) {
                        return exibir_tela_fim(2, score1, score2, modo_cpu);
                    }
                    reiniciar_bola(&bx, &by, &vx, &vy, 1);
                    pausar_ms(350);
                } else if (by >= MAX_COLS - 2) {
                    score1++;
                    rebatidas = 0;
                    intervalo_bola = 4;
                    if (score1 >= PONTOS_VITORIA) {
                        return exibir_tela_fim(1, score1, score2, modo_cpu);
                    }
                    reiniciar_bola(&bx, &by, &vx, &vy, -1);
                    pausar_ms(350);
                }
            }
        }

        /* 3. Montagem da matriz TUI usando a bibtela */
        limpar_matriz();
        desenhar_borda(1);
        desenhar_placar(score1, score2, modo_cpu, PONTOS_VITORIA);
        desenhar_raquete(rx1, COL_RAQUETE_P1, ALTURA_RAQUETE, '#', COR_P1);
        desenhar_raquete(rx2, COL_RAQUETE_P2, ALTURA_RAQUETE, '#', COR_P2);
        desenhar_bola(bx, by, 'O', COR_BOLA);

        if (pausado) {
            desenhar_texto_centralizado(MAX_LINHAS / 2, " [ JOGO PAUSADO - Pressione P para continuar ] ", COR_MENU);
        }

        atualizar_tela();
        pausar_ms(15);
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