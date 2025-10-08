// Nome do integrante
// Helton Brandão

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include "calculadora.h"

// Variáveis globais para estado
double memoria_global = 0.0;
double historico_resultados[MAX_HISTORY_SIZE];
int num_resultados_no_historico = 0;

// Macro auxiliar para verificar delimitadores de palavras-chave
#define IS_KEYWORD_DELIMITER(char_apos_keyword) \
    (isspace(char_apos_keyword) || \
     (char_apos_keyword) == '(' || \
     (char_apos_keyword) == ')' || \
     (char_apos_keyword) == '\0' || \
     (char_apos_keyword) == '\n' || \
     (char_apos_keyword) == '#')

Token* tokenizar(const char* linha, int numeroLinha, int* contadorTokens, int* erroLexicoNaLinha) {
    *erroLexicoNaLinha = 0;
    Token* tokens = (Token*)malloc(MAX_EXPR_TOKENS * sizeof(Token));
    if (!tokens) {
        perror("Falha ao alocar memoria para tokens"); // Mensagem de sistema, geralmente em inglês
        *contadorTokens = 0; *erroLexicoNaLinha = 1; return NULL;
    }

    int contador = 0; int i = 0; int col = 1;

    while (linha[i] != '\0' && linha[i] != '\n' && linha[i] != '#') {
        if (contador >= MAX_EXPR_TOKENS -1) {
            fprintf(stderr, "Erro Lexico linha %d: Excedido o maximo de tokens por linha (%d).\n", numeroLinha, MAX_EXPR_TOKENS);
            *erroLexicoNaLinha = 1; break;
        }
        if (isspace(linha[i])) { i++; col++; continue; }

        Token tokenAtual; tokenAtual.linha = numeroLinha; tokenAtual.coluna = col;
        int col_inicio_token = col;
        int token_len = 0; 

        if (strncmp(&linha[i], "==", 2) == 0) {
            strcpy(tokenAtual.valor, "=="); tokenAtual.tipo = TOKEN_OP_COMPARISON; token_len = 2;
        } else if (strncmp(&linha[i], "!=", 2) == 0) {
            strcpy(tokenAtual.valor, "!="); tokenAtual.tipo = TOKEN_OP_COMPARISON; token_len = 2;
        } else if (strncmp(&linha[i], ">=", 2) == 0) {
            strcpy(tokenAtual.valor, ">="); tokenAtual.tipo = TOKEN_OP_COMPARISON; token_len = 2;
        } else if (strncmp(&linha[i], "<=", 2) == 0) {
            strcpy(tokenAtual.valor, "<="); tokenAtual.tipo = TOKEN_OP_COMPARISON; token_len = 2;
        } 
        else if (strncmp(&linha[i], "THEN", 4) == 0 && IS_KEYWORD_DELIMITER(linha[i+4])) {
            strcpy(tokenAtual.valor, "THEN"); tokenAtual.tipo = TOKEN_KEYWORD_THEN; token_len = 4;
        } else if (strncmp(&linha[i], "ELSE", 4) == 0 && IS_KEYWORD_DELIMITER(linha[i+4])) {
            strcpy(tokenAtual.valor, "ELSE"); tokenAtual.tipo = TOKEN_KEYWORD_ELSE; token_len = 4;
        } else if (strncmp(&linha[i], "FOR", 3) == 0 && IS_KEYWORD_DELIMITER(linha[i+3])) { 
            strcpy(tokenAtual.valor, "FOR"); tokenAtual.tipo = TOKEN_KEYWORD_FOR; token_len = 3;
        } else if (strncmp(&linha[i], "MEM", 3) == 0 && IS_KEYWORD_DELIMITER(linha[i+3])) {
            strcpy(tokenAtual.valor, "MEM"); tokenAtual.tipo = TOKEN_MEM; token_len = 3;
        } else if (strncmp(&linha[i], "RES", 3) == 0 && IS_KEYWORD_DELIMITER(linha[i+3])) {
            strcpy(tokenAtual.valor, "RES"); tokenAtual.tipo = TOKEN_RES; token_len = 3;
        } else if (strncmp(&linha[i], "IF", 2) == 0 && IS_KEYWORD_DELIMITER(linha[i+2])) {
            strcpy(tokenAtual.valor, "IF"); tokenAtual.tipo = TOKEN_KEYWORD_IF; token_len = 2;
        }
        else if (toupper(linha[i]) == 'V' && IS_KEYWORD_DELIMITER(linha[i+1])) {
            tokenAtual.valor[0] = 'V'; tokenAtual.valor[1] = '\0'; tokenAtual.tipo = TOKEN_KEYWORD_V; token_len = 1;
        } else if (toupper(linha[i]) == 'N' && IS_KEYWORD_DELIMITER(linha[i+1])) {
            tokenAtual.valor[0] = 'N'; tokenAtual.valor[1] = '\0'; tokenAtual.tipo = TOKEN_KEYWORD_N; token_len = 1;
        }
        else if (isdigit(linha[i]) || (linha[i] == '.' && isdigit(linha[i+1]))) {
            int contador_ponto_decimal = 0;
            int idx_num_buffer = 0; 
            while (isdigit(linha[i+idx_num_buffer]) || linha[i+idx_num_buffer] == '.') {
                if (linha[i+idx_num_buffer] == '.') contador_ponto_decimal++;
                if (idx_num_buffer < MAX_TOKEN_SIZE - 1) {
                    tokenAtual.valor[idx_num_buffer] = linha[i+idx_num_buffer];
                } else { *erroLexicoNaLinha = 1; break; }
                idx_num_buffer++;
            }
            tokenAtual.valor[idx_num_buffer] = '\0';
            token_len = idx_num_buffer;

            if (contador_ponto_decimal > 1 || (*erroLexicoNaLinha && idx_num_buffer >= MAX_TOKEN_SIZE -1) ) { 
                 if (!*erroLexicoNaLinha) fprintf(stderr, "Erro Lexico linha %d, col %d: Formato numerico invalido '%s'.\n", numeroLinha, col_inicio_token, tokenAtual.valor);
                 tokenAtual.tipo = TOKEN_INVALIDO; *erroLexicoNaLinha = 1;
            } else { tokenAtual.tipo = TOKEN_NUM; }
        }
        else if (strchr("+-*/|%^<>", linha[i])) {
            tokenAtual.valor[0] = linha[i]; tokenAtual.valor[1] = '\0';
            if (linha[i] == '<' || linha[i] == '>') tokenAtual.tipo = TOKEN_OP_COMPARISON;
            else tokenAtual.tipo = TOKEN_OPERATOR;
            token_len = 1;
        } else if (linha[i] == '(') {
            tokenAtual.valor[0] = linha[i]; tokenAtual.valor[1] = '\0'; tokenAtual.tipo = TOKEN_PARENTESE_ABRE; token_len = 1;
        } else if (linha[i] == ')') {
            tokenAtual.valor[0] = linha[i]; tokenAtual.valor[1] = '\0'; tokenAtual.tipo = TOKEN_PARENTESE_FECHA; token_len = 1;
        }
        else {
            int k = 0;
            while(linha[i+k] && !isspace(linha[i+k]) && linha[i+k] != '(' && linha[i+k] != ')' && linha[i+k] != '#' && k < MAX_TOKEN_SIZE -1){
                tokenAtual.valor[k] = linha[i+k]; k++;
            }
            tokenAtual.valor[k] = '\0';
            fprintf(stderr, "Erro Lexico linha %d, col %d: Token desconhecido ou invalido '%s'.\n", numeroLinha, col_inicio_token, tokenAtual.valor);
            tokenAtual.tipo = TOKEN_INVALIDO; *erroLexicoNaLinha = 1;
            token_len = k;
        }

        if(token_len == 0 && !(*erroLexicoNaLinha) && linha[i] != '\0' && linha[i] != '\n' && linha[i] != '#') {
            fprintf(stderr, "Erro Lexico Interno linha %d, col %d: Caractere nao processado '%c'.\n", numeroLinha, col, linha[i]);
            tokenAtual.valor[0] = linha[i]; tokenAtual.valor[1] = '\0';
            tokenAtual.tipo = TOKEN_INVALIDO; *erroLexicoNaLinha = 1;
            token_len = 1; 
        }
        
        i += token_len; 
        col += token_len; 

        // Esta verificação de estouro de buffer é um pouco redundante se idx_num_buffer e k já limitam
        if (*erroLexicoNaLinha && tokenAtual.tipo != TOKEN_INVALIDO && token_len >= MAX_TOKEN_SIZE -1 && token_len > 0) {
             fprintf(stderr, "Erro Lexico linha %d, col %d: Token muito longo, estourou o buffer '%s...'.\n", numeroLinha, col_inicio_token, tokenAtual.valor);
            tokenAtual.tipo = TOKEN_INVALIDO;
        }
        tokens[contador++] = tokenAtual;
    }
    tokens[contador].linha = numeroLinha; tokens[contador].coluna = col;
    tokens[contador].tipo = TOKEN_EOF; strcpy(tokens[contador].valor, "EOF");
    contador++;

    *contadorTokens = contador;
    return tokens;
}

double avaliar_ast(ASTNode* no, int linhaAtual) {
    if (!no) return NAN;

    switch (no->token.tipo) {
        case TOKEN_NUM:
            return atof(no->token.valor);
        case TOKEN_MEM:
            return memoria_global;
        case TOKEN_KEYWORD_V: {
            double valor_para_armazenar = avaliar_ast(no->esquerda, linhaAtual);
            if (isnan(valor_para_armazenar)) return NAN;
            memoria_global = valor_para_armazenar;
            return valor_para_armazenar;
        }
        case TOKEN_KEYWORD_N: {
            double n_double = atof(no->esquerda->token.valor);
            int n_indice = (int)n_double;
            if (n_double != (double)n_indice || n_indice < 0) {
                fprintf(stderr, "Erro Semantico linha %d, col %d: Indice para 'N RES' deve ser um inteiro nao-negativo (recebido: '%s').\n",
                        no->esquerda->token.linha, no->esquerda->token.coluna, no->esquerda->token.valor);
                return NAN;
            }
            int indice_alvo_hist = num_resultados_no_historico - 1 - n_indice;
            if (indice_alvo_hist >= 0 && indice_alvo_hist < num_resultados_no_historico) {
                return historico_resultados[indice_alvo_hist];
            } else {
                fprintf(stderr, "Erro Semantico linha %d: Indice N=%d para 'RES' fora dos limites do historico. Tamanho do historico: %d.\n",
                        no->token.linha, n_indice, num_resultados_no_historico);
                return NAN;
            }
        }
        case TOKEN_KEYWORD_IF: {
            double condicao_val = avaliar_ast(no->esquerda, linhaAtual);
            if (isnan(condicao_val)) return NAN;

            if (condicao_val != 0.0) { 
                return avaliar_ast(no->direita, linhaAtual); 
            } else { 
                if (no->aux1 != NULL) { 
                    return avaliar_ast(no->aux1, linhaAtual);
                } else {
                    return 0.0; 
                }
            }
        }
        case TOKEN_OPERATOR: {
            double valor_esquerda = avaliar_ast(no->esquerda, linhaAtual);
            double valor_direita = avaliar_ast(no->direita, linhaAtual);
            if (isnan(valor_esquerda) || isnan(valor_direita)) return NAN;
            const char* op = no->token.valor;
            if (strcmp(op, "+") == 0) return valor_esquerda + valor_direita;
            if (strcmp(op, "-") == 0) return valor_esquerda - valor_direita;
            if (strcmp(op, "*") == 0) return valor_esquerda * valor_direita;
            if (strcmp(op, "|") == 0) {
                if (valor_direita == 0.0) { fprintf(stderr, "Erro Semantico linha %d: Divisao por zero (real).\n", no->token.linha); return NAN; }
                return valor_esquerda / valor_direita;
            }
            if (strcmp(op, "/") == 0) {
                if ((long long)valor_direita == 0) { fprintf(stderr, "Erro Semantico linha %d: Divisao por zero (inteiros).\n", no->token.linha); return NAN; }
                return (double)((long long)valor_esquerda / (long long)valor_direita);
            }
            if (strcmp(op, "%") == 0) {
                 if ((long long)valor_direita == 0) { fprintf(stderr, "Erro Semantico linha %d: Resto da divisao por zero.\n", no->token.linha); return NAN; }
                return (double)((long long)valor_esquerda % (long long)valor_direita);
            }
            if (strcmp(op, "^") == 0) {
                double expoente_val = valor_direita;
                if (expoente_val < 0 || expoente_val != floor(expoente_val)) {
                     fprintf(stderr, "Erro Semantico linha %d: Expoente para '^' deve ser um inteiro nao-negativo (recebido: %.2f).\n", no->token.linha, expoente_val); return NAN;
                } return pow(valor_esquerda, (int)expoente_val);
            }
            fprintf(stderr, "Erro Semantico linha %d: Operador aritmetico desconhecido '%s'.\n", no->token.linha, op); return NAN;
        }
        case TOKEN_OP_COMPARISON: {
            double valor_esquerda = avaliar_ast(no->esquerda, linhaAtual);
            double valor_direita = avaliar_ast(no->direita, linhaAtual);
            if (isnan(valor_esquerda) || isnan(valor_direita)) return NAN;
            const char* op_comp = no->token.valor;
            if (strcmp(op_comp, "==") == 0) return (valor_esquerda == valor_direita) ? 1.0 : 0.0;
            if (strcmp(op_comp, "!=") == 0) return (valor_esquerda != valor_direita) ? 1.0 : 0.0;
            if (strcmp(op_comp, ">") == 0)  return (valor_esquerda > valor_direita) ? 1.0 : 0.0;
            if (strcmp(op_comp, "<") == 0)  return (valor_esquerda < valor_direita) ? 1.0 : 0.0;
            if (strcmp(op_comp, ">=") == 0) return (valor_esquerda >= valor_direita) ? 1.0 : 0.0;
            if (strcmp(op_comp, "<=") == 0) return (valor_esquerda <= valor_direita) ? 1.0 : 0.0;
            fprintf(stderr, "Erro Semantico linha %d: Operador de comparacao desconhecido '%s'.\n", no->token.linha, op_comp); return NAN;
        }
        default:
            fprintf(stderr, "Erro Semantico linha %d: Impossivel avaliar no AST com tipo de token %d ('%s').\n",
                    no->token.linha, no->token.tipo, no->token.valor);
            return NAN;
    }
}

int main(int argc, char* argv[]) {
    printf("--- Analisador Lexico e Sintatico ---\n"); 
    printf("Integrante : Helton Brandao\n");
    printf("--------------------------------------\n\n");

    if (argc != 2) {
        fprintf(stderr, "Uso: %s <arquivo_de_entrada.txt>\n", argv[0]);
        return EXIT_FAILURE;
    }

    FILE* arquivoEntrada = fopen(argv[1], "r");
    if (!arquivoEntrada) {
        perror("Erro ao abrir o arquivo de entrada"); 
        return EXIT_FAILURE;
    }

    char buffer_linha[2048];
    int numero_linha = 1;
    int total_erros_reportados_no_arquivo = 0;
    
    int i_token_loop; 

    while (fgets(buffer_linha, sizeof(buffer_linha), arquivoEntrada)) {
        buffer_linha[strcspn(buffer_linha, "\n")] = 0;
        char* linha_para_processar = buffer_linha;
        while(isspace((unsigned char)*linha_para_processar)) linha_para_processar++;

        printf("Processando Linha %d: %s\n", numero_linha, buffer_linha);

        if (*linha_para_processar == '\0' || *linha_para_processar == '#') {
            printf("Linha %d: Pulada (vazia ou comentario).\n", numero_linha);
            printf("--------------------------------------\n\n");
            numero_linha++;
            continue;
        }

        int contador_tokens = 0;
        int erro_lexico_nesta_linha = 0;
        Token* tokens = tokenizar(buffer_linha, numero_linha, &contador_tokens, &erro_lexico_nesta_linha);

        if (tokens == NULL) {
            fprintf(stderr, "Falha critica de alocacao ao tokenizar linha %d. Interrompendo.\n", numero_linha); 
            total_erros_reportados_no_arquivo++;
            break; 
        }
        
        int tokens_visiveis = 0;
        for (i_token_loop = 0; i_token_loop < contador_tokens; i_token_loop++) {
            if (tokens[i_token_loop].tipo != TOKEN_EOF) tokens_visiveis++;
        }

        if (tokens_visiveis > 0) {
            printf("Tokens: ");
            for (i_token_loop = 0; i_token_loop < contador_tokens; i_token_loop++) {
                if (tokens[i_token_loop].tipo == TOKEN_EOF) break;
                printf("Coluna %d:'%s' ", tokens[i_token_loop].coluna, tokens[i_token_loop].valor);
            }
            printf("\n");
        }

        ASTNode* raiz_ast = NULL; 
        int erro_sintatico_nesta_linha = 0; 

        if (erro_lexico_nesta_linha) {
            fprintf(stderr, "Linha %d contem erros lexicos. Analise sintatica/semantica nao sera realizada para esta linha.\n", numero_linha);
            total_erros_reportados_no_arquivo++;
        } else if (tokens_visiveis == 0) {
             printf("Linha %d: Vazia ou sem tokens processaveis (apos ignorar comentarios/espacos).\n", numero_linha); 
        } else {
            Token* ponteiro_token_atual = tokens;
            raiz_ast = parse_linha(&ponteiro_token_atual, numero_linha);

            if (raiz_ast == NULL) { 
                erro_sintatico_nesta_linha = 1;
            }

            if (raiz_ast && !erro_sintatico_nesta_linha) {
                Token* token_extra_final = inspecionar_token(&ponteiro_token_atual);
                if (token_extra_final != NULL && token_extra_final->tipo != TOKEN_EOF) {
                    fprintf(stderr, "Erro Sintatico na linha %d, col %d: Tokens inesperados ('%s') ao final da expressao principal da linha.\n",
                                 token_extra_final->linha, token_extra_final->coluna, token_extra_final->valor);
                    free_ast(raiz_ast);
                    raiz_ast = NULL;
                    erro_sintatico_nesta_linha = 1; 
                }
            }

            if (raiz_ast) {
                printf("Arvore Sintatica Abstrata (AST) para a linha %d:\n", numero_linha);
                imprimir_ast(raiz_ast, 0, "", 0);
                printf("\n");

                double resultado = avaliar_ast(raiz_ast, numero_linha);
                if (!isnan(resultado)) {
                    printf("Resultado para a linha %d: %.2f\n", numero_linha, resultado);
                    if (num_resultados_no_historico < MAX_HISTORY_SIZE) {
                        historico_resultados[num_resultados_no_historico++] = resultado;
                    } else {
                        fprintf(stderr, "Aviso: Historico de resultados esta cheio.\n"); 
                    }
                } else {
                    fprintf(stderr, "Erro na Avaliacao ou Resultado Indefinido para a linha %d.\n", numero_linha); 
                    total_erros_reportados_no_arquivo++;
                }
            } else if (erro_sintatico_nesta_linha) { 
                fprintf(stderr, "Falha na analise sintatica da linha %d. AST nao pode ser construida ou foi invalidada.\n", numero_linha); 
                total_erros_reportados_no_arquivo++;
            }
            if(raiz_ast) free_ast(raiz_ast);
        }
        free(tokens);
        printf("--------------------------------------\n\n");
        numero_linha++;
    }

    fclose(arquivoEntrada);
    printf("Processamento concluido. Total de linhas com erros reportados: %d.\n", total_erros_reportados_no_arquivo); 
    return total_erros_reportados_no_arquivo > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
