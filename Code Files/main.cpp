#include "huffman.h"
#include <iostream>
#include <iomanip>

int main() {
    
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

   
    sf::Text freqTableDisplay("", font, 14); 
    freqTableDisplay.setFillColor(sf::Color::Black);
    freqTableDisplay.setPosition(50, 220);

    sf::Text huffmanTreeDisplay("", font, 14); 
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
                if (event.text.unicode == 8) { 
                    if (!inputFilename.empty()) inputFilename.pop_back();
                }
                else if (event.text.unicode == 13) { 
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
                            if (count >= 20) { 
                                ss << "... and " << (freqTable.size() - count) << " more entries\n";
                                break;
                            }
                        }

                        
                        ss << "\n=== Compression Statistics ===\n";

                        if (originalFileSize > 0) {
                           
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