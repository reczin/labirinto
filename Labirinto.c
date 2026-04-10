// ============================================================
//  Desenvolvido por: Roger Eduardo Corrêa
//  Data Original: 10 de Abril de 2026
//  Melhorias aplicadas (N1 - peso 3):
//   01 - Labirinto 10x10
//   02 - Emojis/caracteres ASCII criativos
//   03 - Sistema de sons com Beep diferenciados
//   04 - Contador de passos/movimentos
//   05 - Sistema de pontuacao com penalidades
//   06 - Armadilhas (buracos)
//   07 - Modularizacao com funcoes
//   08 - Coordenadas (linha/coluna) em tempo real
//   09 - Cores no terminal (ANSI escape codes)
// ============================================================

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

// Windows: usa windows.h para Beep() e Sleep()
// Linux/Mac: usa unistd.h para usleep()
#ifdef _WIN32
    #include <windows.h>
    #define LIMPAR_TELA() system("cls")
    #define PAUSA(ms)     Sleep(ms)
    #define TEM_BEEP      1
#else
    #include <unistd.h>
    #define LIMPAR_TELA() system("clear")
    #define PAUSA(ms)     usleep((ms) * 1000)
    #define TEM_BEEP      0
#endif

// ============================================================
//  CONSTANTES E DEFINICOES
// ============================================================
#define N         10    // Tamanho do labirinto (10x10)
#define PAREDE     1
#define SAIDA     -1
#define ARMADILHA -2
#define VISITADO  -3
#define LIVRE      0

// Pontuacao
#define PONTOS_INICIO        1000
#define PENALIDADE_PASSO       -5
#define PENALIDADE_PAREDE     -15
#define PENALIDADE_ARMADILHA  -50

// Cores ANSI (funcionam no terminal Linux/Mac e no Windows 10+ com ANSI habilitado)
#define COR_RESET    "\033[0m"
#define COR_JOGADOR  "\033[1;34m"   // Azul negrito  -> @
#define COR_PAREDE   "\033[1;30m"   // Cinza escuro  -> X
#define COR_SAIDA    "\033[1;33m"   // Amarelo       -> O
#define COR_ARMADILHA "\033[1;31m"  // Vermelho      -> !
#define COR_LIVRE    "\033[0;32m"   // Verde         -> .
#define COR_VISITADO "\033[0;35m"   // Roxo          -> *
#define COR_HUD      "\033[1;36m"   // Ciano negrito (HUD)
#define COR_TITULO   "\033[1;37m"   // Branco negrito
#define COR_AVISO    "\033[1;31m"   // Vermelho (mensagens de erro)
#define COR_SUCESSO  "\033[1;32m"   // Verde (mensagens de sucesso)

// ============================================================
//  LABIRINTO BASE 10x10
//  0  = caminho livre
//  1  = parede
// -1  = saida
// -2  = armadilha (sera inserida em runtime)
// ============================================================
int labirinto[N][N] = {
    { 0, 1, 0, 0, 0, 0, 1, 0, 0, 0 },
    { 0, 1, 0, 1, 1, 0, 1, 0, 1, 0 },
    { 0, 0, 0, 1, 0, 0, 0, 0, 1, 0 },
    { 1, 1, 0, 1, 0, 1, 1, 1, 1, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 1, 0 },
    { 0, 1, 1, 1, 1, 1, 0, 1, 1, 0 },
    { 0, 0, 0, 0, 1, 0, 0, 0, 0, 0 },
    { 0, 1, 1, 0, 1, 0, 1, 1, 1, 0 },
    { 0, 1, 0, 0, 0, 0, 1, 0, 0, 0 },
    { 0, 0, 0, 1, 1, 0, 0, 0, 1,-1 }
};

// Posicoes das armadilhas (linha, coluna)
int armadilhas[4][2] = { {2,4}, {4,7}, {6,5}, {8,7} };
#define NUM_ARMADILHAS 4

// ============================================================
//  VARIAVEIS GLOBAIS DE ESTADO
// ============================================================
int px, py;          // Posicao do jogador
int passos;          // Contador de passos validos
int pontuacao;       // Pontuacao atual
int erros_parede;    // Quantas vezes bateu na parede
int erros_armadilha; // Quantas vezes caiu em armadilha
int jogando;         // Controle do loop principal

// ============================================================
//  FUNCAO: tocarSom
//  Reproduz beep com frequencia e duracao configurados.
//  No Linux, usa o caractere BEL (\a) como fallback.
// ============================================================
void tocarSom(int frequencia, int duracao_ms)
{
#ifdef _WIN32
    Beep(frequencia, duracao_ms);
#else
    // Fallback: caractere BEL (depende do terminal)
    printf("\a");
    fflush(stdout);
    (void)frequencia;
    (void)duracao_ms;
#endif
}

// ============================================================
//  FUNCAO: somMovimento
//  Som curto e rapido — diferente por direcao.
// ============================================================
void somMovimento(char direcao)
{
    switch (direcao)
    {
        case 'W': tocarSom(440, 60); break; // La  - subindo
        case 'S': tocarSom(330, 60); break; // Mi  - descendo
        case 'A': tocarSom(370, 60); break; // Fa# - esquerda
        case 'D': tocarSom(400, 60); break; // Sol - direita
    }
}

// ============================================================
//  FUNCAO: somParede
//  Som grave e longo — indica colisao com parede.
// ============================================================
void somParede(void)
{
    tocarSom(120, 200);
    PAUSA(50);
    tocarSom(100, 200);
}

// ============================================================
//  FUNCAO: somArmadilha
//  Tres pulsos descendentes — impacto dramatico.
// ============================================================
void somArmadilha(void)
{
    tocarSom(300, 120);
    PAUSA(60);
    tocarSom(200, 120);
    PAUSA(60);
    tocarSom(100, 250);
}

// ============================================================
//  FUNCAO: somVitoria
//  Melodia ascendente de 5 notas.
// ============================================================
void somVitoria(void)
{
    int notas[] = { 523, 587, 659, 784, 1047 };
    int i;
    for (i = 0; i < 5; i++)
    {
        tocarSom(notas[i], 180);
        PAUSA(30);
    }
}

// ============================================================
//  FUNCAO: inicializarJogo
//  Reseta o estado e insere armadilhas no labirinto.
// ============================================================
void inicializarJogo(void)
{
    int labirinto_base[N][N] = {
        { 0, 1, 0, 0, 0, 0, 1, 0, 0, 0 },
        { 0, 1, 0, 1, 1, 0, 1, 0, 1, 0 },
        { 0, 0, 0, 1, 0, 0, 0, 0, 1, 0 },
        { 1, 1, 0, 1, 0, 1, 1, 1, 1, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 1, 0 },
        { 0, 1, 1, 1, 1, 1, 0, 1, 1, 0 },
        { 0, 0, 0, 0, 1, 0, 0, 0, 0, 0 },
        { 0, 1, 1, 0, 1, 0, 1, 1, 1, 0 },
        { 0, 1, 0, 0, 0, 0, 1, 0, 0, 0 },
        { 0, 0, 0, 1, 1, 0, 0, 0, 1,-1 }
    };
    int i, j;

    // Copia labirinto base
    for (i = 0; i < N; i++)
        for (j = 0; j < N; j++)
            labirinto[i][j] = labirinto_base[i][j];

    // Insere armadilhas
    for (i = 0; i < NUM_ARMADILHAS; i++)
        labirinto[ armadilhas[i][0] ][ armadilhas[i][1] ] = ARMADILHA;

    px = 0; py = 0;
    passos = 0;
    pontuacao = PONTOS_INICIO;
    erros_parede = 0;
    erros_armadilha = 0;
    jogando = 1;
}

// ============================================================
//  FUNCAO: mostrarHUD
//  Exibe o painel de informacoes acima do labirinto.
// ============================================================
void mostrarHUD(void)
{
    printf(COR_HUD);
    printf("+==========[ LABIRINTO 10x10 ]==========+\n");
    printf("| Passos: %-5d  Pontos: %-6d           |\n", passos, pontuacao);
    printf("| Paredes: %-4d  Armadilhas: %-3d         |\n", erros_parede, erros_armadilha);
    printf("| Posicao: Linha %-2d, Coluna %-2d           |\n", px + 1, py + 1);
    printf("+========================================+\n");
    printf(COR_RESET);
}

// ============================================================
//  FUNCAO: mostrarLegenda
//  Exibe a legenda dos simbolos.
// ============================================================
void mostrarLegenda(void)
{
    printf(COR_JOGADOR " @ " COR_RESET "Jogador  ");
    printf(COR_PAREDE  " X " COR_RESET "Parede  ");
    printf(COR_SAIDA   " O " COR_RESET "Saida  ");
    printf(COR_ARMADILHA " ! " COR_RESET "Armadilha  ");
    printf(COR_VISITADO " * " COR_RESET "Visitado\n\n");
}

// ============================================================
//  FUNCAO: mostrarLabirinto
//  Imprime a matriz com cores e simbolos.
// ============================================================
void mostrarLabirinto(void)
{
    int i, j;

    // Cabecalho de colunas
    printf("    ");
    for (j = 0; j < N; j++)
        printf(COR_HUD "%2d " COR_RESET, j + 1);
    printf("\n");

    for (i = 0; i < N; i++)
    {
        // Numero da linha
        printf(COR_HUD "%2d  " COR_RESET, i + 1);

        for (j = 0; j < N; j++)
        {
            if (i == px && j == py)
                printf(COR_JOGADOR " @ " COR_RESET);
            else if (labirinto[i][j] == PAREDE)
                printf(COR_PAREDE  " X " COR_RESET);
            else if (labirinto[i][j] == SAIDA)
                printf(COR_SAIDA   " O " COR_RESET);
            else if (labirinto[i][j] == ARMADILHA)
                printf(COR_ARMADILHA " ! " COR_RESET);
            else if (labirinto[i][j] == VISITADO)
                printf(COR_VISITADO " * " COR_RESET);
            else
                printf(COR_LIVRE   " . " COR_RESET);
        }
        printf("\n");
    }
    printf("\n");
}

// ============================================================
//  FUNCAO: validarMovimento
//  Retorna 1 se o movimento e valido, 0 caso contrario.
// ============================================================
int validarMovimento(int novoX, int novoY)
{
    if (novoX < 0 || novoX >= N || novoY < 0 || novoY >= N)
        return 0;
    if (labirinto[novoX][novoY] == PAREDE)
        return 0;
    return 1;
}

// ============================================================
//  FUNCAO: processarCelula
//  Verifica o tipo da celula apos o movimento e age.
//  Retorna 1 se o jogo continua, 0 se chegou na saida.
// ============================================================
int processarCelula(void)
{
    if (labirinto[px][py] == SAIDA)
        return 0; // Vitoria

    if (labirinto[px][py] == ARMADILHA)
    {
        erros_armadilha++;
        pontuacao += PENALIDADE_ARMADILHA;
        if (pontuacao < 0) pontuacao = 0;
        labirinto[px][py] = VISITADO; // Remove armadilha apos pisar
        somArmadilha();
        printf(COR_AVISO "\n  !! ARMADILHA! Voce perdeu 50 pontos !!\n" COR_RESET);
        PAUSA(1000);
        return 1;
    }

    // Marca como visitado
    if (labirinto[px][py] == LIVRE)
        labirinto[px][py] = VISITADO;

    return 1;
}

// ============================================================
//  FUNCAO: mostrarTela
//  Limpa e redesenha todo o estado do jogo.
// ============================================================
void mostrarTela(const char *mensagem)
{
    LIMPAR_TELA();
    mostrarHUD();
    mostrarLegenda();
    mostrarLabirinto();
    printf("  Controles: W(cima) A(esquerda) S(baixo) D(direita) Q(sair)\n");
    printf("  Objetivo: chegar na saida " COR_SAIDA "O" COR_RESET "\n\n");
    if (mensagem[0] != '\0')
        printf("  %s\n\n", mensagem);
}

// ============================================================
//  FUNCAO: mostrarVitoria
//  Exibe tela final de vitoria com estatisticas.
// ============================================================
void mostrarVitoria(void)
{
    LIMPAR_TELA();
    somVitoria();

    printf(COR_SUCESSO);
    printf("\n");
    printf("  +===========================================+\n");
    printf("  |                                           |\n");
    printf("  |   PARABENS! VOCE ENCONTROU A SAIDA!      |\n");
    printf("  |                                           |\n");
    printf("  +===========================================+\n\n");
    printf(COR_RESET);

    printf(COR_HUD);
    printf("  --- Estatisticas Finais ---\n\n");
    printf("  Passos realizados : %d\n", passos);
    printf("  Pontuacao final   : %d / %d\n", pontuacao, PONTOS_INICIO);
    printf("  Batidas na parede : %d (-%d pts cada)\n", erros_parede, -PENALIDADE_PAREDE);
    printf("  Armadilhas pisadas: %d (-%d pts cada)\n", erros_armadilha, -PENALIDADE_ARMADILHA);

    if (pontuacao >= 800)
        printf("\n  Classificacao: " COR_SUCESSO "MESTRE DO LABIRINTO!" COR_RESET "\n");
    else if (pontuacao >= 500)
        printf("\n  Classificacao: " COR_HUD "BOM DESEMPENHO!" COR_RESET "\n");
    else
        printf("\n  Classificacao: " COR_AVISO "Pode melhorar, tente novamente!" COR_RESET "\n");

    printf(COR_RESET "\n");
}

// ============================================================
//  FUNCAO PRINCIPAL
// ============================================================
int main(void)
{
    char comando;
    char mensagem[80];
    int novoX, novoY;
    char direcao;

#ifdef _WIN32
    // Habilita cores ANSI no Windows 10+
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif

    char jogar_novamente = 'S';

    while (jogar_novamente == 'S' || jogar_novamente == 's')
    {
        inicializarJogo();
        mensagem[0] = '\0';

        // Marca posicao inicial como visitada
        labirinto[px][py] = VISITADO;

        while (jogando)
        {
            mostrarTela(mensagem);
            mensagem[0] = '\0';

            printf("  Movimento: ");
            fflush(stdout);
            scanf(" %c", &comando);
            comando = toupper((unsigned char)comando);

            if (comando == 'Q')
            {
                printf("\n  Jogo encerrado. Pontuacao: %d\n\n", pontuacao);
                return 0;
            }

            // Calcula nova posicao
            novoX = px;
            novoY = py;
            direcao = comando;

            if      (comando == 'W') novoX--;
            else if (comando == 'S') novoX++;
            else if (comando == 'A') novoY--;
            else if (comando == 'D') novoY++;
            else
            {
                snprintf(mensagem, sizeof(mensagem),
                    COR_AVISO "  Comando invalido! Use W A S D." COR_RESET);
                continue;
            }

            // Valida o movimento
            if (!validarMovimento(novoX, novoY))
            {
                erros_parede++;
                pontuacao += PENALIDADE_PAREDE;
                if (pontuacao < 0) pontuacao = 0;
                somParede();
                snprintf(mensagem, sizeof(mensagem),
                    COR_AVISO "PAREDE! Movimento bloqueado. -%d pontos." COR_RESET,
                    -PENALIDADE_PAREDE);
                continue;
            }

            // Move o jogador
            px = novoX;
            py = novoY;
            passos++;
            pontuacao += PENALIDADE_PASSO;
            if (pontuacao < 0) pontuacao = 0;

            // Processa a celula atual
            if (!processarCelula())
            {
                mostrarVitoria();
                jogando = 0;
            }
            else
            {
                somMovimento(direcao);
                snprintf(mensagem, sizeof(mensagem),
                    "Moveu para Linha %d, Coluna %d", px + 1, py + 1);
            }
        }

        printf("  Deseja jogar novamente? (S/N): ");
        fflush(stdout);
        scanf(" %c", &jogar_novamente);
        jogar_novamente = toupper((unsigned char)jogar_novamente);
    }

    printf("\n  Obrigado por jogar! Ate a proxima!\n\n");
    return 0;
}