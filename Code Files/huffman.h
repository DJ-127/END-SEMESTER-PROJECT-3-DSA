#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <SFML/Graphics.hpp>
#include <map>
#include <string>
#include <vector>
#include <queue>
#include <functional>
#include <fstream>
#include <sstream>
#include <cstdint>
#include <bitset>
#include <algorithm>
#include <iterator>
#include <iomanip>

struct Node {
    char ch;
    int freq;
    Node* left;
    Node* right;
    Node(char c, int f) : ch(c), freq(f), left(nullptr), right(nullptr) {}
    Node(Node* l, Node* r) : ch('\0'), freq(l->freq + r->freq), left(l), right(r) {}
};

size_t getFileSize(const std::string& filename);

struct Compare {
    bool operator()(Node* l, Node* r) { return l->freq > r->freq; }
};

void writeFrequencyTable(const std::map<char, int>& freq, std::ofstream& out);
std::map<char, int> readFrequencyTable(std::ifstream& in);
void generateCodes(Node* root, std::string code, std::map<char, std::string>& codes);
void deleteTree(Node* root);
bool compressFile(const std::string& inputFile, const std::string& outputFile,
    std::string& rawText, std::map<char, int>& outFreq,
    std::map<char, std::string>& outCodes,
    size_t& originalSize, size_t& compressedSize);
bool decompressFile(const std::string& inputFile, std::string& outText,
    std::map<char, int>& outFreq, size_t& compressedSize);
void centerText(sf::Text& text, const sf::RectangleShape& rect);
std::string getNodeString(Node* node);
void buildTreeLevels(Node* root, std::vector<std::string>& lines,
    int depth, int pos, int width);
void renderHuffmanTree(Node* root, std::ostringstream& oss);

#endif // HUFFMAN_H