// test_barrels.cpp - Member 3: dividing the inverted index into barrels and
// loading only the relevant barrels (barrels.h, lru_cache.h).
//
// Build and run (from the project folder):
//     g++ -std=c++17 -O2 -pthread tests/test_barrels.cpp -o test_barrels -lz
//     ./test_barrels
#include "../engine/barrels.h"
#include "../engine/forward_index.h"
#include "../engine/parser.h"
#include "test_helpers.h"

// Build the index of the 8-question fixture with `num_barrels` barrels.
Lexicon build_fixture_index(const std::string& dir, int num_barrels) {
    parse_posts(FIXTURE, dir);
    Lexicon lexicon;
    std::vector<uint32_t> lengths =
        build_forward_index(join_path(dir, DOCUMENTS_FILE), join_path(dir, FORWARD_INDEX_FILE), lexicon);
    build_inverted_index(dir, join_path(dir, FORWARD_INDEX_FILE), lexicon, (long long)lengths.size(), num_barrels);
    return lexicon;
}

void test_every_word_is_in_exactly_one_barrel(const std::string& dir, const Lexicon& lexicon) {
    BarrelReader reader(dir);
    CHECK(reader.num_barrels() == 8);
    CHECK(reader.manifest.vocabulary_size == (long long)lexicon.size());
    // boundaries start at 0 and go up; every word ID maps to one barrel in range
    CHECK(reader.manifest.boundaries[0] == 0);
    CHECK(std::is_sorted(reader.manifest.boundaries.begin(), reader.manifest.boundaries.end()));
    bool all_in_range = true, all_found = true;
    for (int w = 0; w < (int)lexicon.size(); w++) {
        int b = reader.barrel_of(w);
        if (b < 0 || b >= reader.num_barrels() || reader.manifest.boundaries[b] > w) all_in_range = false;
        PostingListPtr list = reader.get(w);
        if (!list || (long long)list->size() != lexicon.df[w]) all_found = false;
    }
    CHECK(all_in_range);
    CHECK(all_found);   // every word's posting list can be read back, with df documents
}

void test_only_relevant_barrels_are_opened(const std::string& dir, const Lexicon& lexicon) {
    BarrelReader reader(dir);
    int tree = lexicon.get_id("tree"), binary = lexicon.get_id("binary");
    CHECK(tree >= 0 && binary >= 0);
    std::vector<PostingListPtr> lists = reader.get_many({tree, binary});
    CHECK(lists[0] && lists[1]);

    std::set<int> expected = {reader.barrel_of(tree), reader.barrel_of(binary)};
    CHECK(reader.barrels_opened == expected);          // nothing else was opened
    CHECK(reader.lists_read == 2);
    CHECK(reader.bytes_read < reader.disk_size());     // far less than the whole index

    // the same words again come from the LRU cache: no disk read
    reader.reset_stats();
    reader.get_many({tree, binary});
    CHECK(reader.barrels_opened.empty() && reader.bytes_read == 0);

    // a word ID that does not exist gives nullptr and opens nothing
    CHECK(reader.get((int)lexicon.size() + 100) == nullptr);
    CHECK(reader.barrels_opened.empty());
}

void test_same_lists_with_any_number_of_barrels(const Lexicon& lexicon_8) {
    // The barrel count must not change the posting lists, only where they are stored.
    std::string dir1 = temp_dir("barrels_1"), dir64 = temp_dir("barrels_64");
    build_fixture_index(dir1, 1);
    build_fixture_index(dir64, 64);
    BarrelReader one(dir1), many(dir64);
    CHECK(one.num_barrels() == 1);
    bool same = true;
    for (int w = 0; w < (int)lexicon_8.size(); w++) {
        PostingListPtr a = one.get(w), b = many.get(w);
        if (!a || !b || a->doc_ids != b->doc_ids || a->positions != b->positions || a->counts != b->counts) same = false;
    }
    CHECK(same);
}

void test_lru_cache() {
    LRUCache<int, int> cache(2);
    int value = 0;
    cache.put(1, 10);
    cache.put(2, 20);
    CHECK(cache.get(1, value) && value == 10);   // 1 is now the most recent
    cache.put(3, 30);                            // full: drops 2, the least recent
    CHECK(!cache.get(2, value));
    CHECK(cache.get(1, value) && cache.get(3, value) && value == 30);
    CHECK(cache.size() == 2);
}

int main() {
    std::string dir = temp_dir("barrels");
    std::streambuf* old = std::cout.rdbuf(nullptr);   // hide progress messages
    Lexicon lexicon = build_fixture_index(dir, 8);
    test_every_word_is_in_exactly_one_barrel(dir, lexicon);
    test_only_relevant_barrels_are_opened(dir, lexicon);
    test_same_lists_with_any_number_of_barrels(lexicon);
    std::cout.rdbuf(old);
    test_lru_cache();
    return finish_tests("barrels");
}
