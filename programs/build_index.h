// build_index.h - builds the whole index from Posts.xml in one command.
//
// Owner: Member 1 - Muhammad Muthar (uses the parts of all three members)
//
// Usage (from the project folder):
//     stackmole build data/sample/Posts_sample.xml.gz
//
// Steps:
//     1. parse Posts.xml          -> index/documents.jsonl + metadata   (Member 1)
//     2. lexicon + forward index  -> index/lexicon.txt, index/forward_index.bin  (Members 2 and 3)
//     3. inverted index + barrels -> index/barrels/                     (Member 3)
#pragma once
#include <chrono>
#include <cmath>
#include <iostream>
#include <string>

#include "../engine/forward_index.h"
#include "../engine/inverted_index.h"
#include "../engine/parser.h"

inline int build_index(const std::string& posts_xml, const std::string& index_dir, int num_barrels) {
    auto start = std::chrono::steady_clock::now();
    fs::remove_all(index_dir);            // start from an empty index folder
    fs::create_directories(index_dir);

    std::cout << "\n[1/3] Parsing the dump\n";
    Json stats = parse_posts(posts_xml, index_dir);

    std::cout << "\n[2/3] Building the lexicon and the forward index\n";
    Lexicon lexicon;
    std::vector<uint32_t> lengths = build_forward_index(join_path(index_dir, DOCUMENTS_FILE),
                                                        join_path(index_dir, FORWARD_INDEX_FILE), lexicon);
    lexicon.save(join_path(index_dir, LEXICON_FILE));
    save_array(meta_path(index_dir, "length"), lengths);
    long long total_words = 0;
    for (uint32_t length : lengths) total_words += length;
    stats.set("vocabulary_size", (long long)lexicon.size());
    stats.set("total_words_indexed", total_words);
    std::cout << "  " << lexicon.size() << " distinct words\n";

    std::cout << "\n[3/3] Building the inverted index and barrels\n";
    build_inverted_index(index_dir, join_path(index_dir, FORWARD_INDEX_FILE), lexicon, (long long)lengths.size(),
                         num_barrels);

    double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    stats.set("build_seconds", std::round(seconds * 10) / 10);
    write_whole_file(join_path(index_dir, "build_stats.json"), stats.dump() + "\n");
    std::cout << "\nDone in " << std::round(seconds * 10) / 10 << " s\n" << stats.dump() << "\n";
    return 0;
}
