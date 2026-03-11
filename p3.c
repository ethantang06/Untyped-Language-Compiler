#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "ASTNode2.h"


typedef struct {
    size_t uniqueNum;
    size_t memoryOffset;
    size_t stringNum;
    ASTNode **processed_nodes;
    char **literals;
    size_t nodeCount;

  // List of functions to be written at end
    ASTNode **functions;
    size_t functionCount;
    size_t functionCapacity;
} Compiler;


Interpreter make_interpreter(char* start_ptr, char* current_ptr);
void hashmapFree(HashMap* map);

Compiler *createCompiler() {
    Compiler *compiler = malloc(sizeof(Compiler));
    if (!compiler) {
        fprintf(stderr, "Error: Memory allocation failed for Compiler.\n");
        exit(EXIT_FAILURE);
    }
    compiler->uniqueNum = 0;
    compiler->memoryOffset = 0;
    compiler->stringNum = 0;
    compiler->nodeCount = 0;
    compiler->processed_nodes = calloc(1000, sizeof(ASTNode *));
    compiler->literals = NULL;
    //function storage initialization
    compiler->functionCount = 0;
    compiler->functionCapacity = 10;
    compiler->functions = malloc(compiler->functionCapacity * sizeof(ASTNode *));
    return compiler;
}

void destroyCompiler(Compiler *compiler) {
    free(compiler->processed_nodes);
    free(compiler->functions);
    free(compiler);
}

void initialize_token_array(TokenArray* array);
void process(ASTNode *node, Compiler *compiler, HashMap *varOffset);
void literal(ASTNode *node, Compiler *compiler);
void printHandle(ASTNode *node, Compiler *compiler, HashMap* varOffset);
void assignment(ASTNode *node, Compiler *compiler, HashMap* varOffset);
void block(ASTNode *node, Compiler *compiler, HashMap* varOffset);
void arithmetic(ASTNode *node, Compiler *compiler, HashMap* varOffset);
void input(Compiler *compiler);
void identifier(ASTNode *node, Compiler *compiler, HashMap* varOffset);
void whileLoop(ASTNode *node, Compiler *compiler, HashMap* varOffset);

int checkProcess(Compiler *compiler, ASTNode *node) {
    ASTNode **processed = compiler->processed_nodes;
    size_t count = compiler->nodeCount;

    for (size_t i = 0; i < count; i++) {
        if (processed[i] == node) {
            return 1;
        }
    }
    compiler->processed_nodes[compiler->nodeCount++] = node;
    return 0;
}

void literal(ASTNode *node, Compiler *compiler) {
    printf("    mov $%lu, %%rax\n", node->data);
}

void identifier(ASTNode *node, Compiler *compiler, HashMap* varOffset) {
    int check = hashmapCheck(varOffset, &node->mySlice);
    size_t offset = hashmapGet(varOffset, &node->mySlice);
    if (check) {
        printf("    mov %ld(%%rbp), %%rax\n", offset);
    } else {
        printf("    mov _");
        print(&node->mySlice);
        printf("(%%rip), %%rax\n");
        printf("\n");
    }
}

void process(ASTNode *node, Compiler *compiler, HashMap *varOffset) {
    if (!node || checkProcess(compiler, node))
        return;

    switch (node->type) {
    case LIT:
        literal(node, compiler);
        break;
    case IDENT:
        identifier(node, compiler, varOffset);
    case ADD:
    case SUB:
    case MULT:
    case DIV:
    case MOD:
    case LSHIFT:
    case RSHIFT:
    case BAND:
    case BOR:
    case XOR:
    case LAND:
    case LOR:
        arithmetic(node, compiler, varOffset);
        break;
    case PRINT:
        printHandle(node, compiler, varOffset);
        break;
    case INP:
        input(compiler);
        break;
    case ASSIGN:
        assignment(node, compiler, varOffset);
        break;
    case WHILE:
        whileLoop(node, compiler, varOffset);
        break;
    case IF:
        block(node, compiler, varOffset);
        break;
    case FUNC:
        if (compiler->functionCount >= compiler->functionCapacity) {
            compiler->functionCapacity *= 2;
            compiler->functions = realloc(compiler->functions, compiler->functionCapacity * sizeof(ASTNode *));
        }
        compiler->functions[compiler->functionCount++] = node;
        printf("    lea .L_func%lu(%%rip), %%rax\n", node->data);
        break;
    // case FUNCCALL:
    //     puts("    sub $8, %rsp");
    //     process(node->children[1], compiler, varOffset);
    //     puts("    add $8, %rsp");
    //     puts("    mov %rax, %rdi");
    //     // func identifier address
    //     printf("    lea _");
    //     print(&node->children[0]->mySlice); 
    //     printf("(%%rip), %%rbx\n");
    //     // dereference
    //     puts("    mov (%rbx), %rax");
    //     puts("    call *%rax");
    //     break;
    case FUNCCALL:
        // Process the function being called (left child) first
        process(node->children[0], compiler, varOffset);

        puts("    push %rax\n");
        puts("    push %rax\n");

        // Process the argument (right child)
        process(node->children[1], compiler, varOffset);
        puts("    mov %rax , %rdi\n");
        puts("    pop %rax\n");
        puts("    pop %rax\n");
        // Call the function

        puts("    call *%rax");

        break;
    case JUMPCALL:
        // Process the function being called (left child) first
        process(node->children[0], compiler, varOffset);

        puts("    push %rax\n");
        puts("    push %rax\n");

        // Process the argument (right child)
        process(node->children[1], compiler, varOffset);
        puts("    mov %rax , %rdi\n");
        puts("    pop %rax\n");
        puts("    pop %rax\n");
        // Call the function

        puts("leaveq\njmp *%rax");

        break;
    case RETURN:
        if(node -> children[0] -> type == FUNCCALL)
            node -> children[0] -> type = JUMPCALL;
        process(node->children[0], compiler, varOffset);
        //puts("    mov %rax, %rdi");
        // puts("    mov %rbp, %rsp");
        // puts("    pop %rbp");
        puts("    leave");
        puts("    ret");
        break;
    case COMMA:
        process(node->children[0], compiler, varOffset);  // Evaluate left
        process(node->children[1], compiler, varOffset);  // Evaluate right (final result in %rax)
        break;
    case EQ:
    case NEQ:
    case LESS:
    case LEQ:
    case GREATER:
    case GEQ:
        process(node->children[0], compiler, varOffset);
        //put left-hand side on the stack
        puts("    sub $8, %rsp");
        puts("    push %rax");
        process(node->children[1], compiler, varOffset);
        puts("    mov %rax, %rbx");
        
        //pop left-hand side from the stack
        puts("    pop %rax");
        puts("    add $8, %rsp");

        puts("    cmp %rbx, %rax");
        switch (node->type) {
        case EQ:
            puts("    sete %al");
            break;
        case NEQ:
            puts("    setne %al");
            break;
        case LESS:
            puts("    setb %al");
            break;
        case LEQ:
            puts("    setbe %al");
            break;
        case GREATER:
            puts("    seta %al");
            break;
        case GEQ:
            puts("    setae %al");
            break;
        default:
            break;
        }
        puts("    movzbq %al, %rax");
        break;
    default:
        break;
    }
}

void block(ASTNode *node, Compiler *compiler, HashMap* varOffset) {
    // if(!node->children[0] || !node->children[1]) {
    //     printf("block error");
    // }
    if (node->type == IF) {
        size_t else_label = compiler->uniqueNum++;
        process(node->children[0], compiler, varOffset);
        printf("    test %%rax, %%rax\n");
        if (node->children[2] != NULL) {
            printf("    jz .Lelse%zu\n", else_label);
        } else {
            printf("    jz .Lend%zu\n", else_label);
        }
        //Process If block
        ASTNode *stmt = node->children[1];
        while (stmt) {
            process(stmt, compiler, varOffset);
            stmt = stmt->next;
        }
        
        if (node->children[2] != NULL) {
            printf("    jmp .Lend%zu\n", else_label);
            printf(".Lelse%zu:\n", else_label);
            ASTNode *else_block = node->children[2];
            while (else_block) {
                process(else_block, compiler, varOffset);
                else_block = else_block->next;
            }
        }
        printf(".Lend%zu:\n", else_label);
    } else {
        ASTNode *current_stmt = node->children[0];
        while (current_stmt) {
            process(current_stmt, compiler, varOffset);
            current_stmt = current_stmt->next;
        }
    }
}



void arithmetic(ASTNode *node, Compiler *compiler, HashMap* varOffset) {
    if (node->type == LAND || node->type == LOR) {
        size_t short_circuit_label = compiler->uniqueNum++;
        //eval left op
        process(node->children[0], compiler, varOffset);
        if (node->type == LAND) {
            printf("    test %%rax, %%rax\n");
            printf("    jz .Lfalse%zu\n", short_circuit_label);
        } else {
            printf("    test %%rax, %%rax\n");
            printf("    jnz .Ltrue%zu\n", short_circuit_label);
        }
        process(node->children[1], compiler, varOffset);
        printf("    test %%rax, %%rax\n");
        if (node->type == LAND) {
            printf("    jz .Lfalse%zu\n", short_circuit_label);
        } else {
            printf("    jnz .Ltrue%zu\n", short_circuit_label);
        }

        if (node->type == LAND) {
            printf("    mov $1, %%rax\n");
            printf("    jmp .Lend%zu\n", short_circuit_label);
            printf(".Lfalse%zu:\n", short_circuit_label);
            printf("    mov $0, %%rax\n");
        } else {
            printf("    mov $0, %%rax\n");
            printf("    jmp .Lend%zu\n", short_circuit_label);
            printf(".Ltrue%zu:\n", short_circuit_label);
            printf("    mov $1, %%rax\n");
        }

        // End label
        printf(".Lend%zu:\n", short_circuit_label);
        return;
    }
    
    //puts("    sub $8, %rsp");
    if (node->type != IDENT){
        process(node->children[0], compiler, varOffset);
    }
    //puts("    add $8, %rsp");
    puts("    sub $8, %rsp");
    puts("    push %rax");
    if (node->type != IDENT){
        process(node->children[1], compiler, varOffset);
    }
    puts("    mov %rax, %rbx");
    puts("    pop %rax");
    puts("    add $8, %rsp");

    switch (node->type) {
    case ADD:
        puts("    add %rbx, %rax");
        break;
    case SUB:
        puts("    sub %rbx, %rax");
        break;
    case MULT:
        puts("    mul %rbx");
        break;
    case DIV:
        puts("    test %rbx, %rbx");
        printf("    jz .divZero%ld\n", compiler->uniqueNum);
        puts("    xor %rdx, %rdx");
        puts("    div %rbx");
        printf("  jmp .divZeroEnd%ld\n", compiler->uniqueNum);
        printf(".divZero%ld:\n", compiler->uniqueNum);
        puts("    mov $0, %rax");
        printf("    .divZeroEnd%ld:\n", compiler->uniqueNum);
        printf("\n");
        compiler->uniqueNum++;
        break;
    case MOD:
        printf("    test %%rbx, %%rbx\n");
        printf("    jz .divZero%ld\n", compiler->uniqueNum);
        puts("    xor %rdx, %rdx");
        puts("    div %rbx");
        puts("    mov %rdx, %rax");
        printf("    jmp .divZeroEnd%ld\n", compiler->uniqueNum);
        printf(".divZero%ld:\n", compiler->uniqueNum);
        puts("    mov $0, %rax");
        printf(".divZeroEnd%ld:\n", compiler->uniqueNum);
        puts("");
        compiler->uniqueNum++;
        break;
    case LSHIFT:
        puts("    mov %rbx, %rcx");
        puts("    shl %cl, %rax"); 
        break;
    case RSHIFT:
        puts("    mov %rbx, %rcx");
        puts("    shr %cl, %rax");
        break;
    case BAND:
        puts("    and %rbx, %rax");
        break;
    case BOR:
        puts("    or %rbx, %rax");
        break;
    case XOR:
        puts("    xor %rbx, %rax");
        break;
    default:
        break;
    }
}

void input(Compiler *compiler) {
    puts("    xor %rax, %rax");
    //Make sure stack is 16-byte aligned before call
    puts("    sub $0x10, %rsp");
    // RSI points to stack location
    puts("    mov %rsp, %rsi");
    puts("    lea scanf_fmt(%rip), %rdi");

    puts("    call scanf");
    puts("    mov (%rsp), %rax ");
    puts("    add $0x10, %rsp");
    printf("\n");
    compiler->uniqueNum++;
}

void assignment(ASTNode *node, Compiler *compile, HashMap* varOffset) {
    process(node->children[1], compile, varOffset);
    int check = hashmapCheck(varOffset, &node->children[0]->mySlice);
    size_t offset = hashmapGet(varOffset, &node->children[0]->mySlice);
    if (check) {
        // Store result in local variable in stack
        printf("    mov %%rax, %ld(%%rbp)\n", offset);
    } else {
        // Store result in global variable
        printf("    lea _");
        print(&node->children[0]->mySlice);
        printf("(%%rip), %%rbx\n");
        printf("    mov %%rax, (%%rbx)\n");
    }
    printf("\n");
}

void printHandle(ASTNode *node, Compiler *compiler, HashMap* varOffset) {
    // if(!node->children[0]) {
    //     printf("print error");
    // }
    process(node->children[0], compiler, varOffset);

    printf("    lea format(%%rip), %%rdi\n");
    // Move value to be printed into RSI
    printf("    mov %%rax, %%rsi\n");
    
    printf("    xor %%rax, %%rax\n");
    printf("    call printf\n");
    printf("\n");
    compiler->uniqueNum++;
}

void whileLoop(ASTNode *node, Compiler *compiler, HashMap* varOffset) {
    size_t start_label = compiler->uniqueNum++;

    printf(".Lwhile%zu:\n", start_label);
    if(!node->children[0] || !node->children[1]) {
        printf("while error");
    }
    process(node->children[0], compiler, varOffset);
    printf("    test %%rax, %%rax\n");
    printf("    jz .Lend%zu\n", start_label);

    ASTNode *stmt = node->children[1];
    //account for blocks of statements
    while (stmt) {
        process(stmt, compiler, varOffset);
        stmt = stmt->next;
    }

    printf("    jmp .Lwhile%zu\n", start_label);

    printf(".Lend%zu:\n", start_label);
}

void writeFunctions(Compiler *compiler) {
    for (size_t i = 0; i < compiler->functionCount; i++) {
        ASTNode *funcNode = compiler->functions[i];

        printf(".L_func%zu:\n", funcNode->data);
        printf("    push %%rbp\n");
        printf("    mov %%rsp, %%rbp\n");
        HashMap* varOffset = create_hashmap();
    
        Slice it_key = (Slice){.start = "it", .len = 2};
        //Map "it" to its offset
        int currentOffset = -16;
        hashmapAdd(varOffset, &it_key, currentOffset);
        //Alignment for "it" push
        printf("    sub $8, %%rsp\n");
        printf("    push %%rdi\n");

    //     if(!funcNode->children[0]) {
    //     printf("while error");
    // }
        ASTNode *body = funcNode->children[0];
        if (body && body->type == DECLARE) {
            printf("    mov $0, %%rax\n");
            for (int j = 0; j < body->numChildren; j++) {
                currentOffset -= 16;
                hashmapAdd(varOffset, &body->children[j]->mySlice, currentOffset);
                printf("    sub $8, %%rsp\n");
                printf("    push %%rax\n");
            }
            body = body->next;
        }
        while (body) {
            process(body, compiler, varOffset);
            body = body->next;
        }

        hashmapFree(varOffset);
        puts("    mov $0, %rax");
        // printf("    mov %%rbp, %%rsp\n");
        // printf("    pop %%rbp\n");
        printf("    leaveq\n");
        printf("    ret\n");
    }
}
void hashmapFree(HashMap* map) {
    for (int i = 0; i < TABLE_SIZE; i++) {
        HashNode* node = map->table[i];
        while (node != NULL) {
            HashNode* temp = node;
            node = node->next;
            free(temp);
        }
    }
    free(map);
}



int main() {
    char temp_chunk[4096];
    ssize_t bytes_read;

    char *input_buffer = NULL;
    size_t input_size = 0;
    while ((bytes_read = read(STDIN_FILENO, temp_chunk, sizeof(temp_chunk))) > 0) {
        input_buffer = realloc(input_buffer, input_size + bytes_read);
        memcpy(input_buffer + input_size, temp_chunk, bytes_read);
        input_size += bytes_read;
    }

    input_buffer = realloc(input_buffer, input_size + 1);
    input_buffer[input_size] = '\0';

    Interpreter interp = make_interpreter(input_buffer, input_buffer);
    create_keyword_hashes();
    TokenArray token_array = tokenize(&interp);
    ASTNode *root = parse_program(&token_array);
    populateNodesArray(root);
    Variables *global_variables = createVariables();
    collectVariables(root, global_variables);

    Compiler *compiler = createCompiler();

    puts("    .data");
    for (int i = 0; i < global_variables->count; i++) {
        printf("_%.*s:\n .quad 0\n", (int)global_variables->names[i]->len, global_variables->names[i]->start);
    }
    puts("format: .asciz \"%ld\\n\"\n");
    puts("scanf_fmt: .asciz \"%ld\"\n");
    
    puts("\n    .text");
    puts("    .global main");
    puts("    .extern printf\n");
    puts("main:");
    puts("    push %rbp");
    puts("    mov %rsp, %rbp");
    HashMap* temp = create_hashmap();
    ASTNode *original_root = root;
    while (root) {
        process(root, compiler, temp);
        root = root->next;
    }
    puts("    mov $0, %rax");
    puts("    leaveq");
    puts("    ret");
    writeFunctions(compiler);
    puts("    .section .note.GNU-stack");
    freeAST(original_root);
    hashmapFree(interp.symbol_table);
    free_token_array(&token_array);
    freeVariables(global_variables);
    destroyCompiler(compiler);
    hashmapFree(temp);
    free(input_buffer);
    return 0;
}
