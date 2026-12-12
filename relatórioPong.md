# Pong em C (bibtela)

**Disciplina:** Programação Estruturada  
**Professor:** Eleudson Queiroz  
**Equipe:** José Dhiogo Frutuoso da Silva e Francisco Rafael Araújo Lopes  
**Repositório:** https://github.com/dhiogoFrutuoso/Pong

---

## Estrutura do Projeto

- `bibtela.h` e `bibtela.c`: biblioteca TUI adaptada pela equipe com matriz lógica (`22x64`), suporte a cores, renderização sem piscar, leitura não bloqueante de teclas (`ler_tecla_pressionada`), movimentação de raquetes com limites (`mover_raquete_com_limites`), placar no topo, menus e barra de status de Power-Ups.
- `pong.c`: lógica do jogo organizada em `structs` (`EstadoPartida`, `Raquete`, `Bola`, `ControlePowerUp`), contendo física de colisão, IA da CPU, pontuação, condição de vitória e reinício de partida.

---

## Controles

- **Jogador 1 (esquerda):** `W` e `S`
- **Jogador 2 (direita):** `Seta para cima` e `Seta para baixo`
- **Pausar / Retomar:** `P`
- **Nova partida:** `R`
- **Menu (ao fim da partida):** `M`
- **Sair:** `Q` ou `ESC`

---

## Como usamos a IA no projeto

A gente fez a maior parte do trabalho na mão (uns 80%), incluindo a separação da `bibtela.h`, `bibtela.c` e `pong.c`, a matriz da tela, o desenho das bordas, o placar, o menu de 1 ou 2 jogadores, a pausa e a tela de nova partida.

Usamos a IA em cerca de 20% do código, só nas partes que deram mais trabalho ou que pedimos ajuda pra ajustar: a leitura do teclado sem travar o loop (principalmente as setas), o jeito de atualizar a tela sem ficar piscando, a conta da colisão/ângulo da bolinha, a compatibilidade entre Git Bash (Windows) e Linux com `ncurses`, além da ideia dos power-ups na quadra, do ajuste final de velocidade do jogo e da revisão de Clean Code.

---

## Fator Inovador

Além do Pong básico, colocamos algumas novidades no jogo:
- **Power-Ups na quadra:** durante a partida aparecem itens coletáveis no meio da tela: `[+]` aumenta a raquete, `[!]` ativa a bola turbo e `[-]` encolhe a raquete do adversário, com uma barra lá embaixo mostrando qual efeito está ativo.
- **Rastro na bolinha:** a bola deixa um rastro curto (`*` e `.`) conforme anda e muda de cor quando o Turbo está ligado.
- **Cores e modos de jogo:** suporte a cores no terminal (Windows e `ncurses`) e opção de jogar sozinho contra a CPU ou 2 jogadores no mesmo teclado.
- **Pausa e nova partida:** dá pra pausar com `P` e reiniciar na hora com `R`.
---

## Diário de Prompts

### 1. Leitura das teclas sem travar o jogo
- **Data/Hora:** 25/11/2026 - 19:42
- **Quem usou:** José Dhiogo Frutuoso da Silva
- **Modelo:** Neon 4
- **Prompt:**
  > to fazendo um pong em C usando uma bibtela propria e preciso ler as teclas W, S e as setas pra cima e pra baixo sem o jogo travar esperando o usuario apertar. no linux vou usar ncurses mas to testando no windows com mingw. como faço a funcao ler_tecla funcionar nos dois?
- **O que aproveitamos:** Usamos a ideia de juntar `nodelay(stdscr, TRUE)` e `keypad(stdscr, TRUE)` no Linux com `_kbhit()` e `_getch()` no Windows (tratando o código 224 das setas), retornando umas constantes próprias (`TECLA_CIMA`, `TECLA_BAIXO`, `TECLA_NENHUMA`) no `bibtela.h`.

---

### 2. Tela piscando e cores no terminal
- **Data/Hora:** 26/11/2026 - 15:18
- **Quem usou:** Francisco Rafael Araújo Lopes
- **Modelo:** Neon 4
- **Prompt:**
  > minha funcao de desenhar a tela ta usando system("cls") e fica piscando demais no windows, alem de ficar tudo branco. como eu faço pra imprimir a matriz sem piscar e colocar cor nas raquetes e na bolinha, funcionando tanto no windows quanto na ncurses?
- **O que aproveitamos:** Trocamos o `cls` por `SetConsoleCursorPosition` voltando o cursor pro `(0,0)` no Windows e colocamos uma matriz paralela `cores[MAX_LINHAS][MAX_COLS]` usando `SetConsoleTextAttribute` no Windows e `init_pair`/`COLOR_PAIR` na `ncurses`.

---

### 3. Bug na colisão da bolinha e aumento de velocidade
- **Data/Hora:** 26/11/2026 - 21:07
- **Quem usou:** José Dhiogo Frutuoso da Silva
- **Modelo:** Neon 4
- **Prompt:**
  > no meu pong.c a bolinha as vezes atravessa a raquete ou fica batendo presa na borda de cima. como ajusto o if da colisao pra ela rebater direito, mudar o angulo dependendo se bateu em cima ou embaixo da raquete e ir ficando mais rapida a cada 4 rebatidas?
- **O que aproveitamos:** Ajustamos a checagem da coluna ao lado da raquete verificando a direção (`vy < 0` ou `vy > 0`), mudamos o `vx` dependendo da metade da raquete que a bola bate e colocamos o contador `rebatidas` diminuindo o `intervalo_bola` a cada 4 batidas.

---

### 4. Erro de ncurses.h no Git Bash
- **Data/Hora:** 27/11/2026 - 20:51
- **Quem usou:** José Dhiogo Frutuoso da Silva
- **Modelo:** Neon 4
- **Prompt:**
  > fui compilar no git bash com gcc pong.c bibtela.c -o pong.exe -lncurses e deu erro que nao achou ncurses.h. como uso #ifdef _WIN32 na bibtela pra compilar direto no git bash sem instalar nada e continuar funcionando com -lncurses no linux?
- **O que aproveitamos:** Colocamos os blocos `#ifdef _WIN32` / `#else` no `bibtela.h` e `bibtela.c` pra compilar direto com `gcc pong.c bibtela.c -o pong.exe` no Windows e rodar com `winpty ./pong.exe` no Git Bash.
---

### 5. Sistema de Power-Ups (Fator Inovador)
- **Data/Hora:** 02/12/2026 - 22:30
- **Quem usou:** Francisco Rafael Araújo Lopes
- **Modelo:** Neon 4
- **Prompt:**
  > adicione algo de inovador no pong e deixe destacado que e o fator inovador do jogo
- **O que aproveitamos:** Adicionamos os power-ups que surgem na quadra (`[+]`, `[!]`, `[-]`), o rastro visual da bolinha e as funções `desenhar_powerup()` e `desenhar_hud_inovacao()` na `bibtela` para mostrar o efeito ativo na borda inferior.

---

### 6. Ajuste de velocidade (+40%) e simplificação da interface
- **Data/Hora:** 02/12/2026 - 22:45
- **Quem usou:** Francisco Rafael Araújo Lopes
- **Modelo:** Neon 4
- **Prompt:**
  > faça a bolinha e o jogo em si ser mais rapido, faça 40% mais rapido, esta muito lento, gostei dos power ups, e deixe a interface um pouco mais simples
- **O que aproveitamos:** Diminuímos o `pausar_ms` de `15` para `9`, baixamos o `intervalo_bola` inicial de `4` para `3` (e `1` no modo Turbo), sincronizamos a CPU para acompanhar o ritmo novo e deixamos o menu, o placar e a tela final mais limpos.

---

### 7. Refatoração para Clean Code e comentários detalhados
- **Data/Hora:** 11/12/2026 - 20:15
- **Quem usou:** José Dhiogo Frutuoso da Silva
- **Modelo:** Neon 4
- **Prompt:**
  > faça todos os codigos seguirem o cleancode, nao tendo variaveis com nomes pequenos, mas variaveis com nomes intuitivos, como diz o clean code. alem disso, adicione comentarios em tudo explicando oque cada coisa faz, e para oque cada decisao e linha serve.
- **O que aproveitamos:** Renomeamos variáveis e funções curtas para nomes descritivos (`ler_tecla_pressionada`, `matriz_cores`, `velocidade_vertical`, `contador_rebatidas`, `desenhar_item_powerup`, `pausar_execucao_ms`), organizamos o estado do jogo em `structs` (`EstadoPartida`, `Raquete`, `Bola`, `ControlePowerUp`) e adicionamos comentários detalhados explicando cada parte do código.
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