# Chunk

Chunk is a dependency-light C CLI for turning dense study material into cognitive chunks, reconstruction prompts, and interleaved review schedules. It applies cognitive psychology ideas—working-memory limits, schema formation, retrieval practice, desirable difficulty, interleaving, and metacognitive calibration—to ordinary notes or textbook excerpts.

## Why it exists

Learners often reread dense text and highlight everything without building a usable mental model. Chunk converts a stream of text into 3–5 item units, labels each unit by its dominant structure, and asks reconstruction questions instead of recognition questions.

## Install

```bash
git clone https://github.com/mojomast/chunkussy.git
cd chunkussy
make
```

No external libraries are required; the project builds with a C11 compiler.

## Usage

Analyze notes and print an ASCII chunk map plus retrieval prompts:

```bash
./chunk analyze notes.txt --level novice --minutes 10
```

Create an interleaved review schedule:

```bash
./chunk schedule notes.txt --level intermediate
```

Calibrate a review after an answer using confidence and correctness:

```bash
./chunk grade 9 0
# illusion-of-competence: immediate review with hints
```

## Features

- Sentence splitting for plain text notes and transcripts
- Structural classification: definition, causal, list, comparison, or general
- Keyword-overlap cohesion scoring
- Greedy 3–5 item chunking aligned with working-memory limits
- ASCII schema tree output
- Retrieval prompts that ask learners to reconstruct chunks from memory
- Interleaved review ordering so adjacent chunks are not practiced in the original blocked order
- Confidence/correctness calibration for illusions of competence and desirable difficulty

## Test

```bash
make test
```

## Architecture

- `chunk.c` / `chunk.h` implement parsing, keyword extraction, chunking, prompt generation, tree rendering, scheduling, and calibration.
- `main.c` is a thin CLI wrapper.
- `test_chunk.c` contains Greatest unit tests for the core cognitive engine.

## Example input

```text
Working memory is a limited mental workspace. Chunking reduces load because related ideas become one unit. First identify definitions; second group causes; third practice retrieval. Retrieval differs from rereading because it forces reconstruction.
```

