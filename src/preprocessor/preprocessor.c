#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "preprocessor.h"

#define MAX_MACROS 64
#define MAX_LINE 2048

typedef struct { char name[128]; char value[512]; } Macro;

static int is_word_char(char c) { return isalnum((unsigned char)c) || c == '_'; }

/* Replaces whole-word macro names with their values across the whole buffer */
static char *substitute_macros(const char *text, Macro *macros, int macro_count) {
    size_t cap = strlen(text) * 2 + 1024;
    char *out = malloc(cap);
    size_t outlen = 0, len = strlen(text), i = 0;
    int in_string = 0;

    while (i < len) {
        char c = text[i];

        if (c == '"') {
            in_string = !in_string;
            if (outlen + 1 >= cap) { cap *= 2; out = realloc(out, cap); }
            out[outlen++] = c;
            i++;
            continue;
        }

        if (!in_string && is_word_char(c) && (i == 0 || !is_word_char(text[i - 1]))) {
            int matched = 0;
            for (int m = 0; m < macro_count; m++) {
                size_t nlen = strlen(macros[m].name);
                if (strncmp(text + i, macros[m].name, nlen) == 0 && !is_word_char(text[i + nlen])) {
                    size_t vlen = strlen(macros[m].value);
                    if (outlen + vlen + 1 > cap) { cap = (outlen + vlen + 1024) * 2; out = realloc(out, cap); }
                    memcpy(out + outlen, macros[m].value, vlen);
                    outlen += vlen; i += nlen; matched = 1;
                    break;
                }
            }
            if (matched) continue;
        }

        if (outlen + 1 >= cap) { cap *= 2; out = realloc(out, cap); }
        out[outlen++] = c;
        i++;
    }
    out[outlen] = '\0';
    return out;
}

char *preprocess_file(const char *path) {
    FILE *in = fopen(path, "r");
    if (!in) return NULL;

    Macro macros[MAX_MACROS];
    int macro_count = 0;

    size_t bufCap = 8192, bufLen = 0;
    char *buf = malloc(bufCap);
    char line[MAX_LINE];

    while (fgets(line, sizeof(line), in)) {
        char *trimmed = line;
        while (*trimmed == ' ' || *trimmed == '\t') trimmed++;

        if (trimmed[0] == '#') {
            /* Handles #include (ignored) and #define NAME VALUE (captured as a macro) */
            if (strncmp(trimmed, "#define", 7) == 0 && macro_count < MAX_MACROS) {
                char name[128], value[512]; value[0] = '\0';
                if (sscanf(trimmed + 7, "%127s %511[^\n]", name, value) >= 1) {
                    strcpy(macros[macro_count].name, name);
                    strcpy(macros[macro_count].value, value);
                    macro_count++;
                }
            }
            /* Replace the directive with a blank line so line numbers in errors stay correct */
            if (bufLen + 2 > bufCap) { bufCap *= 2; buf = realloc(buf, bufCap); }
            buf[bufLen++] = '\n';
        } else {
            size_t llen = strlen(line);
            if (bufLen + llen + 1 > bufCap) { bufCap = (bufLen + llen + 1024) * 2; buf = realloc(buf, bufCap); }
            memcpy(buf + bufLen, line, llen);
            bufLen += llen;
        }
    }
    buf[bufLen] = '\0';
    fclose(in);

    char *substituted = substitute_macros(buf, macros, macro_count);
    free(buf);

    char *outPath = malloc(strlen(path) + 4);
    sprintf(outPath, "%s.pp", path);
    FILE *out = fopen(outPath, "w");
    if (!out) { free(substituted); free(outPath); return NULL; }
    fputs(substituted, out);
    fclose(out);
    free(substituted);

    return outPath;
}