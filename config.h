// config.h - every setting of the search engine in one place.
//
// Keeping all numbers here means that during the viva we can say
// "to change how many barrels we use, change NUM_BARRELS in config.h"
// instead of searching through the code.
//
// Assignment 3 version: only the settings of the lexicon, forward index and
// inverted index.  Ranking, autocomplete and semantic settings are added in
// later milestones.
#pragma once
#include <string>

// ---------------------------------------------------------------------------
// File names inside the index folder (index/)
// ---------------------------------------------------------------------------
const std::string DOCUMENTS_FILE     = "documents.jsonl";   // one JSON document per line
const std::string DOC_OFFSETS_FILE   = "doc_offsets.bin";   // byte position of every line above
const std::string META_DIR           = "meta";              // ranking metadata arrays
const std::string LEXICON_FILE       = "lexicon.txt";       // word <tab> df <tab> cf ; line number = word ID
const std::string FORWARD_INDEX_FILE = "forward_index.bin"; // doc -> words (+ hits)
const std::string BARRELS_DIR        = "barrels";           // inverted index, split into barrels

// ---------------------------------------------------------------------------
// Tokenizer
// ---------------------------------------------------------------------------
const int MAX_WORD_LENGTH = 40;   // longer "words" are usually hashes or junk

// ---------------------------------------------------------------------------
// Forward / inverted index
// ---------------------------------------------------------------------------
// Hit types: WHERE in the document a word occurred.
const int FIELD_TITLE   = 0;
const int FIELD_TAGS    = 1;
const int FIELD_BODY    = 2;   // the question text
const int FIELD_ANSWERS = 3;   // text of all answers
const int NUM_FIELDS    = 4;
const std::string FIELD_NAMES[NUM_FIELDS] = {"title", "tags", "body", "answers"};

// For one word in one document we keep at most this many positions.
// The COUNT is always exact; only the list of positions is cut short.
const int MAX_POSITIONS_PER_WORD = 32;

// Number of barrel files the inverted index is split into.
const int NUM_BARRELS = 64;

// How many posting lists / barrel directories we keep in memory (LRU caches),
// so words that are searched again are not read from disk again.
const int POSTINGS_CACHE_SIZE = 512;
const int BARREL_DIRECTORY_CACHE_SIZE = 64;
