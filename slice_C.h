#pragma once
#include <ctype.h> 
#include <stddef.h>


typedef struct Slice {
    char* start;
    size_t len;
} Slice;

Slice make_slice(char* s, size_t l) {
    Slice newSlice = {s, l};
    return newSlice;
}

Slice make_slice_end(char* start, char* end) {
    Slice newSlice = {start, (size_t)(end - start)};
    return newSlice;
}

int equals_String(Slice* slice, char* p) {
    for (size_t i = 0; i < slice->len; i++) {
        if (p[i] != slice->start[i])
            return 0;
    }
    return p[slice->len] == '\0';
}

int equals_Slice(Slice* a, Slice* b) {
    if (a->len != b->len)
        return 0;
    for (size_t i = 0; i < a->len; i++) {
        if (b->start[i] != a->start[i])
            return 0;
    }
    return 1;
}

int is_identifier(Slice* slice) {
    if (slice->len == 0)
        return 0;
    if (!isalpha(slice->start[0]))
        return 0;
    for (size_t i = 1; i < slice->len; i++) {
        if (!isalnum(slice->start[i]))
            return 0;
    }
    return 1;
}

void print(Slice* slice) {
    for (size_t i = 0; i < slice->len; i++) {
        printf("%c", slice->start[i]);
    }
}

// size_t hash1(const Slice* key) {
//     size_t out = 5381;
//     for (size_t i = 0; i < key->len; i++) {
//         out = out * 33 + key->start[i];
//     }
//     return out;
// }

size_t hash1(Slice* key) {
    size_t out = 5381;
    int loopcount = ((key -> len) > 50) ? 50: key -> len;
    for (size_t i = 0; i < loopcount; i++) {
        if (i < 50 || i % 10 == 0) {
            out = out * 33 + key->start[i];
        }
    }
    return out;
}

// uint64_t hash2(const Slice* key) {
//     uint64_t hash = 0;
//     for (size_t i = 0; i < key->len; i++) {
//         hash = hash * 65599 + key->start[i];
//     }
//     return hash;
// }

uint32_t hash2(Slice* key) {
    uint32_t hash = 0;
    int loopcount = ((key -> len) > 50) ? 50: key -> len;
    for (size_t i = 0; i < loopcount; i++) {
        if (i < 50 || i % 10 == 0) {
            hash = hash * 65599 + key->start[i];
        }
    }
    return hash;
}
