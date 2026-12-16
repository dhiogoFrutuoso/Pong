# Pong em C (bibtela)

**Disciplina:** Programação Estruturada  
**Professor:** Eleudson Queiroz  
**Equipe:** José Dhiogo Frutuoso da Silva e Francisco Rafael Araújo Lopes  
**Repositório:** https://github.com/dhiogoFrutuoso/Pong

---

## Estrutura do Projeto

- `bibtela.h` e `bibtela.c`: biblioteca TUI adaptada pela equipe com matriz lógica (`22x100`), deixando uma quadra central ampla (`70` colunas) e painéis laterais externos (`14` colunas de cada lado) para as cartas de habilidade, ajuste automático da janela do console no Windows, suporte a cores, renderização sem piscar, leitura não bloqueante de teclas (`ler_tecla_pressionada`), relógio em milissegundos reais (`obter_tempo_atual_ms`), movimentação de raquetes com limites (`mover_raquete_com_limites`), placar no topo, menu inicial, menu de dificuldade da CPU, cartas de habilidade (`desenhar_carta_habilidade`), escudo (`desenhar_escudo_vertical`) e barra de status de Power-Ups.
- `pong.c`: lógica do jogo organizada em `structs` (`EstadoPartida`, `Raquete`, `Bola`, `ControlePowerUp`, `CartaHabilidade`, `EstadoHabilidadesJogador`), contendo física de colisão com cadência balanceada, 3 níveis de IA da CPU (Fácil, Médio e Difícil), sistema de cartas com recarga inicial e por uso, power-ups na quadra, pontuação, condição de vitória e reinício de partida.

---

## Controles

- **Jogador 1 (esquerda):** `W` e `S` para mover | `1`, `2` e `3` para ativar as cartas de habilidade
- **Jogador 2 (direita, modo Multiplayer):** `Seta para cima` e `Seta para baixo` para mover | `7`, `8` e `9` para ativar as cartas de habilidade
- **Pausar / Retomar:** `P`
- **Nova partida:** `R`
- **Menu (ao fim da partida ou na escolha de dificuldade):** `M`
- **Sair:** `Q` ou `ESC`

---

## Como usamos a IA no projeto

A gente desenvolveu toda a estrutura, as regras do jogo e o design das mecânicas na mão (uns 85% do projeto), incluindo a separação entre `bibtela.h`, `bibtela.c` e `pong.c`, a matriz da tela, os menus, os power-ups na quadra, as cartas de habilidade com recarga, os níveis da CPU, o placar e a organização em Clean Code.

Usamos a IA em cerca de 15% do trabalho, apenas como apoio pra destravar problemas técnicos mais chatos ou bugs específicos: a leitura do teclado sem travar o loop (principalmente as setas), como atualizar a matriz sem piscar e com cores no Windows/Linux, erros de colisão e travamento da bolinha, conflito entre efeitos de tamanho da raquete, isolamento de colunas na matriz ampliada (`22x100`) e a correção do cronômetro de cooldown usando o relógio real do sistema.

---

## Fator Inovador

Além do Pong básico, colocamos algumas novidades no jogo:
- **Modo 1 ou 2 Jogadores:** o modelo original só permitia dois jogadores no mesmo teclado. Agora o jogo abre com um menu inicial onde dá pra escolher entre **1 Jogador** (contra a CPU) ou **2 Jogadores** (multiplayer local).
- **Condição de vitória e tela final:** no modelo original o placar subia sem parar e a partida nunca acabava. Agora vence quem fizer **5 pontos** primeiro, e aparece uma tela de fim de partida com o vencedor e as opções de jogar de novo (`R`), voltar ao menu (`M`) ou sair (`Q`).
- **Cartas de Habilidade com Cooldown:** fora da quadra, na esquerda (Jogador 1) e na direita (Jogador 2 ou CPU), ficam 3 cartas numeradas: `Raquete+` (aumenta a barra temporariamente), `Congelar` (trava a raquete do adversário por alguns segundos) e `Escudo` (cria uma barreira na linha do gol que rebate a bola uma vez). Todas começam a partida em recarga escalonada pra ninguém soltar tudo logo no início, e a CPU também decide quando usar as cartas dela conforme a dificuldade.
- **Níveis de Dificuldade da CPU:** ao escolher jogar contra a IA, dá pra selecionar entre **Fácil** (reação mais lenta e uso raro de cartas), **Médio** (equilibrado) e **Difícil** (reação a cada ciclo, reposicionamento no centro e uso tático de cartas).
- **Power-Ups na quadra:** durante a partida ainda aparecem itens coletáveis no meio da arena: `[+]` aumenta a raquete, `[!]` ativa a bola turbo e `[-]` encolhe a raquete do adversário, com uma barra embaixo mostrando qual efeito está ativo.
- **Rastro na bolinha e cores:** a bola deixa um rastro curto (`*` e `.`), muda de cor no Turbo, a raquete fica ciano (`~`) quando congelada e o jogo roda com cores no Windows e no Linux (`ncurses`).
- **Pausa e nova partida:** dá pra pausar com `P` e reiniciar na hora com `R`.

---

## Diário de Prompts

### 1. Leitura das teclas sem travar o jogo
- **Data/Hora:** 25/11/2026 - 19:42
- **Quem usou:** José Dhiogo Frutuoso da Silva
- **Modelo:** Neon 4
- **Prompt:**
  > to fazendo um pong em C usando uma bibtela propria e preciso ler as teclas W, S e as setas pra cima e pra baixo sem o jogo travar esperando o usuario apertar. no linux vou usar ncurses mas to testando no windows com mingw. como faço a funcao ler_tecla funcionar nos dois?
- **O que aproveitamos:** Usamos a ideia de juntar `nodelay(stdscr, TRUE)` e `keypad(stdscr, TRUE)` no Linux com `_kbhit()` e `_getch()` no Windows (tratando o código 224 das setas), retornando umas constantes próprias (`TECLA_SETA_CIMA`, `TECLA_SETA_BAIXO`, `TECLA_NENHUMA`) no `bibtela.h`.

---

### 2. Tela piscando e cores no terminal
- **Data/Hora:** 26/11/2026 - 15:18
- **Quem usou:** Francisco Rafael Araújo Lopes
- **Modelo:** Neon 4
- **Prompt:**
  > minha funcao de desenhar a tela ta usando system("cls") e fica piscando demais no windows, alem de ficar tudo branco. como eu faço pra imprimir a matriz sem piscar e colocar cor nas raquetes e na bolinha, funcionando tanto no windows quanto na ncurses?
- **O que aproveitamos:** Trocamos o `cls` por `SetConsoleCursorPosition` voltando o cursor pro `(0,0)` no Windows e colocamos uma matriz paralela `matriz_cores` usando `SetConsoleTextAttribute` no Windows e `init_pair`/`COLOR_PAIR` na `ncurses`.

---

### 3. Bug na colisão da bolinha e aumento de velocidade
- **Data/Hora:** 26/11/2026 - 21:07
- **Quem usou:** José Dhiogo Frutuoso da Silva
- **Modelo:** Neon 4
- **Prompt:**
  > no meu pong.c a bolinha as vezes atravessa a raquete ou fica batendo presa na borda de cima. como ajusto o if da colisao pra ela rebater direito, mudar o angulo dependendo se bateu em cima ou embaixo da raquete e ir ficando mais rapida a cada 4 rebatidas?
- **O que aproveitamos:** Ajustamos a checagem da coluna ao lado da raquete verificando a direção (`velocidade_horizontal < 0` ou `> 0`), mudamos a `velocidade_vertical` dependendo da metade da raquete que a bola bate e colocamos o contador de rebatidas pra acelerar depois de 4 trocas.

---

### 4. Erro de ncurses.h no Git Bash
- **Data/Hora:** 27/11/2026 - 20:51
- **Quem usou:** José Dhiogo Frutuoso da Silva
- **Modelo:** Neon 4
- **Prompt:**
  > fui compilar no git bash com gcc pong.c bibtela.c -o pong.exe -lncurses e deu erro que nao achou ncurses.h. como uso #ifdef _WIN32 na bibtela pra compilar direto no git bash sem instalar nada e continuar funcionando com -lncurses no linux?
- **O que aproveitamos:** Colocamos os blocos `#ifdef _WIN32` / `#else` no `bibtela.h` e `bibtela.c` pra compilar direto com `gcc pong.c bibtela.c -o pong.exe` no Windows e rodar com `winpty ./pong.exe` no Git Bash.

---

### 5. Bug na hora de ativar o power up quando a bola pega
- **Data/Hora:** 02/12/2026 - 22:30
- **Quem usou:** Francisco Rafael Araújo Lopes
- **Modelo:** Neon 4
- **Prompt:**
  > como eu posso fazer esse sistema de power ups quando o power up for pego o efeito ativar? eu consegui criar o efeito e desenhar o bloquinho no meio da quadra, mas nao sei como fazer o efeito ser ativo quando o power up for pego pela bola, as vezes passa direto ou ativa pro cara errado
- **O que aproveitamos:** Colocamos a checagem dentro do `for` que anda a bola de 1 em 1 casa, testando a distância absoluta (`abs`) até o bloco 3x5 e usando `ultimo_jogador_que_rebateu` pra saber quem pegou.

---

### 6. Bola muito rápida e raquete pesada
- **Data/Hora:** 11/12/2026 - 19:38
- **Quem usou:** Francisco Rafael Araújo Lopes
- **Modelo:** Neon 4
- **Prompt:**
  > tentei deixar a bola mais devagar aumentando o Sleep do loop, mas ai a barra do jogador ficou muito lenta e travada pra mexer no W e S. tem como deixar so a bola mais lenta sem estragar a velocidade da raquete?
- **O que aproveitamos:** Deixamos o `Sleep` em `12` ms pro teclado responder normal e fizemos a bola andar só em 3 de cada 5 ciclos no ritmo normal, além de aumentar o passo da raquete do jogador pra `2` e manter a CPU em `1`.

---

### 7. Raquete da CPU tremendo na dificuldade difícil
- **Data/Hora:** 11/12/2026 - 20:04
- **Quem usou:** José Dhiogo Frutuoso da Silva
- **Modelo:** Neon 4
- **Prompt:**
  > fiz os niveis de dificuldade da cpu e no dificil tentei fazer ela voltar pro meio da quadra quando a bola vai pro outro lado, so que agora a raquete fica subindo e descendo tremendo sem parar, oque pode ser?
- **O que aproveitamos:** Vimos que o centro da raquete ficava oscilando quando ela passava do ponto, aí travamos o passo da CPU em `1` e colocamos uma margem de tolerância antes de mover em `atualizar_movimento_da_cpu()`.

---

### 8. Cartas de fora da quadra invadindo o placar e bug na raquete+
- **Data/Hora:** 11/12/2026 - 20:32
- **Quem usou:** Francisco Rafael Araújo Lopes
- **Modelo:** Neon 4
- **Prompt:**
  > coloquei umas cartas de poder do lado de fora da quadra usando a matriz da bibtela, so que o placar e os power ups estao bugando e entrando no meio das cartas, e quando acaba a carta de aumentar raquete ela volta pro tamanho normal mesmo se eu tiver pego o [+] no meio da quadra. como separo isso na matriz e paro de bugar o tamanho?
- **O que aproveitamos:** Separamos as colunas da quadra (`COLUNA_INICIO_QUADRA` e `COLUNA_FIM_QUADRA`) dos painéis dos lados dentro da matriz `22x100` e juntamos o cálculo do tamanho da barra numa função só (`atualizar_alturas_das_raquetes()`).

---

### 9. Segundos das cartas demorando demais pra passar
- **Data/Hora:** 11/12/2026 - 21:18
- **Quem usou:** José Dhiogo Frutuoso da Silva
- **Modelo:** Neon 4
- **Prompt:**
  > o cooldown das cartas era pra descer de 1 em 1 segundo certinho, mas eu fiz diminuindo por volta do loop com Sleep(12) e na tela 1 segundo ta durando quase uns 3 segundos no relogio. pq ta atrasando tanto assim e como faço pra contar o segundo real?
- **O que aproveitamos:** O `Sleep(12)` mais o tempo de desenhar no terminal faz cada frame passar de 20 ms, então criamos `obter_tempo_atual_ms()` usando `GetTickCount()` no Windows e `gettimeofday()` no Linux pra descontar os milissegundos reais.

---

## Configuração do Ambiente de Desenvolvimento

### O que usamos
- **Editor:** VS Code (com a extensão de C/C++ da Microsoft)
- **Compilador:** GCC (MinGW-w64 no Windows / GCC no Linux)
- **Terminal e Git:** Git Bash e GitHub
- **IA:** Neon 4 (pelo navegador)

### Passo a passo pra configurar e rodar

**No Windows (como a equipe desenvolveu):**
1. Instalar o VS Code e a extensão C/C++.
2. Instalar o Git for Windows (que já vem com o Git Bash).
3. Instalar o MinGW-w64 (GCC) e colocar a pasta `bin` no PATH do Windows.
4. Clonar o repositório do projeto:
```bash
git clone https://github.com/dhiogoFrutuoso/Pong
cd Pong
```
5. Compilar e rodar no Git Bash:
```bash
gcc pong.c bibtela.c -o pong.exe
winpty ./pong.exe
```

**No Linux (Ubuntu/Debian):**
1. Instalar o GCC e a `ncurses`:
```bash
sudo apt update && sudo apt install -y gcc libncurses-dev
```
2. Compilar e rodar:
```bash
gcc pong.c bibtela.c -o pong -lncurses
./pong
```

**Uso da IA:**
Não instalamos nenhuma extensão ou CLI de IA no VS Code. Abrimos o Neon 4 direto no navegador, mandamos as dúvidas pontuais acima e fomos testando e adaptando os trechos no nosso código antes de subir os commits pro GitHub.
