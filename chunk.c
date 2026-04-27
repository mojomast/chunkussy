#define _GNU_SOURCE
#include "chunk.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *STOP[] = {"the","and","for","with","that","this","from","into","your","you","are","was","were","have","has","but","not","they","their","when","then","than","because","which","while","about","using","only","most","more","less","can","will","would","should","could","our","its","it's","a","an","of","to","in","on","by","as","is","be","or","at",NULL};

const char *chunk_kind_name(ChunkKind kind) {
    switch (kind) {
        case CHUNK_KIND_DEFINITION: return "definition";
        case CHUNK_KIND_CAUSAL: return "causal";
        case CHUNK_KIND_LIST: return "list";
        case CHUNK_KIND_COMPARISON: return "comparison";
        default: return "general";
    }
}

static int is_stop(const char *w) {
    for (int i=0; STOP[i]; i++) if (strcmp(w, STOP[i]) == 0) return 1;
    return 0;
}

static int add_keyword(Sentence *s, const char *word) {
    if (!word || strlen(word) < 4 || is_stop(word)) return 0;
    for (int i=0;i<s->keyword_count;i++) if (strcmp(s->keywords[i], word)==0) return 0;
    if (s->keyword_count >= CHUNK_MAX_KEYWORDS) return 0;
    strncpy(s->keywords[s->keyword_count], word, 47);
    s->keywords[s->keyword_count][47] = '\0';
    s->keyword_count++;
    return 1;
}

static int contains_ci(const char *hay, const char *needle) {
    size_t n=strlen(needle);
    if (!n) return 1;
    for (const char *p=hay; *p; p++) {
        size_t i=0; while (i<n && p[i] && tolower((unsigned char)p[i])==tolower((unsigned char)needle[i])) i++;
        if (i==n) return 1;
    }
    return 0;
}

static ChunkKind classify_sentence(const char *t) {
    if (contains_ci(t, "because") || contains_ci(t, "leads to") || contains_ci(t, "causes") || contains_ci(t, "therefore")) return CHUNK_KIND_CAUSAL;
    if (contains_ci(t, " is ") || contains_ci(t, " are ") || contains_ci(t, " means ") || contains_ci(t, " refers to ")) return CHUNK_KIND_DEFINITION;
    if (contains_ci(t, "first") || contains_ci(t, "second") || contains_ci(t, "third") || contains_ci(t, ":") || contains_ci(t, ";")) return CHUNK_KIND_LIST;
    if (contains_ci(t, "differs") || contains_ci(t, "versus") || contains_ci(t, " vs ") || contains_ci(t, "compared")) return CHUNK_KIND_COMPARISON;
    return CHUNK_KIND_GENERAL;
}

static void extract_keywords(Sentence *s) {
    char buf[CHUNK_MAX_TEXT]; snprintf(buf, sizeof(buf), "%s", s->text);
    char word[64]; int wi=0;
    for (size_t i=0; ; i++) {
        unsigned char c=(unsigned char)buf[i];
        if (isalnum(c) || c=='-') {
            if (wi < (int)sizeof(word)-1) word[wi++]=(char)tolower(c);
        } else {
            if (wi>0) { word[wi]='\0'; add_keyword(s, word); wi=0; }
            if (c=='\0') break;
        }
    }
}

int split_sentences(const char *text, ChunkDocument *doc) {
    memset(doc, 0, sizeof(*doc));
    if (!text) return 0;
    char current[CHUNK_MAX_TEXT]; int ci=0;
    for (size_t i=0; ; i++) {
        char c=text[i];
        if (c=='\r') continue;
        if (c=='\n') c=' ';
        if (ci < CHUNK_MAX_TEXT-1) current[ci++]=c;
        if (c=='.' || c=='?' || c=='!' || c=='\0') {
            current[ci]='\0';
            int start=0; while (isspace((unsigned char)current[start])) start++;
            int len=(int)strlen(current+start);
            while (len>0 && isspace((unsigned char)current[start+len-1])) current[start+(--len)]='\0';
            if (len>2 && doc->sentence_count < CHUNK_MAX_SENTENCES) {
                snprintf(doc->sentences[doc->sentence_count].text, CHUNK_MAX_TEXT, "%s", current+start);
                doc->sentence_count++;
            }
            ci=0;
        }
        if (c=='\0') break;
    }
    return doc->sentence_count;
}

void analyze_sentences(ChunkDocument *doc) {
    for (int i=0;i<doc->sentence_count;i++) {
        doc->sentences[i].kind=classify_sentence(doc->sentences[i].text);
        extract_keywords(&doc->sentences[i]);
    }
}

double sentence_overlap(const Sentence *a, const Sentence *b) {
    if (!a->keyword_count || !b->keyword_count) return 0.0;
    int shared=0;
    for (int i=0;i<a->keyword_count;i++) for (int j=0;j<b->keyword_count;j++) if (strcmp(a->keywords[i], b->keywords[j])==0) shared++;
    int denom = a->keyword_count < b->keyword_count ? a->keyword_count : b->keyword_count;
    return denom ? (double)shared/(double)denom : 0.0;
}

static int level_base(const char *level) {
    if (level && strcmp(level,"advanced")==0) return 3;
    if (level && strcmp(level,"intermediate")==0) return 2;
    return 1;
}

static void title_chunk(const ChunkDocument *doc, KnowledgeChunk *ch) {
    const Sentence *s=&doc->sentences[ch->start];
    char tmp[96];
    if (s->keyword_count >= 2) snprintf(tmp, sizeof(tmp), "%s / %s", s->keywords[0], s->keywords[1]);
    else if (s->keyword_count == 1) snprintf(tmp, sizeof(tmp), "%s", s->keywords[0]);
    else snprintf(tmp, sizeof(tmp), "chunk %d", ch->start+1);
    snprintf(ch->title, sizeof(ch->title), "%.*s", (int)sizeof(ch->title)-1, tmp);
}

int build_chunks(ChunkDocument *doc, const char *level, int minutes) {
    doc->chunk_count=0;
    int target = minutes <= 5 ? 3 : (minutes <= 10 ? 4 : 5);
    int base=level_base(level);
    for (int i=0; i<doc->sentence_count && doc->chunk_count<CHUNK_MAX_CHUNKS;) {
        KnowledgeChunk *ch=&doc->chunks[doc->chunk_count];
        ch->start=i; ch->count=1; ch->kind=doc->sentences[i].kind; ch->cohesion=1.0; ch->difficulty=base;
        int kind_counts[5]={0}; kind_counts[ch->kind]++;
        while (i+ch->count < doc->sentence_count && ch->count < target) {
            double ov=sentence_overlap(&doc->sentences[i+ch->count-1], &doc->sentences[i+ch->count]);
            if (ch->count>=3 && ov < 0.12) break;
            ch->cohesion += ov;
            kind_counts[doc->sentences[i+ch->count].kind]++;
            ch->count++;
        }
        int best=0; for(int k=1;k<5;k++) if(kind_counts[k]>kind_counts[best]) best=k;
        ch->kind=(ChunkKind)best;
        if (ch->count>1) ch->cohesion /= (double)ch->count;
        title_chunk(doc,ch);
        i += ch->count; doc->chunk_count++;
    }
    return doc->chunk_count;
}

int chunk_generate_prompt(const ChunkDocument *doc, int idx, char *out, size_t out_size) {
    if (!doc || idx<0 || idx>=doc->chunk_count || !out || out_size==0) return 0;
    const KnowledgeChunk *ch=&doc->chunks[idx];
    const Sentence *s=&doc->sentences[ch->start];
    const char *k = s->keyword_count ? s->keywords[0] : "this idea";
    switch (ch->kind) {
        case CHUNK_KIND_DEFINITION: snprintf(out,out_size,"Define %s in your own words, then name %d supporting detail(s).", k, ch->count); break;
        case CHUNK_KIND_CAUSAL: snprintf(out,out_size,"Explain the cause-effect chain in '%s' without rereading it.", ch->title); break;
        case CHUNK_KIND_LIST: snprintf(out,out_size,"Reconstruct the %d items or steps grouped under '%s'.", ch->count, ch->title); break;
        case CHUNK_KIND_COMPARISON: snprintf(out,out_size,"How do the contrasted ideas in '%s' differ, and when would each apply?", ch->title); break;
        default: snprintf(out,out_size,"Teach the chunk '%s' from memory in three sentences, then give one new example.", ch->title); break;
    }
    return 1;
}

int chunk_render_tree(const ChunkDocument *doc, char *out, size_t out_size) {
    if (!doc || !out || out_size==0) return 0;
    size_t n=0;
    n += snprintf(out+n, out_size>n?out_size-n:0, "Chunk Map (%d chunks, %d sentences)\n", doc->chunk_count, doc->sentence_count);
    for (int i=0;i<doc->chunk_count;i++) {
        const KnowledgeChunk *ch=&doc->chunks[i];
        n += snprintf(out+n, out_size>n?out_size-n:0, "├─ [%02d] %s (%s, %d items, cohesion %.2f, difficulty %d)\n", i+1, ch->title, chunk_kind_name(ch->kind), ch->count, ch->cohesion, ch->difficulty);
        for (int j=0;j<ch->count && n<out_size;j++) {
            const char *prefix = (j==ch->count-1) ? "   └ " : "   ├ ";
            n += snprintf(out+n, out_size>n?out_size-n:0, "%s%.90s%s\n", prefix, doc->sentences[ch->start+j].text, strlen(doc->sentences[ch->start+j].text)>90?"...":"");
        }
    }
    return (int)n;
}

int chunk_render_schedule(const ChunkDocument *doc, char *out, size_t out_size) {
    if (!doc || !out || out_size==0) return 0;
    size_t n=0;
    n += snprintf(out+n, out_size-n, "Interleaved Review Schedule\n");
    if (doc->chunk_count==0) return (int)n;
    int order[CHUNK_MAX_CHUNKS]; int k=0;
    for (int pass=0; pass<2; pass++) for (int i=pass; i<doc->chunk_count; i+=2) order[k++]=i;
    for (int i=0;i<k;i++) {
        const KnowledgeChunk *ch=&doc->chunks[order[i]];
        char prompt[192]; chunk_generate_prompt(doc, order[i], prompt, sizeof(prompt));
        n += snprintf(out+n, out_size>n?out_size-n:0, "%2d. Chunk %02d %-18s | %s\n", i+1, order[i]+1, chunk_kind_name(ch->kind), prompt);
    }
    return (int)n;
}

const char *calibrate_review(int confidence, int correct) {
    if (confidence > 7 && !correct) return "illusion-of-competence: immediate review with hints";
    if (correct && confidence >= 7) return "increase desirable difficulty: ask transfer/application question";
    if (!correct && confidence <= 4) return "decrease difficulty: scaffold with keywords and partial answer";
    return "maintain difficulty: repeat after spacing interval";
}

int chunk_analyze_text(const char *text, const char *level, int minutes, ChunkDocument *doc) {
    int n=split_sentences(text, doc);
    analyze_sentences(doc);
    build_chunks(doc, level, minutes);
    return n;
}

char *chunk_read_file(const char *path) {
    FILE *f=fopen(path,"rb"); if(!f) return NULL;
    fseek(f,0,SEEK_END); long size=ftell(f); rewind(f);
    if(size<0 || size>1024*1024) { fclose(f); return NULL; }
    char *buf=(char*)calloc((size_t)size+1,1); if(!buf){fclose(f); return NULL;}
    size_t got = fread(buf,1,(size_t)size,f);
    buf[got]='\0';
    fclose(f); return buf;
}
