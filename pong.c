#include <stdio.h>   // sprintf
#include <stdlib.h>  // rand, srand, abs
#include <time.h>    // time (usado pra gerar semente aleatoria no srand)
#include "bibtela.h" // nossa biblioteca de tela e teclado

// tamanhos possiveis das raquetes (normal, quando pega [+] e quando leva [-])
#define ALTURA_RAQUETE_PADRAO       4
#define ALTURA_RAQUETE_AUMENTADA    7
#define ALTURA_RAQUETE_REDUZIDA     2
// quantas linhas a raquete do jogador anda cada vez que aperta a tecla
#define PASSO_MOVIMENTO_RAQUETE     2
// quantas linhas a raquete da CPU anda por reacao (1 pra nao tremer ao alinhar)
#define PASSO_MOVIMENTO_CPU         1
// colunas fixas onde cada raquete fica posicionada perto das bordas laterais
#define COLUNA_RAQUETE_JOGADOR_1    2
#define COLUNA_RAQUETE_JOGADOR_2    (TOTAL_COLUNAS_TELA - 3)

// quantos pontos precisa fazer pra ganhar a partida
#define PONTOS_PARA_VITORIA         5
// pausa em milissegundos no fim de cada volta do loop principal
#define TEMPO_ENTRE_QUADROS_MS      12
// pausa curta depois que sai um gol pro jogador ver onde a bola passou antes de reiniciar
#define PAUSA_APOS_PONTO_MS         250
// velocidade base da bolinha (quantas casas ela anda quando o ciclo e de movimento)
#define VELOCIDADE_BASE_BOLA        1
// parametros usados pra reduzir a velocidade da bolinha em ~40% sem atrasar o teclado
#define PERIODO_CADENCIA_NORMAL     5
#define FASE_CADENCIA_NORMAL_ZERO   0
#define FASE_CADENCIA_NORMAL_DOIS   2
#define FASE_CADENCIA_NORMAL_QUATRO 4
#define PERIODO_CADENCIA_ACELERADA  10
#define PERIODO_CADENCIA_TURBO      5
// intervalos de reacao da CPU em ciclos conforme a dificuldade escolhida
#define INTERVALO_REACAO_CPU_FACIL   4
#define INTERVALO_REACAO_CPU_MEDIO   2
#define INTERVALO_REACAO_CPU_DIFICIL 1
#define MARGEM_ERRO_CPU_FACIL        1
// a cada 4 rebatidas seguidas sem gol a bola entra no ritmo acelerado
#define REBATIDAS_PARA_ACELERAR     4

// valor interno que diz pro loop principal que a partida nao acabou ainda
#define RESULTADO_CONTINUAR_PARTIDA -1

// identificadores dos 3 tipos de power-ups do fator inovador
#define POWERUP_NENHUM              0
#define POWERUP_RAQUETE_GRANDE      1
#define POWERUP_BOLA_TURBO          2
#define POWERUP_ENCOLHE_RIVAL       3
#define TOTAL_TIPOS_POWERUP         3

// quantos power-ups podem ficar spawnados na quadra ao mesmo tempo
#define MAXIMO_POWERUPS_NA_QUADRA   3

// tempos em ciclos do loop pros power-ups
#define CICLOS_PARA_PRIMEIRO_POWERUP 100
#define CICLOS_PARA_PROXIMO_POWERUP  160
#define DURACAO_EFEITO_POWERUP       400
// margens pra garantir que o bloco 3x5 nasca no meio da quadra longe das raquetes e bordas
#define MARGEM_VERTICAL_POWERUP      3
#define MARGEM_HORIZONTAL_POWERUP    14
// raio de coleta acompanhando o tamanho 3x5 do bloco (1 linha pra cima/baixo, 2 colunas pros lados)
#define RAIO_COLETA_VERTICAL_POWERUP   1
#define RAIO_COLETA_HORIZONTAL_POWERUP 2

// struct que agrupa os dados de uma raquete
typedef struct {
    int linha_topo;    // linha onde comeca o pedaco mais alto da raquete
    int coluna_fixa;   // coluna fixa da raquete na quadra
    int altura_atual;  // tamanho vertical dela (muda com power-ups)
} Raquete;

// struct que guarda tudo da bolinha, incluindo velocidade_base e as duas ultimas posicoes pro rastro
typedef struct {
    int linha;                  // linha atual da bola na matriz
    int coluna;                 // coluna atual da bola na matriz
    int velocidade_base;        // variavel que define a velocidade da bolinha
    int velocidade_vertical;    // -1 sobe uma linha, +1 desce uma linha
    int velocidade_horizontal;  // -1 vai pra esquerda, +1 vai pra direita
    int linha_rastro_recente;   // posicao onde a bola estava 1 passo atras (desenha '*')
    int coluna_rastro_recente;
    int linha_rastro_antigo;    // posicao onde a bola estava 2 passos atras (desenha '.')
    int coluna_rastro_antigo;
} Bola;

// representa um unico item de power-up parado na quadra
typedef struct {
    int ativo_na_quadra; // 1 se esse slot tem um item visivel, 0 se esta livre
    int linha;           // linha central do bloco 3x5
    int coluna;          // coluna central do bloco 3x5
    int tipo;            // qual dos 3 power-ups e esse item
} ItemPowerUp;

// struct que controla os varios itens da quadra e o efeito que esta valendo no momento
typedef struct {
    ItemPowerUp itens[MAXIMO_POWERUPS_NA_QUADRA]; // permite varios power-ups ao mesmo tempo
    int ciclos_ate_proximo_item;                  // contagem regressiva pra nascer outro item

    int tipo_efeito_ativo;        // qual power-up esta fazendo efeito agora (ou POWERUP_NENHUM)
    int ciclos_restantes_efeito;  // quanto tempo falta pro efeito acabar e tudo voltar ao normal
    int jogador_dono_do_efeito;   // 1 = efeito pertence ao P1, 2 = pertence ao P2/CPU
} ControlePowerUp;

// struct principal que junta todo o estado de uma partida em um lugar so
typedef struct {
    int modo_contra_cpu;            // 1 se esta jogando contra a CPU, 0 se e 2 jogadores
    int dificuldade_ia;             // DIFICULDADE_IA_FACIL, MEDIO ou DIFICIL
    int pontos_jogador_1;           // placar do jogador da esquerda
    int pontos_jogador_2;           // placar do jogador da direita (ou CPU)
    int partida_pausada;            // 1 se apertou P pra pausar, 0 se esta rodando
    int contador_ciclos;            // conta quantas voltas o loop principal ja deu
    int bola_acelerada;             // 0 na velocidade inicial, 1 depois de atingir 4 rebatidas
    int contador_rebatidas;         // conta quantas vezes a bola bateu nas raquetes nesse ponto
    int ultimo_jogador_que_rebateu; // guarda quem tocou por ultimo pra dar o power-up pra ele

    Raquete raquete_jogador_1;
    Raquete raquete_jogador_2;
    Bola bola;
    ControlePowerUp powerup;
} EstadoPartida;

// coloca a bola de volta no centro da quadra e zera o rastro
static void reiniciar_bola_no_centro(Bola *bola, int direcao_horizontal_inicial) {
    bola->linha = TOTAL_LINHAS_TELA / 2;
    bola->coluna = TOTAL_COLUNAS_TELA / 2;

    bola->velocidade_vertical = (rand() % 2 == 0) ? 1 : -1;

    if (direcao_horizontal_inicial == 0) {
        bola->velocidade_horizontal = (rand() % 2 == 0) ? 1 : -1;
    } else {
        bola->velocidade_horizontal = direcao_horizontal_inicial;
    }

    bola->linha_rastro_recente = -1;
    bola->coluna_rastro_recente = -1;
    bola->linha_rastro_antigo = -1;
    bola->coluna_rastro_antigo = -1;
}

// prepara todos os valores iniciais quando uma partida nova comeca
static void inicializar_estado_da_partida(EstadoPartida *partida, int modo_contra_cpu,
                                          int dificuldade_ia) {
    int indice_item;

    partida->modo_contra_cpu = modo_contra_cpu;
    partida->dificuldade_ia = dificuldade_ia;
    partida->pontos_jogador_1 = 0;
    partida->pontos_jogador_2 = 0;
    partida->partida_pausada = 0;
    partida->contador_ciclos = 0;
    partida->bola_acelerada = 0;
    partida->contador_rebatidas = 0;

    partida->raquete_jogador_1.altura_atual = ALTURA_RAQUETE_PADRAO;
    partida->raquete_jogador_1.coluna_fixa = COLUNA_RAQUETE_JOGADOR_1;
    partida->raquete_jogador_1.linha_topo = (TOTAL_LINHAS_TELA - ALTURA_RAQUETE_PADRAO) / 2;

    partida->raquete_jogador_2.altura_atual = ALTURA_RAQUETE_PADRAO;
    partida->raquete_jogador_2.coluna_fixa = COLUNA_RAQUETE_JOGADOR_2;
    partida->raquete_jogador_2.linha_topo = (TOTAL_LINHAS_TELA - ALTURA_RAQUETE_PADRAO) / 2;

    for (indice_item = 0; indice_item < MAXIMO_POWERUPS_NA_QUADRA; indice_item++) {
        partida->powerup.itens[indice_item].ativo_na_quadra = 0;
        partida->powerup.itens[indice_item].linha = 0;
        partida->powerup.itens[indice_item].coluna = 0;
        partida->powerup.itens[indice_item].tipo = POWERUP_NENHUM;
    }

    partida->powerup.ciclos_ate_proximo_item = CICLOS_PARA_PRIMEIRO_POWERUP;
    partida->powerup.tipo_efeito_ativo = POWERUP_NENHUM;
    partida->powerup.ciclos_restantes_efeito = 0;
    partida->powerup.jogador_dono_do_efeito = 1;

    partida->bola.velocidade_base = VELOCIDADE_BASE_BOLA;
    reiniciar_bola_no_centro(&partida->bola, 0);

    partida->ultimo_jogador_que_rebateu = (partida->bola.velocidade_horizontal > 0) ? 1 : 2;
}

// le todas as teclas que entraram nesse quadro
static int processar_entrada_do_teclado(EstadoPartida *partida) {
    int tecla_lida;

    while ((tecla_lida = ler_tecla_pressionada()) != TECLA_NENHUMA) {
        if (tecla_lida == 'q' || tecla_lida == 'Q' || tecla_lida == TECLA_ESC) {
            return ACAO_ENCERRAR_JOGO;
        }
        if (tecla_lida == 'r' || tecla_lida == 'R') {
            return ACAO_REINICIAR_PARTIDA;
        }
        if (tecla_lida == 'p' || tecla_lida == 'P') {
            partida->partida_pausada = !partida->partida_pausada;
            continue;
        }

        if (partida->partida_pausada) {
            continue;
        }

        if (tecla_lida == 'w' || tecla_lida == 'W') {
            mover_raquete_com_limites(&partida->raquete_jogador_1.linha_topo,
                                      -PASSO_MOVIMENTO_RAQUETE,
                                      partida->raquete_jogador_1.altura_atual);
        } else if (tecla_lida == 's' || tecla_lida == 'S') {
            mover_raquete_com_limites(&partida->raquete_jogador_1.linha_topo,
                                      PASSO_MOVIMENTO_RAQUETE,
                                      partida->raquete_jogador_1.altura_atual);
        } else if (!partida->modo_contra_cpu && tecla_lida == TECLA_SETA_CIMA) {
            mover_raquete_com_limites(&partida->raquete_jogador_2.linha_topo,
                                      -PASSO_MOVIMENTO_RAQUETE,
                                      partida->raquete_jogador_2.altura_atual);
        } else if (!partida->modo_contra_cpu && tecla_lida == TECLA_SETA_BAIXO) {
            mover_raquete_com_limites(&partida->raquete_jogador_2.linha_topo,
                                      PASSO_MOVIMENTO_RAQUETE,
                                      partida->raquete_jogador_2.altura_atual);
        }
    }

    return RESULTADO_CONTINUAR_PARTIDA;
}

// controla a raquete da direita automaticamente no modo 1 Jogador respeitando o nivel da IA
static void atualizar_movimento_da_cpu(EstadoPartida *partida) {
    int intervalo_reacao = INTERVALO_REACAO_CPU_MEDIO;
    int bola_indo_para_direita = (partida->bola.velocidade_horizontal > 0);
    int linha_alvo;
    int centro_raquete_cpu;
    int margem_tolerancia = 0;

    if (!partida->modo_contra_cpu) {
        return;
    }

    if (partida->dificuldade_ia == DIFICULDADE_IA_FACIL) {
        intervalo_reacao = INTERVALO_REACAO_CPU_FACIL;
        margem_tolerancia = MARGEM_ERRO_CPU_FACIL;
        if (!bola_indo_para_direita || partida->bola.coluna < (TOTAL_COLUNAS_TELA / 2)) {
            return;
        }
    } else if (partida->dificuldade_ia == DIFICULDADE_IA_DIFICIL) {
        intervalo_reacao = INTERVALO_REACAO_CPU_DIFICIL;
    } else {
        intervalo_reacao = INTERVALO_REACAO_CPU_MEDIO;
        if (!bola_indo_para_direita) {
            return;
        }
    }

    if (partida->contador_ciclos % intervalo_reacao != 0) {
        return;
    }

    linha_alvo = bola_indo_para_direita
                     ? partida->bola.linha
                     : (TOTAL_LINHAS_TELA / 2);

    centro_raquete_cpu = partida->raquete_jogador_2.linha_topo +
                         (partida->raquete_jogador_2.altura_atual / 2);

    if (linha_alvo < centro_raquete_cpu - margem_tolerancia) {
        mover_raquete_com_limites(&partida->raquete_jogador_2.linha_topo,
                                  -PASSO_MOVIMENTO_CPU,
                                  partida->raquete_jogador_2.altura_atual);
    } else if (linha_alvo > centro_raquete_cpu + margem_tolerancia) {
        mover_raquete_com_limites(&partida->raquete_jogador_2.linha_topo,
                                  PASSO_MOVIMENTO_CPU,
                                  partida->raquete_jogador_2.altura_atual);
    }
}

// devolve as duas raquetes pro tamanho padrao de 4 linhas
static void restaurar_tamanhos_das_raquetes(EstadoPartida *partida) {
    partida->raquete_jogador_1.altura_atual = ALTURA_RAQUETE_PADRAO;
    partida->raquete_jogador_2.altura_atual = ALTURA_RAQUETE_PADRAO;

    mover_raquete_com_limites(&partida->raquete_jogador_1.linha_topo, 0,
                              partida->raquete_jogador_1.altura_atual);
    mover_raquete_com_limites(&partida->raquete_jogador_2.linha_topo, 0,
                              partida->raquete_jogador_2.altura_atual);
}

// atualiza o tempo de duracao do power-up ativo e faz nascer novos itens nos slots livres
static void atualizar_temporizadores_powerup(EstadoPartida *partida) {
    ControlePowerUp *powerup = &partida->powerup;
    int indice_item;
    int indice_livre = -1;

    if (powerup->ciclos_restantes_efeito > 0) {
        powerup->ciclos_restantes_efeito--;
        if (powerup->ciclos_restantes_efeito == 0) {
            restaurar_tamanhos_das_raquetes(partida);
            powerup->tipo_efeito_ativo = POWERUP_NENHUM;
        }
    }

    for (indice_item = 0; indice_item < MAXIMO_POWERUPS_NA_QUADRA; indice_item++) {
        if (!powerup->itens[indice_item].ativo_na_quadra) {
            indice_livre = indice_item;
            break;
        }
    }

    if (indice_livre != -1) {
        powerup->ciclos_ate_proximo_item--;
        if (powerup->ciclos_ate_proximo_item <= 0) {
            int faixa_linhas = TOTAL_LINHAS_TELA - (2 * MARGEM_VERTICAL_POWERUP);
            int faixa_colunas = TOTAL_COLUNAS_TELA - (2 * MARGEM_HORIZONTAL_POWERUP);

            powerup->itens[indice_livre].ativo_na_quadra = 1;
            powerup->itens[indice_livre].linha = MARGEM_VERTICAL_POWERUP + (rand() % faixa_linhas);
            powerup->itens[indice_livre].coluna = MARGEM_HORIZONTAL_POWERUP + (rand() % faixa_colunas);
            powerup->itens[indice_livre].tipo = 1 + (rand() % TOTAL_TIPOS_POWERUP);

            powerup->ciclos_ate_proximo_item = CICLOS_PARA_PROXIMO_POWERUP;
        }
    }
}

// percorre todos os power-ups ativos na quadra e verifica se a bola encostou em algum deles
static void verificar_coleta_de_powerup(EstadoPartida *partida) {
    ControlePowerUp *powerup = &partida->powerup;
    int indice_item;

    for (indice_item = 0; indice_item < MAXIMO_POWERUPS_NA_QUADRA; indice_item++) {
        ItemPowerUp *item = &powerup->itens[indice_item];

        if (!item->ativo_na_quadra) {
            continue;
        }

        int distancia_vertical = abs(partida->bola.linha - item->linha);
        int distancia_horizontal = abs(partida->bola.coluna - item->coluna);

        if (distancia_vertical <= RAIO_COLETA_VERTICAL_POWERUP &&
            distancia_horizontal <= RAIO_COLETA_HORIZONTAL_POWERUP) {
            restaurar_tamanhos_das_raquetes(partida);

            powerup->tipo_efeito_ativo = item->tipo;
            powerup->jogador_dono_do_efeito = partida->ultimo_jogador_que_rebateu;
            powerup->ciclos_restantes_efeito = DURACAO_EFEITO_POWERUP;

            if (powerup->tipo_efeito_ativo == POWERUP_RAQUETE_GRANDE) {
                if (powerup->jogador_dono_do_efeito == 1) {
                    partida->raquete_jogador_1.altura_atual = ALTURA_RAQUETE_AUMENTADA;
                } else {
                    partida->raquete_jogador_2.altura_atual = ALTURA_RAQUETE_AUMENTADA;
                }
            } else if (powerup->tipo_efeito_ativo == POWERUP_ENCOLHE_RIVAL) {
                if (powerup->jogador_dono_do_efeito == 1) {
                    partida->raquete_jogador_2.altura_atual = ALTURA_RAQUETE_REDUZIDA;
                } else {
                    partida->raquete_jogador_1.altura_atual = ALTURA_RAQUETE_REDUZIDA;
                }
            }

            mover_raquete_com_limites(&partida->raquete_jogador_1.linha_topo, 0,
                                      partida->raquete_jogador_1.altura_atual);
            mover_raquete_com_limites(&partida->raquete_jogador_2.linha_topo, 0,
                                      partida->raquete_jogador_2.altura_atual);

            item->ativo_na_quadra = 0;
            break;
        }
    }
}

// registra quem bateu na bola e liga a aceleracao quando chegar em 4 rebatidas
static void registrar_rebatida_e_acelerar(EstadoPartida *partida, int numero_jogador) {
    partida->ultimo_jogador_que_rebateu = numero_jogador;
    partida->contador_rebatidas++;

    if (partida->contador_rebatidas >= REBATIDAS_PARA_ACELERAR) {
        partida->bola_acelerada = 1;
    }
}

// movimenta a bolinha, resolve colisoes com bordas/raquetes e checa se alguem fez ponto
static int atualizar_fisica_e_pontuacao(EstadoPartida *partida) {
    Bola *bola = &partida->bola;
    Raquete *raquete_esquerda = &partida->raquete_jogador_1;
    Raquete *raquete_direita = &partida->raquete_jogador_2;
    int total_passos_neste_ciclo;
    int passo_atual;

    // aplica cadencia reduzida em ~40% mantendo o loop leve pro teclado responder rapido
    if (partida->powerup.tipo_efeito_ativo == POWERUP_BOLA_TURBO) {
        int passo_extra = (partida->contador_ciclos % PERIODO_CADENCIA_TURBO == 0) ? 1 : 0;
        total_passos_neste_ciclo = bola->velocidade_base + passo_extra;
    } else if (partida->bola_acelerada) {
        total_passos_neste_ciclo =
            (partida->contador_ciclos % PERIODO_CADENCIA_ACELERADA != 0)
                ? bola->velocidade_base
                : 0;
    } else {
        int fase_cadencia = partida->contador_ciclos % PERIODO_CADENCIA_NORMAL;
        int ciclo_de_movimento = (fase_cadencia == FASE_CADENCIA_NORMAL_ZERO ||
                                  fase_cadencia == FASE_CADENCIA_NORMAL_DOIS ||
                                  fase_cadencia == FASE_CADENCIA_NORMAL_QUATRO);
        total_passos_neste_ciclo = ciclo_de_movimento ? bola->velocidade_base : 0;
    }

    for (passo_atual = 0; passo_atual < total_passos_neste_ciclo; passo_atual++) {
        bola->linha_rastro_antigo = bola->linha_rastro_recente;
        bola->coluna_rastro_antigo = bola->coluna_rastro_recente;
        bola->linha_rastro_recente = bola->linha;
        bola->coluna_rastro_recente = bola->coluna;

        bola->linha += bola->velocidade_vertical;
        bola->coluna += bola->velocidade_horizontal;

        verificar_coleta_de_powerup(partida);

        if (bola->linha <= 1) {
            bola->linha = 1;
            bola->velocidade_vertical = 1;
        } else if (bola->linha >= TOTAL_LINHAS_TELA - 2) {
            bola->linha = TOTAL_LINHAS_TELA - 2;
            bola->velocidade_vertical = -1;
        }

        if (bola->velocidade_horizontal < 0 &&
            bola->coluna == raquete_esquerda->coluna_fixa + 1 &&
            bola->linha >= raquete_esquerda->linha_topo &&
            bola->linha < raquete_esquerda->linha_topo + raquete_esquerda->altura_atual) {
            bola->velocidade_horizontal = 1;
            bola->velocidade_vertical =
                (bola->linha < raquete_esquerda->linha_topo + raquete_esquerda->altura_atual / 2)
                    ? -1
                    : 1;
            registrar_rebatida_e_acelerar(partida, 1);
        }

        if (bola->velocidade_horizontal > 0 &&
            bola->coluna == raquete_direita->coluna_fixa - 1 &&
            bola->linha >= raquete_direita->linha_topo &&
            bola->linha < raquete_direita->linha_topo + raquete_direita->altura_atual) {
            bola->velocidade_horizontal = -1;
            bola->velocidade_vertical =
                (bola->linha < raquete_direita->linha_topo + raquete_direita->altura_atual / 2)
                    ? -1
                    : 1;
            registrar_rebatida_e_acelerar(partida, 2);
        }

        if (bola->coluna <= 1) {
            partida->pontos_jogador_2++;
            partida->contador_rebatidas = 0;
            partida->bola_acelerada = 0;

            if (partida->pontos_jogador_2 >= PONTOS_PARA_VITORIA) {
                return exibir_tela_fim_de_partida(2, partida->pontos_jogador_1,
                                                  partida->pontos_jogador_2,
                                                  partida->modo_contra_cpu);
            }

            reiniciar_bola_no_centro(bola, 1);
            partida->ultimo_jogador_que_rebateu = 1;
            pausar_execucao_ms(PAUSA_APOS_PONTO_MS);
            return RESULTADO_CONTINUAR_PARTIDA;
        } else if (bola->coluna >= TOTAL_COLUNAS_TELA - 2) {
            partida->pontos_jogador_1++;
            partida->contador_rebatidas = 0;
            partida->bola_acelerada = 0;

            if (partida->pontos_jogador_1 >= PONTOS_PARA_VITORIA) {
                return exibir_tela_fim_de_partida(1, partida->pontos_jogador_1,
                                                  partida->pontos_jogador_2,
                                                  partida->modo_contra_cpu);
            }

            reiniciar_bola_no_centro(bola, -1);
            partida->ultimo_jogador_que_rebateu = 2;
            pausar_execucao_ms(PAUSA_APOS_PONTO_MS);
            return RESULTADO_CONTINUAR_PARTIDA;
        }
    }

    return RESULTADO_CONTINUAR_PARTIDA;
}

// monta o texto curto que aparece na borda inferior dizendo qual power-up esta ativo
static void formatar_status_powerup(const EstadoPartida *partida, char *destino_texto) {
    const ControlePowerUp *powerup = &partida->powerup;
    const char *nome_dono = (powerup->jogador_dono_do_efeito == 1)
                                ? "P1"
                                : (partida->modo_contra_cpu ? "CPU" : "P2");

    if (powerup->tipo_efeito_ativo == POWERUP_RAQUETE_GRANDE) {
        sprintf(destino_texto, "[+] Raquete+ (%s)", nome_dono);
    } else if (powerup->tipo_efeito_ativo == POWERUP_BOLA_TURBO) {
        sprintf(destino_texto, "[!] Turbo");
    } else if (powerup->tipo_efeito_ativo == POWERUP_ENCOLHE_RIVAL) {
        sprintf(destino_texto, "[-] Rival- (%s)", nome_dono);
    } else {
        sprintf(destino_texto, "[+]Raq [!]Turbo [-]Rival");
    }
}

// remonta toda a matriz do quadro atual e imprime
static void desenhar_quadro_da_partida(const EstadoPartida *partida) {
    char texto_status_hud[64];
    int indice_item;
    int modo_turbo_ativo = (partida->powerup.tipo_efeito_ativo == POWERUP_BOLA_TURBO);
    int cor_atual_bola = modo_turbo_ativo ? COR_MODO_TURBO : COR_BOLA_NORMAL;
    int cor_rastro_antigo = modo_turbo_ativo ? COR_MODO_TURBO : COR_TEXTO_PADRAO;

    limpar_matriz_tela();
    desenhar_borda_arena(1);

    desenhar_placar_no_topo(partida->pontos_jogador_1,
                            partida->pontos_jogador_2,
                            partida->modo_contra_cpu,
                            partida->dificuldade_ia,
                            PONTOS_PARA_VITORIA);
    formatar_status_powerup(partida, texto_status_hud);
    desenhar_barra_status_powerup(texto_status_hud);

    for (indice_item = 0; indice_item < MAXIMO_POWERUPS_NA_QUADRA; indice_item++) {
        const ItemPowerUp *item = &partida->powerup.itens[indice_item];

        if (!item->ativo_na_quadra) {
            continue;
        }

        char simbolo_item = '-';
        int cor_item = COR_DESTAQUE_MENU;

        if (item->tipo == POWERUP_RAQUETE_GRANDE) {
            simbolo_item = '+';
            cor_item = COR_JOGADOR_1;
        } else if (item->tipo == POWERUP_BOLA_TURBO) {
            simbolo_item = '!';
            cor_item = COR_MODO_TURBO;
        }

        desenhar_item_powerup(item->linha, item->coluna, simbolo_item, cor_item);
    }

    desenhar_raquete_vertical(partida->raquete_jogador_1.linha_topo,
                              partida->raquete_jogador_1.coluna_fixa,
                              partida->raquete_jogador_1.altura_atual,
                              '#', COR_JOGADOR_1);
    desenhar_raquete_vertical(partida->raquete_jogador_2.linha_topo,
                              partida->raquete_jogador_2.coluna_fixa,
                              partida->raquete_jogador_2.altura_atual,
                              '#', COR_JOGADOR_2);

    if (partida->bola.linha_rastro_antigo > 0) {
        desenhar_elemento_bola(partida->bola.linha_rastro_antigo,
                               partida->bola.coluna_rastro_antigo,
                               '.', cor_rastro_antigo);
    }
    if (partida->bola.linha_rastro_recente > 0) {
        desenhar_elemento_bola(partida->bola.linha_rastro_recente,
                               partida->bola.coluna_rastro_recente,
                               '*', cor_atual_bola);
    }
    desenhar_elemento_bola(partida->bola.linha,
                           partida->bola.coluna,
                           'O', cor_atual_bola);

    if (partida->partida_pausada) {
        desenhar_texto_centralizado(TOTAL_LINHAS_TELA / 2,
                                    " PAUSADO (P para voltar) ",
                                    COR_DESTAQUE_MENU);
    }

    renderizar_matriz_na_tela();
}

// executa o game loop completo de uma partida ate ela terminar, reiniciar ou sair
static int executar_partida(int modo_contra_cpu, int dificuldade_ia) {
    EstadoPartida partida;
    int resultado_acao;

    inicializar_estado_da_partida(&partida, modo_contra_cpu, dificuldade_ia);
    configurar_leitura_nao_bloqueante(1);

    while (1) {
        resultado_acao = processar_entrada_do_teclado(&partida);
        if (resultado_acao != RESULTADO_CONTINUAR_PARTIDA) {
            return resultado_acao;
        }

        if (!partida.partida_pausada) {
            partida.contador_ciclos++;
            atualizar_temporizadores_powerup(&partida);
            atualizar_movimento_da_cpu(&partida);

            resultado_acao = atualizar_fisica_e_pontuacao(&partida);
            if (resultado_acao != RESULTADO_CONTINUAR_PARTIDA) {
                return resultado_acao;
            }
        }

        desenhar_quadro_da_partida(&partida);
        pausar_execucao_ms(TEMPO_ENTRE_QUADROS_MS);
    }
}

int main(void) {
    int opcao_escolhida_no_menu;
    int acao_pos_partida;

    srand((unsigned int)time(NULL));
    iniciar_tela();

    while (1) {
        int modo_contra_cpu;
        int dificuldade_ia = DIFICULDADE_IA_MEDIO;

        opcao_escolhida_no_menu = exibir_menu_inicial();

        if (opcao_escolhida_no_menu == OPCAO_MENU_SAIR) {
            break;
        }

        modo_contra_cpu = (opcao_escolhida_no_menu == OPCAO_MENU_UM_JOGADOR);

        if (modo_contra_cpu) {
            dificuldade_ia = exibir_menu_dificuldade_ia();
            if (dificuldade_ia == DIFICULDADE_IA_SAIR) {
                break;
            }
            if (dificuldade_ia == DIFICULDADE_IA_VOLTAR) {
                continue;
            }
        }

        do {
            acao_pos_partida = executar_partida(modo_contra_cpu, dificuldade_ia);
        } while (acao_pos_partida == ACAO_REINICIAR_PARTIDA);

        if (acao_pos_partida == ACAO_ENCERRAR_JOGO) {
            break;
        }
    }

    encerrar_tela();
    return 0;
}
