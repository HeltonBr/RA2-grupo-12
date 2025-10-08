// Nome do integrante
// Helton Brandão

#ifndef CALCULADORA_H
#define CALCULADORA_H

#include <stdio.h>

#define MAX_TOKEN_SIZE 100
#define MAX_EXPR_TOKENS 100
#define MAX_HISTORY_SIZE 1000

// Tipos de token possíveis (mesma enum da resposta anterior)
typedef enum {
    TOKEN_NUM, TOKEN_OPERATOR, TOKEN_OP_COMPARISON, TOKEN_PARENTESE_ABRE,
    TOKEN_PARENTESE_FECHA, TOKEN_MEM, TOKEN_RES, TOKEN_KEYWORD_V,
    TOKEN_KEYWORD_N, TOKEN_KEYWORD_IF, TOKEN_KEYWORD_THEN, TOKEN_KEYWORD_ELSE,
    TOKEN_KEYWORD_FOR, TOKEN_EOF, TOKEN_INVALIDO
} TipoToken;

// Estrutura para um token (mesma struct da resposta anterior)
typedef struct {
    char valor[MAX_TOKEN_SIZE];
    TipoToken tipo;
    int linha;
    int coluna;
} Token;

// Estrutura para um nó da AST (mesma struct da resposta anterior com aux1, aux2)
typedef struct ASTNode {
    Token token;
    struct ASTNode* esquerda;
    struct ASTNode* direita;
    struct ASTNode* aux1;
    struct ASTNode* aux2;
} ASTNode;

// ----- Protótipos das Funções -----

Token* tokenizar(const char* linha, int numeroLinha, int* contadorTokens, int* erroLexicoLinha);
ASTNode* parse_linha(Token** ponteiroTokenAtual, int linhaAtual);
void imprimir_ast(ASTNode* no, int nivel, const char* prefixo, int ehEsquerdo);
double avaliar_ast(ASTNode* no, int linhaAtual);
void free_ast(ASTNode* no);

// ***** MODIFICAÇÃO AQUI: Adicionado protótipo *****
Token* inspecionar_token(Token** ponteiro_tokens); // Permite que main chame esta função
// ***** FIM DA MODIFICAÇÃO *****

#endif // CALCULADORA_H
