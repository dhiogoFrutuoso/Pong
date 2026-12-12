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
// constantes de relogio real em milissegundos para os cronometros das cartas
#define MILISSEGUNDOS_POR_SEGUNDO        1000
#define LIMITE_DELTA_QUADRO_MS           100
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
#define MARGEM_HORIZONTAL_POWERUP        14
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

// cooldown inicial em milissegundos reais no comeco da partida pra evitar disparo imediato
#define COOLDOWN_INICIAL_CARTA_RAQUETE_MS   3000
#define COOLDOWN_INICIAL_CARTA_CONGELAR_MS  5000
#define COOLDOWN_INICIAL_CARTA_ESCUDO_MS    7000

// tempo de recarga em milissegundos reais depois de usar cada carta
#define COOLDOWN_USO_CARTA_RAQUETE_MS       8000
#define COOLDOWN_USO_CARTA_CONGELAR_MS      10000
#define COOLDOWN_USO_CARTA_ESCUDO_MS        12000

// duracao do efeito de cada carta em milissegundos reais quando ativada
#define DURACAO_CARTA_RAQUETE_MS            4000
#define DURACAO_CARTA_CONGELAR_MS           2000
#define DURACAO_CARTA_ESCUDO_MS             5000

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

// struct que agrupa os dados de uma raquete
typedef struct {
    int linha_topo;    // linha onde comeca o pedaco mais alto da raquete
    int coluna_fixa;   // coluna fixa da raquete na quadra
    int altura_atual;  // tamanho vertical dela (muda com power-ups ou carta)
} Raquete;

// struct que guarda tudo da bolinha, incluindo velocidade_base e as duas ultimas posicoes pro rastro
typedef struct {
    int linha;                  // linha atual da bola na matriz
    int coluna;                 // coluna atual da bola na matriz
    int velocidade_base;        // quantidade de casas por passo de movimento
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
    int jogador_dono_do_efeito;   // 1 = efeito pertence ao Jogador 1, 2 = pertence ao Jogador 2/CPU
} ControlePowerUp;

// representa uma unica carta de habilidade exibida ao lado da quadra
typedef struct {
    int tipo_habilidade;                  // qual poder essa carta dispara
    int milissegundos_recarga_restantes;  // tempo real em ms ate a carta ficar pronta de novo
    int milissegundos_efeito_restantes;   // tempo real em ms ate o efeito ativo terminar
} CartaHabilidade;

// agrupa todas as cartas e efeitos ativos de um jogador
typedef struct {
    CartaHabilidade cartas[QUANTIDADE_CARTAS_POR_JOGADOR];
    int milissegundos_congelado;             // maior que 0 quando a raquete esta travada
    int milissegundos_escudo_ativo;          // maior que 0 quando o escudo esta ligado no gol
    int milissegundos_raquete_grande_carta;  // maior que 0 enquanto a carta Raquete+ esta ativa
} EstadoHabilidadesJogador;

// struct principal que junta todo o estado de uma partida em um lugar so
// em vez de passar varias variaveis soltas pras funcoes, passamos so um ponteiro EstadoPartida *partida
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
    EstadoHabilidadesJogador habilidades_jogador_1;
    EstadoHabilidadesJogador habilidades_jogador_2;
} EstadoPartida;

// devolve o ponteiro pras habilidades do jogador pedido pra evitar repetir if/else nas funcoes
static EstadoHabilidadesJogador *obter_habilidades_jogador(EstadoPartida *partida,
                                                           int numero_jogador) {
    if (numero_jogador == NUMERO_JOGADOR_1) {
        return &partida->habilidades_jogador_1;
    }
    return &partida->habilidades_jogador_2;
}

// recalcula a altura certa das duas raquetes combinando power-ups da quadra e carta Raquete+
// fazemos o calculo centralizado aqui pra um efeito nunca apagar o outro quando terminar
static void atualizar_alturas_das_raquetes(EstadoPartida *partida) {
    int altura_jogador_1 = ALTURA_RAQUETE_PADRAO;
    int altura_jogador_2 = ALTURA_RAQUETE_PADRAO;
    const ControlePowerUp *powerup = &partida->powerup;

    // primeiro aplica o efeito de encolher o rival caso esteja ativo na quadra
    if (powerup->tipo_efeito_ativo == POWERUP_ENCOLHE_RIVAL) {
        if (powerup->jogador_dono_do_efeito == NUMERO_JOGADOR_1) {
            altura_jogador_2 = ALTURA_RAQUETE_REDUZIDA;
        } else {
            altura_jogador_1 = ALTURA_RAQUETE_REDUZIDA;
        }
    }

    // depois aplica aumento de raquete vindo de power-up da quadra ou da carta do jogador
    if ((powerup->tipo_efeito_ativo == POWERUP_RAQUETE_GRANDE &&
         powerup->jogador_dono_do_efeito == NUMERO_JOGADOR_1) ||
        partida->habilidades_jogador_1.milissegundos_raquete_grande_carta > 0) {
        altura_jogador_1 = ALTURA_RAQUETE_AUMENTADA;
    }

    if ((powerup->tipo_efeito_ativo == POWERUP_RAQUETE_GRANDE &&
         powerup->jogador_dono_do_efeito == NUMERO_JOGADOR_2) ||
        partida->habilidades_jogador_2.milissegundos_raquete_grande_carta > 0) {
        altura_jogador_2 = ALTURA_RAQUETE_AUMENTADA;
    }

    partida->raquete_jogador_1.altura_atual = altura_jogador_1;
    partida->raquete_jogador_2.altura_atual = altura_jogador_2;

    // chamar com passo 0 empurra a raquete pra dentro caso ela tenha crescido perto da borda inferior
    mover_raquete_com_limites(&partida->raquete_jogador_1.linha_topo, 0,
                              partida->raquete_jogador_1.altura_atual);
    mover_raquete_com_limites(&partida->raquete_jogador_2.linha_topo, 0,
                              partida->raquete_jogador_2.altura_atual);
}

// prepara as 3 cartas do jogador com cooldown inicial escalonado no inicio da partida
// assim ninguem consegue soltar todos os poderes logo no primeiro segundo
static void inicializar_cartas_jogador(EstadoHabilidadesJogador *habilidades) {
    habilidades->cartas[INDICE_CARTA_RAQUETE].tipo_habilidade = CARTA_RAQUETE_GRANDE;
    habilidades->cartas[INDICE_CARTA_RAQUETE].milissegundos_recarga_restantes =
        COOLDOWN_INICIAL_CARTA_RAQUETE_MS;
    habilidades->cartas[INDICE_CARTA_RAQUETE].milissegundos_efeito_restantes = 0;

    habilidades->cartas[INDICE_CARTA_CONGELAR].tipo_habilidade = CARTA_CONGELAR_RIVAL;
    habilidades->cartas[INDICE_CARTA_CONGELAR].milissegundos_recarga_restantes =
        COOLDOWN_INICIAL_CARTA_CONGELAR_MS;
    habilidades->cartas[INDICE_CARTA_CONGELAR].milissegundos_efeito_restantes = 0;

    habilidades->cartas[INDICE_CARTA_ESCUDO].tipo_habilidade = CARTA_ESCUDO_DEFENSIVO;
    habilidades->cartas[INDICE_CARTA_ESCUDO].milissegundos_recarga_restantes =
        COOLDOWN_INICIAL_CARTA_ESCUDO_MS;
    habilidades->cartas[INDICE_CARTA_ESCUDO].milissegundos_efeito_restantes = 0;

    habilidades->milissegundos_congelado = 0;
    habilidades->milissegundos_escudo_ativo = 0;
    habilidades->milissegundos_raquete_grande_carta = 0;
}

// coloca a bola de volta no centro da quadra e zera o rastro
// recebe ponteiro pra Bola pra alterar a bola original diretamente
static void reiniciar_bola_no_centro(Bola *bola, int direcao_horizontal_inicial) {
    bola->linha = TOTAL_LINHAS_TELA / 2;
    bola->coluna = COLUNA_CENTRAL_QUADRA;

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

    // posiciona a raquete do Jogador 1 na esquerda, centralizada na vertical
    partida->raquete_jogador_1.altura_atual = ALTURA_RAQUETE_PADRAO;
    partida->raquete_jogador_1.coluna_fixa = COLUNA_RAQUETE_JOGADOR_1;
    partida->raquete_jogador_1.linha_topo = (TOTAL_LINHAS_TELA - ALTURA_RAQUETE_PADRAO) / 2;

    // posiciona a raquete do Jogador 2 ou CPU na direita, tambem centralizada
    partida->raquete_jogador_2.altura_atual = ALTURA_RAQUETE_PADRAO;
    partida->raquete_jogador_2.coluna_fixa = COLUNA_RAQUETE_JOGADOR_2;
    partida->raquete_jogador_2.linha_topo = (TOTAL_LINHAS_TELA - ALTURA_RAQUETE_PADRAO) / 2;

    // limpa todos os slots de power-ups da quadra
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

    // inicia as cartas dos dois lados ja com cooldown inicial para a partida comecar justa
    inicializar_cartas_jogador(&partida->habilidades_jogador_1);
    inicializar_cartas_jogador(&partida->habilidades_jogador_2);

    // define a velocidade base da bolinha e posiciona no centro da quadra
    partida->bola.velocidade_base = VELOCIDADE_BASE_BOLA;
    reiniciar_bola_no_centro(&partida->bola, 0);

    // define um dono inicial caso a bola ja bata num power-up antes de tocar em alguma raquete
    partida->ultimo_jogador_que_rebateu =
        (partida->bola.velocidade_horizontal > 0) ? NUMERO_JOGADOR_1 : NUMERO_JOGADOR_2;
}

// tenta ativar uma carta de habilidade pro jogador informado; devolve 1 se ativou ou 0 se em recarga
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

    // se ainda falta tempo de recarga, ignora o comando do jogador ou da IA
    if (carta_escolhida->milissegundos_recarga_restantes > 0) {
        return 0;
    }

    if (carta_escolhida->tipo_habilidade == CARTA_RAQUETE_GRANDE) {
        carta_escolhida->milissegundos_recarga_restantes = COOLDOWN_USO_CARTA_RAQUETE_MS;
        carta_escolhida->milissegundos_efeito_restantes = DURACAO_CARTA_RAQUETE_MS;
        habilidades_dono->milissegundos_raquete_grande_carta = DURACAO_CARTA_RAQUETE_MS;
        atualizar_alturas_das_raquetes(partida);
    } else if (carta_escolhida->tipo_habilidade == CARTA_CONGELAR_RIVAL) {
        carta_escolhida->milissegundos_recarga_restantes = COOLDOWN_USO_CARTA_CONGELAR_MS;
        carta_escolhida->milissegundos_efeito_restantes = DURACAO_CARTA_CONGELAR_MS;
        habilidades_adversario->milissegundos_congelado = DURACAO_CARTA_CONGELAR_MS;
    } else if (carta_escolhida->tipo_habilidade == CARTA_ESCUDO_DEFENSIVO) {
        carta_escolhida->milissegundos_recarga_restantes = COOLDOWN_USO_CARTA_ESCUDO_MS;
        carta_escolhida->milissegundos_efeito_restantes = DURACAO_CARTA_ESCUDO_MS;
        habilidades_dono->milissegundos_escudo_ativo = DURACAO_CARTA_ESCUDO_MS;
    }

    return 1;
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
        // R avisa o main pra comecar outra partida zerada na mesma configuracao
        if (tecla_lida == 'r' || tecla_lida == 'R') {
            return ACAO_REINICIAR_PARTIDA;
        }
        // P inverte o estado de pausa (se era 0 vira 1, se era 1 vira 0)
        if (tecla_lida == 'p' || tecla_lida == 'P') {
            partida->partida_pausada = !partida->partida_pausada;
            continue;
        }

        // se estiver pausado, pula o resto pra ninguem mexer ou gastar carta com o jogo parado
        if (partida->partida_pausada) {
            continue;
        }

        // controles de movimento do Jogador 1 (bloqueados se estiver congelado por carta rival)
        if ((tecla_lida == 'w' || tecla_lida == 'W') &&
            partida->habilidades_jogador_1.milissegundos_congelado == 0) {
            mover_raquete_com_limites(&partida->raquete_jogador_1.linha_topo,
                                      -PASSO_MOVIMENTO_RAQUETE,
                                      partida->raquete_jogador_1.altura_atual);
        } else if ((tecla_lida == 's' || tecla_lida == 'S') &&
                   partida->habilidades_jogador_1.milissegundos_congelado == 0) {
            mover_raquete_com_limites(&partida->raquete_jogador_1.linha_topo,
                                      PASSO_MOVIMENTO_RAQUETE,
                                      partida->raquete_jogador_1.altura_atual);
        }
        // cartas do Jogador 1 ativadas pelas teclas 1, 2 e 3
        else if (tecla_lida == TECLA_JOGADOR_1_CARTA_1) {
            ativar_carta_habilidade(partida, NUMERO_JOGADOR_1, INDICE_CARTA_RAQUETE);
        } else if (tecla_lida == TECLA_JOGADOR_1_CARTA_2) {
            ativar_carta_habilidade(partida, NUMERO_JOGADOR_1, INDICE_CARTA_CONGELAR);
        } else if (tecla_lida == TECLA_JOGADOR_1_CARTA_3) {
            ativar_carta_habilidade(partida, NUMERO_JOGADOR_1, INDICE_CARTA_ESCUDO);
        }
        // controles do Jogador 2: so funcionam se NAO estiver no modo contra a CPU
        else if (!partida->modo_contra_cpu && tecla_lida == TECLA_SETA_CIMA &&
                 partida->habilidades_jogador_2.milissegundos_congelado == 0) {
            mover_raquete_com_limites(&partida->raquete_jogador_2.linha_topo,
                                      -PASSO_MOVIMENTO_RAQUETE,
                                      partida->raquete_jogador_2.altura_atual);
        } else if (!partida->modo_contra_cpu && tecla_lida == TECLA_SETA_BAIXO &&
                   partida->habilidades_jogador_2.milissegundos_congelado == 0) {
            mover_raquete_com_limites(&partida->raquete_jogador_2.linha_topo,
                                      PASSO_MOVIMENTO_RAQUETE,
                                      partida->raquete_jogador_2.altura_atual);
        }
        // cartas do Jogador 2 ativadas pelas teclas 7, 8 e 9 no modo 2 jogadores
        else if (!partida->modo_contra_cpu && tecla_lida == TECLA_JOGADOR_2_CARTA_1) {
            ativar_carta_habilidade(partida, NUMERO_JOGADOR_2, INDICE_CARTA_RAQUETE);
        } else if (!partida->modo_contra_cpu && tecla_lida == TECLA_JOGADOR_2_CARTA_2) {
            ativar_carta_habilidade(partida, NUMERO_JOGADOR_2, INDICE_CARTA_CONGELAR);
        } else if (!partida->modo_contra_cpu && tecla_lida == TECLA_JOGADOR_2_CARTA_3) {
            ativar_carta_habilidade(partida, NUMERO_JOGADOR_2, INDICE_CARTA_ESCUDO);
        }
    }

    return RESULTADO_CONTINUAR_PARTIDA;
}

// subtrai milissegundos_decorridos garantindo que o contador nunca fique negativo
static int descontar_milissegundos(int tempo_restante_ms, int milissegundos_decorridos) {
    int novo_tempo_ms = tempo_restante_ms - milissegundos_decorridos;
    return (novo_tempo_ms > 0) ? novo_tempo_ms : 0;
}

// desconta o tempo real decorrido das recargas e duracoes das cartas de um jogador
static void atualizar_temporizadores_habilidades_jogador(EstadoPartida *partida,
                                                         EstadoHabilidadesJogador *habilidades,
                                                         int milissegundos_decorridos) {
    int indice_carta;

    for (indice_carta = 0; indice_carta < QUANTIDADE_CARTAS_POR_JOGADOR; indice_carta++) {
        if (habilidades->cartas[indice_carta].milissegundos_recarga_restantes > 0) {
            habilidades->cartas[indice_carta].milissegundos_recarga_restantes =
                descontar_milissegundos(
                    habilidades->cartas[indice_carta].milissegundos_recarga_restantes,
                    milissegundos_decorridos);
        }
        if (habilidades->cartas[indice_carta].milissegundos_efeito_restantes > 0) {
            habilidades->cartas[indice_carta].milissegundos_efeito_restantes =
                descontar_milissegundos(
                    habilidades->cartas[indice_carta].milissegundos_efeito_restantes,
                    milissegundos_decorridos);
        }
    }

    if (habilidades->milissegundos_congelado > 0) {
        habilidades->milissegundos_congelado =
            descontar_milissegundos(habilidades->milissegundos_congelado, milissegundos_decorridos);
    }

    if (habilidades->milissegundos_escudo_ativo > 0) {
        habilidades->milissegundos_escudo_ativo =
            descontar_milissegundos(habilidades->milissegundos_escudo_ativo, milissegundos_decorridos);
    }

    if (habilidades->milissegundos_raquete_grande_carta > 0) {
        habilidades->milissegundos_raquete_grande_carta =
            descontar_milissegundos(habilidades->milissegundos_raquete_grande_carta,
                                    milissegundos_decorridos);
        // quando o efeito da carta Raquete+ acaba, recalcula o tamanho da barra
        if (habilidades->milissegundos_raquete_grande_carta == 0) {
            atualizar_alturas_das_raquetes(partida);
        }
    }
}

// faz a IA decidir quando disparar suas cartas de acordo com a dificuldade escolhida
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
        // no Facil a IA demora pra checar as cartas e so usa de vez em quando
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
            habilidades_cpu->cartas[INDICE_CARTA_ESCUDO].milissegundos_recarga_restantes == 0) {
            ativar_carta_habilidade(partida, NUMERO_JOGADOR_2, INDICE_CARTA_ESCUDO);
        } else if (!bola_indo_para_direita && bola->coluna <= COLUNA_CENTRAL_QUADRA &&
                   habilidades_cpu->cartas[INDICE_CARTA_CONGELAR].milissegundos_recarga_restantes == 0) {
            ativar_carta_habilidade(partida, NUMERO_JOGADOR_2, INDICE_CARTA_CONGELAR);
        } else if (bola_indo_para_direita &&
                   habilidades_cpu->cartas[INDICE_CARTA_RAQUETE].milissegundos_recarga_restantes == 0) {
            ativar_carta_habilidade(partida, NUMERO_JOGADOR_2, INDICE_CARTA_RAQUETE);
        }
        return;
    }

    // no Dificil a IA avalia todo ciclo e usa cada carta no momento mais vantajoso:
    // escudo como defesa de emergencia, congelar quando a bola vai pro P1 e Raquete+ no ataque
    if (bola_indo_para_direita &&
        bola->coluna >= (COLUNA_FIM_QUADRA - DISTANCIA_PERIGO_GOL_CPU) &&
        bola_fora_da_raquete_cpu &&
        habilidades_cpu->cartas[INDICE_CARTA_ESCUDO].milissegundos_recarga_restantes == 0) {
        ativar_carta_habilidade(partida, NUMERO_JOGADOR_2, INDICE_CARTA_ESCUDO);
    }

    if (!bola_indo_para_direita &&
        bola->coluna <= COLUNA_CENTRAL_QUADRA &&
        habilidades_cpu->cartas[INDICE_CARTA_CONGELAR].milissegundos_recarga_restantes == 0) {
        ativar_carta_habilidade(partida, NUMERO_JOGADOR_2, INDICE_CARTA_CONGELAR);
    }

    if (bola_indo_para_direita &&
        bola->coluna >= COLUNA_CENTRAL_QUADRA &&
        habilidades_cpu->cartas[INDICE_CARTA_RAQUETE].milissegundos_recarga_restantes == 0) {
        ativar_carta_habilidade(partida, NUMERO_JOGADOR_2, INDICE_CARTA_RAQUETE);
    }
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

    // se o Jogador 1 usou a carta Congelar, a CPU tambem fica travada ate acabar o efeito
    if (partida->habilidades_jogador_2.milissegundos_congelado > 0) {
        return;
    }

    if (partida->dificuldade_ia == DIFICULDADE_IA_FACIL) {
        intervalo_reacao = INTERVALO_REACAO_CPU_FACIL;
        margem_tolerancia = MARGEM_ERRO_CPU_FACIL;
        // no Facil a CPU so comeca a se mexer depois que a bola atravessa a rede central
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

    // no Dificil, enquanto a bola esta indo pra esquerda, a CPU volta pro meio da quadra
    // pra nao ficar presa num canto esperando a proxima rebatida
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

// atualiza o tempo de duracao do power-up ativo na quadra e faz nascer novos itens nos slots livres
static void atualizar_temporizadores_powerup(EstadoPartida *partida) {
    ControlePowerUp *powerup = &partida->powerup;
    int indice_item;
    int indice_livre = -1;

    // se tiver algum efeito rolando, vai descontando 1 ciclo por quadro
    if (powerup->ciclos_restantes_efeito > 0) {
        powerup->ciclos_restantes_efeito--;
        if (powerup->ciclos_restantes_efeito == 0) {
            powerup->tipo_efeito_ativo = POWERUP_NENHUM;
            atualizar_alturas_das_raquetes(partida);
        }
    }

    // procura o primeiro slot livre no vetor de power-ups
    for (indice_item = 0; indice_item < MAXIMO_POWERUPS_NA_QUADRA; indice_item++) {
        if (!powerup->itens[indice_item].ativo_na_quadra) {
            indice_livre = indice_item;
            break;
        }
    }

    // se ainda cabe mais power-up na quadra, conta regressivamente ate nascer o proximo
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

            // reinicia o timer pra continuar spawnando ate encher o limite da quadra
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

        // abs() devolve a distancia positiva entre a bola e o centro do bloco 3x5
        int distancia_vertical = abs(partida->bola.linha - item->linha);
        int distancia_horizontal = abs(partida->bola.coluna - item->coluna);

        if (distancia_vertical <= RAIO_COLETA_VERTICAL_POWERUP &&
            distancia_horizontal <= RAIO_COLETA_HORIZONTAL_POWERUP) {
            powerup->tipo_efeito_ativo = item->tipo;
            powerup->jogador_dono_do_efeito = partida->ultimo_jogador_que_rebateu;
            powerup->ciclos_restantes_efeito = DURACAO_EFEITO_POWERUP;

            // recalcula as raquetes preservando qualquer carta Raquete+ que ja esteja ligada
            atualizar_alturas_das_raquetes(partida);

            // remove apenas o item coletado; os outros continuam na quadra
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

// limpa congelamento pendente depois de um gol pra ninguem comecar o proximo ponto travado
static void limpar_congelamento_apos_ponto(EstadoPartida *partida) {
    partida->habilidades_jogador_1.milissegundos_congelado = 0;
    partida->habilidades_jogador_2.milissegundos_congelado = 0;
    partida->habilidades_jogador_1.cartas[INDICE_CARTA_CONGELAR].milissegundos_efeito_restantes = 0;
    partida->habilidades_jogador_2.cartas[INDICE_CARTA_CONGELAR].milissegundos_efeito_restantes = 0;
}

// movimenta a bolinha, resolve colisoes com bordas/raquetes/escudos e checa se alguem fez ponto
static int atualizar_fisica_e_pontuacao(EstadoPartida *partida) {
    Bola *bola = &partida->bola;
    Raquete *raquete_esquerda = &partida->raquete_jogador_1;
    Raquete *raquete_direita = &partida->raquete_jogador_2;
    int total_passos_neste_ciclo;
    int passo_atual;

    // aplica cadencia reduzida em ~40% mantendo a taxa de quadros alta pro teclado responder bem:
    // - modo Turbo: 1,2 passos por ciclo em media
    // - bola acelerada pelas rebatidas: 0,9 passos por ciclo em media
    // - ritmo normal: 0,6 passos por ciclo em media (anda nas fases 0, 2 e 4 de cada 5 ciclos)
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

    // executa um passo de 1 casa por vez dentro do for pra bola nunca pular raquetes, escudos ou itens
    for (passo_atual = 0; passo_atual < total_passos_neste_ciclo; passo_atual++) {
        // empurra a fila do rastro: o recente vira antigo, e a posicao atual vira o recente
        bola->linha_rastro_antigo = bola->linha_rastro_recente;
        bola->coluna_rastro_antigo = bola->coluna_rastro_recente;
        bola->linha_rastro_recente = bola->linha;
        bola->coluna_rastro_recente = bola->coluna;

        // atualiza a coordenada da bola somando a velocidade vertical e horizontal
        bola->linha += bola->velocidade_vertical;
        bola->coluna += bola->velocidade_horizontal;

        // depois de andar, checa se passou por cima de algum power-up
        verificar_coleta_de_powerup(partida);

        // colisao com o teto (linha 1) e com o chao (penultima linha)
        if (bola->linha <= 1) {
            bola->linha = 1;
            bola->velocidade_vertical = 1;
        } else if (bola->linha >= TOTAL_LINHAS_TELA - 2) {
            bola->linha = TOTAL_LINHAS_TELA - 2;
            bola->velocidade_vertical = -1;
        }

        // colisao com a raquete esquerda (Jogador 1)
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

        // colisao com a raquete direita (Jogador 2 ou CPU)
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

        // chegou na linha de defesa do lado esquerdo: checa escudo antes de marcar ponto
        if (bola->velocidade_horizontal < 0 && bola->coluna <= COLUNA_ESCUDO_JOGADOR_1) {
            if (partida->habilidades_jogador_1.milissegundos_escudo_ativo > 0) {
                // o escudo salva o gol uma vez, rebate a bola pra direita e se desfaz
                bola->coluna = COLUNA_ESCUDO_JOGADOR_1;
                bola->velocidade_horizontal = 1;
                partida->habilidades_jogador_1.milissegundos_escudo_ativo = 0;
                partida->habilidades_jogador_1.cartas[INDICE_CARTA_ESCUDO].milissegundos_efeito_restantes = 0;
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
        }
        // chegou na linha de defesa do lado direito: checa escudo antes de marcar ponto
        else if (bola->velocidade_horizontal > 0 && bola->coluna >= COLUNA_ESCUDO_JOGADOR_2) {
            if (partida->habilidades_jogador_2.milissegundos_escudo_ativo > 0) {
                bola->coluna = COLUNA_ESCUDO_JOGADOR_2;
                bola->velocidade_horizontal = -1;
                partida->habilidades_jogador_2.milissegundos_escudo_ativo = 0;
                partida->habilidades_jogador_2.cartas[INDICE_CARTA_ESCUDO].milissegundos_efeito_restantes = 0;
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

// monta o texto curto que aparece na borda inferior dizendo qual power-up esta ativo
// recebe const EstadoPartida * porque essa funcao so le os dados e nao modifica nada na partida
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
        // quando nao tem nenhum efeito ativo, mostra a legenda resumida pros jogadores lembrarem
        sprintf(destino_texto, "[+]Raq [!]Turbo [-]Rival");
    }
}

// devolve o nome curto que aparece dentro da caixinha da carta de habilidade
static const char *obter_nome_carta(int tipo_habilidade) {
    if (tipo_habilidade == CARTA_RAQUETE_GRANDE) {
        return "Raquete+";
    }
    if (tipo_habilidade == CARTA_CONGELAR_RIVAL) {
        return "Congelar";
    }
    return "Escudo";
}

// converte a contagem regressiva de milissegundos pra segundos arredondados pra cima
static int converter_milissegundos_para_segundos(int quantidade_milissegundos) {
    return (quantidade_milissegundos + MILISSEGUNDOS_POR_SEGUNDO - 1) / MILISSEGUNDOS_POR_SEGUNDO;
}

// desenha todas as 3 cartas de um jogador fora da quadra (painel esquerdo pro P1, direito pro P2/CPU)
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

    // escolhe o titulo do painel lateral de acordo com quem controla aquele lado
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

        // Jogador 1 usa 1, 2, 3; Jogador 2 usa 7, 8, 9; contra CPU mostra 1, 2, 3 no painel da IA
        if (numero_jogador == NUMERO_JOGADOR_2 && !partida->modo_contra_cpu) {
            numero_tecla = (char)(TECLA_JOGADOR_2_CARTA_1 + indice_carta);
        } else {
            numero_tecla = (char)(TECLA_JOGADOR_1_CARTA_1 + indice_carta);
        }

        if (carta->milissegundos_efeito_restantes > 0) {
            int segundos_ativos =
                converter_milissegundos_para_segundos(carta->milissegundos_efeito_restantes);
            sprintf(texto_estado, "ATIVO: %02ds", segundos_ativos);
            estado_visual = ESTADO_CARTA_ATIVA;
        } else if (carta->milissegundos_recarga_restantes > 0) {
            int segundos_recarga =
                converter_milissegundos_para_segundos(carta->milissegundos_recarga_restantes);
            sprintf(texto_estado, "%02ds", segundos_recarga);
            estado_visual = ESTADO_CARTA_RECARREGANDO;
        } else {
            sprintf(texto_estado, "PRONTO");
            estado_visual = ESTADO_CARTA_PRONTA;
        }

        desenhar_carta_habilidade(linha_topo_carta, coluna_painel, numero_tecla,
                                  obter_nome_carta(carta->tipo_habilidade),
                                  texto_estado, estado_visual, codigo_cor_jogador);
    }

    // mostra um resumo curto de teclas e alertas logo abaixo das 3 cartas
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

    if (habilidades->milissegundos_congelado > 0) {
        desenhar_texto_na_matriz(LINHA_ALERTA_ESTADO_PAINEL, coluna_painel,
                                 "CONGELADO!", COR_BORDA_ARENA);
    }

    if (habilidades->milissegundos_escudo_ativo > 0) {
        desenhar_texto_na_matriz(LINHA_ESCUDO_ATIVO_PAINEL, coluna_painel,
                                 "Escudo ativo", COR_DESTAQUE_MENU);
    }
}

// remonta toda a matriz do quadro atual na ordem certa e envia pro terminal
static void desenhar_quadro_da_partida(const EstadoPartida *partida) {
    char texto_status_hud[TAMANHO_BUFFER_STATUS];
    int indice_item;
    int modo_turbo_ativo = (partida->powerup.tipo_efeito_ativo == POWERUP_BOLA_TURBO);
    // no modo turbo a bola e o rastro ficam vermelhos pra dar destaque visual
    int cor_atual_bola = modo_turbo_ativo ? COR_MODO_TURBO : COR_BOLA_NORMAL;
    int cor_rastro_antigo = modo_turbo_ativo ? COR_MODO_TURBO : COR_TEXTO_PADRAO;
    char simbolo_raquete_1 = (partida->habilidades_jogador_1.milissegundos_congelado > 0)
                                 ? SIMBOLO_RAQUETE_CONGELADA
                                 : SIMBOLO_RAQUETE_NORMAL;
    int cor_raquete_1 = (partida->habilidades_jogador_1.milissegundos_congelado > 0)
                            ? COR_BORDA_ARENA
                            : COR_JOGADOR_1;
    char simbolo_raquete_2 = (partida->habilidades_jogador_2.milissegundos_congelado > 0)
                                 ? SIMBOLO_RAQUETE_CONGELADA
                                 : SIMBOLO_RAQUETE_NORMAL;
    int cor_raquete_2 = (partida->habilidades_jogador_2.milissegundos_congelado > 0)
                            ? COR_BORDA_ARENA
                            : COR_JOGADOR_2;

    // 1) apaga tudo do quadro passado e desenha a quadra central com a rede (1)
    limpar_matriz_tela();
    desenhar_borda_arena(1);

    // 2) escreve o placar na borda de cima e o status dos power-ups na borda de baixo da quadra
    desenhar_placar_no_topo(partida->pontos_jogador_1,
                            partida->pontos_jogador_2,
                            partida->modo_contra_cpu,
                            partida->dificuldade_ia,
                            PONTOS_PARA_VITORIA);
    formatar_status_powerup(partida, texto_status_hud);
    desenhar_barra_status_powerup(texto_status_hud);

    // 3) desenha as cartas numeradas nos paineis externos da esquerda (P1) e direita (P2/CPU)
    desenhar_painel_cartas_jogador(partida, NUMERO_JOGADOR_1, COLUNA_PAINEL_ESQUERDO);
    desenhar_painel_cartas_jogador(partida, NUMERO_JOGADOR_2, COLUNA_PAINEL_DIREITO);

    // 4) desenha os escudos defensivos caso algum jogador tenha ativado a carta Escudo
    if (partida->habilidades_jogador_1.milissegundos_escudo_ativo > 0) {
        desenhar_escudo_vertical(COLUNA_ESCUDO_JOGADOR_1,
                                 SIMBOLO_ESCUDO_ESQUERDA, COR_DESTAQUE_MENU);
    }
    if (partida->habilidades_jogador_2.milissegundos_escudo_ativo > 0) {
        desenhar_escudo_vertical(COLUNA_ESCUDO_JOGADOR_2,
                                 SIMBOLO_ESCUDO_DIREITA, COR_DESTAQUE_MENU);
    }

    // 5) desenha todos os power-ups ativos na quadra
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

    // 6) desenha as raquetes dos dois lados (ficam ciano com '~' quando congeladas)
    desenhar_raquete_vertical(partida->raquete_jogador_1.linha_topo,
                              partida->raquete_jogador_1.coluna_fixa,
                              partida->raquete_jogador_1.altura_atual,
                              simbolo_raquete_1, cor_raquete_1);
    desenhar_raquete_vertical(partida->raquete_jogador_2.linha_topo,
                              partida->raquete_jogador_2.coluna_fixa,
                              partida->raquete_jogador_2.altura_atual,
                              simbolo_raquete_2, cor_raquete_2);

    // 7) desenha o rastro antigo (.), depois o recente (*) e por ultimo a bola (O)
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

    // 8) se estiver pausado, escreve o aviso bem no meio da quadra por cima de tudo
    if (partida->partida_pausada) {
        desenhar_texto_centralizado_na_quadra(TOTAL_LINHAS_TELA / 2,
                                              " PAUSADO (P para voltar) ",
                                              COR_DESTAQUE_MENU);
    }

    // 9) por fim manda a matriz pronta pro terminal
    renderizar_matriz_na_tela();
}

// executa o game loop completo de uma partida ate ela terminar, reiniciar ou sair
static int executar_partida(int modo_contra_cpu, int dificuldade_ia) {
    EstadoPartida partida;
    int resultado_acao;
    unsigned long tempo_quadro_anterior_ms;

    // zera e prepara todas as variaveis dentro da struct partida
    inicializar_estado_da_partida(&partida, modo_contra_cpu, dificuldade_ia);

    // liga o modo nao bloqueante (1) pro loop nao parar esperando o usuario apertar tecla
    configurar_leitura_nao_bloqueante(1);

    // marca o relogio inicial pra medir exatamente quantos milissegundos reais passam por quadro
    tempo_quadro_anterior_ms = obter_tempo_atual_ms();

    while (1) {
        unsigned long tempo_quadro_atual_ms = obter_tempo_atual_ms();
        int milissegundos_decorridos = (int)(tempo_quadro_atual_ms - tempo_quadro_anterior_ms);
        tempo_quadro_anterior_ms = tempo_quadro_atual_ms;

        // limita saltos grandes caso o jogo tenha parado por pausa de gol ou movimentacao da janela
        if (milissegundos_decorridos < 0) {
            milissegundos_decorridos = 0;
        } else if (milissegundos_decorridos > LIMITE_DELTA_QUADRO_MS) {
            milissegundos_decorridos = LIMITE_DELTA_QUADRO_MS;
        }

        // primeiro le todas as teclas apertadas nesse frame
        resultado_acao = processar_entrada_do_teclado(&partida);
        if (resultado_acao != RESULTADO_CONTINUAR_PARTIDA) {
            return resultado_acao;
        }

        // so atualiza a logica do jogo se nao estiver pausado
        if (!partida.partida_pausada) {
            partida.contador_ciclos++;
            atualizar_temporizadores_powerup(&partida);
            atualizar_temporizadores_habilidades_jogador(&partida,
                                                         &partida.habilidades_jogador_1,
                                                         milissegundos_decorridos);
            atualizar_temporizadores_habilidades_jogador(&partida,
                                                         &partida.habilidades_jogador_2,
                                                         milissegundos_decorridos);
            decidir_uso_cartas_cpu(&partida);
            atualizar_movimento_da_cpu(&partida);

            resultado_acao = atualizar_fisica_e_pontuacao(&partida);
            if (resultado_acao != RESULTADO_CONTINUAR_PARTIDA) {
                return resultado_acao;
            }
        }

        // desenha o estado atualizado na tela e aguarda antes do proximo quadro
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

    // loop geral do programa: mostra menu -> (dificuldade se vs CPU) -> joga -> repete ou sai
    while (1) {
        int modo_contra_cpu;
        int dificuldade_ia = DIFICULDADE_IA_MEDIO;

        opcao_escolhida_no_menu = exibir_menu_inicial();

        // se escolheu Q ou ESC no menu, sai do while e fecha o programa
        if (opcao_escolhida_no_menu == OPCAO_MENU_SAIR) {
            break;
        }

        modo_contra_cpu = (opcao_escolhida_no_menu == OPCAO_MENU_UM_JOGADOR);

        // quando escolhe 1 Jogador, abre a tela de dificuldade antes de entrar na quadra
        if (modo_contra_cpu) {
            dificuldade_ia = exibir_menu_dificuldade_ia();
            if (dificuldade_ia == DIFICULDADE_IA_SAIR) {
                break;
            }
            if (dificuldade_ia == DIFICULDADE_IA_VOLTAR) {
                continue;
            }
        }

        // do-while garante que a partida rode pelo menos uma vez
        // se o usuario apertar R durante a partida ou na tela final, recomeca no mesmo modo e nivel
        do {
            acao_pos_partida = executar_partida(modo_contra_cpu, dificuldade_ia);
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
