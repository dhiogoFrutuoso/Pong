// ifndef e define evitam que esse arquivo seja incluido duas vezes no mesmo projeto
// se o pong.c e a bibtela.c incluirem o mesmo .h, o compilador nao reclama de definicao repetida
#ifndef BIBTELA_H
#define BIBTELA_H

// o compilador no windows cria automaticamente a macro _WIN32
// entao se NAO estiver no windows (tipo no linux), a gente inclui a ncurses
// se estiver no windows, pula isso e usa windows.h e conio.h la dentro da bibtela.c
#ifndef _WIN32
#include <ncurses.h>
#endif

// tamanho fixo da matriz que representa a tela inteira do jogo
// 22 linhas por 100 colunas deixa a quadra central bem larga (70 colunas)
// e ainda reserva 14 colunas em cada lado pros paineis das cartas de habilidade
#define TOTAL_LINHAS_TELA               22
#define TOTAL_COLUNAS_TELA              100
#define LARGURA_PAINEL_CARTAS           14
#define ESPACO_ENTRE_PAINEL_E_QUADRA    1
#define COLUNA_PAINEL_ESQUERDO          0
#define COLUNA_INICIO_QUADRA            (LARGURA_PAINEL_CARTAS + ESPACO_ENTRE_PAINEL_E_QUADRA)
#define COLUNA_FIM_QUADRA               (TOTAL_COLUNAS_TELA - 1 - LARGURA_PAINEL_CARTAS - ESPACO_ENTRE_PAINEL_E_QUADRA)
#define LARGURA_QUADRA                  (COLUNA_FIM_QUADRA - COLUNA_INICIO_QUADRA + 1)
#define COLUNA_CENTRAL_QUADRA           (COLUNA_INICIO_QUADRA + (LARGURA_QUADRA / 2))
#define COLUNA_PAINEL_DIREITO           (COLUNA_FIM_QUADRA + 1 + ESPACO_ENTRE_PAINEL_E_QUADRA)

// numeros que representam cada cor no nosso codigo
// em vez de decorar numero solto, damos nomes claros pra cada coisa do jogo
// depois a bibtela.c converte cada id desse pra cor real do windows ou da ncurses
#define COR_TEXTO_PADRAO    1
#define COR_BORDA_ARENA     2
#define COR_JOGADOR_1       3
#define COR_JOGADOR_2       4
#define COR_BOLA_NORMAL     5
#define COR_BARRA_PLACAR    6
#define COR_DESTAQUE_MENU   7
#define COR_MODO_TURBO      8

// codigos proprios pras teclas especiais
// como no windows a seta cima volta 72 e na ncurses volta KEY_UP, padronizamos aqui
// assim o pong.c so pergunta por TECLA_SETA_CIMA e nao precisa saber qual sistema esta rodando
#define TECLA_NENHUMA      -1
#define TECLA_ESC          27
#define TECLA_SETA_CIMA  1001
#define TECLA_SETA_BAIXO 1002

// opcoes que o menu inicial devolve pro main saber o que o usuario escolheu
#define OPCAO_MENU_SAIR           0
#define OPCAO_MENU_UM_JOGADOR     1
#define OPCAO_MENU_DOIS_JOGADORES 2

// acoes que uma partida pode devolver quando termina ou quando o jogador aperta R, M ou Q
#define ACAO_ENCERRAR_JOGO        0
#define ACAO_REINICIAR_PARTIDA    1
#define ACAO_VOLTAR_AO_MENU       2

// niveis de dificuldade da CPU quando o jogador escolhe 1 Jogador
#define DIFICULDADE_IA_SAIR      -1
#define DIFICULDADE_IA_VOLTAR     0
#define DIFICULDADE_IA_FACIL      1
#define DIFICULDADE_IA_MEDIO      2
#define DIFICULDADE_IA_DIFICIL    3

// estados visuais possiveis de uma carta de habilidade nos paineis laterais
#define ESTADO_CARTA_RECARREGANDO 0
#define ESTADO_CARTA_PRONTA       1
#define ESTADO_CARTA_ATIVA        2

// prepara o terminal antes de comecar (esconde o cursor, ativa cores e limpa a matriz)
void iniciar_tela(void);

// devolve o terminal ao estado normal antes de fechar o programa (mostra cursor e reseta cor)
void encerrar_tela(void);

// preenche toda a matriz com espacos em branco pra apagar o desenho do quadro anterior
void limpar_matriz_tela(void);

// desenha a moldura externa da quadra; se passar 1 desenha a rede no meio, se passar 0 nao desenha
void desenhar_borda_arena(int exibir_rede_central);

// coloca um unico caractere e a cor dele numa posicao (linha, coluna) da matriz
void desenhar_caractere_na_matriz(int linha, int coluna, char caractere, int codigo_cor);

// escreve uma frase inteira na matriz comecando da linha e coluna informadas
void desenhar_texto_na_matriz(int linha, int coluna, const char *texto, int codigo_cor);

// faz a conta do tamanho do texto e escreve ele centralizado na tela inteira (menus)
void desenhar_texto_centralizado(int linha, const char *texto, int codigo_cor);

// centraliza o texto considerando apenas a largura da quadra no meio da tela
void desenhar_texto_centralizado_na_quadra(int linha, const char *texto, int codigo_cor);

// imprime a matriz inteira de uma vez na tela fisica do terminal
void renderizar_matriz_na_tela(void);

// escolhe se o teclado trava esperando apertar algo (0, usado nos menus)
// ou se continua rodando mesmo sem tecla (1, usado durante a partida)
void configurar_leitura_nao_bloqueante(int ativar_modo_nao_bloqueante);

// le a tecla apertada e devolve no formato padronizado (ou TECLA_NENHUMA se nao apertou nada)
int ler_tecla_pressionada(void);

// segura a execucao por alguns milissegundos pra controlar a velocidade do jogo
void pausar_execucao_ms(int milissegundos);

// devolve o relogio monotono em milissegundos reais pra contar cooldowns e efeitos sem atraso
unsigned long obter_tempo_atual_ms(void);

// desenha uma raquete de cima pra baixo comecando em linha_topo ate linha_topo + altura_raquete - 1
void desenhar_raquete_vertical(int linha_topo, int coluna_fixa, int altura_raquete,
                               char simbolo_raquete, int codigo_cor);

// soma deslocamento_vertical na posicao da raquete usando ponteiro pra alterar a variavel original
// tambem trava a posicao pra raquete nao subir alem do teto nem descer alem do chao
void mover_raquete_com_limites(int *ponteiro_linha_topo, int deslocamento_vertical,
                               int altura_raquete);

// desenha a bolinha ou o rastro dela garantindo que fique dentro da area jogavel
void desenhar_elemento_bola(int linha, int coluna, char simbolo_bola, int codigo_cor);

// monta o texto do placar e coloca centralizado na linha 0 (borda superior da quadra)
void desenhar_placar_no_topo(int pontos_jogador_1, int pontos_jogador_2,
                             int modo_contra_cpu, int dificuldade_ia,
                             int pontos_para_vitoria);

// mostra a tela inicial e fica num loop ate o usuario escolher 1, 2 ou Q
int exibir_menu_inicial(void);

// mostra a selecao de dificuldade da CPU logo depois de escolher jogar contra a IA
int exibir_menu_dificuldade_ia(void);

// mostra quem venceu, o placar final e espera o usuario escolher R, M ou Q
int exibir_tela_fim_de_partida(int numero_vencedor, int pontos_jogador_1,
                               int pontos_jogador_2, int modo_contra_cpu);

// desenha o power-up na quadra em formato de bloco 3x5 pra ficar grande e facil de pegar
void desenhar_item_powerup(int linha, int coluna, char simbolo_powerup, int codigo_cor);

// mostra na ultima linha da quadra a legenda ou qual power-up esta ativo no momento
void desenhar_barra_status_powerup(const char *texto_status);

// desenha uma carta de habilidade numerada no painel lateral esquerdo ou direito
void desenhar_carta_habilidade(int linha_topo, int coluna_esquerda, char numero_tecla,
                               const char *nome_carta, const char *texto_status,
                               int estado_carta, int codigo_cor_jogador);

// desenha a barreira vertical da carta Escudo na linha de defesa do jogador
void desenhar_escudo_vertical(int coluna_escudo, char simbolo_escudo, int codigo_cor);

#endif