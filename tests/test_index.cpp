// test_index.cpp - Member 3: forward index and inverted index (barrels).
//
// Build and run (from the project folder):
//     g++ -std=c++17 -O2 tests/test_index.cpp -o test_index -lz
//     ./test_index
#include "../engine/forward_index.h"
#include "../engine/inverted_index.h"
#include "../engine/parser.h"
#include "test_helpers.h"

// Read one word's posting list straight from its barrel file.
PostingList posting_list_from_barrel(const std::string& dir, const Manifest& manifest, int word_id) {
    int b = barrel_of(word_id, manifest.boundaries);
    std::vector<int64_t> directory = load_array<int64_t>(barrel_path(dir, b, "dir"));
    size_t slot = 2 * (size_t)(word_id - manifest.boundaries[b]);
    std::ifstream file(barrel_path(dir, b, "bin"), std::ios::binary);
    file.seekg(directory[slot]);
    std::string bytes(directory[slot + 1], '\0');
    file.read(&bytes[0], bytes.size());
    return PostingList::from_bytes(bytes.data());
}

void test_forward_and_inverted(const std::string& dir) {
    Lexicon lexicon;
    std::vector<uint32_t> lengths =
        build_forward_index(join_path(dir, DOCUMENTS_FILE), join_path(dir, FORWARD_INDEX_FILE), lexicon);
    CHECK(lengths.size() == 8);
    int tree = lexicon.get_id("tree");
    CHECK(tree >= 0 && lexicon.df[tree] == 1 && lexicon.cf[tree] >= 3);

    // forward index: documents in order; "binary" is the first word of the first title
    std::ifstream file(join_path(dir, FORWARD_INDEX_FILE), std::ios::binary);
    std::vector<uint32_t> record;
    std::vector<std::vector<uint32_t>> records;
    while (read_forward_record(file, record)) records.push_back(record);
    CHECK(records.size() == 8);
    for (size_t d = 0; d < records.size(); d++) CHECK(records[d][0] == d);
    bool found_binary = false;
    for (const ForwardEntry& e : decode_record(records[0]))
        if ((int)e.word_id == lexicon.get_id("binary")) found_binary = (e.counts[FIELD_TITLE] == 1 && e.positions[0] == 0);
    CHECK(found_binary);

    // inverted index in 4 barrels
    Manifest manifest = build_inverted_index(dir, join_path(dir, FORWARD_INDEX_FILE), lexicon, 8, 4);
    CHECK(manifest.boundaries.size() == 4 && manifest.indexed_docs == 8);

    // Rebuild the inverted index by hand from the forward index and compare every posting.
    std::map<uint32_t, std::vector<std::pair<uint32_t, ForwardEntry>>> expected;
    for (const auto& r : records)
        for (const ForwardEntry& e : decode_record(r)) expected[e.word_id].push_back({r[0], e});
    bool all_same = true;
    for (size_t word_id = 0; word_id < lexicon.size(); word_id++) {
        PostingList postings = posting_list_from_barrel(dir, manifest, (int)word_id);
        const auto& want = expected[(uint32_t)word_id];
        if (postings.size() != want.size() || (long long)postings.size() != lexicon.df[word_id]) { all_same = false; continue; }
        for (size_t i = 0; i < want.size(); i++) {
            if (postings.doc_ids[i] != want[i].first || postings.positions_of(i) != want[i].second.positions) all_same = false;
            for (int f = 0; f < NUM_FIELDS; f++)
                if (postings.field_count(i, f) != want[i].second.counts[f]) all_same = false;
        }
    }
    CHECK(all_same);
}

void test_barrel_boundaries_are_balanced() {
    std::vector<long long> df = {100, 50, 1, 1, 1, 1, 30, 30, 30, 30, 1, 1};
    std::vector<int> boundaries = choose_boundaries(df, 3);
    CHECK(boundaries.size() == 3 && boundaries[0] == 0 && std::is_sorted(boundaries.begin(), boundaries.end()));
    CHECK(barrel_of(0, boundaries) == 0);
    CHECK(barrel_of((int)df.size() - 1, boundaries) == 2);
}

int main() {
    std::string dir = temp_dir("index");
    std::streambuf* old = std::cout.rdbuf(nullptr);   // hide progress messages
    parse_posts(FIXTURE, dir);
    test_forward_and_inverted(dir);
    std::cout.rdbuf(old);
    test_barrel_boundaries_are_balanced();
    return finish_tests("index");
}
