#ifndef BIBTELA_H
#define BIBTELA_H

#ifndef _WIN32
#include <ncurses.h>
#endif

#define MAX_LINHAS 22
#define MAX_COLS   64

#define COR_PADRAO  1
#define COR_BORDA   2
#define COR_P1      3
#define COR_P2      4
#define COR_BOLA    5
#define COR_PLACAR  6
#define COR_MENU    7
#define COR_TURBO   8

#define TECLA_NENHUMA -1
#define TECLA_ESC     27
#define TECLA_CIMA    1001
#define TECLA_BAIXO   1002

/* Funcoes base da bibtela */
void iniciar_tela(void);
void encerrar_tela(void);
void limpar_matriz(void);
void desenhar_borda(int mostrar_rede);
void desenhar_char(int linha, int col, char c, int cor);
void desenhar_texto(int linha, int col, const char *texto, int cor);
void desenhar_texto_centralizado(int linha, const char *texto, int cor);
void atualizar_tela(void);

/* Funcoes de interatividade e movimentacao */
void configurar_leitura_nao_bloqueante(int ativo);
int ler_tecla(void);
void pausar_ms(int ms);
void desenhar_raquete(int linha_topo, int col, int altura, char simbolo, int cor);
void mover_raquete(int *linha_topo, int delta, int altura);
void desenhar_bola(int linha, int col, char simbolo, int cor);
void desenhar_placar(int score1, int score2, int modo_cpu, int meta_pontos);
int exibir_menu_inicial(void);
int exibir_tela_fim(int vencedor, int score1, int score2, int modo_cpu);

/* Fator inovador: power-ups e barra de status */
void desenhar_powerup(int linha, int col, char simbolo, int cor);
void desenhar_hud_inovacao(const char *status_efeito);

#endif