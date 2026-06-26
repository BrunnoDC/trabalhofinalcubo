#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

// Definição das faces do cubo
#define U 0 // Up / Cima
#define L 1 // Left / Esquerda
#define F 2 // Front / Frente
#define R 3 // Right / Direita
#define B 4 // Back / Trás
#define D 5 // Down / Baixo

// Estrutura que representa o estado do Cubo Mágico
typedef struct {
    char faces[6][3][3];
} Cubo;

// Estrutura do Nó da Árvore de Busca (e Fila do BFS)
typedef struct No {
    Cubo estado;
    char movimento_gerador[4]; // Guarda o movimento que gerou este estado (ex: "U", "R'")
    struct No* pai;
    struct No* proximo; // Usado para a estrutura de Fila no BFS
} No;

// --- FUNÇÕES DE MANIPULAÇÃO DO CUBO ---

// Verifica se o cubo está resolvido (todas as faces com cores homogêneas)
bool esta_resolvido(Cubo* c) {
    for (int f = 0; f < 6; f++) {
        char cor_base = c->faces[f][0][0];
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                if (c->faces[f][i][j] != cor_base) return false;
            }
        }
    }
    return true;
}

// Rotaciona uma face 3x3 no sentido horário
void rotacionar_face_horario(char face[3][3]) {
    char temp[3][3];
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            temp[j][2 - i] = face[i][j];
        }
    }
    memcpy(face, temp, 9 * sizeof(char));
}

// Copia o estado de um cubo para outro
void copiar_cubo(Cubo* destino, Cubo* origem) {
    memcpy(destino->faces, origem->faces, sizeof(origem->faces));
}

// Aplica o movimento "U" (Face de Cima no sentido horário) e altera as adjacências
Cubo mover_U(Cubo c) {
    Cubo novo;
    copiar_cubo(&novo, &c);
    rotacionar_face_horario(novo.faces[U]);
    
    // Linha superior das faces laterais rotaciona: F <- R <- B <- L <- F
    char temp[3];
    for(int j=0; j<3; j++) temp[j] = novo.faces[F][0][j];
    for(int j=0; j<3; j++) novo.faces[F][0][j] = novo.faces[R][0][j];
    for(int j=0; j<3; j++) novo.faces[R][0][j] = novo.faces[B][0][j];
    for(int j=0; j<3; j++) novo.faces[B][0][j] = novo.faces[L][0][j];
    for(int j=0; j<3; j++) novo.faces[L][0][j] = temp[j];
    
    return novo;
}

// Aplica o movimento "R" (Face da Direita no sentido horário)
Cubo mover_R(Cubo c) {
    Cubo novo;
    copiar_cubo(&novo, &c);
    rotacionar_face_horario(novo.faces[R]);
    
    // Coluna da direita rotaciona entre U, B, D, F
    char temp[3];
    for(int i=0; i<3; i++) temp[i] = novo.faces[U][i][2];
    for(int i=0; i<3; i++) novo.faces[U][i][2] = novo.faces[F][i][2];
    for(int i=0; i<3; i++) novo.faces[F][i][2] = novo.faces[D][i][2];
    // Na face de trás (B), a coluna é invertida geometricamente
    for(int i=0; i<3; i++) novo.faces[D][i][2] = novo.faces[B][2-i][0];
    for(int i=0; i<3; i++) novo.faces[B][2-i][0] = temp[i];
    
    return novo;
}

// Aplica o movimento "F" (Face da Frente no sentido horário)
Cubo mover_F(Cubo c) {
    Cubo novo;
    copiar_cubo(&novo, &c);
    rotacionar_face_horario(novo.faces[F]);
    
    char temp[3];
    for(int j=0; j<3; j++) temp[j] = novo.faces[U][2][j];
    for(int j=0; j<3; j++) novo.faces[U][2][j] = novo.faces[L][2-j][2];
    for(int i=0; i<3; i++) novo.faces[L][i][2] = novo.faces[D][0][i];
    for(int j=0; j<3; j++) novo.faces[D][0][j] = novo.faces[R][2-j][0];
    for(int i=0; i<3; i++) novo.faces[R][i][0] = temp[i];
    
    return novo;
}

// Gerador de movimentos baseados nos 3 eixos principais (U, R, F)
Cubo aplicar_movimento(Cubo c, int tipo) {
    if (tipo == 0) return mover_U(c);
    if (tipo == 1) return mover_R(c);
    return mover_F(c);
}

const char* nome_movimento(int tipo) {
    if (tipo == 0) return "U";
    if (tipo == 1) return "R";
    return "F";
}

// --- FUNÇÕES DA ÁRVORE DE BUSCA / FILA ---

void rastrear_solucao(No* no_solucao) {
    // Aloca vetor dinâmico para inverter a ordem (da raiz para as folhas)
    char passos[100][4];
    int qtd_movimentos = 0;
    
    No* atual = no_solucao;
    while (atual != NULL && strlen(atual->movimento_gerador) > 0) {
        strcpy(passos[qtd_movimentos], atual->movimento_gerador);
        qtd_movimentos++;
        atual = atual->pai;
    }
    
    printf("-A quantidade de movimentos necessários para solucionar o cubo.\n%d\n\n", qtd_movimentos);
    printf("-Os movimentos necessários para solução do cubo.\n");
    if (qtd_movimentos == 0) {
        printf("Nenhum (O cubo já está resolvido).\n");
    } else {
        for (int i = qtd_movimentos - 1; i >= 0; i--) {
            printf("%s ", passos[i]);
        }
        printf("\n");
    }
}

// Limpa a memória alocada pela árvore/fila
void liberar_arvore(No* raiz) {
    No* atual = raiz;
    while (atual != NULL) {
        No* prox = atual->proximo;
        free(atual);
        atual = prox;
    }
}

// Executa a busca em largura (BFS) construindo a árvore de estados
void buscar_solucao(Cubo inicial) {
    if (esta_resolvido(&inicial)) {
        printf("-A quantidade de movimentos necessários para solucionar o cubo.\n0\n\n");
        printf("-Os movimentos necessários para solução do cubo.\nNenhum (Já resolvido)\n");
        return;
    }

    // Inicializa a raiz da árvore
    No* raiz = (No*)malloc(sizeof(No));
    raiz->estado = inicial;
    strcpy(raiz->movimento_gerador, "");
    raiz->pai = NULL;
    raiz->proximo = NULL;

    No* inicio_fila = raiz;
    No* fim_fila = raiz;
    
    int nos_visitados = 0;
    // Limitador de segurança para evitar estouro de memória no BFS completo
    int limite_maximo = 20000; 

    while (inicio_fila != NULL && nos_visitados < limite_maximo) {
        No* atual = inicio_fila;
        inicio_fila = inicio_fila->proximo;
        nos_visitados++;

        // Tenta aplicar os movimentos válidos (U, R, F)
        for (int m = 0; m < 3; m++) {
            Cubo proximo_estado = aplicar_movimento(atual->estado, m);

            // Cria o nó filho na árvore
            No* filho = (No*)malloc(sizeof(No));
            filho->estado = proximo_estado;
            strcpy(filho->movimento_gerador, nome_movimento(m));
            filho->pai = atual;
            filho->proximo = NULL;

            if (esta_resolvido(&filho->estado)) {
                rastrear_solucao(filho);
                free(filho);
                liberar_arvore(raiz);
                return;
            }

            // Adiciona no fim da fila para continuar a busca em largura
            fim_fila->proximo = filho;
            fim_fila = filho;
        }
    }

    // Caso exceda o limite didático sem achar a raiz (cubo muito embaralhado)
    printf("Solução não encontrada no limite de profundidade da árvore acadêmica.\n");
    liberar_arvore(raiz);
}

// --- FUNÇÃO PRINCIPAL ---

int main() {
    char entrada[100];
    
    // Lê a string contínua via stdin (suporta arquivos redirecionados com <)
    if (scanf("%99s", entrada) != 1) {
        printf("Erro ao ler a entrada.\n");
        return 1;
    }

    if (strlen(entrada) != 54) {
        printf("Erro: A entrada deve conter exatamente 54 caracteres (6 faces x 9 posições).\n");
        return 1;
    }

    Cubo cubo;
    int idx = 0;

    // Mapeia a string linear para a estrutura 3D de faces [6][3][3]
    for (int f = 0; f < 6; f++) {
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                cubo.faces[f][i][j] = entrada[idx++];
            }
        }
    }

    // Inicia o algoritmo de resolução
    buscar_solucao(cubo);

    return 0;
}