#include "bibtela.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#endif

static char tela[MAX_LINHAS][MAX_COLS];
static int cores[MAX_LINHAS][MAX_COLS];

#ifdef _WIN32
static int modo_nao_bloqueante = 0;

static WORD obter_cor_windows(int cor) {
    switch (cor) {
        case COR_BORDA:  return FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
        case COR_P1:     return FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        case COR_P2:     return FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
        case COR_BOLA:   return FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        case COR_PLACAR: return BACKGROUND_GREEN | BACKGROUND_BLUE | BACKGROUND_INTENSITY;
        case COR_MENU:   return FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        case COR_TURBO:  return FOREGROUND_RED | FOREGROUND_INTENSITY;
        default:         return FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
    }
}
#else
static int suporta_cores = 0;
#endif

void iniciar_tela(void) {
#ifdef _WIN32
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(hConsole, &cursorInfo);
    cursorInfo.bVisible = FALSE;
    SetConsoleCursorInfo(hConsole, &cursorInfo);
    system("cls");
#else
    initscr();
    cbreak();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);

    if (has_colors()) {
        start_color();
        use_default_colors();
        init_pair(COR_PADRAO, COLOR_WHITE,   -1);
        init_pair(COR_BORDA,  COLOR_CYAN,    -1);
        init_pair(COR_P1,     COLOR_GREEN,   -1);
        init_pair(COR_P2,     COLOR_MAGENTA, -1);
        init_pair(COR_BOLA,   COLOR_YELLOW,  -1);
        init_pair(COR_PLACAR, COLOR_BLACK,   COLOR_CYAN);
        init_pair(COR_MENU,   COLOR_YELLOW,  -1);
        init_pair(COR_TURBO,  COLOR_RED,     -1);
        suporta_cores = 1;
    }
#endif
    limpar_matriz();
}

void encerrar_tela(void) {
#ifdef _WIN32
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cursorInfo;
    SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    GetConsoleCursorInfo(hConsole, &cursorInfo);
    cursorInfo.bVisible = TRUE;
    SetConsoleCursorInfo(hConsole, &cursorInfo);
    system("cls");
#else
    endwin();
#endif
}

void limpar_matriz(void) {
    int i, j;
    for (i = 0; i < MAX_LINHAS; i++) {
        for (j = 0; j < MAX_COLS; j++) {
            tela[i][j] = ' ';
            cores[i][j] = COR_PADRAO;
        }
    }
}

void desenhar_char(int linha, int col, char c, int cor) {
    if (linha >= 0 && linha < MAX_LINHAS && col >= 0 && col < MAX_COLS) {
        tela[linha][col] = c;
        cores[linha][col] = cor;
    }
}

void desenhar_texto(int linha, int col, const char *texto, int cor) {
    int j = col;
    if (linha < 0 || linha >= MAX_LINHAS) {
        return;
    }
    while (*texto != '\0' && j < MAX_COLS) {
        if (j >= 0) {
            tela[linha][j] = *texto;
            cores[linha][j] = cor;
        }
        texto++;
        j++;
    }
}

void desenhar_texto_centralizado(int linha, const char *texto, int cor) {
    int tam = (int)strlen(texto);
    int col_inicio = (MAX_COLS - tam) / 2;
    if (col_inicio < 1) {
        col_inicio = 1;
    }
    desenhar_texto(linha, col_inicio, texto, cor);
}

void desenhar_borda(int mostrar_rede) {
    int i, j;

    for (j = 0; j < MAX_COLS; j++) {
        desenhar_char(0, j, '-', COR_BORDA);
        desenhar_char(MAX_LINHAS - 1, j, '-', COR_BORDA);
    }

    for (i = 1; i < MAX_LINHAS - 1; i++) {
        desenhar_char(i, 0, '|', COR_BORDA);
        desenhar_char(i, MAX_COLS - 1, '|', COR_BORDA);

        if (mostrar_rede && (i % 2 == 1)) {
            desenhar_char(i, MAX_COLS / 2, ':', COR_BORDA);
        }
    }

    desenhar_char(0, 0, '+', COR_BORDA);
    desenhar_char(0, MAX_COLS - 1, '+', COR_BORDA);
    desenhar_char(MAX_LINHAS - 1, 0, '+', COR_BORDA);
    desenhar_char(MAX_LINHAS - 1, MAX_COLS - 1, '+', COR_BORDA);
}

void atualizar_tela(void) {
    int i, j;

#ifdef _WIN32
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    COORD coord = {0, 0};
    int ultima_cor = -1;

    SetConsoleCursorPosition(hConsole, coord);

    for (i = 0; i < MAX_LINHAS; i++) {
        for (j = 0; j < MAX_COLS; j++) {
            if (cores[i][j] != ultima_cor) {
                SetConsoleTextAttribute(hConsole, obter_cor_windows(cores[i][j]));
                ultima_cor = cores[i][j];
            }
            putchar(tela[i][j]);
        }
        SetConsoleTextAttribute(hConsole, obter_cor_windows(COR_PADRAO));
        ultima_cor = COR_PADRAO;
        putchar('\n');
    }
    fflush(stdout);
#else
    for (i = 0; i < MAX_LINHAS; i++) {
        for (j = 0; j < MAX_COLS; j++) {
            if (suporta_cores) {
                attron(COLOR_PAIR(cores[i][j]));
                if (cores[i][j] == COR_BOLA || cores[i][j] == COR_P1 ||
                    cores[i][j] == COR_P2 || cores[i][j] == COR_TURBO) {
                    attron(A_BOLD);
                }
            }

            mvaddch(i, j, tela[i][j]);

            if (suporta_cores) {
                if (cores[i][j] == COR_BOLA || cores[i][j] == COR_P1 ||
                    cores[i][j] == COR_P2 || cores[i][j] == COR_TURBO) {
                    attroff(A_BOLD);
                }
                attroff(COLOR_PAIR(cores[i][j]));
            }
        }
    }
    refresh();
#endif
}

void configurar_leitura_nao_bloqueante(int ativo) {
#ifdef _WIN32
    modo_nao_bloqueante = ativo ? 1 : 0;
#else
    nodelay(stdscr, ativo ? TRUE : FALSE);
#endif
}

int ler_tecla(void) {
#ifdef _WIN32
    int ch;
    if (modo_nao_bloqueante && !_kbhit()) {
        return TECLA_NENHUMA;
    }
    ch = _getch();
    if (ch == 0 || ch == 224) {
        int seta = _getch();
        if (seta == 72) return TECLA_CIMA;
        if (seta == 80) return TECLA_BAIXO;
        return TECLA_NENHUMA;
    }
    return ch;
#else
    int ch = getch();
    if (ch == ERR) return TECLA_NENHUMA;
    if (ch == KEY_UP) return TECLA_CIMA;
    if (ch == KEY_DOWN) return TECLA_BAIXO;
    return ch;
#endif
}

void pausar_ms(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    napms(ms);
#endif
}

void desenhar_raquete(int linha_topo, int col, int altura, char simbolo, int cor) {
    int i;
    for (i = 0; i < altura; i++) {
        int pos_l = linha_topo + i;
        if (pos_l > 0 && pos_l < MAX_LINHAS - 1) {
            desenhar_char(pos_l, col, simbolo, cor);
        }
    }
}

void mover_raquete(int *linha_topo, int delta, int altura) {
    int nova_pos = *linha_topo + delta;
    int limite_min = 1;
    int limite_max = MAX_LINHAS - 1 - altura;

    if (nova_pos < limite_min) {
        nova_pos = limite_min;
    } else if (nova_pos > limite_max) {
        nova_pos = limite_max;
    }

    *linha_topo = nova_pos;
}

void desenhar_bola(int linha, int col, char simbolo, int cor) {
    if (linha > 0 && linha < MAX_LINHAS - 1 && col > 0 && col < MAX_COLS - 1) {
        desenhar_char(linha, col, simbolo, cor);
    }
}

/* Fator inovador: desenha o power-up no meio da quadra */
void desenhar_powerup(int linha, int col, char simbolo, int cor) {
    if (linha > 0 && linha < MAX_LINHAS - 1 && col > 1 && col < MAX_COLS - 2) {
        desenhar_char(linha, col - 1, '[', COR_BORDA);
        desenhar_char(linha, col, simbolo, cor);
        desenhar_char(linha, col + 1, ']', COR_BORDA);
    }
}

/* Fator inovador: mostra o status do power-up na borda inferior */
void desenhar_hud_inovacao(const char *status_efeito) {
    char hud[64];
    sprintf(hud, " Power-Ups: %s ", status_efeito);
    desenhar_texto_centralizado(MAX_LINHAS - 1, hud, COR_MENU);
}

void desenhar_placar(int score1, int score2, int modo_cpu, int meta_pontos) {
    char placar[64];
    const char *nome_p2 = modo_cpu ? "CPU" : "P2";

    sprintf(placar, " P1 %d x %d %s (ate %d) | P:Pausa R:Novo Q:Sair ",
            score1, score2, nome_p2, meta_pontos);
    desenhar_texto_centralizado(0, placar, COR_PLACAR);
}

int exibir_menu_inicial(void) {
    int tecla;

    configurar_leitura_nao_bloqueante(0);

    while (1) {
        limpar_matriz();
        desenhar_borda(0);

        desenhar_texto_centralizado(3,  "PONG EM C", COR_MENU);
        desenhar_texto_centralizado(4,  "bibtela", COR_PADRAO);

        desenhar_texto_centralizado(7,  "1 - Jogar vs CPU", COR_P1);
        desenhar_texto_centralizado(8,  "2 - 2 Jogadores", COR_P2);
        desenhar_texto_centralizado(9,  "Q - Sair", COR_PADRAO);

        desenhar_texto_centralizado(12, "Inovacao: Power-Ups na quadra", COR_TURBO);
        desenhar_texto_centralizado(13, "[+] Aumenta raquete  [!] Bola turbo  [-] Encolhe rival", COR_PADRAO);

        desenhar_texto_centralizado(16, "P1: W / S   |   P2: Setas Cima / Baixo", COR_PADRAO);
        desenhar_texto_centralizado(17, "P: Pausar   |   R: Reiniciar   |   Q: Sair", COR_PADRAO);

        atualizar_tela();

        tecla = ler_tecla();
        if (tecla == '1') {
            return 1;
        } else if (tecla == '2') {
            return 2;
        } else if (tecla == 'q' || tecla == 'Q' || tecla == TECLA_ESC) {
            return 0;
        }
    }
}

int exibir_tela_fim(int vencedor, int score1, int score2, int modo_cpu) {
    int tecla;
    char msg_vencedor[64];
    char msg_placar[64];

    configurar_leitura_nao_bloqueante(0);

    if (vencedor == 1) {
        sprintf(msg_vencedor, "Jogador 1 venceu!");
    } else if (modo_cpu) {
        sprintf(msg_vencedor, "CPU venceu!");
    } else {
        sprintf(msg_vencedor, "Jogador 2 venceu!");
    }

    sprintf(msg_placar, "Placar: P1 %d x %d %s",
            score1, score2, modo_cpu ? "CPU" : "P2");

    while (1) {
        limpar_matriz();
        desenhar_borda(0);

        desenhar_texto_centralizado(6,  "FIM DE JOGO", COR_BORDA);
        desenhar_texto_centralizado(9,  msg_vencedor, (vencedor == 1) ? COR_P1 : COR_P2);
        desenhar_texto_centralizado(11, msg_placar, COR_BOLA);

        desenhar_texto_centralizado(14, "R - Nova partida", COR_P1);
        desenhar_texto_centralizado(15, "M - Menu", COR_MENU);
        desenhar_texto_centralizado(16, "Q - Sair", COR_PADRAO);

        atualizar_tela();

        tecla = ler_tecla();
        if (tecla == 'r' || tecla == 'R') {
            return 1;
        } else if (tecla == 'm' || tecla == 'M') {
            return 2;
        } else if (tecla == 'q' || tecla == 'Q' || tecla == TECLA_ESC) {
            return 0;
        }
    }
}