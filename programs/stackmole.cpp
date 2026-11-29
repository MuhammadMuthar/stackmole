// stackmole.cpp - the main program (Assignment 3 version).
//
//     stackmole build <Posts.xml> [--barrels 64]   build lexicon, forward index and inverted index
//     stackmole word <word>                        show a word's lexicon entry and posting list
//     stackmole doc <doc id>                       show a document's forward-index entry
//
// Every command also takes  --index-dir <folder>  (default: index).
//
// Build it (from the project folder):
//     g++ -std=c++17 -O2 -pthread programs/stackmole.cpp -o stackmole -lz
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "build_index.h"
#include "show_index.h"

const char* USAGE =
    "Usage:\n"
    "  stackmole build <Posts.xml> [--barrels 64]\n"
    "  stackmole word <word>\n"
    "  stackmole doc <doc id>\n"
    "Every command also takes --index-dir <folder> (default: index)\n";

int main(int argc, char** argv) {
    // Read the arguments: words, and "--name value" options.
    std::vector<std::string> words;
    std::string index_dir = "index";
    int barrels = NUM_BARRELS;
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--index-dir" && i + 1 < argc) index_dir = argv[++i];
        else if (arg == "--barrels" && i + 1 < argc) barrels = std::atoi(argv[++i]);
        else words.push_back(arg);
    }
    if (words.size() < 2) {
        std::cout << USAGE;
        return 1;
    }
    try {
        if (words[0] == "build") return build_index(words[1], index_dir, barrels);
        if (words[0] == "word") return show_word(index_dir, words[1]);
        if (words[0] == "doc") return show_doc(index_dir, (uint32_t)std::stoul(words[1]));
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n";
        return 1;
    }
    std::cout << USAGE;
    return 1;
}
