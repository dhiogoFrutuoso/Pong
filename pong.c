#include <stdio.h>   // sprintf
#include <stdlib.h>  // rand, srand, abs
#include <time.h>    // time (usado pra gerar semente aleatoria no srand)
#include "bibtela.h" // nossa biblioteca de tela e teclado

// tamanhos possiveis das raquetes (normal, quando pega [+] ou carta, e quando leva [-])
#define ALTURA_RAQUETE_PADRAO            4
#define ALTURA_RAQUETE_AUMENTADA         7
#define ALTURA_RAQUETE_REDUZIDA          2
// quantas linhas a raquete do jogador anda cada vez que aperta a tecla
#define PASSO_MOVIMENTO_RAQUETE          2
// quantas linhas a raquete da CPU anda por reacao (1 pra nao tremer ao tentar alinhar)
#define PASSO_MOVIMENTO_CPU              1
// colunas fixas onde cada raquete e cada escudo ficam posicionados dentro da quadra
#define COLUNA_ESCUDO_JOGADOR_1          (COLUNA_INICIO_QUADRA + 1)
#define COLUNA_RAQUETE_JOGADOR_1         (COLUNA_INICIO_QUADRA + 2)
#define COLUNA_RAQUETE_JOGADOR_2         (COLUNA_FIM_QUADRA - 2)
#define COLUNA_ESCUDO_JOGADOR_2          (COLUNA_FIM_QUADRA - 1)

// identificadores numericos dos dois lados da quadra
#define NUMERO_JOGADOR_1                 1
#define NUMERO_JOGADOR_2                 2

// quantos pontos precisa fazer pra ganhar a partida
#define PONTOS_PARA_VITORIA              5
// pausa em milissegundos no fim de cada volta do loop principal
#define TEMPO_ENTRE_QUADROS_MS           12
// quantos ciclos cabem em 1 segundo aproximado (1000 / 12 = 83 ciclos)
#define CICLOS_POR_SEGUNDO               83
// pausa curta depois que sai um gol pro jogador ver onde a bola passou antes de reiniciar
#define PAUSA_APOS_PONTO_MS              250
// velocidade base da bolinha (quantas casas ela anda quando o ciclo e de movimento)
#define VELOCIDADE_BASE_BOLA             1
// parametros usados pra reduzir a velocidade da bolinha em ~40% sem atrasar o teclado
#define PERIODO_CADENCIA_NORMAL          5
#define FASE_CADENCIA_NORMAL_ZERO        0
#define FASE_CADENCIA_NORMAL_DOIS        2
#define FASE_CADENCIA_NORMAL_QUATRO      4
#define PERIODO_CADENCIA_ACELERADA       10
#define PERIODO_CADENCIA_TURBO           5
// a cada 4 rebatidas seguidas sem gol a bola entra no ritmo acelerado
#define REBATIDAS_PARA_ACELERAR          4

// intervalos de reacao da CPU em ciclos conforme a dificuldade escolhida
#define INTERVALO_REACAO_CPU_FACIL       4
#define INTERVALO_REACAO_CPU_MEDIO       2
#define INTERVALO_REACAO_CPU_DIFICIL     1
#define MARGEM_ERRO_CPU_FACIL            1
#define INTERVALO_DECISAO_CARTA_FACIL    60
#define CHANCE_USAR_CARTA_FACIL          4
#define INTERVALO_DECISAO_CARTA_MEDIO    25
#define DISTANCIA_PERIGO_GOL_CPU         12
#define DISTANCIA_MINIMA_ESCUDO_MEDIO    2

// valor interno que diz pro loop principal que a partida nao acabou ainda
#define RESULTADO_CONTINUAR_PARTIDA      -1

// identificadores dos 3 tipos de power-ups que nascem no meio da quadra
#define POWERUP_NENHUM                   0
#define POWERUP_RAQUETE_GRANDE           1
#define POWERUP_BOLA_TURBO               2
#define POWERUP_ENCOLHE_RIVAL            3
#define TOTAL_TIPOS_POWERUP              3

// quantos power-ups podem ficar visiveis na quadra ao mesmo tempo
#define MAXIMO_POWERUPS_NA_QUADRA        3

// tempos em ciclos do loop pros power-ups da quadra
#define CICLOS_PARA_PRIMEIRO_POWERUP     100
#define CICLOS_PARA_PROXIMO_POWERUP      160
#define DURACAO_EFEITO_POWERUP           400
// margens pra garantir que o bloco 3x5 nasca no meio da quadra longe das raquetes e bordas
#define MARGEM_VERTICAL_POWERUP          3
#define MARGEM_HORIZONTAL_POWERUP        10
// raio de coleta acompanhando o tamanho 3x5 do bloco (1 linha pra cima/baixo, 2 colunas pros lados)
#define RAIO_COLETA_VERTICAL_POWERUP     1
#define RAIO_COLETA_HORIZONTAL_POWERUP   2

// definicoes do sistema de cartas de habilidade (3 cartas fora da quadra para cada lado)
#define QUANTIDADE_CARTAS_POR_JOGADOR    3
#define INDICE_CARTA_RAQUETE             0
#define INDICE_CARTA_CONGELAR            1
#define INDICE_CARTA_ESCUDO              2

#define CARTA_RAQUETE_GRANDE             1
#define CARTA_CONGELAR_RIVAL             2
#define CARTA_ESCUDO_DEFENSIVO           3

// cooldown inicial no comeco da partida pra evitar que jogador ou IA disparem todas as cartas juntas
#define COOLDOWN_INICIAL_CARTA_RAQUETE   (3 * CICLOS_POR_SEGUNDO)
#define COOLDOWN_INICIAL_CARTA_CONGELAR  (5 * CICLOS_POR_SEGUNDO)
#define COOLDOWN_INICIAL_CARTA_ESCUDO    (7 * CICLOS_POR_SEGUNDO)

// tempo de recarga depois de usar cada carta
#define COOLDOWN_USO_CARTA_RAQUETE       (8 * CICLOS_POR_SEGUNDO)
#define COOLDOWN_USO_CARTA_CONGELAR      (10 * CICLOS_POR_SEGUNDO)
#define COOLDOWN_USO_CARTA_ESCUDO        (12 * CICLOS_POR_SEGUNDO)

// duracao do efeito de cada carta quando ativada
#define DURACAO_CARTA_RAQUETE            (4 * CICLOS_POR_SEGUNDO)
#define DURACAO_CARTA_CONGELAR           (2 * CICLOS_POR_SEGUNDO)
#define DURACAO_CARTA_ESCUDO             (5 * CICLOS_POR_SEGUNDO)

// teclas numericas de ativacao das cartas para Jogador 1 (esquerda) e Jogador 2 (direita)
#define TECLA_JOGADOR_1_CARTA_1          '1'
#define TECLA_JOGADOR_1_CARTA_2          '2'
#define TECLA_JOGADOR_1_CARTA_3          '3'
#define TECLA_JOGADOR_2_CARTA_1          '7'
#define TECLA_JOGADOR_2_CARTA_2          '8'
#define TECLA_JOGADOR_2_CARTA_3          '9'

// linhas fixas onde desenha as 3 cartas nos paineis fora da quadra e o texto de dica embaixo
#define LINHA_CABECALHO_PAINEL           0
#define LINHA_TOPO_PRIMEIRA_CARTA        2
#define ESPACAMENTO_VERTICAL_CARTAS      5
#define LINHA_DICA_TECLAS_PAINEL         17
#define LINHA_ALERTA_ESTADO_PAINEL       18
#define LINHA_ESCUDO_ATIVO_PAINEL        19
#define TAMANHO_BUFFER_STATUS            64

// simbolos visuais usados nas raquetes e nos escudos de defesa
#define SIMBOLO_RAQUETE_NORMAL           '#'
#define SIMBOLO_RAQUETE_CONGELADA        '~'
#define SIMBOLO_ESCUDO_ESQUERDA          '['
#define SIMBOLO_ESCUDO_DIREITA           ']'

typedef struct {
    int linha_topo;
    int coluna_fixa;
    int altura_atual;
} Raquete;

typedef struct {
    int linha;
    int coluna;
    int velocidade_base;
    int velocidade_vertical;
    int velocidade_horizontal;
    int linha_rastro_recente;
    int coluna_rastro_recente;
    int linha_rastro_antigo;
    int coluna_rastro_antigo;
} Bola;

typedef struct {
    int ativo_na_quadra;
    int linha;
    int coluna;
    int tipo;
} ItemPowerUp;

typedef struct {
    ItemPowerUp itens[MAXIMO_POWERUPS_NA_QUADRA];
    int ciclos_ate_proximo_item;
    int tipo_efeito_ativo;
    int ciclos_restantes_efeito;
    int jogador_dono_do_efeito;
} ControlePowerUp;

typedef struct {
    int tipo_habilidade;
    int ciclos_recarga_restantes;
    int ciclos_efeito_restantes;
} CartaHabilidade;

typedef struct {
    CartaHabilidade cartas[QUANTIDADE_CARTAS_POR_JOGADOR];
    int ciclos_congelado;
    int ciclos_escudo_ativo;
    int ciclos_raquete_grande_carta;
} EstadoHabilidadesJogador;

typedef struct {
    int modo_contra_cpu;
    int dificuldade_ia;
    int pontos_jogador_1;
    int pontos_jogador_2;
    int partida_pausada;
    int contador_ciclos;
    int bola_acelerada;
    int contador_rebatidas;
    int ultimo_jogador_que_rebateu;

    Raquete raquete_jogador_1;
    Raquete raquete_jogador_2;
    Bola bola;
    ControlePowerUp powerup;
    EstadoHabilidadesJogador habilidades_jogador_1;
    EstadoHabilidadesJogador habilidades_jogador_2;
} EstadoPartida;

static EstadoHabilidadesJogador *obter_habilidades_jogador(EstadoPartida *partida,
                                                           int numero_jogador) {
    if (numero_jogador == NUMERO_JOGADOR_1) {
        return &partida->habilidades_jogador_1;
    }
    return &partida->habilidades_jogador_2;
}

static void atualizar_alturas_das_raquetes(EstadoPartida *partida) {
    int altura_jogador_1 = ALTURA_RAQUETE_PADRAO;
    int altura_jogador_2 = ALTURA_RAQUETE_PADRAO;
    const ControlePowerUp *powerup = &partida->powerup;

    if (powerup->tipo_efeito_ativo == POWERUP_ENCOLHE_RIVAL) {
        if (powerup->jogador_dono_do_efeito == NUMERO_JOGADOR_1) {
            altura_jogador_2 = ALTURA_RAQUETE_REDUZIDA;
        } else {
            altura_jogador_1 = ALTURA_RAQUETE_REDUZIDA;
        }
    }

    if ((powerup->tipo_efeito_ativo == POWERUP_RAQUETE_GRANDE &&
         powerup->jogador_dono_do_efeito == NUMERO_JOGADOR_1) ||
        partida->habilidades_jogador_1.ciclos_raquete_grande_carta > 0) {
        altura_jogador_1 = ALTURA_RAQUETE_AUMENTADA;
    }

    if ((powerup->tipo_efeito_ativo == POWERUP_RAQUETE_GRANDE &&
         powerup->jogador_dono_do_efeito == NUMERO_JOGADOR_2) ||
        partida->habilidades_jogador_2.ciclos_raquete_grande_carta > 0) {
        altura_jogador_2 = ALTURA_RAQUETE_AUMENTADA;
    }

    partida->raquete_jogador_1.altura_atual = altura_jogador_1;
    partida->raquete_jogador_2.altura_atual = altura_jogador_2;

    mover_raquete_com_limites(&partida->raquete_jogador_1.linha_topo, 0,
                              partida->raquete_jogador_1.altura_atual);
    mover_raquete_com_limites(&partida->raquete_jogador_2.linha_topo, 0,
                              partida->raquete_jogador_2.altura_atual);
}

static void inicializar_cartas_jogador(EstadoHabilidadesJogador *habilidades) {
    habilidades->cartas[INDICE_CARTA_RAQUETE].tipo_habilidade = CARTA_RAQUETE_GRANDE;
    habilidades->cartas[INDICE_CARTA_RAQUETE].ciclos_recarga_restantes = COOLDOWN_INICIAL_CARTA_RAQUETE;
    habilidades->cartas[INDICE_CARTA_RAQUETE].ciclos_efeito_restantes = 0;

    habilidades->cartas[INDICE_CARTA_CONGELAR].tipo_habilidade = CARTA_CONGELAR_RIVAL;
    habilidades->cartas[INDICE_CARTA_CONGELAR].ciclos_recarga_restantes = COOLDOWN_INICIAL_CARTA_CONGELAR;
    habilidades->cartas[INDICE_CARTA_CONGELAR].ciclos_efeito_restantes = 0;

    habilidades->cartas[INDICE_CARTA_ESCUDO].tipo_habilidade = CARTA_ESCUDO_DEFENSIVO;
    habilidades->cartas[INDICE_CARTA_ESCUDO].ciclos_recarga_restantes = COOLDOWN_INICIAL_CARTA_ESCUDO;
    habilidades->cartas[INDICE_CARTA_ESCUDO].ciclos_efeito_restantes = 0;

    habilidades->ciclos_congelado = 0;
    habilidades->ciclos_escudo_ativo = 0;
    habilidades->ciclos_raquete_grande_carta = 0;
}

static void reiniciar_bola_no_centro(Bola *bola, int direcao_horizontal_inicial) {
    bola->linha = TOTAL_LINHAS_TELA / 2;
    bola->coluna = COLUNA_CENTRAL_QUADRA;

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
    partida->powerup.jogador_dono_do_efeito = NUMERO_JOGADOR_1;

    inicializar_cartas_jogador(&partida->habilidades_jogador_1);
    inicializar_cartas_jogador(&partida->habilidades_jogador_2);

    partida->bola.velocidade_base = VELOCIDADE_BASE_BOLA;
    reiniciar_bola_no_centro(&partida->bola, 0);

    partida->ultimo_jogador_que_rebateu =
        (partida->bola.velocidade_horizontal > 0) ? NUMERO_JOGADOR_1 : NUMERO_JOGADOR_2;
}

static int ativar_carta_habilidade(EstadoPartida *partida, int numero_jogador, int indice_carta) {
    EstadoHabilidadesJogador *habilidades_dono;
    EstadoHabilidadesJogador *habilidades_adversario;
    CartaHabilidade *carta_escolhida;
    int numero_adversario;

    if (indice_carta < 0 || indice_carta >= QUANTIDADE_CARTAS_POR_JOGADOR) {
        return 0;
    }

    numero_adversario = (numero_jogador == NUMERO_JOGADOR_1)
                            ? NUMERO_JOGADOR_2
                            : NUMERO_JOGADOR_1;
    habilidades_dono = obter_habilidades_jogador(partida, numero_jogador);
    habilidades_adversario = obter_habilidades_jogador(partida, numero_adversario);
    carta_escolhida = &habilidades_dono->cartas[indice_carta];

    if (carta_escolhida->ciclos_recarga_restantes > 0) {
        return 0;
    }

    if (carta_escolhida->tipo_habilidade == CARTA_RAQUETE_GRANDE) {
        carta_escolhida->ciclos_recarga_restantes = COOLDOWN_USO_CARTA_RAQUETE;
        carta_escolhida->ciclos_efeito_restantes = DURACAO_CARTA_RAQUETE;
        habilidades_dono->ciclos_raquete_grande_carta = DURACAO_CARTA_RAQUETE;
        atualizar_alturas_das_raquetes(partida);
    } else if (carta_escolhida->tipo_habilidade == CARTA_CONGELAR_RIVAL) {
        carta_escolhida->ciclos_recarga_restantes = COOLDOWN_USO_CARTA_CONGELAR;
        carta_escolhida->ciclos_efeito_restantes = DURACAO_CARTA_CONGELAR;
        habilidades_adversario->ciclos_congelado = DURACAO_CARTA_CONGELAR;
    } else if (carta_escolhida->tipo_habilidade == CARTA_ESCUDO_DEFENSIVO) {
        carta_escolhida->ciclos_recarga_restantes = COOLDOWN_USO_CARTA_ESCUDO;
        carta_escolhida->ciclos_efeito_restantes = DURACAO_CARTA_ESCUDO;
        habilidades_dono->ciclos_escudo_ativo = DURACAO_CARTA_ESCUDO;
    }

    return 1;
}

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

        if ((tecla_lida == 'w' || tecla_lida == 'W') &&
            partida->habilidades_jogador_1.ciclos_congelado == 0) {
            mover_raquete_com_limites(&partida->raquete_jogador_1.linha_topo,
                                      -PASSO_MOVIMENTO_RAQUETE,
                                      partida->raquete_jogador_1.altura_atual);
        } else if ((tecla_lida == 's' || tecla_lida == 'S') &&
                   partida->habilidades_jogador_1.ciclos_congelado == 0) {
            mover_raquete_com_limites(&partida->raquete_jogador_1.linha_topo,
                                      PASSO_MOVIMENTO_RAQUETE,
                                      partida->raquete_jogador_1.altura_atual);
        } else if (tecla_lida == TECLA_JOGADOR_1_CARTA_1) {
            ativar_carta_habilidade(partida, NUMERO_JOGADOR_1, INDICE_CARTA_RAQUETE);
        } else if (tecla_lida == TECLA_JOGADOR_1_CARTA_2) {
            ativar_carta_habilidade(partida, NUMERO_JOGADOR_1, INDICE_CARTA_CONGELAR);
        } else if (tecla_lida == TECLA_JOGADOR_1_CARTA_3) {
            ativar_carta_habilidade(partida, NUMERO_JOGADOR_1, INDICE_CARTA_ESCUDO);
        } else if (!partida->modo_contra_cpu && tecla_lida == TECLA_SETA_CIMA &&
                   partida->habilidades_jogador_2.ciclos_congelado == 0) {
            mover_raquete_com_limites(&partida->raquete_jogador_2.linha_topo,
                                      -PASSO_MOVIMENTO_RAQUETE,
                                      partida->raquete_jogador_2.altura_atual);
        } else if (!partida->modo_contra_cpu && tecla_lida == TECLA_SETA_BAIXO &&
                   partida->habilidades_jogador_2.ciclos_congelado == 0) {
            mover_raquete_com_limites(&partida->raquete_jogador_2.linha_topo,
                                      PASSO_MOVIMENTO_RAQUETE,
                                      partida->raquete_jogador_2.altura_atual);
        } else if (!partida->modo_contra_cpu && tecla_lida == TECLA_JOGADOR_2_CARTA_1) {
            ativar_carta_habilidade(partida, NUMERO_JOGADOR_2, INDICE_CARTA_RAQUETE);
        } else if (!partida->modo_contra_cpu && tecla_lida == TECLA_JOGADOR_2_CARTA_2) {
            ativar_carta_habilidade(partida, NUMERO_JOGADOR_2, INDICE_CARTA_CONGELAR);
        } else if (!partida->modo_contra_cpu && tecla_lida == TECLA_JOGADOR_2_CARTA_3) {
            ativar_carta_habilidade(partida, NUMERO_JOGADOR_2, INDICE_CARTA_ESCUDO);
        }
    }

    return RESULTADO_CONTINUAR_PARTIDA;
}

static void atualizar_temporizadores_habilidades_jogador(EstadoPartida *partida,
                                                         EstadoHabilidadesJogador *habilidades) {
    int indice_carta;

    for (indice_carta = 0; indice_carta < QUANTIDADE_CARTAS_POR_JOGADOR; indice_carta++) {
        if (habilidades->cartas[indice_carta].ciclos_recarga_restantes > 0) {
            habilidades->cartas[indice_carta].ciclos_recarga_restantes--;
        }
        if (habilidades->cartas[indice_carta].ciclos_efeito_restantes > 0) {
            habilidades->cartas[indice_carta].ciclos_efeito_restantes--;
        }
    }

    if (habilidades->ciclos_congelado > 0) {
        habilidades->ciclos_congelado--;
    }

    if (habilidades->ciclos_escudo_ativo > 0) {
        habilidades->ciclos_escudo_ativo--;
    }

    if (habilidades->ciclos_raquete_grande_carta > 0) {
        habilidades->ciclos_raquete_grande_carta--;
        if (habilidades->ciclos_raquete_grande_carta == 0) {
            atualizar_alturas_das_raquetes(partida);
        }
    }
}

static void decidir_uso_cartas_cpu(EstadoPartida *partida) {
    const EstadoHabilidadesJogador *habilidades_cpu = &partida->habilidades_jogador_2;
    const Bola *bola = &partida->bola;
    const Raquete *raquete_cpu = &partida->raquete_jogador_2;
    int bola_indo_para_direita = (bola->velocidade_horizontal > 0);
    int bola_fora_da_raquete_cpu = (bola->linha < raquete_cpu->linha_topo ||
                                    bola->linha >= raquete_cpu->linha_topo + raquete_cpu->altura_atual);

    if (!partida->modo_contra_cpu) {
        return;
    }

    if (partida->dificuldade_ia == DIFICULDADE_IA_FACIL) {
        if (partida->contador_ciclos % INTERVALO_DECISAO_CARTA_FACIL != 0) {
            return;
        }
        if ((rand() % CHANCE_USAR_CARTA_FACIL) == 0) {
            int indice_sorteado = rand() % QUANTIDADE_CARTAS_POR_JOGADOR;
            ativar_carta_habilidade(partida, NUMERO_JOGADOR_2, indice_sorteado);
        }
        return;
    }

    if (partida->dificuldade_ia == DIFICULDADE_IA_MEDIO) {
        int centro_raquete_cpu = raquete_cpu->linha_topo + (raquete_cpu->altura_atual / 2);
        int distancia_vertical = abs(bola->linha - centro_raquete_cpu);

        if (partida->contador_ciclos % INTERVALO_DECISAO_CARTA_MEDIO != 0) {
            return;
        }

        if (bola_indo_para_direita && bola->coluna >= COLUNA_CENTRAL_QUADRA &&
            distancia_vertical >= DISTANCIA_MINIMA_ESCUDO_MEDIO &&
            habilidades_cpu->cartas[INDICE_CARTA_ESCUDO].ciclos_recarga_restantes == 0) {
            ativar_carta_habilidade(partida, NUMERO_JOGADOR_2, INDICE_CARTA_ESCUDO);
        } else if (!bola_indo_para_direita && bola->coluna <= COLUNA_CENTRAL_QUADRA &&
                   habilidades_cpu->cartas[INDICE_CARTA_CONGELAR].ciclos_recarga_restantes == 0) {
            ativar_carta_habilidade(partida, NUMERO_JOGADOR_2, INDICE_CARTA_CONGELAR);
        } else if (bola_indo_para_direita &&
                   habilidades_cpu->cartas[INDICE_CARTA_RAQUETE].ciclos_recarga_restantes == 0) {
            ativar_carta_habilidade(partida, NUMERO_JOGADOR_2, INDICE_CARTA_RAQUETE);
        }
        return;
    }

    if (bola_indo_para_direita &&
        bola->coluna >= (COLUNA_FIM_QUADRA - DISTANCIA_PERIGO_GOL_CPU) &&
        bola_fora_da_raquete_cpu &&
        habilidades_cpu->cartas[INDICE_CARTA_ESCUDO].ciclos_recarga_restantes == 0) {
        ativar_carta_habilidade(partida, NUMERO_JOGADOR_2, INDICE_CARTA_ESCUDO);
    }

    if (!bola_indo_para_direita &&
        bola->coluna <= COLUNA_CENTRAL_QUADRA &&
        habilidades_cpu->cartas[INDICE_CARTA_CONGELAR].ciclos_recarga_restantes == 0) {
        ativar_carta_habilidade(partida, NUMERO_JOGADOR_2, INDICE_CARTA_CONGELAR);
    }

    if (bola_indo_para_direita &&
        bola->coluna >= COLUNA_CENTRAL_QUADRA &&
        habilidades_cpu->cartas[INDICE_CARTA_RAQUETE].ciclos_recarga_restantes == 0) {
        ativar_carta_habilidade(partida, NUMERO_JOGADOR_2, INDICE_CARTA_RAQUETE);
    }
}

static void atualizar_movimento_da_cpu(EstadoPartida *partida) {
    int intervalo_reacao = INTERVALO_REACAO_CPU_MEDIO;
    int bola_indo_para_direita = (partida->bola.velocidade_horizontal > 0);
    int linha_alvo;
    int centro_raquete_cpu;
    int margem_tolerancia = 0;

    if (!partida->modo_contra_cpu) {
        return;
    }

    if (partida->habilidades_jogador_2.ciclos_congelado > 0) {
        return;
    }

    if (partida->dificuldade_ia == DIFICULDADE_IA_FACIL) {
        intervalo_reacao = INTERVALO_REACAO_CPU_FACIL;
        margem_tolerancia = MARGEM_ERRO_CPU_FACIL;
        if (!bola_indo_para_direita || partida->bola.coluna < COLUNA_CENTRAL_QUADRA) {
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

static void atualizar_temporizadores_powerup(EstadoPartida *partida) {
    ControlePowerUp *powerup = &partida->powerup;
    int indice_item;
    int indice_livre = -1;

    if (powerup->ciclos_restantes_efeito > 0) {
        powerup->ciclos_restantes_efeito--;
        if (powerup->ciclos_restantes_efeito == 0) {
            powerup->tipo_efeito_ativo = POWERUP_NENHUM;
            atualizar_alturas_das_raquetes(partida);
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
            int faixa_colunas = LARGURA_QUADRA - (2 * MARGEM_HORIZONTAL_POWERUP);

            powerup->itens[indice_livre].ativo_na_quadra = 1;
            powerup->itens[indice_livre].linha = MARGEM_VERTICAL_POWERUP + (rand() % faixa_linhas);
            powerup->itens[indice_livre].coluna =
                COLUNA_INICIO_QUADRA + MARGEM_HORIZONTAL_POWERUP + (rand() % faixa_colunas);
            powerup->itens[indice_livre].tipo = 1 + (rand() % TOTAL_TIPOS_POWERUP);

            powerup->ciclos_ate_proximo_item = CICLOS_PARA_PROXIMO_POWERUP;
        }
    }
}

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
            powerup->tipo_efeito_ativo = item->tipo;
            powerup->jogador_dono_do_efeito = partida->ultimo_jogador_que_rebateu;
            powerup->ciclos_restantes_efeito = DURACAO_EFEITO_POWERUP;

            atualizar_alturas_das_raquetes(partida);

            item->ativo_na_quadra = 0;
            break;
        }
    }
}

static void registrar_rebatida_e_acelerar(EstadoPartida *partida, int numero_jogador) {
    partida->ultimo_jogador_que_rebateu = numero_jogador;
    partida->contador_rebatidas++;

    if (partida->contador_rebatidas >= REBATIDAS_PARA_ACELERAR) {
        partida->bola_acelerada = 1;
    }
}

static void limpar_congelamento_apos_ponto(EstadoPartida *partida) {
    partida->habilidades_jogador_1.ciclos_congelado = 0;
    partida->habilidades_jogador_2.ciclos_congelado = 0;
    partida->habilidades_jogador_1.cartas[INDICE_CARTA_CONGELAR].ciclos_efeito_restantes = 0;
    partida->habilidades_jogador_2.cartas[INDICE_CARTA_CONGELAR].ciclos_efeito_restantes = 0;
}

static int atualizar_fisica_e_pontuacao(EstadoPartida *partida) {
    Bola *bola = &partida->bola;
    Raquete *raquete_esquerda = &partida->raquete_jogador_1;
    Raquete *raquete_direita = &partida->raquete_jogador_2;
    int total_passos_neste_ciclo;
    int passo_atual;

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
            registrar_rebatida_e_acelerar(partida, NUMERO_JOGADOR_1);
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
            registrar_rebatida_e_acelerar(partida, NUMERO_JOGADOR_2);
        }

        if (bola->velocidade_horizontal < 0 && bola->coluna <= COLUNA_ESCUDO_JOGADOR_1) {
            if (partida->habilidades_jogador_1.ciclos_escudo_ativo > 0) {
                bola->coluna = COLUNA_ESCUDO_JOGADOR_1;
                bola->velocidade_horizontal = 1;
                partida->habilidades_jogador_1.ciclos_escudo_ativo = 0;
                partida->habilidades_jogador_1.cartas[INDICE_CARTA_ESCUDO].ciclos_efeito_restantes = 0;
                registrar_rebatida_e_acelerar(partida, NUMERO_JOGADOR_1);
            } else {
                partida->pontos_jogador_2++;
                partida->contador_rebatidas = 0;
                partida->bola_acelerada = 0;
                limpar_congelamento_apos_ponto(partida);

                if (partida->pontos_jogador_2 >= PONTOS_PARA_VITORIA) {
                    return exibir_tela_fim_de_partida(NUMERO_JOGADOR_2,
                                                      partida->pontos_jogador_1,
                                                      partida->pontos_jogador_2,
                                                      partida->modo_contra_cpu);
                }

                reiniciar_bola_no_centro(bola, 1);
                partida->ultimo_jogador_que_rebateu = NUMERO_JOGADOR_1;
                pausar_execucao_ms(PAUSA_APOS_PONTO_MS);
                return RESULTADO_CONTINUAR_PARTIDA;
            }
        } else if (bola->velocidade_horizontal > 0 && bola->coluna >= COLUNA_ESCUDO_JOGADOR_2) {
            if (partida->habilidades_jogador_2.ciclos_escudo_ativo > 0) {
                bola->coluna = COLUNA_ESCUDO_JOGADOR_2;
                bola->velocidade_horizontal = -1;
                partida->habilidades_jogador_2.ciclos_escudo_ativo = 0;
                partida->habilidades_jogador_2.cartas[INDICE_CARTA_ESCUDO].ciclos_efeito_restantes = 0;
                registrar_rebatida_e_acelerar(partida, NUMERO_JOGADOR_2);
            } else {
                partida->pontos_jogador_1++;
                partida->contador_rebatidas = 0;
                partida->bola_acelerada = 0;
                limpar_congelamento_apos_ponto(partida);

                if (partida->pontos_jogador_1 >= PONTOS_PARA_VITORIA) {
                    return exibir_tela_fim_de_partida(NUMERO_JOGADOR_1,
                                                      partida->pontos_jogador_1,
                                                      partida->pontos_jogador_2,
                                                      partida->modo_contra_cpu);
                }

                reiniciar_bola_no_centro(bola, -1);
                partida->ultimo_jogador_que_rebateu = NUMERO_JOGADOR_2;
                pausar_execucao_ms(PAUSA_APOS_PONTO_MS);
                return RESULTADO_CONTINUAR_PARTIDA;
            }
        }
    }

    return RESULTADO_CONTINUAR_PARTIDA;
}

static void formatar_status_powerup(const EstadoPartida *partida, char *destino_texto) {
    const ControlePowerUp *powerup = &partida->powerup;
    const char *nome_dono = (powerup->jogador_dono_do_efeito == NUMERO_JOGADOR_1)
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

static const char *obter_nome_carta(int tipo_habilidade) {
    if (tipo_habilidade == CARTA_RAQUETE_GRANDE) {
        return "Raquete+";
    }
    if (tipo_habilidade == CARTA_CONGELAR_RIVAL) {
        return "Congelar";
    }
    return "Escudo";
}

static int converter_ciclos_para_segundos(int quantidade_ciclos) {
    return (quantidade_ciclos + CICLOS_POR_SEGUNDO - 1) / CICLOS_POR_SEGUNDO;
}

static void desenhar_painel_cartas_jogador(const EstadoPartida *partida,
                                           int numero_jogador,
                                           int coluna_painel) {
    const EstadoHabilidadesJogador *habilidades =
        (numero_jogador == NUMERO_JOGADOR_1)
            ? &partida->habilidades_jogador_1
            : &partida->habilidades_jogador_2;
    int codigo_cor_jogador = (numero_jogador == NUMERO_JOGADOR_1)
                                 ? COR_JOGADOR_1
                                 : COR_JOGADOR_2;
    int indice_carta;
    char texto_cabecalho[TAMANHO_BUFFER_STATUS];

    if (numero_jogador == NUMERO_JOGADOR_1) {
        sprintf(texto_cabecalho, "P1 CARTAS");
    } else if (partida->modo_contra_cpu) {
        if (partida->dificuldade_ia == DIFICULDADE_IA_FACIL) {
            sprintf(texto_cabecalho, "CPU: Facil");
        } else if (partida->dificuldade_ia == DIFICULDADE_IA_DIFICIL) {
            sprintf(texto_cabecalho, "CPU: Dificil");
        } else {
            sprintf(texto_cabecalho, "CPU: Medio");
        }
    } else {
        sprintf(texto_cabecalho, "P2 CARTAS");
    }

    desenhar_texto_na_matriz(LINHA_CABECALHO_PAINEL, coluna_painel,
                             texto_cabecalho, codigo_cor_jogador);

    for (indice_carta = 0; indice_carta < QUANTIDADE_CARTAS_POR_JOGADOR; indice_carta++) {
        const CartaHabilidade *carta = &habilidades->cartas[indice_carta];
        char numero_tecla;
        char texto_estado[TAMANHO_BUFFER_STATUS];
        int estado_visual;
        int linha_topo_carta = LINHA_TOPO_PRIMEIRA_CARTA +
                               (indice_carta * ESPACAMENTO_VERTICAL_CARTAS);

        if (numero_jogador == NUMERO_JOGADOR_2 && !partida->modo_contra_cpu) {
            numero_tecla = (char)(TECLA_JOGADOR_2_CARTA_1 + indice_carta);
        } else {
            numero_tecla = (char)(TECLA_JOGADOR_1_CARTA_1 + indice_carta);
        }

        if (carta->ciclos_efeito_restantes > 0) {
            int segundos_ativos = converter_ciclos_para_segundos(carta->ciclos_efeito_restantes);
            sprintf(texto_estado, "ATIVO: %02ds", segundos_ativos);
            estado_visual = ESTADO_CARTA_ATIVA;
        } else if (carta->ciclos_recarga_restantes > 0) {
            int segundos_recarga = converter_ciclos_para_segundos(carta->ciclos_recarga_restantes);
            sprintf(texto_estado, "Recarga:%02ds", segundos_recarga);
            estado_visual = ESTADO_CARTA_RECARREGANDO;
        } else {
            sprintf(texto_estado, "PRONTO");
            estado_visual = ESTADO_CARTA_PRONTA;
        }

        desenhar_carta_habilidade(linha_topo_carta, coluna_painel, numero_tecla,
                                  obter_nome_carta(carta->tipo_habilidade),
                                  texto_estado, estado_visual, codigo_cor_jogador);
    }

    if (numero_jogador == NUMERO_JOGADOR_1) {
        desenhar_texto_na_matriz(LINHA_DICA_TECLAS_PAINEL, coluna_painel,
                                 "Teclas: 1,2,3", COR_TEXTO_PADRAO);
    } else if (partida->modo_contra_cpu) {
        desenhar_texto_na_matriz(LINHA_DICA_TECLAS_PAINEL, coluna_painel,
                                 "IA usa cartas", COR_TEXTO_PADRAO);
    } else {
        desenhar_texto_na_matriz(LINHA_DICA_TECLAS_PAINEL, coluna_painel,
                                 "Teclas: 7,8,9", COR_TEXTO_PADRAO);
    }

    if (habilidades->ciclos_congelado > 0) {
        desenhar_texto_na_matriz(LINHA_ALERTA_ESTADO_PAINEL, coluna_painel,
                                 "CONGELADO!", COR_BORDA_ARENA);
    }

    if (habilidades->ciclos_escudo_ativo > 0) {
        desenhar_texto_na_matriz(LINHA_ESCUDO_ATIVO_PAINEL, coluna_painel,
                                 "Escudo ativo", COR_DESTAQUE_MENU);
    }
}

static void desenhar_quadro_da_partida(const EstadoPartida *partida) {
    char texto_status_hud[TAMANHO_BUFFER_STATUS];
    int indice_item;
    int modo_turbo_ativo = (partida->powerup.tipo_efeito_ativo == POWERUP_BOLA_TURBO);
    int cor_atual_bola = modo_turbo_ativo ? COR_MODO_TURBO : COR_BOLA_NORMAL;
    int cor_rastro_antigo = modo_turbo_ativo ? COR_MODO_TURBO : COR_TEXTO_PADRAO;
    char simbolo_raquete_1 = (partida->habilidades_jogador_1.ciclos_congelado > 0)
                                 ? SIMBOLO_RAQUETE_CONGELADA
                                 : SIMBOLO_RAQUETE_NORMAL;
    int cor_raquete_1 = (partida->habilidades_jogador_1.ciclos_congelado > 0)
                            ? COR_BORDA_ARENA
                            : COR_JOGADOR_1;
    char simbolo_raquete_2 = (partida->habilidades_jogador_2.ciclos_congelado > 0)
                                 ? SIMBOLO_RAQUETE_CONGELADA
                                 : SIMBOLO_RAQUETE_NORMAL;
    int cor_raquete_2 = (partida->habilidades_jogador_2.ciclos_congelado > 0)
                            ? COR_BORDA_ARENA
                            : COR_JOGADOR_2;

    limpar_matriz_tela();
    desenhar_borda_arena(1);

    desenhar_placar_no_topo(partida->pontos_jogador_1,
                            partida->pontos_jogador_2,
                            partida->modo_contra_cpu,
                            partida->dificuldade_ia,
                            PONTOS_PARA_VITORIA);
    formatar_status_powerup(partida, texto_status_hud);
    desenhar_barra_status_powerup(texto_status_hud);

    desenhar_painel_cartas_jogador(partida, NUMERO_JOGADOR_1, COLUNA_PAINEL_ESQUERDO);
    desenhar_painel_cartas_jogador(partida, NUMERO_JOGADOR_2, COLUNA_PAINEL_DIREITO);

    if (partida->habilidades_jogador_1.ciclos_escudo_ativo > 0) {
        desenhar_escudo_vertical(COLUNA_ESCUDO_JOGADOR_1,
                                 SIMBOLO_ESCUDO_ESQUERDA, COR_DESTAQUE_MENU);
    }
    if (partida->habilidades_jogador_2.ciclos_escudo_ativo > 0) {
        desenhar_escudo_vertical(COLUNA_ESCUDO_JOGADOR_2,
                                 SIMBOLO_ESCUDO_DIREITA, COR_DESTAQUE_MENU);
    }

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
                              simbolo_raquete_1, cor_raquete_1);
    desenhar_raquete_vertical(partida->raquete_jogador_2.linha_topo,
                              partida->raquete_jogador_2.coluna_fixa,
                              partida->raquete_jogador_2.altura_atual,
                              simbolo_raquete_2, cor_raquete_2);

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
        desenhar_texto_centralizado_na_quadra(TOTAL_LINHAS_TELA / 2,
                                              " PAUSADO (P para voltar) ",
                                              COR_DESTAQUE_MENU);
    }

    renderizar_matriz_na_tela();
}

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
            atualizar_temporizadores_habilidades_jogador(&partida,
                                                         &partida.habilidades_jogador_1);
            atualizar_temporizadores_habilidades_jogador(&partida,
                                                         &partida.habilidades_jogador_2);
            decidir_uso_cartas_cpu(&partida);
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
