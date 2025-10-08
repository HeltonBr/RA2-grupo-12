// Nome do integrante
// Helton Brandao

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "calculadora.h"

static int erro_sintatico_reportado_na_linha;

// Protótipos internos
static ASTNode* parse_conteudo(Token** tokens, int linhaAtual);
static ASTNode* parse_operando(Token** tokens, int linhaAtual);
static ASTNode* parse_if_statement_content(Token token_if, Token** tokens, int linhaAtual);
static ASTNode* parse_cauda_rpn(ASTNode* primeiro_no_operando, Token** tokens, int linhaAtual);

static Token* proximo_token(Token** ponteiro_tokens) {
    if (*ponteiro_tokens == NULL || (*ponteiro_tokens)->tipo == TOKEN_EOF) {
        return NULL;
    }
    Token* atual = *ponteiro_tokens;
    if (atual->tipo != TOKEN_EOF) {
         (*ponteiro_tokens)++;
    }
    return atual;
}

Token* inspecionar_token(Token** ponteiro_tokens) {
    if (*ponteiro_tokens == NULL || (*ponteiro_tokens)->tipo == TOKEN_EOF) {
        return NULL;
    }
    return *ponteiro_tokens;
}

static int reportar_erro_sintatico(const char* mensagem, int linha, int coluna) {
    if (!erro_sintatico_reportado_na_linha) {

        if (linha != -1 && coluna != -1) {
            fprintf(stderr, "Erro Sintatico na linha %d, col %d: %s\n", linha, coluna, mensagem);
        } else if (linha != -1) {
            fprintf(stderr, "Erro Sintatico na linha %d: %s\n", linha, mensagem);
        } else {
            fprintf(stderr, "Erro Sintatico: %s\n", mensagem);
        }
        erro_sintatico_reportado_na_linha = 1;
    }
    return 0;
}

static ASTNode* criar_no_ast(Token token, ASTNode* esquerda, ASTNode* direita) {
    ASTNode* no = (ASTNode*)malloc(sizeof(ASTNode));
    if (!no) {
        perror("Falha ao alocar memoria para no AST"); 
        return NULL;
    }
    no->token = token;
    no->esquerda = esquerda;
    no->direita = direita;
    no->aux1 = NULL;
    no->aux2 = NULL;
    return no;
}

static ASTNode* parse_operando(Token** tokens, int linhaAtual) {
    if (erro_sintatico_reportado_na_linha) return NULL;
    Token* t = inspecionar_token(tokens);
    if (!t || t->tipo == TOKEN_EOF) {
        reportar_erro_sintatico("Fim inesperado da entrada ou token invalido ao esperar um operando.", linhaAtual, t ? t->coluna : -1);
        return NULL;
    }
    if (t->tipo == TOKEN_NUM) {
        proximo_token(tokens);
        return criar_no_ast(*t, NULL, NULL);
    } else if (t->tipo == TOKEN_PARENTESE_ABRE) {
        return parse_linha(tokens, linhaAtual);
    } else if (t->tipo == TOKEN_MEM) {
         proximo_token(tokens);
         return criar_no_ast(*t, NULL, NULL);
    } else {
        reportar_erro_sintatico("Operando invalido ou token inesperado encontrado.", t->linha, t->coluna);
        return NULL;
    }
}

static ASTNode* parse_cauda_rpn(ASTNode* primeiro_no_operando, Token** tokens, int linhaAtual) {
    if (erro_sintatico_reportado_na_linha) { free_ast(primeiro_no_operando); return NULL; }
    if (!primeiro_no_operando) { return NULL; }
    ASTNode* segundo_no_operando = parse_operando(tokens, linhaAtual);
    if (!segundo_no_operando) { free_ast(primeiro_no_operando); return NULL; }
    Token* token_operador = proximo_token(tokens);
    if (!token_operador || (token_operador->tipo != TOKEN_OPERATOR && token_operador->tipo != TOKEN_OP_COMPARISON)) {
        int err_linha = token_operador ? token_operador->linha : linhaAtual;
        int err_col = token_operador ? token_operador->coluna : -1;
        reportar_erro_sintatico("Esperado operador (aritmetico ou de comparacao) em expressao RPN.", err_linha, err_col);
        free_ast(primeiro_no_operando); free_ast(segundo_no_operando); return NULL;
    }
    return criar_no_ast(*token_operador, primeiro_no_operando, segundo_no_operando);
}

static ASTNode* parse_if_statement_content(Token token_if, Token** tokens, int linhaAtual) {
    if (erro_sintatico_reportado_na_linha) return NULL;
    ASTNode* condicao_no = parse_linha(tokens, linhaAtual);
    if (!condicao_no) {
        if(!erro_sintatico_reportado_na_linha) reportar_erro_sintatico("Esperada expressao condicional parentizada '(condicao)' apos IF.", linhaAtual, (*tokens) ? (*tokens)->coluna : -1);
        return NULL;
    }
    Token* then_token = proximo_token(tokens);
    if (!then_token || then_token->tipo != TOKEN_KEYWORD_THEN) {
        reportar_erro_sintatico("Esperada palavra-chave 'THEN' apos a condicao do IF.", then_token ? then_token->linha : linhaAtual, then_token ? then_token->coluna : -1);
        free_ast(condicao_no); return NULL;
    }
    ASTNode* then_no = parse_linha(tokens, linhaAtual);
    if (!then_no) {
        if(!erro_sintatico_reportado_na_linha) reportar_erro_sintatico("Esperada expressao parentizada '(entao)' para o bloco THEN.", linhaAtual, (*tokens) ? (*tokens)->coluna : -1);
        free_ast(condicao_no); return NULL;
    }
    ASTNode* else_no = NULL;
    Token* else_token_peek = inspecionar_token(tokens);
    if (else_token_peek && else_token_peek->tipo == TOKEN_KEYWORD_ELSE) {
        proximo_token(tokens); 
        else_no = parse_linha(tokens, linhaAtual);
        if (!else_no) {
            if(!erro_sintatico_reportado_na_linha) reportar_erro_sintatico("Esperada expressao parentizada '(senao)' para o bloco ELSE.", linhaAtual, (*tokens) ? (*tokens)->coluna : -1);
            free_ast(condicao_no); free_ast(then_no); return NULL;
        }
    }
    ASTNode* if_node = criar_no_ast(token_if, condicao_no, then_no);
    if (if_node) { if_node->aux1 = else_no; } 
    else { free_ast(condicao_no); free_ast(then_no); free_ast(else_no); }
    return if_node;
}

static ASTNode* parse_conteudo(Token** tokens, int linhaAtual) {
    if (erro_sintatico_reportado_na_linha) return NULL;

    Token* primeiro_token_conteudo = inspecionar_token(tokens);
    if (!primeiro_token_conteudo || primeiro_token_conteudo->tipo == TOKEN_EOF || primeiro_token_conteudo->tipo == TOKEN_PARENTESE_FECHA) {
        if (!primeiro_token_conteudo || primeiro_token_conteudo->tipo == TOKEN_EOF)
             reportar_erro_sintatico("Fim inesperado da entrada ou entrada vazia dentro de parenteses.", linhaAtual, primeiro_token_conteudo ? primeiro_token_conteudo->coluna : -1);
        return NULL;
    }

    ASTNode* no_ast = NULL;
    
    switch (primeiro_token_conteudo->tipo) {
        case TOKEN_KEYWORD_IF: {
            Token keyword_token_if = *proximo_token(tokens); 
            no_ast = parse_if_statement_content(keyword_token_if, tokens, linhaAtual);
            break;
        }
        case TOKEN_KEYWORD_V: {
            Token keyword_token_v = *proximo_token(tokens); 
            ASTNode* operando_valor = parse_operando(tokens, linhaAtual);
            if (!operando_valor) { return NULL; }
            Token* token_mem_v = proximo_token(tokens); 
            if (!token_mem_v || token_mem_v->tipo != TOKEN_MEM) {
                reportar_erro_sintatico("Esperada palavra-chave 'MEM' apos o valor no comando 'V'.", token_mem_v ? token_mem_v->linha : linhaAtual, token_mem_v ? token_mem_v->coluna : -1);
                free_ast(operando_valor); return NULL;
            }
            no_ast = criar_no_ast(keyword_token_v, operando_valor, NULL);
            break;
        }
        case TOKEN_KEYWORD_N: {
            Token keyword_token_n = *proximo_token(tokens); 
            Token* token_indice = proximo_token(tokens);
            if (!token_indice || token_indice->tipo != TOKEN_NUM) {
                 reportar_erro_sintatico("Esperado um numero (indice) apos 'N' no comando 'N RES'.", token_indice ? token_indice->linha : linhaAtual, token_indice ? token_indice->coluna : -1);
                 return NULL;
            }
            ASTNode* no_indice = criar_no_ast(*token_indice, NULL, NULL);
             if(!no_indice) { return NULL; }
            Token* token_res_n = proximo_token(tokens); 
            if (!token_res_n || token_res_n->tipo != TOKEN_RES) {
                reportar_erro_sintatico("Esperada palavra-chave 'RES' apos o indice no comando 'N'.", token_res_n ? token_res_n->linha : linhaAtual, token_res_n ? token_res_n->coluna : -1);
                free_ast(no_indice); return NULL;
            }
            no_ast = criar_no_ast(keyword_token_n, no_indice, NULL);
            break;
        }
        case TOKEN_MEM: {
            Token token_mem_cmd = *proximo_token(tokens);
            Token* proximo_mem = inspecionar_token(tokens); 
            if (proximo_mem && proximo_mem->tipo == TOKEN_PARENTESE_FECHA) {
                no_ast = criar_no_ast(token_mem_cmd, NULL, NULL);
            } else {
                ASTNode* primeiro_no_operando_mem = criar_no_ast(token_mem_cmd, NULL, NULL); 
                if(!primeiro_no_operando_mem) { return NULL; }
                no_ast = parse_cauda_rpn(primeiro_no_operando_mem, tokens, linhaAtual);
            }
            break;
        }
        case TOKEN_NUM:
        case TOKEN_PARENTESE_ABRE:
        {
            ASTNode* primeiro_no_operando_rpn = parse_operando(tokens, linhaAtual); 
            if (!primeiro_no_operando_rpn) { return NULL; }
            Token* proximo_apos_op1 = inspecionar_token(tokens);
            if (proximo_apos_op1 && proximo_apos_op1->tipo == TOKEN_PARENTESE_FECHA) {
                no_ast = primeiro_no_operando_rpn; 
            } else {
                no_ast = parse_cauda_rpn(primeiro_no_operando_rpn, tokens, linhaAtual);
            }
            break;
        }
        default: {
            reportar_erro_sintatico("Token inesperado no inicio do conteudo da expressao/comando.", primeiro_token_conteudo->linha, primeiro_token_conteudo->coluna); 
            return NULL; 
        }
    }
    return no_ast;
}

ASTNode* parse_linha(Token** ponteiro_tokens, int linhaAtual) {
    erro_sintatico_reportado_na_linha = 0;
    Token* t_abre = proximo_token(ponteiro_tokens);
    if (!t_abre || t_abre->tipo != TOKEN_PARENTESE_ABRE) {
        reportar_erro_sintatico("Esperado '(' no inicio de uma expressao parentizada.", t_abre ? t_abre->linha : linhaAtual, t_abre ? t_abre->coluna : -1);
        return NULL;
    }
    Token* next_peek = inspecionar_token(ponteiro_tokens);
    if (next_peek && next_peek->tipo == TOKEN_PARENTESE_FECHA) { 
        proximo_token(ponteiro_tokens); 
        reportar_erro_sintatico("Expressao vazia '()' nao e permitida.", t_abre->linha, t_abre->coluna); 
        return NULL;
    }
    ASTNode* no_conteudo = parse_conteudo(ponteiro_tokens, linhaAtual);
    if (!no_conteudo) { return NULL; }
    Token* t_fecha = proximo_token(ponteiro_tokens);
    if (!t_fecha || t_fecha->tipo != TOKEN_PARENTESE_FECHA) {
        int err_col = -1;
        if (no_conteudo && no_conteudo->token.valor && strlen(no_conteudo->token.valor) > 0) {
            err_col = no_conteudo->token.coluna + strlen(no_conteudo->token.valor);
        } else if (t_abre) { err_col = t_abre->coluna +1; }
         reportar_erro_sintatico("Esperado ')' para fechar a expressao parentizada.", t_fecha ? t_fecha->linha : linhaAtual, t_fecha ? t_fecha->coluna : err_col ); 
        free_ast(no_conteudo); return NULL;
    }
    return no_conteudo;
}

void imprimir_ast(ASTNode* no, int nivel, const char* prefixo, int ehEsquerdo) {
    if (no == NULL) { return; }
    printf("%s", prefixo);
    if (nivel > 0) { printf("%s", ehEsquerdo ? "+-- " : "+-- "); }
    printf("%s", no->token.valor);
    if (no->token.tipo == TOKEN_KEYWORD_IF || no->token.tipo == TOKEN_KEYWORD_FOR ||
        no->token.tipo == TOKEN_KEYWORD_V || no->token.tipo == TOKEN_KEYWORD_N) {
        printf(" [CMD]");
    }
    printf("\n");
    char novo_prefixo[256];
    if (nivel > 0) { snprintf(novo_prefixo, sizeof(novo_prefixo), "%s%s", prefixo, ehEsquerdo ? "¦   " : "    "); }
    else { snprintf(novo_prefixo, sizeof(novo_prefixo), "%s%s", prefixo, ""); }

    if (no->token.tipo == TOKEN_KEYWORD_IF) {
        ASTNode* cond_ast = no->esquerda;
        ASTNode* then_ast = no->direita;
        ASTNode* else_ast = no->aux1;
        int tem_then = (then_ast != NULL);
        int tem_else = (else_ast != NULL);

        if (cond_ast) {
            printf("%s%sCondicao:\n", novo_prefixo, (tem_then || tem_else) ? "+-- " : "+-- "); 
            char prefixo_netos_cond[256];
            snprintf(prefixo_netos_cond, sizeof(prefixo_netos_cond), "%s%s", novo_prefixo, (tem_then || tem_else) ? "¦   " : "    ");
            imprimir_ast(cond_ast, nivel + 2, prefixo_netos_cond, 1);
        }
        if (tem_then) {
            printf("%s%sEntao:\n", novo_prefixo, tem_else ? "+-- " : "+-- "); 
            char prefixo_netos_then[256];
            snprintf(prefixo_netos_then, sizeof(prefixo_netos_then), "%s%s", novo_prefixo, tem_else ? "¦   " : "    ");
            imprimir_ast(then_ast, nivel + 2, prefixo_netos_then, 1);
        }
        if (tem_else) {
            printf("%s%sSenao:\n", novo_prefixo, "+-- "); 
            char prefixo_netos_else[256];
            snprintf(prefixo_netos_else, sizeof(prefixo_netos_else), "%s%s", novo_prefixo, "    ");
            imprimir_ast(else_ast, nivel + 2, prefixo_netos_else, 1);
        }
    } else if (no->token.tipo == TOKEN_KEYWORD_FOR) {
        imprimir_ast(no->esquerda, nivel + 1, novo_prefixo, (no->direita != NULL || no->aux1 != NULL || no->aux2 != NULL) );
        imprimir_ast(no->direita, nivel + 1, novo_prefixo, (no->aux1 != NULL || no->aux2 != NULL) );
        imprimir_ast(no->aux1, nivel + 1, novo_prefixo, (no->aux2 != NULL) );
        imprimir_ast(no->aux2, nivel + 1, novo_prefixo, 0 );
    } else {
        ASTNode* filhos[4] = {no->esquerda, no->direita, no->aux1, no->aux2};
        int indices_filhos_reais[4];
        int contador_filhos_reais = 0;
        for(int k=0; k<4; ++k) {
            if (filhos[k]) {
                indices_filhos_reais[contador_filhos_reais++] = k;
            }
        }
        for (int k_idx = 0; k_idx < contador_filhos_reais; ++k_idx) {
            int indice_filho_original = indices_filhos_reais[k_idx];
            imprimir_ast(filhos[indice_filho_original], nivel + 1, novo_prefixo, (k_idx < contador_filhos_reais - 1));
        }
    }
}

void free_ast(ASTNode* no) {
    if (no == NULL) { return; }
    free_ast(no->esquerda); free_ast(no->direita);
    free_ast(no->aux1); free_ast(no->aux2);
    free(no);
}
