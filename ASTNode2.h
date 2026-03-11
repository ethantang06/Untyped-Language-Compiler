#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "Hashmap_C.h"
#include "slice_C.h"
#include "Tokenization.h"
#define MAX_AST_NODES 256

typedef enum Type {
    ASSIGN,
    PRINT,
    WHILE,
    IF,
    FUNC,
    MULT,
    DIV,
    MOD,
    BAND,
    LAND,
    LSHIFT,
    RSHIFT,
    COM,
    EQ,
    NEQ,
    LESS,
    ADD,
    SUB,
    GREATER,
    LEQ,
    GEQ,
    BOR,
    LOR,
    XOR,
    LIT,
    IDENT,
    INP,
    RETURN,
    DEC,
    DECLARE,
    COMMA,
    FUNCCALL,
    JUMPCALL
    //IT
} Type;

typedef struct ASTNode {
    Type type;
    uint64_t data;
    int numChildren;
    Slice mySlice;
    struct ASTNode** children;
    struct ASTNode* next;
} ASTNode;

typedef struct {
    Slice **names; // Array of pointers to Slices
    size_t count;
    size_t capacity;
} Variables;

bool sliceInList(Variables *list, Slice *name) {
    for (size_t i = 0; i < list->count; i++) {
        if (equals_Slice(list->names[i], name)) {
            return true;
        }
    }
    return false;
}

Interpreter make_interpreter(char* start, char* current) {
    Interpreter newInterpreter = {start, current};
    newInterpreter.symbol_table = create_hashmap();
    return newInterpreter;
}
int function_counter = 0;
ASTNode* parse_block(TokenArray *tokens);
ASTNode* parse_statement(TokenArray *tokens);
ASTNode* parse_expression(TokenArray *tokens);


Token consume_token(TokenArray* tokens) {
    if (tokens->index < tokens->size) {
        return tokens->tokens[tokens->index++];
    }
    fprintf(stderr, "Error: No more tokens to consume!\n");
    exit(1);
}

int match_token(TokenArray *tokens, TokenType type) {
    if (tokens->index < tokens->size) {
        //printf("Checking token: expected %d, got %d\n", type, tokens->tokens[tokens->index].type);
        return tokens->tokens[tokens->index].type == type;
    }
    return 0;
}

ASTNode* createNode(Type type, uint64_t data, int numChildren) {
    ASTNode* node = (ASTNode*)malloc(sizeof(ASTNode));
    node->type = type;
    node->data = data;
    node->numChildren = numChildren;
    node->children = (ASTNode**)malloc(numChildren * sizeof(ASTNode*));
    node->next = NULL;
    node->mySlice = make_slice(0,0);
    //printf("Created ASTNode: Type = %d, Data = %lu, NumChildren = %d\n", type, data, numChildren);
    return node;
}

//e0
ASTNode* e0(TokenArray *tokens) {
    if (match_token(tokens, TOKEN_FUN)) {
        // Consume fun
        consume_token(tokens); 
        
        //ASTNode* name = createNode(IDENT, 0, 0);
        
        ASTNode* body;
        if (match_token(tokens, TOKEN_LBRACE)) {
            body = parse_block(tokens);
        } else {
            body = parse_statement(tokens);
        }
        
        ASTNode* func = createNode(FUNC, function_counter++, 1);
        //func->children[0] = name;
        func->children[0] = body;
        
        return func;
    } else if(match_token(tokens, TOKEN_AT)){
        consume_token(tokens);
        ASTNode* node = createNode(INP, 0, 0);
        return node;
    } else if(match_token(tokens, TOKEN_LPAREN)) {
        consume_token(tokens);
        ASTNode* node = parse_expression(tokens);
        consume_token(tokens);
        return node;
    } else {
        Token token = consume_token(tokens);
        if (token.type == TOKEN_NUMBER) {
            ASTNode* node = createNode(LIT, token.value, 0);
            return node;
        // } else if (token.type == TOKEN_IT) {
        //     ASTNode* node = createNode(IT, 0, 0);
        //     return node;
        } else if (token.type == TOKEN_IDENTIFIER) {
            ASTNode* node = createNode(IDENT, 0, 0);
            node->mySlice = token.slice;
            return node;
        }
    }
    return NULL;
}

//e1
ASTNode *e1(TokenArray *tokens) {
    ASTNode* node = e0(tokens);
    // if(match_token(tokens, TOKEN_LPAREN)) {
    //     consume_token(tokens);
    //     ASTNode* expr = parse_expression(tokens);

    //     ASTNode* funcCall = createNode(FUNCCALL, 0, 2);
    //     funcCall->children[0] = node;
    //     funcCall->children[1] = expr; 
        
    //     consume_token(tokens);
    //     return funcCall;
    // }
    // return node;
    while (match_token(tokens, TOKEN_LPAREN)) {
        consume_token(tokens);

        ASTNode* arg = parse_expression(tokens);

        ASTNode* funcCall = createNode(FUNCCALL, 0, 2);
        funcCall->children[0] = node;
        funcCall->children[1] = arg;

        // Update the node to be the new FUNCCALL node
        node = funcCall;

        if (!match_token(tokens, TOKEN_RPAREN)) {
            fprintf(stderr, "Error: Expected ')' after function argument\n");
            exit(1);
        }
        consume_token(tokens);
    }

    return node;
}

//e2
ASTNode* e2(TokenArray *tokens) {
    // if (match_token(tokens, TOKEN_PLUS_PLUS) || match_token(tokens, TOKEN_MINUS_MINUS)) {
    //     Token op = consume_token(tokens);
    //     Type opType;
    //     if (op.type == TOKEN_PLUS_PLUS) {
    //         opType = ADD;
    //     } else if (op.type == TOKEN_MINUS_MINUS) {
    //         opType = SUB;
    //     } else {
    //         fprintf(stderr, "Unexpected unary operator token: %d\n", op.type);
    //         exit(1);
    //     }
    //     ASTNode* operand = e1(tokens);
    //     ASTNode* node = createNode(opType, 0, 1);
    //     node->children[0] = operand;
    //     return node;
    // }
    return e1(tokens);
}

//e3
ASTNode* e3(TokenArray *tokens) {
    ASTNode* left = e2(tokens);
    while (match_token(tokens, TOKEN_STAR) || match_token(tokens, TOKEN_SLASH) || match_token(tokens, TOKEN_MOD)) {
        Token op = consume_token(tokens);
        Type opType;
        if (op.type == TOKEN_STAR) {
            opType = MULT;
        } else if (op.type == TOKEN_SLASH) {
            opType = DIV;
        } else if (op.type == TOKEN_MOD) {
            opType = MOD;
        } else {
            fprintf(stderr, "Unexpected multiplicative operator token: %d\n", op.type);
            exit(1);
        }
        ASTNode* right = e2(tokens);
        ASTNode* node = createNode(opType, 0, 2);
        node->children[0] = left;
        node->children[1] = right;
        left = node;
    }
    return left;
}

//e4
ASTNode* e4(TokenArray *tokens) {
    ASTNode* left = e3(tokens);
    while (match_token(tokens, TOKEN_PLUS) || match_token(tokens, TOKEN_MINUS)) {
        Token op = consume_token(tokens);
        Type opType;
        if (op.type == TOKEN_PLUS) {
            opType = ADD;
        } else if (op.type == TOKEN_MINUS) {
            opType = SUB;
        } else {
            fprintf(stderr, "Unexpected additive operator token: %d\n", op.type);
            exit(1);
        }

        ASTNode* right = e3(tokens);
        
        // First child is left op
        if (right -> type == LIT && left -> type == LIT) {
            left -> data += right -> data;
            free(right);
        } else {
            ASTNode* node = createNode(opType, 0, 2);
            node->children[0] = left;
            node->children[1] = right;
            left = node;
        }
    }
    return left;
}

//e5
ASTNode* e5(TokenArray *tokens) {
    ASTNode* left = e4(tokens);
    while (match_token(tokens, TOKEN_LEFT_SHIFT) || match_token(tokens, TOKEN_RIGHT_SHIFT)) {
        Token op = consume_token(tokens);
        Type opType;
        if (op.type == TOKEN_LEFT_SHIFT) {
            opType = LSHIFT;
        } else if (op.type == TOKEN_RIGHT_SHIFT) {
            opType = RSHIFT;
        } else {
            fprintf(stderr, "Unexpected shift operator token: %d\n", op.type);
            exit(1);
        }
        ASTNode* right = e4(tokens);
        ASTNode* node = createNode(opType, 0, 2);
        node->children[0] = left;
        node->children[1] = right;
        left = node;
    }
    return left;
}

//e6
ASTNode* e6(TokenArray *tokens) {
    ASTNode* left = e5(tokens);
    while (match_token(tokens, TOKEN_LESS) || match_token(tokens, TOKEN_GREATER) ||
           match_token(tokens, TOKEN_LESS_EQUAL) || match_token(tokens, TOKEN_GREATER_EQUAL)) {
        Token op = consume_token(tokens);
        Type opType;
        if (op.type == TOKEN_LESS) {
            opType = LESS;
        } else if (op.type == TOKEN_GREATER) {
            opType = GREATER;
        } else if (op.type == TOKEN_LESS_EQUAL) {
            opType = LEQ;
        } else if (op.type == TOKEN_GREATER_EQUAL) {
            opType = GEQ;
        } else {
            fprintf(stderr, "Unexpected comparison operator token: %d\n", op.type);
            exit(1);
        }
        ASTNode* right = e5(tokens);
        ASTNode* node = createNode(opType, 0, 2);
        node->children[0] = left;
        node->children[1] = right;
        left = node;
    }
    return left;
}

//e7
ASTNode* e7(TokenArray *tokens) {
    ASTNode* left = e6(tokens);
    while (match_token(tokens, TOKEN_EQUAL_EQUAL) || match_token(tokens, TOKEN_NOT_EQUAL)) {
        Token op = consume_token(tokens);
        Type opType;
        if (op.type == TOKEN_EQUAL_EQUAL) {
            opType = EQ;
        } else if (op.type == TOKEN_NOT_EQUAL) {
            opType = NEQ;
        } else {
            fprintf(stderr, "Unexpected equality operator token: %d\n", op.type);
            exit(1);
        }
        ASTNode* right = e6(tokens);
        ASTNode* node = createNode(opType, 0, 2);
        node->children[0] = left;
        node->children[1] = right; 
        left = node;
    }
    return left;
}

//e8
ASTNode* e8(TokenArray *tokens) {
    ASTNode* left = e7(tokens);
    while (match_token(tokens, TOKEN_BITWISE_AND)) {
        consume_token(tokens);
        ASTNode* right = e7(tokens);
        ASTNode* node = createNode(BAND, 0, 2);
        node->children[0] = left; 
        node->children[1] = right; 
        left = node;
    }
    return left;
}

//e9
ASTNode* e9(TokenArray *tokens) {
    ASTNode* left = e8(tokens);
    while (match_token(tokens, TOKEN_BITWISE_XOR)) {
        consume_token(tokens);
        ASTNode* right = e8(tokens);
        ASTNode* node = createNode(XOR, 0, 2);
        node->children[0] = left;
        node->children[1] = right; 
        left = node;
    }
    return left;
}

//e10
ASTNode* e10(TokenArray *tokens) {
    ASTNode* left = e9(tokens);
    while (match_token(tokens, TOKEN_BITWISE_OR)) {
        consume_token(tokens);
        ASTNode* right = e9(tokens);
        ASTNode* node = createNode(BOR, 0, 2);
        node->children[0] = left;
        node->children[1] = right; 
        left = node;
    }
    return left;
}

//e11
ASTNode* e11(TokenArray *tokens) {
    ASTNode* left = e10(tokens);
    while (match_token(tokens, TOKEN_LOGICAL_AND)) {
        consume_token(tokens);
        ASTNode* right = e10(tokens);
        ASTNode* node = createNode(LAND, 0, 2);
        node->children[0] = left;
        node->children[1] = right; 
        left = node;
    }
    return left;
}

//e12
ASTNode* e12(TokenArray *tokens) {
    ASTNode* left = e11(tokens);
    while (match_token(tokens, TOKEN_LOGICAL_OR)) {
        consume_token(tokens);
        ASTNode* right = e11(tokens);
        ASTNode* node = createNode(LOR, 0, 2);
        node->children[0] = left;
        node->children[1] = right; 
        left = node;
    }
    return left;
}

//e13
ASTNode* e13(TokenArray *tokens) {
    ASTNode* left = e12(tokens);
    while (match_token(tokens, TOKEN_COMMA)) {
        consume_token(tokens);
        ASTNode* right = e12(tokens);
        ASTNode* node = createNode(COMMA, 0, 2);
        node->children[0] = left;
        node->children[1] = right;
        left = node;
    }
    return left;
}

ASTNode* parse_expression(TokenArray *tokens) {
    return e13(tokens);
}

void addVar(Variables *list, Slice *name) {
    if (sliceInList(list, name)) {
        return;
    }

    if (list->count >= list->capacity) {
        list->capacity *= 2;
        list->names = realloc(list->names, sizeof(Slice *) * list->capacity);
    }

    Slice *newSlice = malloc(sizeof(Slice));
    *newSlice = *name;
    list->names[list->count++] = newSlice;
}

ASTNode *parse_statement(TokenArray *tokens) {
    //printf("Parse Statement tyep: %d\n", tokens->tokens[tokens->index].type);
    if (match_token(tokens, TOKEN_IF)) {
        consume_token(tokens);
        ASTNode* node = createNode(IF, 0, 3);
        node->children[0] = parse_expression(tokens);
        node->children[1] = match_token(tokens, TOKEN_LBRACE) ? parse_block(tokens) : parse_statement(tokens);
        if (match_token(tokens, TOKEN_ELSE)) {
            consume_token(tokens);
            if (match_token(tokens, TOKEN_LBRACE)) {
                node->children[2] = parse_block(tokens); 
            } else {
                node->children[2] = parse_statement(tokens);
            }
        } else {
            node->children[2] = NULL;
        }
        return node;
    } else if (match_token(tokens, TOKEN_PRINT)) {
        consume_token(tokens);
        ASTNode* node = createNode(PRINT, 0, 1);
        node->children[0] = parse_expression(tokens);
        return node;
    } else if (match_token(tokens, TOKEN_WHILE)) {
        consume_token(tokens);
        ASTNode* node = createNode(WHILE, 0, 2);
        node->children[0] = parse_expression(tokens);
        node->children[1] = match_token(tokens, TOKEN_LBRACE) ? parse_block(tokens) : parse_statement(tokens);
        return node;
    } else if (match_token(tokens, TOKEN_RETURN)) {
        consume_token(tokens);
        ASTNode* node = createNode(RETURN, 0, 1);
        node->children[0] = parse_expression(tokens);
        return node;
    } else if (match_token(tokens, TOKEN_IDENTIFIER)) {
        Token idToken = consume_token(tokens);
        //print(&idToken.slice);
        if (match_token(tokens, TOKEN_ASSIGN)) {
            consume_token(tokens);
            ASTNode* value = parse_expression(tokens);
            ASTNode* node = createNode(ASSIGN, 0, 2);
            ASTNode* ident = createNode(IDENT, 0, 0);
            ident->mySlice = idToken.slice;
            node->children[0] = ident;
            node->children[1] = value;
            return (ASTNode*)node;
        }
    } else if (match_token(tokens, TOKEN_DECLARE)) {
        consume_token(tokens);
        if (!match_token(tokens, TOKEN_IDENTIFIER)) {
            fprintf(stderr, "Expected identifier after declare\n");
            exit(1);
        }
        ASTNode* node = createNode(DECLARE, 0, 0);
        do {
            //Consume Identifier
            Token idToken = consume_token(tokens);
            
            ASTNode* ident = createNode(IDENT, 0, 0);
            ident->mySlice = idToken.slice;
            
            // Add it as a child to the declare node
            node->children = realloc(node->children, (node->numChildren + 1) * sizeof(ASTNode*));
            node->children[node->numChildren] = ident;
            node->numChildren++;
            if (match_token(tokens, TOKEN_COMMA)) {
                //Comma
                consume_token(tokens);
            } else {
                break;
            }
        } while (1); //loop until no more idents
        consume_token(tokens);
        return node;
    }
    return parse_expression(tokens);
}

// ASTNode *parse_declare(TokenArray *tokens) {
//     if (match_token(tokens, TOKEN_DECLARE)) {
//         consume_token(tokens);
//         if (match_token(tokens, TOKEN_IDENTIFIER)) {
//             Token idToken = consume_token(tokens);
//             ASTNode* node = createNode(DEC, 0, 2);
//             node->type = NODE_DECLARE;
//             node->id = (ASTIdentifier*)malloc(sizeof(ASTIdentifier));
//             node->id->type = NODE_IDENTIFIER;
//             node->id->name = idToken.slice;
//             return (ASTNode*)node;
//         } else {
//             fprintf(stderr, "Expected identifier after 'let'\n");
//             exit(1);
//         }
//     }
//     return NULL;
// }

ASTNode *parse_block(TokenArray *tokens) {
    if (!match_token(tokens, TOKEN_LBRACE)) {
        fprintf(stderr, "Expected '{' at beginning of block\n");
    }
    consume_token(tokens);
    
    ASTNode* blockHead = NULL; // Head of the linked list of statements
    ASTNode* blockTail = NULL; // Tail of the linked list of statements

    while (!match_token(tokens, TOKEN_RBRACE)) {
        ASTNode* statement = parse_statement(tokens);

        // Add the statement to the linked list
        if (blockHead == NULL) {
            // If this is the first statement, set it as the head
            blockHead = statement;
            blockTail = statement;
        } else {
            // Otherwise, append it to the tail
            blockTail->next = statement;
            blockTail = statement;
        }
    }
    consume_token(tokens);
    
    return blockHead;
}

ASTNode* parse_program(TokenArray* tokens) {
    // for (size_t i = 0; i < tokens->size; i++) {
    //     Token token = tokens->tokens[i];
    //     printf("Token type: %d, Token slice: ", token.type);
    //     print(&token.slice);  // Assuming print is implemented for Slice
    //     printf("\n");
    // }
    tokens->index = 0;
    ASTNode* programHead = NULL; // Head of the linked list 
    ASTNode* programTail = NULL; // Tail of the linked list
    while (tokens->index < tokens->size) {
        // Parse a statement
        ASTNode* statement = parse_statement(tokens);

        // Add the statement to the linked list
        if (programHead == NULL) {
            programHead = statement;
            programTail = statement;
        } else {
            programTail->next = statement;
            programTail = statement;
        }
    }

    return programHead;
}






Variables *createVariables() {
    Variables *list = malloc(sizeof(Variables));
    list->capacity = 16;
    list->count = 0;
    list->names = malloc(sizeof(Slice *) * list->capacity);
    return list;
}



void collectVariables(ASTNode *node, Variables *vars) {
    if (!node) return;
    if (node->type == IDENT) {
        addVar(vars, &node->mySlice);
    }

    if (node->type == ASSIGN && node->numChildren >= 2) {
        collectVariables(node->children[0], vars);
        collectVariables(node->children[1], vars);
    }

    if ((node->type == WHILE || node->type == IF) && node->numChildren >= 2) {
        collectVariables(node->children[0], vars);
        collectVariables(node->children[1], vars);
        if (node->type == IF && node->numChildren == 3) {
            collectVariables(node->children[2], vars);
        }
    }

    if (node->type == FUNC && node->numChildren > 0) {
        ASTNode *stmt = node->children[0];
        while (stmt) {
            collectVariables(stmt, vars);
            stmt = stmt->next;
        }
    }

    if (node->type == DEC) {
        addVar(vars, &node->mySlice);
    }

    if (node->numChildren > 0) {
        for (int i = 0; i < node->numChildren; i++) {
            collectVariables(node->children[i], vars);
        }
    }
    collectVariables(node->next, vars);
}

void freeVariables(Variables *list) {
    for (size_t i = 0; i < list->count; i++) {
        free(list->names[i]);
    }
    free(list->names);
    free(list);
}
bool visited[MAX_AST_NODES];
ASTNode *nodes[MAX_AST_NODES]; 
int node_count = 0;

void freeAST(ASTNode *node) {
    if (!node) {
        return;
    }
    
    for (int i = 0; i < node->numChildren; i++) {
        freeAST(node->children[i]);
    }
    
    //free(node->children);

    freeAST(node->next);

    free(node);
    return;
}



void populateNodesArray(ASTNode *node) {
    if (node == NULL || node_count >= MAX_AST_NODES) {
        return;
    }
    nodes[node_count++] = node;
    
    for (int i = 0; i < node->numChildren; i++) {
        populateNodesArray(node->children[i]);
    }
    if (node->next) {
        populateNodesArray(node->next);
    }
}