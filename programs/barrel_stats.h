// barrel_stats.h - shows how the inverted index was divided into barrels.
//
// Owner: Member 3 - Muhammad Ali
//
//     stackmole barrels
//
// prints, for every barrel: its word-ID range, how many words and postings
// it holds, and its size on disk.  Because choose_boundaries() balances the
// barrels by number of postings, the "postings" column should be about the
// same for every barrel.
#pragma once
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <string>

#include "../engine/barrels.h"
#include "../engine/lexicon.h"

inline int show_barrels(const std::string& index_dir) {
    BarrelReader reader(index_dir);
    Lexicon lexicon = Lexicon::load(join_path(index_dir, LEXICON_FILE));
    const Manifest& m = reader.manifest;
    int n = reader.num_barrels();
    std::cout << n << " barrels, " << m.vocabulary_size << " words, " << m.indexed_docs << " documents\n\n";
    std::printf("%7s  %17s  %8s  %10s  %10s\n", "barrel", "word IDs", "words", "postings", "KB on disk");
    long long smallest = -1, largest = 0;
    for (int b = 0; b < n; b++) {
        int first = m.boundaries[b];
        int end = (b + 1 < n) ? m.boundaries[b + 1] : (int)m.vocabulary_size;
        long long postings = 0;
        for (int w = first; w < end && w < (int)lexicon.size(); w++) postings += lexicon.df[w];
        long long bytes = (long long)fs::file_size(barrel_path(index_dir, b, "bin")) +
                          (long long)fs::file_size(barrel_path(index_dir, b, "dir"));
        std::printf("%7d  %8d..%-8d  %8d  %10lld  %10.1f\n", b, first, end - 1, end - first, postings, bytes / 1024.0);
        smallest = (smallest < 0) ? postings : std::min(smallest, postings);
        largest = std::max(largest, postings);
    }
    std::cout << "\npostings per barrel: smallest " << smallest << ", largest " << largest
              << "\ntotal size of all barrels: " << reader.disk_size() / 1024 << " KB\n";
    return 0;
}
