# StackMole: a search engine for Software Engineering Stack Exchange

CS-250 Data Structures and Algorithms project (BESE-2025, Prof. Dr. Faisal Shafait).
Group: Muhammad Muthar (540395), Muhammad Saad Murtaza (543326), Muhammad Ali (553575).

StackMole indexes the questions (with their answers) of
[softwareengineering.stackexchange.com](https://softwareengineering.stackexchange.com).
It follows the design in *"The Anatomy of a Large-Scale Hypertextual Web Search Engine"*
(Brin & Page): a lexicon, a forward index, and an inverted index split into barrels,
all stored in files. It is written in C++17 with only the standard library and zlib.
