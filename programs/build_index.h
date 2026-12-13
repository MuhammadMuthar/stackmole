// build_index.h - builds the whole index from Posts.xml in one command.
//
// Owner: Member 1 - Muhammad Muthar (steps 1-2) and Member 2 - Muhammad Saad Murtaza (step 3)
//
// Usage (from the project folder):
//     stackmole build data/Posts.xml
//
// Steps:
//     1. parse Posts.xml          -> index/documents.jsonl + metadata
//     2. lexicon + forward index  -> index/lexicon.txt, index/forward_index.bin
//     3. inverted index + barrels -> index/barrels/
//     4. word pairs for autocomplete -> index/bigrams.tsv
#pragma once
#include <iostream>
#include <string>

#include "../engine/autocomplete.h"
#include "../engine/forward_index.h"
#include "../engine/inverted_index.h"
#include "../engine/parser.h"

inline int build_index(const std::string& posts_xml, const std::string& index_dir, int num_barrels) {
    auto start = std::chrono::steady_clock::now();

    // Start from an empty index folder (but keep the GloVe files and the query log).
    if (fs::is_directory(index_dir)) {
        for (const auto& entry : fs::directory_iterator(index_dir)) {
            std::string name = entry.path().filename().string();
            if (starts_with(name, "glove_") || name == QUERY_LOG_FILE) continue;
            fs::remove_all(entry.path());
        }
    }
    fs::create_directories(index_dir);

    std::cout << "\n[1/4] Parsing the dump\n";
    Json stats = parse_posts(posts_xml, index_dir);

    std::cout << "\n[2/4] Building the lexicon and the forward index\n";
    auto step = std::chrono::steady_clock::now();
    Lexicon lexicon;
    std::vector<uint32_t> lengths = build_forward_index(join_path(index_dir, DOCUMENTS_FILE),
                                                        join_path(index_dir, FORWARD_INDEX_FILE), lexicon);
    lexicon.save(join_path(index_dir, LEXICON_FILE));
    save_array(meta_path(index_dir, "length"), lengths);
    long long total_words = 0;
    for (uint32_t length : lengths) total_words += length;
    stats.set("vocabulary_size", (long long)lexicon.size());
    stats.set("total_words_indexed", total_words);
    std::cout << "  " << lexicon.size() << " distinct words in "
              << std::chrono::duration<double>(std::chrono::steady_clock::now() - step).count() << " s\n";

    std::cout << "\n[3/4] Building the inverted index and barrels\n";
    build_inverted_index(index_dir, join_path(index_dir, FORWARD_INDEX_FILE), lexicon, (long long)lengths.size(),
                         num_barrels);

    std::cout << "\n[4/4] Counting word pairs in titles for autocomplete\n";
    size_t with_followers = build_bigrams(join_path(index_dir, DOCUMENTS_FILE), join_path(index_dir, BIGRAMS_FILE));
    std::cout << "  " << with_followers << " words have common followers\n";

    double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    stats.set("build_seconds", std::round(seconds * 10) / 10);
    write_whole_file(join_path(index_dir, "build_stats.json"), stats.dump() + "\n");
    std::cout << "\nDone in " << std::round(seconds * 10) / 10 << " s\n" << stats.dump() << "\n";
    return 0;
}
