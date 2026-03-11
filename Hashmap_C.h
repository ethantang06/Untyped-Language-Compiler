#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>

#pragma once
#include "slice_C.h"

#define TABLE_SIZE 100

typedef struct HashNode {
    Slice* key;
    uint64_t value;
    size_t   hash1;  // Primary hash
    uint64_t hash2;  // Secondary hash
    struct HashNode* next;  
} HashNode;

typedef struct HashMap {
    HashNode* table[TABLE_SIZE];
} HashMap;

HashMap* create_hashmap();

HashNode* createHashNode(Slice* key, uint64_t value, size_t h1, uint64_t h2) {
    HashNode* newNode = (HashNode*)malloc(sizeof(HashNode));
    if (!newNode) {
        fprintf(stderr, "Memory allocation for node failed\n");
        exit(1);
    }

    newNode->key = key;
    newNode->value = value;
    newNode->next = NULL;
    newNode->hash1 = h1;
    newNode->hash2 = h2;
    return newNode;
}

HashMap* create_hashmap() {
    HashMap* newMap = (HashMap*)malloc(sizeof(HashMap));
    if (!newMap) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }

    for (int i = 0; i < TABLE_SIZE; i++) {
        newMap->table[i] = NULL;
    }
    return newMap;
}

void hashmapAdd(HashMap* map, Slice* key, uint64_t value) {
    //printf("Reached hashmapAdd function\n");
    if (!key) {
        printf("Error: key is NULL\n");
        return;
    }

    size_t h1 = hash1(key);
    uint64_t h2 = hash2(key);

    HashNode* node = map->table[h1  % TABLE_SIZE];
    while (node != NULL) {
        if ((node->hash1 == h1) && (node->hash2 == h2)) {
            node->value = value;
            //printf("updated value: %ld \n", value);
            return;
        }
        node = node->next;
    }

    HashNode* newNode = createHashNode(key, value, h1, h2);
    //printf("value: %ld \n", value);
    if (map->table[h1 % TABLE_SIZE] == NULL) {
        map->table[h1 % TABLE_SIZE] = newNode;
    } else {
        newNode->next = map->table[h1 % TABLE_SIZE];
        map->table[h1 % TABLE_SIZE] = newNode;
    }
}

size_t hashmapGet(HashMap* map, Slice* key) {
    //printf("i got here\n");
    size_t h1 = hash1(key);
    uint64_t h2 = hash2(key);
    
    HashNode* node = map->table[h1  % TABLE_SIZE];
    while (node != NULL) {
        if ((node->hash1 == h1) && (node->hash2 == h2)) {
            //printf("gotten value: %ld \n", node->value);
            return node->value;
        }
        node = node->next;
    }
    return 0;
}

int hashmapCheck(HashMap* map, Slice* key) {
    size_t h1 = hash1(key);
    uint64_t h2 = hash2(key);
    HashNode* node = map->table[h1  % TABLE_SIZE];
    while (node != NULL) {
        if ((node->hash1 == h1) && (node->hash2 == h2)) {
            return 1;
        }
        node = node->next;
    }
    return 0;
}



