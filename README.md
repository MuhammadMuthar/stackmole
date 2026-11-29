# StackMole: a search engine for Software Engineering Stack Exchange

CS-250 Data Structures and Algorithms project (BESE-2025, Prof. Dr. Faisal Shafait).
Group: Muhammad Muthar (540395), Muhammad Saad Murtaza (543326), Muhammad Ali (553575).

StackMole indexes the questions (with their answers) of
[softwareengineering.stackexchange.com](https://softwareengineering.stackexchange.com).
It follows the design in *"The Anatomy of a Large-Scale Hypertextual Web Search Engine"*
(Brin & Page): a lexicon, a forward index, and an inverted index split into barrels,
all stored in files. It is written in C++17 with only the standard library and zlib.

## Assignment 3: lexicon, forward index, inverted index

```
config.h                 every setting in one place
engine/
  json.h                 tiny JSON reader/writer (helper)          (Member 1)
  binary_io.h            save / load packed number arrays          (Member 1)
  tokenizer.h            text -> words                             (Member 1)
  parser.h               Posts.xml -> documents.jsonl              (Member 1)
  docstore.h             documents + metadata on disk              (Member 1)
  lexicon.h              word -> word ID, df, cf                   (Member 2)
  postings.h             one word's posting list + disk format     (Member 2)
  forward_index.h        document -> words with hit lists          (Member 3)
  inverted_index.h       forward index -> inverted index -> barrels (Member 3)
programs/
  stackmole.cpp          main program: build / word / doc
  build_index.h          the whole index with one command
  show_index.h           prints the lexicon, forward index and barrels
tests/                   test_parser (M1), test_lexicon (M2), test_index (M3)
data/sample/             Posts_sample.xml.gz: 19,991 rows = 1,769 questions
```

## Build and run

You need g++ with C++17 and zlib (Ubuntu: `sudo apt install g++ zlib1g-dev`;
Windows: MSYS2 MinGW with `mingw-w64-ucrt-x86_64-gcc` and `mingw-w64-ucrt-x86_64-zlib`).

```
chmod +x build.sh && ./build.sh            # Windows: build.bat
./test_parser && ./test_lexicon && ./test_index
./stackmole build data/sample/Posts_sample.xml.gz
./stackmole word tree                       # lexicon entry + posting list
./stackmole doc 0                           # forward index entry of document 0
```

The index is written to `index/`:

| File | What it is |
|---|---|
| `documents.jsonl`, `doc_offsets.bin`, `meta/` | the parsed documents |
| `lexicon.txt` | one word per line: word, df, cf. Line number = word ID |
| `forward_index.bin` | doc ID -> (word ID, 4 field counts, positions) |
| `barrels/barrel_NNN.bin/.dir`, `manifest.json` | inverted index: word ID -> posting list, split into 64 barrels |

## Data

The full dump is not stored in this repository. `data/sample/Posts_sample.xml.gz` holds
the first 19,991 rows of `Posts.xml` from the Software Engineering Stack Exchange data dump
(31 December 2025). Content by Stack Exchange users, licensed CC BY-SA
(see each row's `ContentLicense`).
To build the full index, download the dump from
https://archive.org/download/stackexchange_20251231/stackexchange_20251231/softwareengineering.stackexchange.com.7z
(about 377 MB), extract `Posts.xml` from it (for example with 7-Zip, or `7z x` on Linux), then run
`./stackmole build Posts.xml`.
