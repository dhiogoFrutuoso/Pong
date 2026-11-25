#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <windows.h>
#include <conio.h>



// Feito por Francisco Rafael Araújo Lopes
#define MAX_LINHAS 20
#define MAX_COLS 60

char tela[MAX_LINHAS][MAX_COLS + 1];



// Feitas com o auxílio da IA
void init_screen(void) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(hConsole, &cursorInfo);
    cursorInfo.bVisible = FALSE;
    SetConsoleCursorInfo(hConsole, &cursorInfo);
    system("cls");
}

void end_screen(void) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(hConsole, &cursorInfo);
    cursorInfo.bVisible = TRUE;
    SetConsoleCursorInfo(hConsole, &cursorInfo);
    system("cls");
}



// Feito por Francisco Rafael Araújo Lopes
// Limpa o buffer lógico da matriz com espaços em branco a cada quadro
void clear_buffer(void) {
    for (int i = 0; i < MAX_LINHAS; i++) {
        for (int j = 0; j < MAX_COLS; j++) {
            tela[i][j] = ' ';
        }
        tela[i][MAX_COLS] = '\0';
    }
}

// Desenha a arena menor e compacta (20x60)
void draw_window(void) {
    for (int j = 0; j < MAX_COLS; j++) {
        tela[0][j] = '=';
        tela[MAX_LINHAS - 1][j] = '=';
    }
    tela[0][0] = '#';
    tela[0][MAX_COLS - 1] = '#';
    tela[MAX_LINHAS - 1][0] = '#';
    tela[MAX_LINHAS - 1][MAX_COLS - 1] = '#';

    for (int i = 1; i < MAX_LINHAS - 1; i++) {
        tela[i][0] = '|';
        tela[i][MAX_COLS - 1] = '|';
    }
}



// Feito por José Dhiogo Frutuoso da Silva
// Escreve strings (placar) no buffer
void draw_string(int x, int y, const char *str) {
    int j = y;
    while (*str && j < MAX_COLS - 1) {
        tela[x][j++] = *str++;
    }
}



// Feitas com o auxílio da IA
// Renderiza o buffer inteiro sem piscar (zero rastros)
void render_screen(void) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    COORD coord = {0, 0};
    SetConsoleCursorPosition(hConsole, coord);
    
    for (int i = 0; i < MAX_LINHAS; i++) {
        printf("%s\n", tela[i]);
    }
}



int main(void) {
    srand((unsigned int)time(NULL));
    init_screen();



    // Feito por Francisco Rafael Araújo Lopes
    int score1 = 0, score2 = 0;

    // Posição e Vetores de Velocidade da Bola (Mais rápida)
    int bx = MAX_LINHAS / 2;
    int by = MAX_COLS / 2;
    int bvx = (rand() % 2 == 0) ? 1 : -1;
    int bvy = (rand() % 2 == 0) ? 1 : -1;

    // Raquetes (Tamanho H = 5, mais ágeis)
    int h_paddle = 5;
    int rx1 = MAX_LINHAS / 2 - h_paddle / 2;
    int rx2 = MAX_LINHAS / 2 - h_paddle / 2;
    int col1 = 2;              // Coluna da raquete esquerda
    int col2 = MAX_COLS - 3;   // Coluna da raquete direita

    int running = 1;

    while (running) {
        // 1. Limpeza e reconstrução total da matriz do quadro
        clear_buffer();
        draw_window();



        // Feito por José Dhiogo Frutuoso da Silva
        // 2. Placar centralizado no topo
        char placar_str[60];
        sprintf(placar_str, " PONG | P1: %d  vs  P2: %d [ESC: Sair] ", score1, score2);
        int start_y = (MAX_COLS - (int)strlen(placar_str)) / 2;
        draw_string(0, start_y, placar_str);



        // Feito por Francisco Rafael Araújo Lopes
        // 3. Desenho das Raquetes (Mais rápidas e responsivas)
        for (int i = 0; i < h_paddle; i++) {
            if (rx1 + i > 0 && rx1 + i < MAX_LINHAS - 1)
                tela[rx1 + i][col1] = '#';
            if (rx2 + i > 0 && rx2 + i < MAX_LINHAS - 1)
                tela[rx2 + i][col2] = '#';
        }



        // Feito por José Dhiogo Frutuoso da Silva
        // 4. Desenho da Bolinha Maior (Bloco 2x2 para maior destaque)
        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 2; j++) {
                int px = bx + i;
                int py = by + j;
                if (px > 0 && px < MAX_LINHAS - 1 && py > 0 && py < MAX_COLS - 1) {
                    tela[px][py] = 'O';
                }
            }
        }



        // Feitas com o auxílio da IA
        // 5. Atualização visual instantânea
        render_screen();



        // Feito por José Dhiogo Frutuoso da Silva
        // 6. Leitura de teclado ultra-fluida (Barras mais rápidas com passos de 2 unidades)
        while (_kbhit()) {
            int ch = _getch();
            if (ch == 27) { // ESC
                running = 0;
            } else if (ch == 'w' || ch == 'W') {
                if (rx1 > 2) rx1 -= 2;
                else rx1 = 1;
            } else if (ch == 's' || ch == 'S') {
                if (rx1 + h_paddle < MAX_LINHAS - 2) rx1 += 2;
                else rx1 = MAX_LINHAS - 1 - h_paddle;
            } else if (ch == 0 || ch == 224) { // Setas do Teclado
                int arrow = _getch();
                if (arrow == 72) { // Seta Cima
                    if (rx2 > 2) rx2 -= 2;
                    else rx2 = 1;
                } else if (arrow == 80) { // Seta Baixo
                    if (rx2 + h_paddle < MAX_LINHAS - 2) rx2 += 2;
                    else rx2 = MAX_LINHAS - 1 - h_paddle;
                }
            }
        }



        // Feitas com o auxílio da IA
        // 7. Atualização da Posição da Bola (Movimento fluido e acelerado a cada quadro)
        bx += bvx;
        by += bvy;

        // Colisão com Teto e Chão
        if (bx <= 1) {
            bx = 1;
            bvx = -bvx;
        } else if (bx + 1 >= MAX_LINHAS - 2) {
            bx = MAX_LINHAS - 2 - 1;
            bvx = -bvx;
        }

        // Colisão com a Raquete Esquerda (P1)
        if (by <= col1 + 1 && (bx + 1 >= rx1 && bx <= rx1 + h_paddle - 1)) {
            bvy = -bvy;
            by = col1 + 2;
        }

        // Colisão com a Raquete Direita (P2)
        if (by + 1 >= col2 - 1 && (bx + 1 >= rx2 && bx <= rx2 + h_paddle - 1)) {
            bvy = -bvy;
            by = col2 - 2;
        }



        // Feito por José Dhiogo Frutuoso da Silva
        // Sistema de Pontuação e Reinício Dinâmico
        if (by < 2) {
            score2++;
            bx = MAX_LINHAS / 2;
            by = MAX_COLS / 2;
            bvx = (rand() % 2 == 0) ? 1 : -1;
            bvy = 1;
        } else if (by > MAX_COLS - 3) {
            score1++;
            bx = MAX_LINHAS / 2;
            by = MAX_COLS / 2;
            bvx = (rand() % 2 == 0) ? 1 : -1;
            bvy = -1;
        }



        // Feito por Francisco Rafael Araújo Lopes
        // Taxa de atualização otimizada para máxima fluidez visual (Aprox. 60 FPS)
        Sleep(15);
    }

    end_screen();
    return 0;
}