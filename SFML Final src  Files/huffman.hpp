#include <SFML/Graphics.hpp>
#include <fstream>
#include <iostream>
#include <map>
#include <queue>
#include <string>
#include <vector>
#include <bitset>
#include <sstream>
#include <algorithm>
#include <iterator>
#include <cstdint>
#include <iomanip>      // For std::setprecision
#include <functional>   // For std::function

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

void generateCodes(Node* root, std::string code, std::map<char, std::string>& codes) {
    if (!root) return;
    if (!root->left && !root->right) {
        codes[root->ch] = code;
    }
    generateCodes(root->left, code + "0", codes);
    generateCodes(root->right, code + "1", codes);
}

void deleteTree(Node* root) {
    if (!root) return;
    deleteTree(root->left);
    deleteTree(root->right);
    delete root;
}

void writeFrequencyTable(const std::map<char, int>& freq, std::ofstream& out) {
    uint64_t size = freq.size();
    out.write(reinterpret_cast<const char*>(&size), sizeof(size));
    for (const auto& p : freq) {
        char c = p.first;
        int32_t f = static_cast<int32_t>(p.second);
        out.write(reinterpret_cast<const char*>(&c), sizeof(c));
        out.write(reinterpret_cast<const char*>(&f), sizeof(f));
    }
}

std::map<char, int> readFrequencyTable(std::ifstream& in) {
    std::map<char, int> freq;
    uint64_t size = 0;
    if (!in.read(reinterpret_cast<char*>(&size), sizeof(size))) return freq;
    for (uint64_t i = 0; i < size; ++i) {
        char c;
        int32_t f;
        if (!in.read(reinterpret_cast<char*>(&c), sizeof(c))) break;
        if (!in.read(reinterpret_cast<char*>(&f), sizeof(f))) break;
        freq[c] = static_cast<int>(f);
    }
    return freq;
}

bool compressFile(const std::string& inputFile, const std::string& outputFile,
    std::string& rawText, std::map<char, int>& outFreq,
    std::map<char, std::string>& outCodes,
    size_t& originalSize, size_t& compressedSize) {
    std::ifstream in(inputFile, std::ios::binary);
    if (!in.is_open()) return false;

    rawText.assign((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();

    originalSize = rawText.size();

    std::map<char, int> freq;
    for (char c : rawText) freq[c]++;
    outFreq = freq;

    std::priority_queue<Node*, std::vector<Node*>, Compare> pq;
    for (auto& p : freq) pq.push(new Node(p.first, p.second));
    while (pq.size() > 1) {
        Node* left = pq.top(); pq.pop();
        Node* right = pq.top(); pq.pop();
        pq.push(new Node(left, right));
    }
    if (pq.empty()) return false; // empty input file
    Node* root = pq.top();

    std::map<char, std::string> codes;
    generateCodes(root, "", codes);
    outCodes = codes;

    std::string encodedBits;
    for (char c : rawText) encodedBits += codes[c];

    std::ofstream out(outputFile, std::ios::binary);
    if (!out.is_open()) {
        deleteTree(root);
        return false;
    }

    writeFrequencyTable(freq, out);

    int count = 0;
    unsigned char byte = 0;
    for (char bit : encodedBits) {
        byte = (byte << 1) | (bit - '0');
        count++;
        if (count == 8) {
            out.put(byte);
            count = 0;
            byte = 0;
        }
    }
    if (count > 0) {
        byte = byte << (8 - count);
        out.put(byte);
    }
    out.close();

    compressedSize = getFileSize(outputFile);

    deleteTree(root);
    return true;
}

bool decompressFile(const std::string& inputFile, std::string& outText,
    std::map<char, int>& outFreq, size_t& compressedSize) {
    std::ifstream in(inputFile, std::ios::binary);
    if (!in.is_open()) return false;

    std::map<char, int> freq = readFrequencyTable(in);
    outFreq = freq;

    std::priority_queue<Node*, std::vector<Node*>, Compare> pq;
    for (auto& p : freq) pq.push(new Node(p.first, p.second));
    while (pq.size() > 1) {
        Node* left = pq.top(); pq.pop();
        Node* right = pq.top(); pq.pop();
        pq.push(new Node(left, right));
    }
    if (pq.empty()) return false;
    Node* root = pq.top();

    std::stringstream ss;
    char byte;
    while (in.get(byte)) {
        for (int i = 7; i >= 0; --i) {
            ss << (((byte >> i) & 1) ? '1' : '0');
        }
    }
    in.close();

    compressedSize = getFileSize(inputFile);

    std::string bits = ss.str();
    Node* current = root;
    outText.clear();
    int totalChars = 0;
    for (auto& p : freq) totalChars += p.second;
    int decodedChars = 0;

    for (size_t i = 0; i < bits.size() && decodedChars < totalChars; ++i) {
        if (bits[i] == '0') current = current->left;
        else current = current->right;

        if (!current->left && !current->right) {
            outText += current->ch;
            current = root;
            decodedChars++;
        }
    }
    deleteTree(root);
    return true;
}

size_t getFileSize(const std::string& filename) {
    std::ifstream in(filename, std::ios::binary | std::ios::ate);
    return in.is_open() ? (size_t)in.tellg() : 0;
}

void centerText(sf::Text& text, const sf::RectangleShape& rect) {
    sf::FloatRect textBounds = text.getLocalBounds();
    sf::Vector2f rectPos = rect.getPosition();
    sf::Vector2f rectSize = rect.getSize();
    text.setOrigin(textBounds.left + textBounds.width / 2.f, textBounds.top + textBounds.height / 2.f);
    text.setPosition(rectPos.x + rectSize.x / 2.f, rectPos.y + rectSize.y / 2.f);
}

// Helper function to get node string representation
std::string getNodeString(Node* node) {
    if (!node) return "";

    std::string nodeStr;
    if (!node->left && !node->right) {
        // Leaf node: show character
        if (node->ch == ' ') nodeStr = "' '";
        else if (node->ch == '\n') nodeStr = "\\n";
        else if (node->ch == '\t') nodeStr = "\\t";
        else if (node->ch == '\r') nodeStr = "\\r";
        else nodeStr = std::string(1, node->ch);
        nodeStr += ":" + std::to_string(node->freq);
    }
    else {
        // Internal node
        nodeStr = "*:" + std::to_string(node->freq);
    }
    return nodeStr;
}

// Recursive function to build tree levels for display
void buildTreeLevels(Node* root, std::vector<std::string>& lines, int depth, int pos, int width) {
    if (!root) return;

    // Get node string
    std::string nodeStr = getNodeString(root);
    int nodeWidth = nodeStr.length();

    // Center the node in its position
    int startPos = pos - nodeWidth / 2;
    if (startPos < 0) startPos = 0;

    // Make sure we have enough lines
    while (lines.size() <= depth) {
        lines.push_back(std::string(width, ' '));
    }

    // Place node in the line
    for (int i = 0; i < nodeWidth && startPos + i < width; i++) {
        lines[depth][startPos + i] = nodeStr[i];
    }

    // Calculate positions for children
    int childSpacing = width / (1 << (depth + 2)); // Exponential spacing
    int leftPos = pos - childSpacing;
    int rightPos = pos + childSpacing;

    // Draw connection lines to children
    if (root->left || root->right) {
        int nextDepth = depth + 2; // Leave a line for connections

        // Make sure we have enough lines
        while (lines.size() <= nextDepth - 1) {
            lines.push_back(std::string(width, ' '));
        }

        if (root->left) {
            // Draw left connection
            for (int i = leftPos + 1; i < pos; i++) {
                if (i >= 0 && i < width) lines[nextDepth - 1][i] = '_';
            }
            if (leftPos >= 0 && leftPos < width) lines[nextDepth - 1][leftPos] = '/';

            // Recursively build left subtree
            buildTreeLevels(root->left, lines, nextDepth, leftPos, width);
        }

        if (root->right) {
            // Draw right connection
            for (int i = pos + 1; i < rightPos; i++) {
                if (i >= 0 && i < width) lines[nextDepth - 1][i] = '_';
            }
            if (rightPos >= 0 && rightPos < width) lines[nextDepth - 1][rightPos] = '\\';

            // Recursively build right subtree
            buildTreeLevels(root->right, lines, nextDepth, rightPos, width);
        }
    }
}

// Render Huffman tree in ASCII art format
void renderHuffmanTree(Node* root, std::ostringstream& oss) {
    if (!root) {
        oss << "Empty tree.\n";
        return;
    }

    const int DISPLAY_WIDTH = 120;
    std::vector<std::string> lines;

    // Build the tree starting from center
    buildTreeLevels(root, lines, 0, DISPLAY_WIDTH / 2, DISPLAY_WIDTH);

    // Output the tree
    oss << "=== HUFFMAN TREE VISUALIZATION ===\n";
    oss << "Format: (Node:Frequency)\n";
    oss << "*:N = Internal node (combined frequency)\n";
    oss << "'X':N = Leaf node (character 'X' with frequency N)\n";
    oss << "Left branch = 0, Right branch = 1\n\n";

    bool hasContent = false;
    for (const auto& line : lines) {
        // Trim trailing spaces
        std::string trimmedLine = line;
        while (!trimmedLine.empty() && trimmedLine.back() == ' ') {
            trimmedLine.pop_back();
        }

        if (!trimmedLine.empty()) {
            oss << trimmedLine << "\n";
            hasContent = true;
        }
    }

    if (!hasContent) {
        oss << "Tree visualization not available.\n";
    }

    // Also show tree in hierarchical format
    oss << "\n=== TREE STRUCTURE (Hierarchical) ===\n";

    std::function<void(Node*, const std::string&, bool)> printHierarchical;
    printHierarchical = [&](Node* node, const std::string& prefix, bool isLeft) {
        if (!node) return;

        oss << prefix;
        oss << (isLeft ? "├── " : "└── ");
        oss << getNodeString(node) << "\n";

        // Recursively print children
        std::string newPrefix = prefix + (isLeft ? "│   " : "    ");
        if (node->left) {
            printHierarchical(node->left, newPrefix, true);
        }
        if (node->right) {
            printHierarchical(node->right, newPrefix, false);
        }
        };

    printHierarchical(root, "", false);
}

int main() {
    // Increased window size to accommodate more content
    sf::RenderWindow window(sf::VideoMode(1200, 900), "Huffman Encoding Compression");
    window.setFramerateLimit(60);

    sf::Font font;
    if (!font.loadFromFile("arial.ttf")) {
        std::cerr << "Failed to load font arial.ttf\n";
        return -1;
    }

    sf::Text title("Huffman Encoding Compression", font, 28);
    title.setFillColor(sf::Color::Black);
    title.setPosition(600.f, 10.f);
    sf::FloatRect titleBounds = title.getLocalBounds();
    title.setOrigin(titleBounds.left + titleBounds.width / 2.f, titleBounds.top + titleBounds.height / 2.f);

    sf::RectangleShape compressBtn(sf::Vector2f(200, 50));
    compressBtn.setPosition(50, 60);
    compressBtn.setFillColor(sf::Color(100, 100, 250));
    sf::Text compressText("Compress File", font, 20);
    compressText.setFillColor(sf::Color::White);
    compressText.setStyle(sf::Text::Bold);
    centerText(compressText, compressBtn);

    sf::RectangleShape decompressBtn(sf::Vector2f(200, 50));
    decompressBtn.setPosition(300, 60);
    decompressBtn.setFillColor(sf::Color(100, 250, 100));
    sf::Text decompressText("Decompress File", font, 20);
    decompressText.setFillColor(sf::Color::Black);
    decompressText.setStyle(sf::Text::Bold);
    centerText(decompressText, decompressBtn);

    sf::RectangleShape freqBtn(sf::Vector2f(200, 50));
    freqBtn.setPosition(550, 60);
    freqBtn.setFillColor(sf::Color(250, 200, 50));
    sf::Text freqText("Show Frequency Table", font, 18);
    freqText.setFillColor(sf::Color::Black);
    freqText.setStyle(sf::Text::Bold);
    centerText(freqText, freqBtn);

    sf::RectangleShape treeBtn(sf::Vector2f(200, 50));
    treeBtn.setPosition(800, 60);
    treeBtn.setFillColor(sf::Color(250, 150, 50));
    sf::Text treeText("Show Huffman Tree", font, 18);
    treeText.setFillColor(sf::Color::Black);
    treeText.setStyle(sf::Text::Bold);
    centerText(treeText, treeBtn);

    // Input box to enter filename
    sf::RectangleShape inputBox(sf::Vector2f(400, 40));
    inputBox.setPosition(50, 130);
    inputBox.setFillColor(sf::Color(220, 220, 220));
    sf::Text inputText("", font, 22);
    inputText.setFillColor(sf::Color::Black);
    inputText.setPosition(55, 135);

    sf::Text inputLabel("Enter filename:", font, 20);
    inputLabel.setFillColor(sf::Color::Black);
    inputLabel.setPosition(50, 100);

    sf::Text status("", font, 18);
    status.setFillColor(sf::Color::Black);
    status.setPosition(50, 180);

    // Display areas with increased size
    sf::Text freqTableDisplay("", font, 14); // Smaller font to fit more
    freqTableDisplay.setFillColor(sf::Color::Black);
    freqTableDisplay.setPosition(50, 220);

    sf::Text huffmanTreeDisplay("", font, 14); // Smaller font for tree
    huffmanTreeDisplay.setFillColor(sf::Color::Black);
    huffmanTreeDisplay.setPosition(50, 220);

    sf::Text rawInputDisplay("", font, 16);
    rawInputDisplay.setFillColor(sf::Color::Black);
    rawInputDisplay.setPosition(50, 220);

    sf::Text decompressedTextDisplay("", font, 16);
    decompressedTextDisplay.setFillColor(sf::Color::Black);
    decompressedTextDisplay.setPosition(50, 750);

    std::string inputFilename;
    bool inputActive = false;

    // Data holders
    std::string rawText, decompressedText;
    std::map<char, int> freqTable;
    std::map<char, std::string> huffmanCodes;
    Node* huffmanRoot = nullptr;
    size_t originalFileSize = 0, compressedFileSize = 0;
    size_t decompressedFileSize = 0;
    bool showFreqTable = false;
    bool showHuffmanTree = false;

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();

            if (event.type == sf::Event::TextEntered && inputActive) {
                if (event.text.unicode == 8) { // backspace
                    if (!inputFilename.empty()) inputFilename.pop_back();
                }
                else if (event.text.unicode == 13) { // enter key
                    inputActive = false;
                }
                else if (event.text.unicode >= 32 && event.text.unicode <= 126) {
                    inputFilename += static_cast<char>(event.text.unicode);
                }
                inputText.setString(inputFilename);
            }

            if (event.type == sf::Event::MouseButtonPressed) {
                sf::Vector2f mousePos(event.mouseButton.x, event.mouseButton.y);

                if (inputBox.getGlobalBounds().contains(mousePos)) {
                    inputActive = true;
                }
                else inputActive = false;

                if (compressBtn.getGlobalBounds().contains(mousePos)) {
                    if (inputFilename.empty()) {
                        status.setString("Please enter a filename to compress.");
                        continue;
                    }
                    std::string outputFile = "output.bin";
                    bool success = compressFile(inputFilename, outputFile, rawText, freqTable,
                        huffmanCodes, originalFileSize, compressedFileSize);
                    if (success) {
                        status.setString("Compression successful! Output: " + outputFile);
                        freqTableDisplay.setString("");
                        huffmanTreeDisplay.setString("");
                        decompressedTextDisplay.setString("");
                        rawInputDisplay.setString("Raw Input Text:\n" + rawText);
                        showFreqTable = false;
                        showHuffmanTree = false;
                    }
                    else {
                        status.setString("Compression failed. File may not exist or be empty.");
                    }
                }

                if (decompressBtn.getGlobalBounds().contains(mousePos)) {
                    if (inputFilename.empty()) {
                        status.setString("Please enter a filename to decompress.");
                        continue;
                    }
                    decompressedText.clear();
                    std::map<char, int> freq;
                    size_t compressedSize = 0;
                    bool success = decompressFile(inputFilename, decompressedText, freq, compressedSize);
                    if (success) {
                        status.setString("Decompression successful!");
                        decompressedTextDisplay.setString("Decompressed Text:\n" + decompressedText);
                        freqTableDisplay.setString("");
                        huffmanTreeDisplay.setString("");
                        rawInputDisplay.setString("");
                        showFreqTable = false;
                        showHuffmanTree = false;

                        // Store decompression data for statistics
                        freqTable = freq;
                        compressedFileSize = compressedSize;
                        decompressedFileSize = decompressedText.size();
                    }
                    else {
                        status.setString("Decompression failed. File may not exist or be invalid.");
                    }
                }

                if (freqBtn.getGlobalBounds().contains(mousePos)) {
                    if (freqTable.empty()) {
                        status.setString("No frequency table available. Compress or decompress a file first.");
                        freqTableDisplay.setString("");
                    }
                    else {
                        std::stringstream ss;
                        ss << "=== Frequency Table (Char : Freq : Code) ===\n";
                        int count = 0;
                        for (auto& p : freqTable) {
                            if (p.first == '\n') ss << "\\n";
                            else if (p.first == '\r') ss << "\\r";
                            else if (p.first == '\t') ss << "\\t";
                            else if (p.first == ' ') ss << "[space]";
                            else ss << p.first;
                            ss << " : " << p.second << " : ";
                            auto it = huffmanCodes.find(p.first);
                            if (it != huffmanCodes.end()) ss << it->second;
                            else ss << "N/A";
                            ss << "\n";
                            count++;
                            if (count >= 20) { // Increased limit
                                ss << "... and " << (freqTable.size() - count) << " more entries\n";
                                break;
                            }
                        }

                        // Add compression statistics
                        ss << "\n=== Compression Statistics ===\n";

                        if (originalFileSize > 0) {
                            // Compression case
                            ss << "Original Size: " << originalFileSize << " bytes\n";
                            ss << "Compressed Size: " << compressedFileSize << " bytes\n";
                            if (originalFileSize > 0) {
                                float compressionRatio = (1.0f - static_cast<float>(compressedFileSize) / originalFileSize) * 100.0f;
                                float sizeRatio = static_cast<float>(compressedFileSize) / originalFileSize * 100.0f;
                                ss << "Compression Ratio: " << std::fixed << std::setprecision(2) << compressionRatio << "% (space saved)\n";
                                ss << "Size Ratio: " << std::fixed << std::setprecision(2) << sizeRatio << "% (compressed/original)\n";
                            }
                        }
                        else if (decompressedFileSize > 0) {
                            // Decompression case
                            ss << "Compressed Size: " << compressedFileSize << " bytes\n";
                            ss << "Decompressed Size: " << decompressedFileSize << " bytes\n";
                            if (compressedFileSize > 0) {
                                float expansionRatio = (static_cast<float>(decompressedFileSize) / compressedFileSize - 1.0f) * 100.0f;
                                ss << "Expansion Ratio: " << std::fixed << std::setprecision(2) << expansionRatio << "% (size increase)\n";
                            }
                        }
                        else {
                            ss << "No compression statistics available.\n";
                        }

                        freqTableDisplay.setString(ss.str());
                        showFreqTable = true;
                        showHuffmanTree = false;
                        decompressedTextDisplay.setString("");
                        rawInputDisplay.setString("");
                        status.setString("Displayed frequency table with compression statistics.");
                    }
                }

                if (treeBtn.getGlobalBounds().contains(mousePos)) {
                    if (freqTable.empty()) {
                        status.setString("No Huffman tree available. Compress a file first.");
                        huffmanTreeDisplay.setString("");
                    }
                    else {
                        // Rebuild Huffman tree for display
                        std::priority_queue<Node*, std::vector<Node*>, Compare> pq;
                        for (auto& p : freqTable) pq.push(new Node(p.first, p.second));
                        while (pq.size() > 1) {
                            Node* left = pq.top(); pq.pop();
                            Node* right = pq.top(); pq.pop();
                            pq.push(new Node(left, right));
                        }
                        if (!pq.empty()) {
                            if (huffmanRoot) deleteTree(huffmanRoot);
                            huffmanRoot = pq.top();
                            std::ostringstream oss;
                            renderHuffmanTree(huffmanRoot, oss);

                            // Use the full tree display
                            huffmanTreeDisplay.setString(oss.str());
                            showHuffmanTree = true;
                            showFreqTable = false;
                            freqTableDisplay.setString("");
                            decompressedTextDisplay.setString("");
                            rawInputDisplay.setString("");
                            status.setString("Displayed Huffman tree with ASCII art visualization.");
                        }
                        else {
                            status.setString("Empty Huffman tree.");
                            huffmanTreeDisplay.setString("");
                        }
                    }
                }
            }
        }

        window.clear(sf::Color::White);
        window.draw(title);

        window.draw(compressBtn);
        window.draw(compressText);

        window.draw(decompressBtn);
        window.draw(decompressText);

        window.draw(freqBtn);
        window.draw(freqText);

        window.draw(treeBtn);
        window.draw(treeText);

        window.draw(inputBox);
        window.draw(inputText);
        window.draw(inputLabel);

        window.draw(status);

        if (!rawText.empty() && !showFreqTable && !showHuffmanTree) {
            window.draw(rawInputDisplay);
        }
        if (showFreqTable) window.draw(freqTableDisplay);
        if (showHuffmanTree) window.draw(huffmanTreeDisplay);
        window.draw(decompressedTextDisplay);

        window.display();
    }

    if (huffmanRoot) deleteTree(huffmanRoot);

    return 0;
}