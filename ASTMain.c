// #include <stdio.h>
// #include <stdlib.h>
// #include <stdbool.h>
// #include "ASTNode2.h"
// #define MAX_AST_NODES 256


// void test_tokenization() {
//     // Sample program for testing
//     char* program = "if while else return fun declare { } ( ) , ; + - * / % ++ -- & | ^ << >> && || == != < <= > >= = += -= ? : x y z a b c dasdhfjksad //123";
    
//     // Initialize the interpreter
//     Interpreter interp = { program, program, NULL };
//     create_keyword_hashes();
//     // Tokenize the input and print the tokens
//     TokenArray token_array = tokenize(&interp);
//     printf("Total tokens: %zu\n", token_array.index);
//     for (size_t i = 0; i < token_array.index; i++) {
//         Token token = token_array.tokens[i];
//         printf("Token type: %d, Token slice: ", token.type);
//         print(&token.slice);  // Assuming print is implemented for Slice
//         printf("\n");
//     }
    
    
// //     Token token;  // Declare token outside the loop to access after the loop
// //     do {
// //         token = next_token(&interp);  // Get the next token
// //         if (token.type != TOKEN_EOF) {  // Ensure we don't print EOF token
// //             printf("Token type: %d, Token slice: ", token.type);
// //             print(&token.slice);  // Assuming print is implemented for Slice
// //             printf("\n");
// //         }
// //     } while (token.type != TOKEN_EOF);
// }

//  /// storage constant

// void printAST(ASTNode *node, int indentLevel) {
//     if (node == NULL) return;

//     size_t index = 0;
//     bool found = false;
//     for (size_t i = 0; i < node_count; ++i) {
//         if (nodes[i] == node) {
//             index = i;
//             found = true;
//             break;
//         }
//     }
//     if (!found) {
//         fprintf(stderr, "Error: Node not found in nodes array.\n");
//         return;
//     }

//     if (visited[index]) return;  // Avoid infinite loops
//     visited[index] = true;

//     for (int i = 0; i < indentLevel; i++) {
//         printf("  ");  // Indentation for readability
//     }
    
//     // Print node type
//     printf("[");
//     switch (node->type) {
//     case ASSIGN:   printf("Assign"); break;
//     case PRINT:    printf("Print"); break;
//     case WHILE:    printf("While"); break;
//     case IF:       printf("If"); break;
//     case FUNC:     printf("Function: %ld", node->data); break;
//     case FUNCCALL: printf("Function Call:%ld", node->children[1]->data); print(&node->children[0]->mySlice); break;
//     case ADD:      printf("Add"); break;
//     case SUB:      printf("Subtract"); break;
//     case MULT:     printf("Multiply"); break;
//     case DIV:      printf("Divide"); break;
//     case MOD:      printf("Modulo"); break;
//     case LSH:      printf("Left Shift"); break;
//     case RSH:      printf("Right Shift"); break;
//     case COM:      printf("Bitwise Complement"); break;
//     case EQ:       printf("Equal"); break;
//     case NEQ:      printf("Not Equal"); break;
//     case LESS:     printf("Less Than"); break;
//     case GREATER:  printf("Greater Than"); break;
//     case LEQ:      printf("Less Than or Equal"); break;
//     case GEQ:      printf("Greater Than or Equal"); break;
//     case BAND:     printf("Bitwise AND"); break;
//     case LAND:     printf("Logical AND"); break;
//     case BOR:      printf("Bitwise OR"); break;
//     case LOR:      printf("Logical OR"); break;
//     case XOR:      printf("Bitwise XOR"); break;
//     case LIT:      printf("Literal: %lu", node->data); break;
//     case IDENT:    printf("Identifier: "); print(&node->mySlice); break;
//     case INP:      printf("Input"); break;
//     case RETURN:   printf("Return"); break;
//     case DEC:      printf("Decrement"); break;
//     case DECLARE:  printf("Declare"); break;
//     default:       printf("Unknown Type"); break;
// }
//     printf("]\n");

//     // Print children recursively
//     for (int i = 0; i < node->numChildren; i++) {
//         printAST(node->children[i], indentLevel + 1);
//     }
//     if (node->next) {
//         printAST(node->next, indentLevel);
//     }
// }


// int main() {
//     //test_tokenization();
//     // Initialize the interpreter
//     char* program = "x = @ \n print x \n y = @ \nprint y \n print x + y + 1";
//     Interpreter interp = { program, program, NULL };
//     create_keyword_hashes();
//     // Tokenize the input and print the tokens
//     TokenArray token_array = tokenize(&interp);
//     ASTNode *root = parse_program(&token_array);
//     memset(visited, 0, sizeof(visited));
//     node_count = 0;
//     populateNodesArray(root);
//     printAST(root, 0);
//     return 0;
// }