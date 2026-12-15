# StackMole: a search engine for Software Engineering Stack Exchange

CS-250 Data Structures and Algorithms project (BESE-2025, Prof. Dr. Faisal Shafait).
Group: Muhammad Muthar (540395), Muhammad Saad Murtaza (543326), Muhammad Ali (553575).

StackMole indexes every question (with its answers) on
[softwareengineering.stackexchange.com](https://softwareengineering.stackexchange.com).
It follows the design in *"The Anatomy of a Large-Scale Hypertextual Web Search Engine"*
(Brin & Page): a lexicon, a forward index, and an inverted index split into barrels,
all stored in files. No database is used.

Features:
- single-word and multi-word search
- semantic search using GloVe word vectors
- autocomplete under 1 ms
- "did you mean" spelling correction
- ranking with BM25, word proximity and four metadata fields
- documents can be added while the engine is running: through the web form, or as a JSON, XML
  (the dataset's own format) or plain-text file

## Project layout

The search engine (everything the viva is about) is written in **C++17**, with no
libraries except the standard library and zlib (to read `.gz` files). Every part is one
header file in `engine/`. The website (React) and the thin web API (FastAPI) are unchanged.
The API starts the C++ engine once and talks to it (see `programs/serve.h`).

```
config.h                 every setting and ranking weight in one place
engine/
  json.h                 tiny JSON reader/writer (helper)                (Member 1)
  tokenizer.h            text -> words                                  (Member 1)
  parser.h               Posts.xml -> documents.jsonl                    (Member 1)
  docstore.h             documents + ranking metadata on disk           (Member 1)
  binary_io.h            save / load packed number arrays               (Member 1)
  lexicon.h              word -> word ID                                 (Member 1)
  forward_index.h        document -> words with hit lists                (Member 1)
  postings.h             one word's posting list and its disk format     (Member 2)
  inverted_index.h       forward index -> inverted index -> barrels      (Member 2)
  barrels.h              read only the needed bytes; merge new documents (Member 2)
  lru_cache.h            least-recently-used cache (hash map + linked list) (Member 2)
  intersect.h            AND / OR of sorted lists (two pointers, galloping, heap) (Member 2)
  ranking.h              BM25 + proximity + metadata score               (Member 2)
  search.h               query processing from start to finish           (Member 2)
  trie.h                 prefix tree: autocomplete + spelling             (Member 3)
  autocomplete.h         suggestions from lexicon, word pairs, query log (Member 3)
  semantic.h             similar words with GloVe vectors                 (Member 3)
  delta_index.h          in-memory index for newly added documents       (Member 3)
  engine.h               SearchEngine: ties everything together          (Member 3)
  new_documents.h        checking and adding user documents (JSON/XML/TXT) (Member 3)
programs/
  stackmole.cpp             the main program: one command per tool
  build_index.h          stackmole build: the whole index with one command
  prepare_glove.h        stackmole prepare-glove: trims GloVe to our vocabulary
  benchmark.h            stackmole benchmark: speed and memory measurements
  inspect_index.h        stackmole inspect: prints the lexicon / forward index / barrels (for the viva)
  serve.h                stackmole serve: the engine side of the web API
api/main.py              FastAPI web API                                  (Member 3)
api/engine_process.py    starts "stackmole serve" and talks to it            (Member 3)
config.py                settings of the web API only
frontend/                React app (Vite)                                 (Member 1)
tests/test_*.cpp         C++ test programs (algorithms, indexing, search; 899 checks), with a tiny fixture of real-format posts
tests/test_api.py        tests of the HTTP API (pytest)
CMakeLists.txt, build.sh, build.bat   ways to compile the engine
.github/workflows/       GitHub Actions: compiles, runs the tests and the React build on every push
data/sample/             small real sample of the dump (for tests and the online demo)
Dockerfile, render.yaml  deployment to Render's free tier
```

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

On the sample, `./stackmole search "binary search tree"` opens 3 of the 64 barrels and reads
about 3 KB of the 5.6 MB of barrel files. `./stackmole inspect barrels` shows the range, words,
postings and size of every barrel.

## Running it on your laptop

You need a **C++17 compiler** (g++ 9+, clang 10+ or Visual Studio 2019+) with **zlib**,
**Python 3.10 or newer** (for the web API) and **Node.js 20.19 or newer** (for the React app).
On Windows the easiest compiler is MSYS2: `pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-zlib`.

### 1. Build the C++ engine

```bash
./build.sh                       # Linux / macOS     (Windows: build.bat)
```

or with CMake (also works with Visual Studio):

```bash
cmake -B build && cmake --build build --config Release
```

Both put `stackmole` (`stackmole.exe` on Windows) and the test programs in the project folder.
Without zlib, compile with `-DSTACKMOLE_NO_ZLIB` and extract `.gz` files before building the index.

### 2. Install the website

```bash
python -m venv .venv
.venv\Scripts\activate          # Windows   (macOS/Linux: source .venv/bin/activate)
pip install -r requirements-dev.txt
cd frontend && npm install && npm run build && cd ..
```

### 3. Get the data (not in Git: it is too big)

- **Dataset:** log in to softwareengineering.stackexchange.com, then go to Profile → Settings →
  *Data dump access*, and download `softwareengineering.stackexchange.com.7z`.
  The same 2025-12-31 release is on archive.org (note the doubled folder in the address):
  https://archive.org/download/stackexchange_20251231/stackexchange_20251231/softwareengineering.stackexchange.com.7z  (about 377 MB).
  Extract it with 7-Zip and put `Posts.xml` in `data/`.
- **Word vectors:** download `glove.6B.zip` from https://nlp.stanford.edu/projects/glove/,
  extract it, and put `glove.6B.100d.txt` in `data/`.

### 4. Build the index (about a minute for the whole site)

```bash
./stackmole build data/Posts.xml
./stackmole prepare-glove data/glove.6B.100d.txt
```

To try it in seconds without the full dump, build from the sample instead:
`./stackmole build data/sample/Posts_sample.xml.gz`, then
`cp data/sample/glove_* index/` for semantic search.

### 5. Use it from the terminal (good for the viva)

```bash
./stackmole search "binary search tree"
./stackmole search "fast sorting" --semantic
./stackmole suggest "unit te"
./stackmole inspect word python         # lexicon entry, barrel, posting list
./stackmole inspect doc 42              # forward index of one document
./stackmole inspect barrels             # all barrels and their sizes
```

### 6. Start the website

```bash
uvicorn api.main:app --port 8000
```

Open http://localhost:8000 for the app, or http://localhost:8000/docs to try the API directly.
The API starts `./stackmole serve` by itself (set `STACKMOLE_BIN` if the program is somewhere else).

While working on the React code, also run `npm run dev` inside `frontend/`. Then open
http://localhost:5173: the page reloads on every save, and `/api` calls are forwarded to port 8000.

### 7. Tests and benchmark

```bash
./test_algorithms && ./test_indexing && ./test_search   # engine tests (899 checks)
./test_parser && ./test_lexicon && ./test_index && ./test_barrels   # earlier unit tests (73 checks)
python -m pytest                     # the HTTP API tests
./stackmole benchmark                   # speed of searches, autocomplete, memory
```

## Deployment (free)

**Live demo (sample data): _add the Render URL here once the service is deployed._**

### Vercel

`vercel.json` holds all the settings: Vercel builds the React app, and `api/main.py` runs as one Python
function that starts the C++ engine. On https://vercel.com/new import the repository and press **Deploy**;
nothing has to be changed on that page.

- Vercel runs the ready-made Linux program `bin/stackmole-linux-x64`. After changing the C++ code, rebuild it
  (on Linux or WSL) and commit it:
  `g++ -std=c++17 -O2 -pthread -static -s programs/stackmole.cpp -o bin/stackmole-linux-x64 -lz`
- The project folder is read-only on Vercel, so the server builds the sample index in its temporary folder when
  it starts (about a second). Documents added online are lost when Vercel starts a new server.
- Uploaded files can be at most 4.5 MB (a Vercel limit).

### Render

1. Push the repository to GitHub.
2. Optional, to enable semantic search online: after `stackmole prepare-glove`, copy
   `index/glove_vectors.npy` and `index/glove_vocab.txt` into `data/sample/` and commit them.
3. On https://render.com choose **New → Blueprint**, pick the repository, and Render reads
   `render.yaml`. The Dockerfile builds the React app, compiles the C++ engine, installs Python and indexes
   `data/sample/`.

Render's free plan has 512 MB of memory and sleeps when nobody uses it, so the online
demo runs on the sample. The full-scale index is demonstrated on a laptop, as the
project description allows. Documents added online are lost when the free server restarts.

## API

| Method | Path | What it does |
|---|---|---|
| GET | `/api/search?q=&page=&size=&semantic=` | ranked results with snippets, timing and spelling correction |
| GET | `/api/autocomplete?q=` | up to 5 suggestions |
| GET | `/api/documents/{id}` | the full document |
| POST | `/api/documents` | add one document (JSON, our format or the dataset's) or a list of them |
| POST | `/api/documents/upload` | add documents from a `.json`, `.xml` (Posts.xml rows) or `.txt` file |
| POST | `/api/merge` | merge new documents into the barrels now |
| GET | `/api/stats` | index sizes, cache hits, memory, last merge |

## Data licence and attribution

All questions and answers come from
[Software Engineering Stack Exchange](https://softwareengineering.stackexchange.com) and are
licensed under [CC BY-SA](https://creativecommons.org/licenses/by-sa/4.0/). Older posts use
version 2.5 or 3.0, as recorded in each post's `ContentLicense` field. Every result links to
the original post and shows its author and licence version. The raw dump is not stored in
this repository. Only the small sample in `data/sample/` is included, with the same
attribution. GloVe vectors: Pennington, Socher & Manning (2014), Stanford NLP, Public Domain
Dedication and License.
