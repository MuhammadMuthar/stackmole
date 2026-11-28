# StackMole: a search engine for Software Engineering Stack Exchange

CS-250 Data Structures and Algorithms project (BESE-2025, Prof. Dr. Faisal Shafait).
Group: Muhammad Muthar (540395), Muhammad Saad Murtaza (543326), Muhammad Ali (553575).

StackMole indexes the questions (with their answers) of
[softwareengineering.stackexchange.com](https://softwareengineering.stackexchange.com).
It follows the design in *"The Anatomy of a Large-Scale Hypertextual Web Search Engine"*
(Brin & Page): a lexicon, a forward index, and an inverted index split into barrels,
all stored in files. It is written in C++17 with only the standard library and zlib.

# Test sample

`Posts_sample.xml.gz` holds the first 19,991 rows of `Posts.xml` from the Software
Engineering Stack Exchange data dump (31 December 2025 release). Those rows give
1,769 questions with their answers. We use it to test the index.

**Licence and attribution.** The content was written by Stack Exchange users and is
licensed under Creative Commons Attribution-ShareAlike (CC BY-SA 2.5, 3.0 or 4.0;
each row's `ContentLicense` attribute gives its version). Source:
https://softwareengineering.stackexchange.com. Any reuse must keep this attribution
and the same licence.

The full dump is **not** stored in this repository (see the main README for how to
download it).
