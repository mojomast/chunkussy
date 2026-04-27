#ifndef CHUNK_H
#define CHUNK_H

#include <stddef.h>

#define CHUNK_MAX_SENTENCES 128
#define CHUNK_MAX_CHUNKS 32
#define CHUNK_MAX_TEXT 512
#define CHUNK_MAX_KEYWORDS 16

typedef enum {
    CHUNK_KIND_DEFINITION,
    CHUNK_KIND_CAUSAL,
    CHUNK_KIND_LIST,
    CHUNK_KIND_COMPARISON,
    CHUNK_KIND_GENERAL
} ChunkKind;

typedef struct {
    char text[CHUNK_MAX_TEXT];
    char keywords[CHUNK_MAX_KEYWORDS][48];
    int keyword_count;
    ChunkKind kind;
} Sentence;

typedef struct {
    int start;
    int count;
    char title[96];
    ChunkKind kind;
    double cohesion;
    int difficulty;
} KnowledgeChunk;

typedef struct {
    Sentence sentences[CHUNK_MAX_SENTENCES];
    int sentence_count;
    KnowledgeChunk chunks[CHUNK_MAX_CHUNKS];
    int chunk_count;
} ChunkDocument;

const char *chunk_kind_name(ChunkKind kind);
int split_sentences(const char *text, ChunkDocument *doc);
void analyze_sentences(ChunkDocument *doc);
int build_chunks(ChunkDocument *doc, const char *level, int minutes);
double sentence_overlap(const Sentence *a, const Sentence *b);
int chunk_generate_prompt(const ChunkDocument *doc, int chunk_index, char *out, size_t out_size);
int chunk_render_tree(const ChunkDocument *doc, char *out, size_t out_size);
int chunk_render_schedule(const ChunkDocument *doc, char *out, size_t out_size);
const char *calibrate_review(int confidence, int correct);
int chunk_analyze_text(const char *text, const char *level, int minutes, ChunkDocument *doc);
char *chunk_read_file(const char *path);

#endif
