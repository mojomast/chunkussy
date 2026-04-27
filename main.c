#include "chunk.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(const char *prog) {
    printf("Chunk — cognitive psychology chunking for learning\n\n");
    printf("Usage:\n");
    printf("  %s analyze <file> [--level novice|intermediate|advanced] [--minutes 5|10|15]\n", prog);
    printf("  %s schedule <file> [--level novice|intermediate|advanced]\n", prog);
    printf("  %s grade <confidence 1-10> <correct 0|1>\n", prog);
    printf("\nExamples:\n  %s analyze notes.txt --level novice --minutes 10\n  %s schedule chapter.txt\n", prog, prog);
}

static const char *arg_value(int argc, char **argv, const char *flag, const char *fallback) {
    for (int i=0;i<argc-1;i++) if (strcmp(argv[i], flag)==0) return argv[i+1];
    return fallback;
}

static int arg_minutes(int argc, char **argv) {
    const char *m=arg_value(argc, argv, "--minutes", "10");
    int v=atoi(m); return v>0 ? v : 10;
}

static int run_analyze(int argc, char **argv, int schedule_only) {
    if (argc < 3) { usage(argv[0]); return 2; }
    char *text=chunk_read_file(argv[2]);
    if (!text) { fprintf(stderr, "chunk: cannot read %s\n", argv[2]); return 1; }
    const char *level=arg_value(argc, argv, "--level", "novice");
    int minutes=arg_minutes(argc, argv);
    ChunkDocument doc;
    chunk_analyze_text(text, level, minutes, &doc);
    free(text);
    char *buf=(char*)calloc(20000,1);
    if (!buf) return 1;
    if (schedule_only) chunk_render_schedule(&doc, buf, 20000);
    else {
        chunk_render_tree(&doc, buf, 20000);
        printf("%s\nRetrieval Prompts\n", buf);
        for (int i=0;i<doc.chunk_count;i++) {
            char prompt[256]; chunk_generate_prompt(&doc, i, prompt, sizeof(prompt));
            printf("%2d. %s\n", i+1, prompt);
        }
        free(buf); return 0;
    }
    printf("%s", buf); free(buf); return 0;
}

int main(int argc, char **argv) {
    if (argc < 2 || strcmp(argv[1], "--help")==0 || strcmp(argv[1], "-h")==0) { usage(argv[0]); return 0; }
    if (strcmp(argv[1], "analyze")==0) return run_analyze(argc, argv, 0);
    if (strcmp(argv[1], "schedule")==0) return run_analyze(argc, argv, 1);
    if (strcmp(argv[1], "grade")==0) {
        if (argc < 4) { usage(argv[0]); return 2; }
        int confidence=atoi(argv[2]); int correct=atoi(argv[3]);
        printf("%s\n", calibrate_review(confidence, correct));
        return 0;
    }
    usage(argv[0]); return 2;
}
