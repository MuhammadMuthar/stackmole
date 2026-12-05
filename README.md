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
  barrels.h              loads only the barrels a query needs        (Member 2)
  lru_cache.h            LRU cache for posting lists and directories (Member 2)
programs/
  stackmole.cpp          main program: build / word / doc / barrels / search
  build_index.h          the whole index with one command
  show_index.h           prints the lexicon, forward index and barrels
  barrel_stats.h         how the index is divided into barrels       (Member 3)
  search.h               search that loads only the relevant barrels (Member 1)
tests/                   test_parser (M1), test_lexicon (M2), test_index (M3), test_barrels (M3)
data/sample/             Posts_sample.xml.gz: 19,991 rows = 1,769 questions
```

## Build and run

You need g++ with C++17 and zlib (Ubuntu: `sudo apt install g++ zlib1g-dev`;
Windows: MSYS2 MinGW with `mingw-w64-ucrt-x86_64-gcc` and `mingw-w64-ucrt-x86_64-zlib`).

```
chmod +x build.sh && ./build.sh            # Windows: build.bat
./test_parser && ./test_lexicon && ./test_index && ./test_barrels
./stackmole build data/sample/Posts_sample.xml.gz
./stackmole word tree                       # lexicon entry + posting list
./stackmole doc 0                           # forward index entry of document 0
./stackmole barrels                         # how the index is divided into barrels
./stackmole search binary search tree       # search, loading only the relevant barrels
```

The index is written to `index/`:

| File | What it is |
|---|---|
| `documents.jsonl`, `doc_offsets.bin`, `meta/` | the parsed documents |
| `lexicon.txt` | one word per line: word, df, cf. Line number = word ID |
| `forward_index.bin` | doc ID -> (word ID, 4 field counts, positions) |
| `barrels/barrel_NNN.bin/.dir`, `manifest.json` | inverted index: word ID -> posting list, split into 64 barrels |

## Barrels

**Dividing the index.** The inverted index is split into `NUM_BARRELS` (64, in `config.h`)
barrels by word-ID range, like the Google paper. The ranges are not equal in size: word IDs
are given in the order words are first seen, so low IDs are common words with long posting
lists. `choose_boundaries` (in `inverted_index.h`) picks the ranges so that every barrel holds
about the same number of postings. To build them without loading the whole index into memory,
the forward index is read once and every entry is copied into its barrel's bucket file; then
one barrel at a time is grouped by word and written. Each barrel has two files:

- `barrel_NNN.bin`: the posting lists of the barrel's words, one after another
- `barrel_NNN.dir`: for every word ID in the range, the byte offset and length of its list

`manifest.json` stores the first word ID of every barrel.

**Loading only what a query needs.** `BarrelReader::get_many` (in `barrels.h`):

1. finds each query word's barrel with a binary search in the boundaries, O(log B)
2. groups the words by barrel, so each relevant barrel is opened once
3. reads the barrel's small `.dir` file to get the word's offset and length
4. seeks to that offset and reads only those bytes, never the whole barrel
5. keeps recently used lists and directories in an LRU cache, so a repeated word costs no disk read

On the sample, `./stackmole search binary search tree` opens 3 of the 64 barrels and reads
about 3 KB of the 5.6 MB of barrel files. `./stackmole barrels` shows the range, words,
postings and size of every barrel.

## Data

The full dump is not stored in this repository. `data/sample/Posts_sample.xml.gz` holds
the first 19,991 rows of `Posts.xml` from the Software Engineering Stack Exchange data dump
(31 December 2025). Content by Stack Exchange users, licensed CC BY-SA
(see each row's `ContentLicense`).
To build the full index, download the dump from
https://archive.org/download/stackexchange_20251231/stackexchange_20251231/softwareengineering.stackexchange.com.7z
(about 377 MB), extract `Posts.xml` from it (for example with 7-Zip, or `7z x` on Linux), then run
`./stackmole build Posts.xml`.
