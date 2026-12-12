#include "bibtela.h"
#include <stdio.h>   // putchar, sprintf, fflush
#include <stdlib.h>  // system
#include <string.h>  // strlen

#ifdef _WIN32
#include <windows.h> // funcoes do console do windows (cursor, cor e Sleep)
#include <conio.h>   // _kbhit e _getch pra ler teclado direto sem apertar enter

// quando aperta seta no windows, o _getch devolve dois numeros em sequencia
// primeiro vem 0 ou 224 avisando que e tecla especial, depois vem 72 (cima) ou 80 (baixo)
#define PREFIXO_TECLA_ESTENDIDA_ZERO 0
#define PREFIXO_TECLA_ESTENDIDA_224  224
#define CODIGO_WINDOWS_SETA_CIMA     72
#define CODIGO_WINDOWS_SETA_BAIXO    80
#endif

// tamanho seguro pros vetores de char usados no sprintf do placar e das mensagens
#define TAMANHO_BUFFER_TEXTO 128

// matriz que guarda todos os caracteres que vao aparecer na tela nesse frame
// usamos static pra deixar essas matrizes privadas dentro da bibtela.c
// assim o pong.c e obrigado a usar as funcoes da biblioteca e nao mexe direto na matriz
static char matriz_caracteres[TOTAL_LINHAS_TELA][TOTAL_COLUNAS_TELA];

// matriz paralela do mesmo tamanho que guarda qual cor pintar em cada posicao da tela
static int matriz_cores[TOTAL_LINHAS_TELA][TOTAL_COLUNAS_TELA];

#ifdef _WIN32
// flag interna pro windows saber se ler_tecla_pressionada deve esperar tecla ou voltar logo
static int leitura_nao_bloqueante_ativa = 0;

// funcao auxiliar privada (static) que converte nosso id de cor pro formato do windows
// no windows a gente mistura bits de vermelho, verde, azul e intensidade com o operador |
static WORD converter_para_cor_windows(int codigo_cor) {
    switch (codigo_cor) {
        case COR_BORDA_ARENA:
            // verde + azul + brilho = ciano claro
            return FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
        case COR_JOGADOR_1:
            // verde claro
            return FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        case COR_JOGADOR_2:
            // vermelho + azul + brilho = magenta/roxo claro
            return FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
        case COR_BOLA_NORMAL:
            // vermelho + verde + brilho = amarelo claro
            return FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        case COR_BARRA_PLACAR:
            // so cor de fundo ciano e nenhum bit de cor na letra deixa o texto preto no fundo ciano
            return BACKGROUND_GREEN | BACKGROUND_BLUE | BACKGROUND_INTENSITY;
        case COR_DESTAQUE_MENU:
            // amarelo claro pros titulos e avisos
            return FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        case COR_MODO_TURBO:
            // vermelho claro pra destacar quando o turbo ativa
            return FOREGROUND_RED | FOREGROUND_INTENSITY;
        default:
            // vermelho + verde + azul = branco padrao do terminal
            return FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
    }
}
#else
// no linux guarda se o terminal aberto aceita cores na ncurses
static int terminal_suporta_cores = 0;
#endif

// inicializa o terminal uma unica vez no comeco do programa
void iniciar_tela(void) {
#ifdef _WIN32
    // pega o identificador da janela de saida do console atual
    HANDLE identificador_console = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO informacoes_cursor;

    // le o estado atual do cursor, muda bVisible pra FALSE e aplica de volta
    // fazemos isso pro tracinho do cursor nao ficar piscando no meio do jogo
    GetConsoleCursorInfo(identificador_console, &informacoes_cursor);
    informacoes_cursor.bVisible = FALSE;
    SetConsoleCursorInfo(identificador_console, &informacoes_cursor);

    // da um cls so na abertura pra limpar comandos antigos do terminal
    system("cls");
#else
    // inicia o modo de tela cheia da biblioteca ncurses
    initscr();
    // cbreak faz cada tecla ser entregue na hora sem esperar o usuario apertar enter
    cbreak();
    // noecho impede que as teclas w, s, p etc aparecam escritas por cima do jogo
    noecho();
    // 0 deixa o cursor invisivel na ncurses
    curs_set(0);
    // ativa o reconhecimento das teclas especiais (setas KEY_UP e KEY_DOWN)
    keypad(stdscr, TRUE);

    // so liga as cores se o terminal do usuario suportar
    if (has_colors()) {
        start_color();
        // use_default_colors libera usar -1 pra manter o fundo padrao do terminal
        use_default_colors();
        init_pair(COR_TEXTO_PADRAO,  COLOR_WHITE,   -1);
        init_pair(COR_BORDA_ARENA,   COLOR_CYAN,    -1);
        init_pair(COR_JOGADOR_1,     COLOR_GREEN,   -1);
        init_pair(COR_JOGADOR_2,     COLOR_MAGENTA, -1);
        init_pair(COR_BOLA_NORMAL,   COLOR_YELLOW,  -1);
        init_pair(COR_BARRA_PLACAR,  COLOR_BLACK,   COLOR_CYAN);
        init_pair(COR_DESTAQUE_MENU, COLOR_YELLOW,  -1);
        init_pair(COR_MODO_TURBO,    COLOR_RED,     -1);
        terminal_suporta_cores = 1;
    }
#endif

    // ja comeca com a matriz toda limpa de espacos
    limpar_matriz_tela();
}

// restaura tudo no terminal quando o jogador escolhe sair
void encerrar_tela(void) {
#ifdef _WIN32
    HANDLE identificador_console = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO informacoes_cursor;

    // volta pra letra branca normal pra nao baguncar o prompt depois que o jogo fechar
    SetConsoleTextAttribute(identificador_console,
                            FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);

    // faz o cursor voltar a aparecer
    GetConsoleCursorInfo(identificador_console, &informacoes_cursor);
    informacoes_cursor.bVisible = TRUE;
    SetConsoleCursorInfo(identificador_console, &informacoes_cursor);

    system("cls");
#else
    // endwin fecha o modo ncurses e devolve o terminal normal pro linux
    endwin();
#endif
}

// percorre todas as linhas e colunas limpando o quadro antigo da memoria
void limpar_matriz_tela(void) {
    int indice_linha;
    int indice_coluna;

    for (indice_linha = 0; indice_linha < TOTAL_LINHAS_TELA; indice_linha++) {
        for (indice_coluna = 0; indice_coluna < TOTAL_COLUNAS_TELA; indice_coluna++) {
            matriz_caracteres[indice_linha][indice_coluna] = ' ';
            matriz_cores[indice_linha][indice_coluna] = COR_TEXTO_PADRAO;
        }
    }
}

// grava um caractere e sua cor na matriz, checando antes se a coordenada existe
void desenhar_caractere_na_matriz(int linha, int coluna, char caractere, int codigo_cor) {
    // essa checagem evita acessar memoria fora da matriz e travar o programa
    int linha_valida = (linha >= 0 && linha < TOTAL_LINHAS_TELA);
    int coluna_valida = (coluna >= 0 && coluna < TOTAL_COLUNAS_TELA);

    if (linha_valida && coluna_valida) {
        matriz_caracteres[linha][coluna] = caractere;
        matriz_cores[linha][coluna] = codigo_cor;
    }
}

// escreve uma string inteira na matriz andando uma coluna por vez pra direita
void desenhar_texto_na_matriz(int linha, int coluna, const char *texto, int codigo_cor) {
    int coluna_atual = coluna;

    // se a linha passada nao existir na matriz, ja sai da funcao
    if (linha < 0 || linha >= TOTAL_LINHAS_TELA) {
        return;
    }

    // copia letra por letra ate chegar no '\0' (fim da string) ou bater na borda direita
    while (*texto != '\0' && coluna_atual < TOTAL_COLUNAS_TELA) {
        if (coluna_atual >= 0) {
            matriz_caracteres[linha][coluna_atual] = *texto;
            matriz_cores[linha][coluna_atual] = codigo_cor;
        }
        // avanca o ponteiro pra proxima letra da string e anda uma coluna
        texto++;
        coluna_atual++;
    }
}

// centraliza automaticamente qualquer texto na largura da tela
void desenhar_texto_centralizado(int linha, const char *texto, int codigo_cor) {
    // pega quantas letras tem a frase
    int comprimento_texto = (int)strlen(texto);
    // sobra = largura total menos tamanho do texto; divide por 2 pra deixar metade de cada lado
    int coluna_inicial = (TOTAL_COLUNAS_TELA - comprimento_texto) / 2;

    // se a frase for grande demais e der 0 ou negativo, trava na coluna 1 pra preservar a borda
    if (coluna_inicial < 1) {
        coluna_inicial = 1;
    }

    desenhar_texto_na_matriz(linha, coluna_inicial, texto, codigo_cor);
}

// desenha a moldura da quadra e opcionalmente a rede no meio
void desenhar_borda_arena(int exibir_rede_central) {
    int indice_linha;
    int indice_coluna;
    int ultima_linha = TOTAL_LINHAS_TELA - 1;
    int ultima_coluna = TOTAL_COLUNAS_TELA - 1;
    int coluna_central = TOTAL_COLUNAS_TELA / 2;

    // percorre todas as colunas desenhando o teto (linha 0) e o chao (ultima linha)
    for (indice_coluna = 0; indice_coluna < TOTAL_COLUNAS_TELA; indice_coluna++) {
        desenhar_caractere_na_matriz(0, indice_coluna, '-', COR_BORDA_ARENA);
        desenhar_caractere_na_matriz(ultima_linha, indice_coluna, '-', COR_BORDA_ARENA);
    }

    // percorre as linhas internas desenhando as paredes laterais esquerda e direita
    for (indice_linha = 1; indice_linha < ultima_linha; indice_linha++) {
        desenhar_caractere_na_matriz(indice_linha, 0, '|', COR_BORDA_ARENA);
        desenhar_caractere_na_matriz(indice_linha, ultima_coluna, '|', COR_BORDA_ARENA);

        // o resto da divisao por 2 (indice_linha % 2 == 1) faz desenhar linha sim, linha nao
        // isso cria o efeito pontilhado da rede no meio da quadra
        if (exibir_rede_central && (indice_linha % 2 == 1)) {
            desenhar_caractere_na_matriz(indice_linha, coluna_central, ':', COR_BORDA_ARENA);
        }
    }

    // coloca '+' nos quatro cantos pra fechar o retangulo
    desenhar_caractere_na_matriz(0, 0, '+', COR_BORDA_ARENA);
    desenhar_caractere_na_matriz(0, ultima_coluna, '+', COR_BORDA_ARENA);
    desenhar_caractere_na_matriz(ultima_linha, 0, '+', COR_BORDA_ARENA);
    desenhar_caractere_na_matriz(ultima_linha, ultima_coluna, '+', COR_BORDA_ARENA);
}

// manda o conteudo das duas matrizes (letras e cores) pro terminal de verdade
void renderizar_matriz_na_tela(void) {
    int indice_linha;
    int indice_coluna;

#ifdef _WIN32
    HANDLE identificador_console = GetStdHandle(STD_OUTPUT_HANDLE);
    // coordenada (0, 0) e o canto superior esquerdo do terminal
    COORD coordenada_origem = {0, 0};
    // guarda a ultima cor usada pra nao chamar a funcao do windows sem necessidade
    int ultima_cor_aplicada = -1;

    // em vez de usar system("cls") todo frame (que faz a tela piscar),
    // a gente so devolve o cursor pro canto (0,0) e reescreve tudo por cima
    SetConsoleCursorPosition(identificador_console, coordenada_origem);

    for (indice_linha = 0; indice_linha < TOTAL_LINHAS_TELA; indice_linha++) {
        for (indice_coluna = 0; indice_coluna < TOTAL_COLUNAS_TELA; indice_coluna++) {
            int cor_celula = matriz_cores[indice_linha][indice_coluna];

            // so muda a cor no console quando a proxima letra tiver cor diferente da anterior
            // isso deixa a impressao bem mais rapida
            if (cor_celula != ultima_cor_aplicada) {
                SetConsoleTextAttribute(identificador_console,
                                        converter_para_cor_windows(cor_celula));
                ultima_cor_aplicada = cor_celula;
            }
            putchar(matriz_caracteres[indice_linha][indice_coluna]);
        }

        // antes de pular de linha, volta pra cor padrao
        // se nao fizer isso, a cor de fundo do placar pinta o resto da linha inteira do terminal
        SetConsoleTextAttribute(identificador_console,
                                converter_para_cor_windows(COR_TEXTO_PADRAO));
        ultima_cor_aplicada = COR_TEXTO_PADRAO;
        putchar('\n');
    }

    // fflush obriga o C a descarregar tudo pro terminal na mesma hora
    fflush(stdout);
#else
    for (indice_linha = 0; indice_linha < TOTAL_LINHAS_TELA; indice_linha++) {
        for (indice_coluna = 0; indice_coluna < TOTAL_COLUNAS_TELA; indice_coluna++) {
            int cor_celula = matriz_cores[indice_linha][indice_coluna];
            // deixa bola, raquetes e modo turbo em negrito pra ficarem mais vivos no linux
            int destacar_em_negrito = (cor_celula == COR_BOLA_NORMAL ||
                                       cor_celula == COR_JOGADOR_1 ||
                                       cor_celula == COR_JOGADOR_2 ||
                                       cor_celula == COR_MODO_TURBO);

            if (terminal_suporta_cores) {
                attron(COLOR_PAIR(cor_celula));
                if (destacar_em_negrito) {
                    attron(A_BOLD);
                }
            }

            // mvaddch move pro ponto (linha, coluna) e desenha o caractere no buffer da ncurses
            mvaddch(indice_linha, indice_coluna, matriz_caracteres[indice_linha][indice_coluna]);

            // desliga os atributos logo depois pra nao vazar pro proximo caractere
            if (terminal_suporta_cores) {
                if (destacar_em_negrito) {
                    attroff(A_BOLD);
                }
                attroff(COLOR_PAIR(cor_celula));
            }
        }
    }

    // refresh compara o buffer novo com a tela atual e redesenha so o que mudou (zero piscar)
    refresh();
#endif
}

// alterna entre leitura bloqueante (espera tecla) e nao bloqueante (nao trava o jogo)
void configurar_leitura_nao_bloqueante(int ativar_modo_nao_bloqueante) {
#ifdef _WIN32
    // guarda 1 ou 0 na variavel interna que o ler_tecla_pressionada consulta
    leitura_nao_bloqueante_ativa = ativar_modo_nao_bloqueante ? 1 : 0;
#else
    // nodelay TRUE faz o getch() da ncurses voltar ERR na hora se o usuario nao apertou nada
    nodelay(stdscr, ativar_modo_nao_bloqueante ? TRUE : FALSE);
#endif
}

// le o teclado e converte tudo pros nossos codigos padronizados do bibtela.h
int ler_tecla_pressionada(void) {
#ifdef _WIN32
    int codigo_lido;

    // _kbhit() pergunta pro windows se tem alguma tecla esperando na fila
    // se estiver no modo nao bloqueante e nao tiver nada, devolve TECLA_NENHUMA sem travar
    if (leitura_nao_bloqueante_ativa && !_kbhit()) {
        return TECLA_NENHUMA;
    }

    // _getch() le o caractere direto do teclado sem precisar dar enter e sem imprimir na tela
    codigo_lido = _getch();

    // se veio 0 ou 224, significa que o usuario apertou uma tecla estendida (como as setas)
    // ai chamamos _getch() uma segunda vez pra descobrir qual seta foi
    if (codigo_lido == PREFIXO_TECLA_ESTENDIDA_ZERO ||
        codigo_lido == PREFIXO_TECLA_ESTENDIDA_224) {
        int codigo_seta = _getch();
        if (codigo_seta == CODIGO_WINDOWS_SETA_CIMA) {
            return TECLA_SETA_CIMA;
        }
        if (codigo_seta == CODIGO_WINDOWS_SETA_BAIXO) {
            return TECLA_SETA_BAIXO;
        }
        // se for outra tecla especial (tipo F1, Delete, etc), ignora
        return TECLA_NENHUMA;
    }

    // se for tecla normal (w, s, p, r, q, 1, 2, ESC), devolve o proprio codigo ASCII dela
    return codigo_lido;
#else
    // na ncurses, getch() ja le tanto teclas normais quanto as setas (por causa do keypad TRUE)
    int codigo_lido = getch();

    if (codigo_lido == ERR) {
        return TECLA_NENHUMA;
    }
    if (codigo_lido == KEY_UP) {
        return TECLA_SETA_CIMA;
    }
    if (codigo_lido == KEY_DOWN) {
        return TECLA_SETA_BAIXO;
    }

    return codigo_lido;
#endif
}

// faz o programa dormir por X milissegundos pra nao rodar rapido demais e nem usar 100% da CPU
void pausar_execucao_ms(int milissegundos) {
#ifdef _WIN32
    Sleep(milissegundos);
#else
    // napms e a funcao pronta da ncurses pra pausar em milissegundos no linux
    napms(milissegundos);
#endif
}

// desenha a barra vertical da raquete comecando em linha_topo
void desenhar_raquete_vertical(int linha_topo, int coluna_fixa, int altura_raquete,
                               char simbolo_raquete, int codigo_cor) {
    int deslocamento;

    // repete conforme a altura atual (4 normal, 7 grande ou 2 pequena)
    for (deslocamento = 0; deslocamento < altura_raquete; deslocamento++) {
        int linha_segmento = linha_topo + deslocamento;
        // garante que nenhum pedaco da raquete sobrescreva o teto (0) ou o chao (TOTAL_LINHAS_TELA - 1)
        if (linha_segmento > 0 && linha_segmento < TOTAL_LINHAS_TELA - 1) {
            desenhar_caractere_na_matriz(linha_segmento, coluna_fixa,
                                         simbolo_raquete, codigo_cor);
        }
    }
}

// movimenta a raquete alterando a variavel original atraves de um ponteiro
void mover_raquete_com_limites(int *ponteiro_linha_topo, int deslocamento_vertical,
                               int altura_raquete) {
    // pega o valor atual apontado pelo ponteiro e soma o passo (-1 pra subir, +1 pra descer)
    int nova_linha_topo = (*ponteiro_linha_topo) + deslocamento_vertical;

    // linha 1 e a primeira linha jogavel logo abaixo da borda superior
    int limite_superior = 1;
    // a ultima linha que o topo da raquete pode ficar e antes da borda de baixo menos a altura dela
    int limite_inferior = TOTAL_LINHAS_TELA - 1 - altura_raquete;

    // trava nos limites pra raquete nao sair da quadra
    if (nova_linha_topo < limite_superior) {
        nova_linha_topo = limite_superior;
    } else if (nova_linha_topo > limite_inferior) {
        nova_linha_topo = limite_inferior;
    }

    // salva o novo valor corrigido de volta na variavel original la no pong.c
    *ponteiro_linha_topo = nova_linha_topo;
}

// desenha a bola (ou os pontinhos do rastro) so se estiver dentro das bordas
void desenhar_elemento_bola(int linha, int coluna, char simbolo_bola, int codigo_cor) {
    int dentro_linhas_internas = (linha > 0 && linha < TOTAL_LINHAS_TELA - 1);
    int dentro_colunas_internas = (coluna > 0 && coluna < TOTAL_COLUNAS_TELA - 1);

    if (dentro_linhas_internas && dentro_colunas_internas) {
        desenhar_caractere_na_matriz(linha, coluna, simbolo_bola, codigo_cor);
    }
}

// desenha o item de power-up como um bloco 3x5 pra ficar grande e facil de pegar:
// +---+
// |+++|
// +---+
void desenhar_item_powerup(int linha, int coluna, char simbolo_powerup, int codigo_cor) {
    // checa margem de 1 linha pra cima/baixo e 2 colunas pra esquerda/direita
    int posicao_segura = (linha > 1 && linha < TOTAL_LINHAS_TELA - 2 &&
                          coluna > 2 && coluna < TOTAL_COLUNAS_TELA - 3);

    if (posicao_segura) {
        // borda de cima do bloco
        desenhar_caractere_na_matriz(linha - 1, coluna - 2, '+', COR_BORDA_ARENA);
        desenhar_caractere_na_matriz(linha - 1, coluna - 1, '-', COR_BORDA_ARENA);
        desenhar_caractere_na_matriz(linha - 1, coluna,     '-', COR_BORDA_ARENA);
        desenhar_caractere_na_matriz(linha - 1, coluna + 1, '-', COR_BORDA_ARENA);
        desenhar_caractere_na_matriz(linha - 1, coluna + 2, '+', COR_BORDA_ARENA);

        // meio do bloco com o simbolo repetido 3 vezes na cor do power-up
        desenhar_caractere_na_matriz(linha, coluna - 2, '|', COR_BORDA_ARENA);
        desenhar_caractere_na_matriz(linha, coluna - 1, simbolo_powerup, codigo_cor);
        desenhar_caractere_na_matriz(linha, coluna,     simbolo_powerup, codigo_cor);
        desenhar_caractere_na_matriz(linha, coluna + 1, simbolo_powerup, codigo_cor);
        desenhar_caractere_na_matriz(linha, coluna + 2, '|', COR_BORDA_ARENA);

        // borda de baixo do bloco
        desenhar_caractere_na_matriz(linha + 1, coluna - 2, '+', COR_BORDA_ARENA);
        desenhar_caractere_na_matriz(linha + 1, coluna - 1, '-', COR_BORDA_ARENA);
        desenhar_caractere_na_matriz(linha + 1, coluna,     '-', COR_BORDA_ARENA);
        desenhar_caractere_na_matriz(linha + 1, coluna + 1, '-', COR_BORDA_ARENA);
        desenhar_caractere_na_matriz(linha + 1, coluna + 2, '+', COR_BORDA_ARENA);
    }
}

// coloca na borda de baixo (ultima linha) o status do power-up ativo ou a legenda deles
void desenhar_barra_status_powerup(const char *texto_status) {
    char texto_hud[TAMANHO_BUFFER_TEXTO];

    // monta a frase formatada dentro do buffer texto_hud
    sprintf(texto_hud, " Power-Ups: %s ", texto_status);
    desenhar_texto_centralizado(TOTAL_LINHAS_TELA - 1, texto_hud, COR_DESTAQUE_MENU);
}

// monta e centraliza o placar na linha 0 (topo da matriz), incluindo a dificuldade quando for vs CPU
void desenhar_placar_no_topo(int pontos_jogador_1, int pontos_jogador_2,
                             int modo_contra_cpu, int dificuldade_ia,
                             int pontos_para_vitoria) {
    char texto_placar[TAMANHO_BUFFER_TEXTO];
    const char *rotulo_adversario = "P2";

    if (modo_contra_cpu) {
        if (dificuldade_ia == DIFICULDADE_IA_FACIL) {
            rotulo_adversario = "CPU-F";
        } else if (dificuldade_ia == DIFICULDADE_IA_DIFICIL) {
            rotulo_adversario = "CPU-D";
        } else {
            rotulo_adversario = "CPU-M";
        }
    }

    sprintf(texto_placar, " P1 %d x %d %s (ate %d) | P:Pausa R:Novo Q:Sair ",
            pontos_jogador_1, pontos_jogador_2, rotulo_adversario, pontos_para_vitoria);
    desenhar_texto_centralizado(0, texto_placar, COR_BARRA_PLACAR);
}

// tela inicial do jogo; fica parada esperando escolher 1, 2 ou sair
int exibir_menu_inicial(void) {
    int tecla_digitada;

    // no menu desligamos o modo nao bloqueante (0) pro programa esperar o usuario apertar uma tecla
    // isso evita que o loop fique redesenhando a tela parada milhares de vezes por segundo
    configurar_leitura_nao_bloqueante(0);

    while (1) {
        limpar_matriz_tela();
        // passa 0 na borda pra nao desenhar a rede no meio do menu
        desenhar_borda_arena(0);

        desenhar_texto_centralizado(3,  "PONG EM C", COR_DESTAQUE_MENU);
        desenhar_texto_centralizado(4,  "bibtela", COR_TEXTO_PADRAO);

        desenhar_texto_centralizado(7,  "1 - Jogar vs CPU (escolher dificuldade)", COR_JOGADOR_1);
        desenhar_texto_centralizado(8,  "2 - 2 Jogadores", COR_JOGADOR_2);
        desenhar_texto_centralizado(9,  "Q - Sair", COR_TEXTO_PADRAO);

        // explicacao rapida do fator inovador direto no menu
        desenhar_texto_centralizado(12, "Inovacao: Power-Ups na quadra", COR_MODO_TURBO);
        desenhar_texto_centralizado(13, "[+] Aumenta raquete  [!] Bola turbo  [-] Encolhe rival",
                                    COR_TEXTO_PADRAO);

        desenhar_texto_centralizado(16, "P1: W / S   |   P2: Setas Cima / Baixo",
                                    COR_TEXTO_PADRAO);
        desenhar_texto_centralizado(17, "P: Pausar   |   R: Reiniciar   |   Q: Sair",
                                    COR_TEXTO_PADRAO);

        renderizar_matriz_na_tela();

        // espera apertar alguma tecla valida; se apertar outra coisa, o while repete
        tecla_digitada = ler_tecla_pressionada();
        if (tecla_digitada == '1') {
            return OPCAO_MENU_UM_JOGADOR;
        } else if (tecla_digitada == '2') {
            return OPCAO_MENU_DOIS_JOGADORES;
        } else if (tecla_digitada == 'q' || tecla_digitada == 'Q' || tecla_digitada == TECLA_ESC) {
            return OPCAO_MENU_SAIR;
        }
    }
}

// tela secundaria exibida logo apos escolher "1 - Jogar vs CPU" pra definir o nivel da IA
int exibir_menu_dificuldade_ia(void) {
    int tecla_digitada;

    configurar_leitura_nao_bloqueante(0);

    while (1) {
        limpar_matriz_tela();
        desenhar_borda_arena(0);

        desenhar_texto_centralizado(4,  "DIFICULDADE DA CPU", COR_DESTAQUE_MENU);

        desenhar_texto_centralizado(8,  "1 - Facil   (CPU mais lenta)", COR_JOGADOR_1);
        desenhar_texto_centralizado(10, "2 - Medio   (Ritmo equilibrado)", COR_BOLA_NORMAL);
        desenhar_texto_centralizado(12, "3 - Dificil (Reacao rapida)", COR_MODO_TURBO);

        desenhar_texto_centralizado(16, "M - Voltar ao menu", COR_TEXTO_PADRAO);
        desenhar_texto_centralizado(17, "Q - Sair", COR_TEXTO_PADRAO);

        renderizar_matriz_na_tela();

        tecla_digitada = ler_tecla_pressionada();
        if (tecla_digitada == '1') {
            return DIFICULDADE_IA_FACIL;
        } else if (tecla_digitada == '2') {
            return DIFICULDADE_IA_MEDIO;
        } else if (tecla_digitada == '3') {
            return DIFICULDADE_IA_DIFICIL;
        } else if (tecla_digitada == 'm' || tecla_digitada == 'M') {
            return DIFICULDADE_IA_VOLTAR;
        } else if (tecla_digitada == 'q' || tecla_digitada == 'Q' || tecla_digitada == TECLA_ESC) {
            return DIFICULDADE_IA_SAIR;
        }
    }
}

// tela exibida quando alguem atinge a pontuacao maxima
// devolve pro main se o usuario quer jogar outra partida, voltar pro menu ou fechar
int exibir_tela_fim_de_partida(int numero_vencedor, int pontos_jogador_1,
                               int pontos_jogador_2, int modo_contra_cpu) {
    int tecla_digitada;
    char mensagem_vencedor[TAMANHO_BUFFER_TEXTO];
    char mensagem_placar_final[TAMANHO_BUFFER_TEXTO];
    // pinta a mensagem de vitoria com a cor de quem ganhou
    int cor_vencedor = (numero_vencedor == 1) ? COR_JOGADOR_1 : COR_JOGADOR_2;

    // volta pra leitura bloqueante pra esperar a decisao do jogador
    configurar_leitura_nao_bloqueante(0);

    if (numero_vencedor == 1) {
        sprintf(mensagem_vencedor, "Jogador 1 venceu!");
    } else if (modo_contra_cpu) {
        sprintf(mensagem_vencedor, "CPU venceu!");
    } else {
        sprintf(mensagem_vencedor, "Jogador 2 venceu!");
    }

    sprintf(mensagem_placar_final, "Placar: P1 %d x %d %s",
            pontos_jogador_1, pontos_jogador_2, modo_contra_cpu ? "CPU" : "P2");

    while (1) {
        limpar_matriz_tela();
        desenhar_borda_arena(0);

        desenhar_texto_centralizado(6,  "FIM DE JOGO", COR_BORDA_ARENA);
        desenhar_texto_centralizado(9,  mensagem_vencedor, cor_vencedor);
        desenhar_texto_centralizado(11, mensagem_placar_final, COR_BOLA_NORMAL);

        desenhar_texto_centralizado(14, "R - Nova partida", COR_JOGADOR_1);
        desenhar_texto_centralizado(15, "M - Menu", COR_DESTAQUE_MENU);
        desenhar_texto_centralizado(16, "Q - Sair", COR_TEXTO_PADRAO);

        renderizar_matriz_na_tela();

        tecla_digitada = ler_tecla_pressionada();
        if (tecla_digitada == 'r' || tecla_digitada == 'R') {
            return ACAO_REINICIAR_PARTIDA;
        } else if (tecla_digitada == 'm' || tecla_digitada == 'M') {
            return ACAO_VOLTAR_AO_MENU;
        } else if (tecla_digitada == 'q' || tecla_digitada == 'Q' || tecla_digitada == TECLA_ESC) {
            return ACAO_ENCERRAR_JOGO;
        }
    }
}