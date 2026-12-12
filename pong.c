#include <stdio.h>   // sprintf
#include <stdlib.h>  // rand, srand, abs
#include <time.h>    // time (usado pra gerar semente aleatoria no srand)
#include "bibtela.h" // nossa biblioteca de tela e teclado

// tamanhos possiveis das raquetes (normal, quando pega [+] e quando leva [-])
#define ALTURA_RAQUETE_PADRAO       4
#define ALTURA_RAQUETE_AUMENTADA    7
#define ALTURA_RAQUETE_REDUZIDA     2
// quantas linhas a raquete anda cada vez que aperta a tecla
#define PASSO_MOVIMENTO_RAQUETE     1
// colunas fixas onde cada raquete fica posicionada perto das bordas laterais
#define COLUNA_RAQUETE_JOGADOR_1    2
#define COLUNA_RAQUETE_JOGADOR_2    (TOTAL_COLUNAS_TELA - 3)

// quantos pontos precisa fazer pra ganhar a partida
#define PONTOS_PARA_VITORIA         5
// pausa em milissegundos no fim de cada volta do loop principal (9ms deixa o jogo rapido e suave)
#define TEMPO_ENTRE_QUADROS_MS      9
// pausa curta depois que sai um gol pro jogador ver onde a bola passou antes de reiniciar
#define PAUSA_APOS_PONTO_MS         250
// a bola nao anda todo ciclo do loop; ela anda a cada 3 ciclos no inicio e acelera ate 2
// isso permite que o teclado continue respondendo super rapido enquanto a bola tem velocidade controlada
#define INTERVALO_BOLA_INICIAL      3
#define INTERVALO_BOLA_RAPIDO       2
// quando pega o power-up [!] turbo, a bola anda em todo ciclo (velocidade maxima)
#define INTERVALO_BOLA_TURBO        1
// a CPU so decide se sobe ou desce a cada 3 ciclos, senao ela nunca perderia
#define INTERVALO_REACAO_CPU        3
// a cada 4 rebatidas seguidas sem gol a bola diminui o intervalo e fica mais rapida
#define REBATIDAS_PARA_ACELERAR     4

// valor interno que diz pro loop principal que a partida nao acabou ainda
#define RESULTADO_CONTINUAR_PARTIDA -1

// identificadores dos 3 tipos de power-ups do fator inovador
#define POWERUP_NENHUM              0
#define POWERUP_RAQUETE_GRANDE      1
#define POWERUP_BOLA_TURBO          2
#define POWERUP_ENCOLHE_RIVAL       3
#define TOTAL_TIPOS_POWERUP         3

// tempos em ciclos do loop (como cada ciclo dura ~9ms, 500 ciclos da perto de 5 segundos)
#define CICLOS_PARA_PRIMEIRO_POWERUP 200
#define CICLOS_PARA_PROXIMO_POWERUP  320
#define DURACAO_EFEITO_POWERUP       500
// margens pra garantir que o power-up nasca no meio da quadra e nao colado nas raquetes ou bordas
#define MARGEM_VERTICAL_POWERUP      3
#define MARGEM_HORIZONTAL_POWERUP    14
// distancia de 1 casa pra facilitar coletar o item, ja que o visual [+] ocupa 3 colunas
#define RAIO_COLETA_POWERUP          1

// struct que agrupa os dados de uma raquete
typedef struct {
    int linha_topo;    // linha onde comeca o pedaco mais alto da raquete
    int coluna_fixa;   // coluna fixa da raquete na quadra
    int altura_atual;  // tamanho vertical dela (muda com power-ups)
} Raquete;

// struct que guarda tudo da bolinha, incluindo as duas ultimas posicoes pro rastro visual
typedef struct {
    int linha;                  // linha atual da bola na matriz
    int coluna;                 // coluna atual da bola na matriz
    int velocidade_vertical;    // -1 sobe uma linha, +1 desce uma linha
    int velocidade_horizontal;  // -1 vai pra esquerda, +1 vai pra direita
    int linha_rastro_recente;   // posicao onde a bola estava 1 passo atras (desenha '*')
    int coluna_rastro_recente;
    int linha_rastro_antigo;    // posicao onde a bola estava 2 passos atras (desenha '.')
    int coluna_rastro_antigo;
} Bola;

// struct que controla o item parado na quadra e o efeito que esta valendo no momento
typedef struct {
    int item_visivel_na_quadra;   // 1 se existe um power-up desenhado na arena, 0 se nao existe
    int linha_item;               // linha onde o item nasceu
    int coluna_item;              // coluna onde o item nasceu
    int tipo_item_na_quadra;      // qual dos 3 power-ups e aquele item
    int ciclos_ate_proximo_item;  // contagem regressiva pra nascer o proximo item

    int tipo_efeito_ativo;        // qual power-up esta fazendo efeito agora (ou POWERUP_NENHUM)
    int ciclos_restantes_efeito;  // quanto tempo falta pro efeito acabar e tudo voltar ao normal
    int jogador_dono_do_efeito;   // 1 = efeito pertence ao P1, 2 = pertence ao P2/CPU
} ControlePowerUp;

// struct principal que junta todo o estado de uma partida em um lugar so
// em vez de passar 15 variaveis soltas pras funcoes, passamos so um ponteiro EstadoPartida *partida
typedef struct {
    int modo_contra_cpu;            // 1 se esta jogando contra a CPU, 0 se e 2 jogadores
    int pontos_jogador_1;           // placar do jogador da esquerda
    int pontos_jogador_2;           // placar do jogador da direita (ou CPU)
    int partida_pausada;            // 1 se apertou P pra pausar, 0 se esta rodando
    int contador_ciclos;            // conta quantas voltas o loop principal ja deu
    int intervalo_movimento_bola;   // controla a velocidade atual da bola (3 normal, 2 rapido)
    int contador_rebatidas;         // conta quantas vezes a bola bateu nas raquetes nesse ponto
    int ultimo_jogador_que_rebateu; // guarda quem tocou por ultimo pra dar o power-up pra ele

    Raquete raquete_jogador_1;
    Raquete raquete_jogador_2;
    Bola bola;
    ControlePowerUp powerup;
} EstadoPartida;

// coloca a bola de volta no centro da quadra e zera o rastro
// recebe ponteiro pra Bola pra alterar a bola original diretamente
static void reiniciar_bola_no_centro(Bola *bola, int direcao_horizontal_inicial) {
    bola->linha = TOTAL_LINHAS_TELA / 2;
    bola->coluna = TOTAL_COLUNAS_TELA / 2;

    // rand() % 2 da 0 ou 1; usamos isso pra sortear se ela sai subindo (-1) ou descendo (+1)
    bola->velocidade_vertical = (rand() % 2 == 0) ? 1 : -1;

    // se passar 0 (comeco da partida), sorteia o lado
    // se passar 1 ou -1 (depois de um gol), manda a bola pro lado indicado
    if (direcao_horizontal_inicial == 0) {
        bola->velocidade_horizontal = (rand() % 2 == 0) ? 1 : -1;
    } else {
        bola->velocidade_horizontal = direcao_horizontal_inicial;
    }

    // -1 indica que o rastro esta vazio e nao deve ser desenhado ate a bola andar
    bola->linha_rastro_recente = -1;
    bola->coluna_rastro_recente = -1;
    bola->linha_rastro_antigo = -1;
    bola->coluna_rastro_antigo = -1;
}

// prepara todos os valores iniciais quando uma partida nova comeca
static void inicializar_estado_da_partida(EstadoPartida *partida, int modo_contra_cpu) {
    partida->modo_contra_cpu = modo_contra_cpu;
    partida->pontos_jogador_1 = 0;
    partida->pontos_jogador_2 = 0;
    partida->partida_pausada = 0;
    partida->contador_ciclos = 0;
    partida->intervalo_movimento_bola = INTERVALO_BOLA_INICIAL;
    partida->contador_rebatidas = 0;

    // posiciona a raquete do P1 na esquerda, centralizada na vertical
    partida->raquete_jogador_1.altura_atual = ALTURA_RAQUETE_PADRAO;
    partida->raquete_jogador_1.coluna_fixa = COLUNA_RAQUETE_JOGADOR_1;
    partida->raquete_jogador_1.linha_topo = (TOTAL_LINHAS_TELA - ALTURA_RAQUETE_PADRAO) / 2;

    // posiciona a raquete do P2/CPU na direita, tambem centralizada
    partida->raquete_jogador_2.altura_atual = ALTURA_RAQUETE_PADRAO;
    partida->raquete_jogador_2.coluna_fixa = COLUNA_RAQUETE_JOGADOR_2;
    partida->raquete_jogador_2.linha_topo = (TOTAL_LINHAS_TELA - ALTURA_RAQUETE_PADRAO) / 2;

    // comeca sem nenhum power-up na tela e inicia o cronometro pro primeiro aparecer
    partida->powerup.item_visivel_na_quadra = 0;
    partida->powerup.linha_item = 0;
    partida->powerup.coluna_item = 0;
    partida->powerup.tipo_item_na_quadra = POWERUP_NENHUM;
    partida->powerup.ciclos_ate_proximo_item = CICLOS_PARA_PRIMEIRO_POWERUP;
    partida->powerup.tipo_efeito_ativo = POWERUP_NENHUM;
    partida->powerup.ciclos_restantes_efeito = 0;
    partida->powerup.jogador_dono_do_efeito = 1;

    reiniciar_bola_no_centro(&partida->bola, 0);

    // define um dono inicial caso a bola ja bata num power-up antes de tocar em alguma raquete
    partida->ultimo_jogador_que_rebateu = (partida->bola.velocidade_horizontal > 0) ? 1 : 2;
}

// le todas as teclas que entraram nesse quadro
// usamos while em vez de if pra esvaziar toda a fila do teclado e evitar lag ao segurar uma tecla
static int processar_entrada_do_teclado(EstadoPartida *partida) {
    int tecla_lida;

    while ((tecla_lida = ler_tecla_pressionada()) != TECLA_NENHUMA) {
        // Q ou ESC encerram o jogo imediatamente
        if (tecla_lida == 'q' || tecla_lida == 'Q' || tecla_lida == TECLA_ESC) {
            return ACAO_ENCERRAR_JOGO;
        }
        // R avisa o main pra comecar outra partida zerada
        if (tecla_lida == 'r' || tecla_lida == 'R') {
            return ACAO_REINICIAR_PARTIDA;
        }
        // P inverte o estado de pausa (se era 0 vira 1, se era 1 vira 0)
        if (tecla_lida == 'p' || tecla_lida == 'P') {
            partida->partida_pausada = !partida->partida_pausada;
            continue;
        }

        // se estiver pausado, pula o resto pra ninguem mexer a raquete com o jogo parado
        if (partida->partida_pausada) {
            continue;
        }

        // controles do jogador 1: W sobe (-1) e S desce (+1)
        // passamos o endereco (&) de linha_topo pra bibtela alterar direto na struct
        if (tecla_lida == 'w' || tecla_lida == 'W') {
            mover_raquete_com_limites(&partida->raquete_jogador_1.linha_topo,
                                      -PASSO_MOVIMENTO_RAQUETE,
                                      partida->raquete_jogador_1.altura_atual);
        } else if (tecla_lida == 's' || tecla_lida == 'S') {
            mover_raquete_com_limites(&partida->raquete_jogador_1.linha_topo,
                                      PASSO_MOVIMENTO_RAQUETE,
                                      partida->raquete_jogador_1.altura_atual);
        }
        // controles do jogador 2: so funcionam se NAO estiver no modo contra a CPU
        else if (!partida->modo_contra_cpu && tecla_lida == TECLA_SETA_CIMA) {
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

// controla a raquete da direita automaticamente no modo 1 Jogador
static void atualizar_movimento_da_cpu(EstadoPartida *partida) {
    // checa se a bola esta indo pro lado da CPU (direita)
    int bola_indo_para_direita = (partida->bola.velocidade_horizontal > 0);
    // checa se esse ciclo e o momento da CPU reagir
    int ciclo_de_reacao = (partida->contador_ciclos % INTERVALO_REACAO_CPU == 0);

    // se nao estiver no modo CPU, ou a bola estiver indo pra esquerda, ou nao for o ciclo dela, nao mexe
    if (!partida->modo_contra_cpu || !bola_indo_para_direita || !ciclo_de_reacao) {
        return;
    }

    // calcula qual linha e o meio exato da raquete da CPU pra ela mirar com o centro
    int centro_raquete_cpu = partida->raquete_jogador_2.linha_topo +
                             (partida->raquete_jogador_2.altura_atual / 2);

    // se a bola estiver acima do centro da raquete, sobe; se estiver abaixo, desce
    if (partida->bola.linha < centro_raquete_cpu) {
        mover_raquete_com_limites(&partida->raquete_jogador_2.linha_topo,
                                  -PASSO_MOVIMENTO_RAQUETE,
                                  partida->raquete_jogador_2.altura_atual);
    } else if (partida->bola.linha > centro_raquete_cpu) {
        mover_raquete_com_limites(&partida->raquete_jogador_2.linha_topo,
                                  PASSO_MOVIMENTO_RAQUETE,
                                  partida->raquete_jogador_2.altura_atual);
    }
}

// devolve as duas raquetes pro tamanho padrao de 4 linhas
static void restaurar_tamanhos_das_raquetes(EstadoPartida *partida) {
    partida->raquete_jogador_1.altura_atual = ALTURA_RAQUETE_PADRAO;
    partida->raquete_jogador_2.altura_atual = ALTURA_RAQUETE_PADRAO;

    // chamar mover_raquete_com_limites com passo 0 serve pra empurrar a raquete pra dentro
    // caso o tamanho dela tenha mudado bem encostado na borda de baixo
    mover_raquete_com_limites(&partida->raquete_jogador_1.linha_topo, 0,
                              partida->raquete_jogador_1.altura_atual);
    mover_raquete_com_limites(&partida->raquete_jogador_2.linha_topo, 0,
                              partida->raquete_jogador_2.altura_atual);
}

// atualiza o tempo de duracao do power-up ativo e faz nascer novos itens na quadra
static void atualizar_temporizadores_powerup(EstadoPartida *partida) {
    // pega o endereco do sub-bloco powerup pra escrever menos codigo aqui dentro
    ControlePowerUp *powerup = &partida->powerup;

    // se tiver algum efeito rolando, vai descontando 1 ciclo por quadro
    if (powerup->ciclos_restantes_efeito > 0) {
        powerup->ciclos_restantes_efeito--;
        // quando zera o tempo, desfaz o efeito e volta tudo ao padrao
        if (powerup->ciclos_restantes_efeito == 0) {
            restaurar_tamanhos_das_raquetes(partida);
            powerup->tipo_efeito_ativo = POWERUP_NENHUM;
        }
    }

    // se nao existe item parado na quadra agora, vai contando ate sortear um novo
    if (!powerup->item_visivel_na_quadra) {
        powerup->ciclos_ate_proximo_item--;
        if (powerup->ciclos_ate_proximo_item <= 0) {
            // calcula a area segura do meio descontando as margens dos dois lados
            int faixa_linhas = TOTAL_LINHAS_TELA - (2 * MARGEM_VERTICAL_POWERUP);
            int faixa_colunas = TOTAL_COLUNAS_TELA - (2 * MARGEM_HORIZONTAL_POWERUP);

            powerup->item_visivel_na_quadra = 1;
            powerup->linha_item = MARGEM_VERTICAL_POWERUP + (rand() % faixa_linhas);
            powerup->coluna_item = MARGEM_HORIZONTAL_POWERUP + (rand() % faixa_colunas);
            // rand() % 3 da 0, 1 ou 2; somando 1 vira 1 (+), 2 (!) ou 3 (-)
            powerup->tipo_item_na_quadra = 1 + (rand() % TOTAL_TIPOS_POWERUP);
        }
    }
}

// verifica se a bola encostou no power-up da quadra e aplica o efeito
static void verificar_coleta_de_powerup(EstadoPartida *partida) {
    ControlePowerUp *powerup = &partida->powerup;

    // se nao tem item na quadra, nao precisa checar nada
    if (!powerup->item_visivel_na_quadra) {
        return;
    }

    // abs() devolve a distancia positiva entre a bola e o centro do power-up
    int distancia_vertical = abs(partida->bola.linha - powerup->linha_item);
    int distancia_horizontal = abs(partida->bola.coluna - powerup->coluna_item);

    // se a bola chegou a 1 casa ou menos de distancia, coletou o item
    if (distancia_vertical <= RAIO_COLETA_POWERUP &&
        distancia_horizontal <= RAIO_COLETA_POWERUP) {
        // limpa qualquer efeito anterior antes de ligar o novo pra nao empilhar bugs de tamanho
        restaurar_tamanhos_das_raquetes(partida);

        powerup->tipo_efeito_ativo = powerup->tipo_item_na_quadra;
        // quem ganha o beneficio e o jogador que rebateu a bola por ultimo
        powerup->jogador_dono_do_efeito = partida->ultimo_jogador_que_rebateu;
        powerup->ciclos_restantes_efeito = DURACAO_EFEITO_POWERUP;

        // aplica o tamanho novo conforme o tipo sorteado
        // (o POWERUP_BOLA_TURBO nao mexe nas raquetes, ele age na velocidade da bola la embaixo)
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

        // revalida os limites caso a raquete aumentada estivesse colada no fundo da tela
        mover_raquete_com_limites(&partida->raquete_jogador_1.linha_topo, 0,
                                  partida->raquete_jogador_1.altura_atual);
        mover_raquete_com_limites(&partida->raquete_jogador_2.linha_topo, 0,
                                  partida->raquete_jogador_2.altura_atual);

        // apaga o item da quadra e programa o tempo pro proximo nascer
        powerup->item_visivel_na_quadra = 0;
        powerup->ciclos_ate_proximo_item = CICLOS_PARA_PROXIMO_POWERUP;
    }
}

// registra quem bateu na bola e acelera o jogo a cada 4 rebatidas
static void registrar_rebatida_e_acelerar(EstadoPartida *partida, int numero_jogador) {
    partida->ultimo_jogador_que_rebateu = numero_jogador;
    partida->contador_rebatidas++;

    // quando completa multiplo de 4 rebatidas e ainda nao chegou no limite rapido, diminui o intervalo
    if (partida->contador_rebatidas % REBATIDAS_PARA_ACELERAR == 0 &&
        partida->intervalo_movimento_bola > INTERVALO_BOLA_RAPIDO) {
        partida->intervalo_movimento_bola--;
    }
}

// movimenta a bolinha, resolve colisoes com bordas/raquetes e checa se alguem fez ponto
static int atualizar_fisica_e_pontuacao(EstadoPartida *partida) {
    Bola *bola = &partida->bola;
    Raquete *raquete_p1 = &partida->raquete_jogador_1;
    Raquete *raquete_p2 = &partida->raquete_jogador_2;

    // se o turbo estiver ligado usa intervalo 1 (anda todo ciclo); senao usa a velocidade normal
    int intervalo_atual = (partida->powerup.tipo_efeito_ativo == POWERUP_BOLA_TURBO)
                              ? INTERVALO_BOLA_TURBO
                              : partida->intervalo_movimento_bola;

    // so move a bola quando contador_ciclos for divisivel pelo intervalo_atual
    if (partida->contador_ciclos % intervalo_atual != 0) {
        return RESULTADO_CONTINUAR_PARTIDA;
    }

    // empurra a fila do rastro: o recente vira antigo, e a posicao atual vira o recente
    bola->linha_rastro_antigo = bola->linha_rastro_recente;
    bola->coluna_rastro_antigo = bola->coluna_rastro_recente;
    bola->linha_rastro_recente = bola->linha;
    bola->coluna_rastro_recente = bola->coluna;

    // atualiza a coordenada da bola somando a velocidade vertical e horizontal
    bola->linha += bola->velocidade_vertical;
    bola->coluna += bola->velocidade_horizontal;

    // depois de andar, checa se passou por cima do power-up
    verificar_coleta_de_powerup(partida);

    // colisao com o teto (linha 1) e com o chao (penultima linha)
    // trava a posicao dentro da quadra e forca a direcao pra dentro pra bola nao ficar presa na parede
    if (bola->linha <= 1) {
        bola->linha = 1;
        bola->velocidade_vertical = 1;
    } else if (bola->linha >= TOTAL_LINHAS_TELA - 2) {
        bola->linha = TOTAL_LINHAS_TELA - 2;
        bola->velocidade_vertical = -1;
    }

    // colisao com a raquete esquerda (P1):
    // 1) bola->velocidade_horizontal < 0 garante que ela esta vindo pra esquerda
    // 2) bola->coluna == raquete_p1->coluna_fixa + 1 checa se chegou na coluna logo a frente da raquete
    // 3) as duas condicoes de linha checam se a altura da bola esta dentro do tamanho atual da raquete
    if (bola->velocidade_horizontal < 0 &&
        bola->coluna == raquete_p1->coluna_fixa + 1 &&
        bola->linha >= raquete_p1->linha_topo &&
        bola->linha < raquete_p1->linha_topo + raquete_p1->altura_atual) {
        // manda a bola de volta pra direita
        bola->velocidade_horizontal = 1;
        // se bateu na metade de cima da raquete sobe (-1); se bateu na metade de baixo desce (+1)
        bola->velocidade_vertical =
            (bola->linha < raquete_p1->linha_topo + raquete_p1->altura_atual / 2) ? -1 : 1;
        registrar_rebatida_e_acelerar(partida, 1);
    }

    // colisao com a raquete direita (P2 ou CPU), usando a mesma logica espelhada
    if (bola->velocidade_horizontal > 0 &&
        bola->coluna == raquete_p2->coluna_fixa - 1 &&
        bola->linha >= raquete_p2->linha_topo &&
        bola->linha < raquete_p2->linha_topo + raquete_p2->altura_atual) {
        // manda a bola de volta pra esquerda
        bola->velocidade_horizontal = -1;
        bola->velocidade_vertical =
            (bola->linha < raquete_p2->linha_topo + raquete_p2->altura_atual / 2) ? -1 : 1;
        registrar_rebatida_e_acelerar(partida, 2);
    }

    // se a bola chegou na coluna 1 ou menos, passou da raquete do P1 -> ponto pro P2 / CPU
    if (bola->coluna <= 1) {
        partida->pontos_jogador_2++;
        // reseta a aceleracao pro proximo saque comecar na velocidade padrao
        partida->contador_rebatidas = 0;
        partida->intervalo_movimento_bola = INTERVALO_BOLA_INICIAL;

        // se atingiu a meta de pontos, abre a tela de fim de partida e devolve a escolha pro main
        if (partida->pontos_jogador_2 >= PONTOS_PARA_VITORIA) {
            return exibir_tela_fim_de_partida(2, partida->pontos_jogador_1,
                                              partida->pontos_jogador_2,
                                              partida->modo_contra_cpu);
        }

        // senao, reinicia a bola no meio indo pra direita e da uma pausa curta
        reiniciar_bola_no_centro(bola, 1);
        partida->ultimo_jogador_que_rebateu = 1;
        pausar_execucao_ms(PAUSA_APOS_PONTO_MS);
    }
    // se chegou na penultima coluna ou mais, passou do P2 / CPU -> ponto pro P1
    else if (bola->coluna >= TOTAL_COLUNAS_TELA - 2) {
        partida->pontos_jogador_1++;
        partida->contador_rebatidas = 0;
        partida->intervalo_movimento_bola = INTERVALO_BOLA_INICIAL;

        if (partida->pontos_jogador_1 >= PONTOS_PARA_VITORIA) {
            return exibir_tela_fim_de_partida(1, partida->pontos_jogador_1,
                                              partida->pontos_jogador_2,
                                              partida->modo_contra_cpu);
        }

        // reinicia a bola no meio indo pra esquerda
        reiniciar_bola_no_centro(bola, -1);
        partida->ultimo_jogador_que_rebateu = 2;
        pausar_execucao_ms(PAUSA_APOS_PONTO_MS);
    }

    return RESULTADO_CONTINUAR_PARTIDA;
}

// monta o texto curto que aparece na borda inferior dizendo qual power-up esta ativo
// recebe const EstadoPartida * porque essa funcao so le os dados e nao modifica nada na partida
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
        // quando nao tem nenhum efeito ativo, mostra a legenda resumida pros jogadores lembrarem
        sprintf(destino_texto, "[+]Raq [!]Turbo [-]Rival");
    }
}

// remonta toda a matriz do quadro atual na ordem certa (fundo -> borda -> itens -> bola) e imprime
static void desenhar_quadro_da_partida(const EstadoPartida *partida) {
    char texto_status_hud[64];
    int modo_turbo_ativo = (partida->powerup.tipo_efeito_ativo == POWERUP_BOLA_TURBO);
    // no modo turbo a bola e o rastro ficam vermelhos pra dar destaque visual
    int cor_atual_bola = modo_turbo_ativo ? COR_MODO_TURBO : COR_BOLA_NORMAL;
    int cor_rastro_antigo = modo_turbo_ativo ? COR_MODO_TURBO : COR_TEXTO_PADRAO;

    // 1) apaga tudo do quadro passado e desenha a quadra com a rede (1)
    limpar_matriz_tela();
    desenhar_borda_arena(1);

    // 2) escreve o placar por cima da borda de cima e o status dos power-ups na borda de baixo
    desenhar_placar_no_topo(partida->pontos_jogador_1,
                            partida->pontos_jogador_2,
                            partida->modo_contra_cpu,
                            PONTOS_PARA_VITORIA);
    formatar_status_powerup(partida, texto_status_hud);
    desenhar_barra_status_powerup(texto_status_hud);

    // 3) se existir um power-up na quadra, escolhe o simbolo e a cor dele e desenha
    if (partida->powerup.item_visivel_na_quadra) {
        char simbolo_item = '-';
        int cor_item = COR_DESTAQUE_MENU;

        if (partida->powerup.tipo_item_na_quadra == POWERUP_RAQUETE_GRANDE) {
            simbolo_item = '+';
            cor_item = COR_JOGADOR_1;
        } else if (partida->powerup.tipo_item_na_quadra == POWERUP_BOLA_TURBO) {
            simbolo_item = '!';
            cor_item = COR_MODO_TURBO;
        }

        desenhar_item_powerup(partida->powerup.linha_item,
                              partida->powerup.coluna_item,
                              simbolo_item,
                              cor_item);
    }

    // 4) desenha a raquete do P1 (verde) e do P2/CPU (magenta)
    desenhar_raquete_vertical(partida->raquete_jogador_1.linha_topo,
                              partida->raquete_jogador_1.coluna_fixa,
                              partida->raquete_jogador_1.altura_atual,
                              '#', COR_JOGADOR_1);
    desenhar_raquete_vertical(partida->raquete_jogador_2.linha_topo,
                              partida->raquete_jogador_2.coluna_fixa,
                              partida->raquete_jogador_2.altura_atual,
                              '#', COR_JOGADOR_2);

    // 5) desenha o rastro antigo (.), depois o recente (*) e por ultimo a bola (O)
    // desenhando nessa ordem, a bola sempre aparece por cima do rastro e da rede central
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

    // 6) se estiver pausado, escreve o aviso bem no meio por cima de tudo
    if (partida->partida_pausada) {
        desenhar_texto_centralizado(TOTAL_LINHAS_TELA / 2,
                                    " PAUSADO (P para voltar) ",
                                    COR_DESTAQUE_MENU);
    }

    // 7) por fim manda a matriz pronta pro terminal
    renderizar_matriz_na_tela();
}

// executa o game loop completo de uma partida ate ela terminar, reiniciar ou sair
static int executar_partida(int modo_contra_cpu) {
    EstadoPartida partida;
    int resultado_acao;

    // zera e prepara todas as variaveis dentro da struct partida
    inicializar_estado_da_partida(&partida, modo_contra_cpu);

    // liga o modo nao bloqueante (1) pro loop nao parar esperando o usuario apertar tecla
    configurar_leitura_nao_bloqueante(1);

    while (1) {
        // primeiro le todas as teclas apertadas nesse frame
        resultado_acao = processar_entrada_do_teclado(&partida);
        if (resultado_acao != RESULTADO_CONTINUAR_PARTIDA) {
            return resultado_acao;
        }

        // so atualiza a logica do jogo se nao estiver pausado
        if (!partida.partida_pausada) {
            partida.contador_ciclos++;
            atualizar_temporizadores_powerup(&partida);
            atualizar_movimento_da_cpu(&partida);

            resultado_acao = atualizar_fisica_e_pontuacao(&partida);
            if (resultado_acao != RESULTADO_CONTINUAR_PARTIDA) {
                return resultado_acao;
            }
        }

        // desenha o estado atualizado na tela e espera 9ms antes do proximo quadro
        desenhar_quadro_da_partida(&partida);
        pausar_execucao_ms(TEMPO_ENTRE_QUADROS_MS);
    }
}

int main(void) {
    int opcao_escolhida_no_menu;
    int acao_pos_partida;

    // inicia o gerador de numeros aleatorios usando o horario atual do computador
    // sem isso, o rand() sorteia sempre a mesma sequencia toda vez que abre o jogo
    srand((unsigned int)time(NULL));

    // configura o terminal pela bibtela
    iniciar_tela();

    // loop geral do programa: mostra menu -> joga -> repete ou volta pro menu ou sai
    while (1) {
        opcao_escolhida_no_menu = exibir_menu_inicial();

        // se escolheu Q ou ESC no menu, sai do while e fecha o programa
        if (opcao_escolhida_no_menu == OPCAO_MENU_SAIR) {
            break;
        }

        // do-while garante que a partida rode pelo menos uma vez
        // se o usuario apertar R durante a partida ou na tela final, recomeca direto no mesmo modo
        do {
            int modo_contra_cpu = (opcao_escolhida_no_menu == OPCAO_MENU_UM_JOGADOR);
            acao_pos_partida = executar_partida(modo_contra_cpu);
        } while (acao_pos_partida == ACAO_REINICIAR_PARTIDA);

        // se apertou Q durante o jogo ou na tela final, encerra o programa
        if (acao_pos_partida == ACAO_ENCERRAR_JOGO) {
            break;
        }
        // se retornou ACAO_VOLTAR_AO_MENU (apertou M), o while(1) repete e abre o menu de novo
    }

    // restaura o cursor e as cores originais do terminal antes de encerrar
    encerrar_tela();
    return 0;
}