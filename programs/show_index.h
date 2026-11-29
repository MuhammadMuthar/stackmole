// show_index.h - prints what is inside the lexicon, forward index and barrels.
//
// Owner: Member 1 - Muhammad Muthar
//
// The index files are binary, so we cannot open them in a text editor.
// These two commands let us SHOW the TA what was built:
//     stackmole word tree    lexicon entry of "tree" + its posting list (inverted index)
//     stackmole doc 0        the words of document 0 with their hits (forward index)
#pragma once
#include <algorithm>
#include <fstream>
#include <iostream>
#include <string>

#include "../engine/docstore.h"
#include "../engine/forward_index.h"
#include "../engine/inverted_index.h"

// Read one word's posting list from its barrel: find the barrel (binary search
// in the boundaries), look up (offset, length) in the barrel's directory,
// jump there with seekg and read only those bytes.
inline PostingList read_posting_list(const std::string& index_dir, int word_id) {
    Manifest manifest = load_manifest(index_dir);
    int b = barrel_of(word_id, manifest.boundaries);
    std::vector<int64_t> directory = load_array<int64_t>(barrel_path(index_dir, b, "dir"));
    size_t slot = 2 * (size_t)(word_id - manifest.boundaries[b]);
    if (slot + 1 >= directory.size() || directory[slot + 1] == 0) return PostingList();
    std::ifstream file(barrel_path(index_dir, b, "bin"), std::ios::binary);
    file.seekg(directory[slot]);
    std::string bytes((size_t)directory[slot + 1], '\0');
    file.read(&bytes[0], bytes.size());
    std::cout << "barrel " << b << ", bytes " << directory[slot] << " .. " << directory[slot] + directory[slot + 1] << "\n";
    return PostingList::from_bytes(bytes.data());
}

inline int show_word(const std::string& index_dir, const std::string& word) {
    Lexicon lexicon = Lexicon::load(join_path(index_dir, LEXICON_FILE));
    int word_id = lexicon.get_id(to_lower(word));
    if (word_id < 0) {
        std::cout << "\"" << word << "\" is not in the lexicon\n";
        return 1;
    }
    std::cout << "word \"" << lexicon.words[word_id] << "\": word ID " << word_id << ", in " << lexicon.df[word_id]
              << " documents (df), " << lexicon.cf[word_id] << " times in total (cf)\n";
    PostingList list = read_posting_list(index_dir, word_id);
    DocStore store(index_dir);
    std::cout << "posting list (first 10 of " << list.size() << " documents):\n";
    for (size_t i = 0; i < std::min<size_t>(10, list.size()); i++) {
        std::cout << "  doc " << list.doc_ids[i] << "  title/tags/body/answers = " << list.field_count(i, 0) << "/"
                  << list.field_count(i, 1) << "/" << list.field_count(i, 2) << "/" << list.field_count(i, 3)
                  << "  positions:";
        std::vector<uint32_t> positions = list.positions_of(i);
        for (size_t p = 0; p < std::min<size_t>(8, positions.size()); p++) std::cout << " " << positions[p];
        if (positions.size() > 8) std::cout << " ...";
        std::cout << "\n      " << store.get((int)list.doc_ids[i]).get("title").as_string() << "\n";
    }
    return 0;
}

inline int show_doc(const std::string& index_dir, uint32_t doc_id) {
    DocStore store(index_dir);
    if (doc_id >= store.size()) {
        std::cout << "there are only " << store.size() << " documents\n";
        return 1;
    }
    Json doc = store.get((int)doc_id);
    std::cout << "doc " << doc_id << ": " << doc.get("title").as_string() << "\n"
              << "  " << doc.get("answers").size() << " answers, score " << doc.get("score").as_int() << "\n";
    Lexicon lexicon = Lexicon::load(join_path(index_dir, LEXICON_FILE));
    std::ifstream file(join_path(index_dir, FORWARD_INDEX_FILE), std::ios::binary);
    std::vector<uint32_t> record;
    while (read_forward_record(file, record)) {
        if (record[0] != doc_id) continue;
        std::vector<ForwardEntry> entries = decode_record(record);
        std::cout << "forward index: " << entries.size() << " distinct words (first 15 shown)\n";
        for (size_t i = 0; i < std::min<size_t>(15, entries.size()); i++) {
            const ForwardEntry& e = entries[i];
            std::cout << "  " << lexicon.words[e.word_id] << " (ID " << e.word_id << ")  title/tags/body/answers = "
                      << e.counts[0] << "/" << e.counts[1] << "/" << e.counts[2] << "/" << e.counts[3] << "  positions:";
            for (size_t p = 0; p < std::min<size_t>(6, e.positions.size()); p++) std::cout << " " << e.positions[p];
            if (e.positions.size() > 6) std::cout << " ...";
            std::cout << "\n";
        }
        return 0;
    }
    return 1;
}
