# Pong em C

Trabalho da cadeira de **Programação Estruturada**, do **Prof. Eleudson Queiroz**. A proposta aqui foi recriar o clássico jogo **Pong** em C para rodar direto no terminal, funcionando tanto no **Windows** quanto no **Linux**.

## Como fizemos

A ideia era fazer um Pong simples e leve em C, sem precisar de bibliotecas gráficas. Nós fizemos toda a base do código, incluindo a matemática básica, a montagem da tela (`20x60`), o placar e o movimento das raquetes. Na parte da física da bolinha (direção, batidas e velocidade) e em alguns trechos mais difíceis  do código, usamos o **Claude Code** para nos ajudar a montar e ajustar tudo.

## Como funciona

O código está no arquivo `pong_bibtela.c`. Para a tela não ficar piscando, o jogo monta tudo antes em uma matriz e depois joga por cima a partir do topo do terminal. As raquetes (`#`) andam de 2 em 2 linhas para ficar mais rápido de controlar, a bolinha (`O`) tem tamanho `2x2` para ficar mais fácil de ver e o placar vai atualizando no topo. Toda vez que alguém faz ponto, a bola volta para o meio e sai para um lado aleatório com o `rand()`.

## Controles

* **Jogador 1 (esquerda):** `W` e `S`
* **Jogador 2 (direita):** `Seta para cima` e `Seta para baixo`
* **Sair:** `ESC`

## Como rodar

Só precisa ter o **GCC** instalado.

**Windows:**
```bash
gcc pong_bibtela.c -o pong_app.exe
.\pong_app.exe
```
*(Se preferir, dá para abrir direto o `pong_app.exe` que já está aqui na pasta.)*

**Linux:**
```bash
gcc pong_bibtela.c -o pong_app
./pong_app
```

## Equipe

* Francisco Rafael Araújo Lopes
* José Dhiogo Frutuoso da Silva