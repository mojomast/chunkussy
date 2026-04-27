#include "greatest.h"
#include "chunk.h"
#include <string.h>

static const char *sample =
    "Working memory is a limited mental workspace. "
    "Chunking reduces load because related ideas become one unit. "
    "First identify definitions; second group causes; third practice retrieval. "
    "Retrieval differs from rereading because it forces reconstruction. "
    "Schema formation means new knowledge hangs on prior knowledge. "
    "Interleaving mixes topics so learners discriminate between ideas.";

TEST splits_sentences(void) {
    ChunkDocument doc;
    ASSERT_EQ(6, split_sentences(sample, &doc));
    ASSERT_STR_EQ("Working memory is a limited mental workspace.", doc.sentences[0].text);
    PASS();
}

TEST classifies_definition(void) {
    ChunkDocument doc;
    split_sentences("A schema is a framework for knowledge.", &doc);
    analyze_sentences(&doc);
    ASSERT_EQ(CHUNK_KIND_DEFINITION, doc.sentences[0].kind);
    PASS();
}

TEST classifies_causal(void) {
    ChunkDocument doc;
    split_sentences("Practice improves recall because retrieval strengthens cues.", &doc);
    analyze_sentences(&doc);
    ASSERT_EQ(CHUNK_KIND_CAUSAL, doc.sentences[0].kind);
    PASS();
}

TEST extracts_keywords(void) {
    ChunkDocument doc;
    split_sentences("Working memory stores active learning goals.", &doc);
    analyze_sentences(&doc);
    ASSERT(doc.sentences[0].keyword_count >= 3);
    ASSERT_STR_EQ("working", doc.sentences[0].keywords[0]);
    PASS();
}

TEST overlap_detects_shared_terms(void) {
    ChunkDocument doc;
    split_sentences("Retrieval practice improves memory. Retrieval cues support memory.", &doc);
    analyze_sentences(&doc);
    ASSERT(sentence_overlap(&doc.sentences[0], &doc.sentences[1]) > 0.2);
    PASS();
}

TEST builds_manageable_chunks(void) {
    ChunkDocument doc;
    chunk_analyze_text(sample, "novice", 10, &doc);
    ASSERT(doc.chunk_count >= 1);
    for (int i=0;i<doc.chunk_count;i++) ASSERT(doc.chunks[i].count >= 1 && doc.chunks[i].count <= 4);
    PASS();
}

TEST advanced_level_increases_difficulty(void) {
    ChunkDocument doc;
    chunk_analyze_text(sample, "advanced", 10, &doc);
    ASSERT_EQ(3, doc.chunks[0].difficulty);
    PASS();
}

TEST prompt_mentions_define_for_definition(void) {
    ChunkDocument doc;
    chunk_analyze_text("Encoding is connecting new knowledge to old knowledge.", "novice", 5, &doc);
    char prompt[256];
    ASSERT(chunk_generate_prompt(&doc, 0, prompt, sizeof(prompt)) == 1);
    ASSERT(strstr(prompt, "Define") != 0);
    PASS();
}

TEST renders_ascii_tree(void) {
    ChunkDocument doc;
    chunk_analyze_text(sample, "novice", 10, &doc);
    char out[4096];
    chunk_render_tree(&doc, out, sizeof(out));
    ASSERT(strstr(out, "Chunk Map") != 0);
    ASSERT(strstr(out, "├─") != 0);
    PASS();
}

TEST schedule_interleaves_output(void) {
    ChunkDocument doc;
    chunk_analyze_text(sample, "novice", 5, &doc);
    char out[4096];
    chunk_render_schedule(&doc, out, sizeof(out));
    ASSERT(strstr(out, "Interleaved Review Schedule") != 0);
    ASSERT(strstr(out, "Chunk") != 0);
    PASS();
}

TEST calibration_flags_illusion(void) {
    ASSERT_STR_EQ("illusion-of-competence: immediate review with hints", calibrate_review(9, 0));
    PASS();
}

TEST calibration_increases_difficulty(void) {
    ASSERT_STR_EQ("increase desirable difficulty: ask transfer/application question", calibrate_review(8, 1));
    PASS();
}

SUITE(the_suite) {
    RUN_TEST(splits_sentences);
    RUN_TEST(classifies_definition);
    RUN_TEST(classifies_causal);
    RUN_TEST(extracts_keywords);
    RUN_TEST(overlap_detects_shared_terms);
    RUN_TEST(builds_manageable_chunks);
    RUN_TEST(advanced_level_increases_difficulty);
    RUN_TEST(prompt_mentions_define_for_definition);
    RUN_TEST(renders_ascii_tree);
    RUN_TEST(schedule_interleaves_output);
    RUN_TEST(calibration_flags_illusion);
    RUN_TEST(calibration_increases_difficulty);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
    GREATEST_MAIN_BEGIN();
    RUN_SUITE(the_suite);
    GREATEST_MAIN_END();
}
