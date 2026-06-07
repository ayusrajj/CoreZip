#include "huffman.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <queue>
#include <unordered_map>
#include <chrono>
#include <memory>
#include <algorithm>

struct HuffNode {
    unsigned char ch;
    int freq;
    int id; // For deterministic tie-breaking
    std::shared_ptr<HuffNode> left, right;
    HuffNode(unsigned char character, int frequency, int identifier = 0) : ch(character), freq(frequency), id(identifier), left(nullptr), right(nullptr) {}
};

struct CompareNode {
    bool operator()(std::shared_ptr<HuffNode> const& l, std::shared_ptr<HuffNode> const& r) {
        if (l->freq == r->freq) {
            return l->id > r->id; // Tie-breaker for identical frequencies
        }
        return l->freq > r->freq;
    }
};

void generateCodes(std::shared_ptr<HuffNode> root, const std::string& str, std::unordered_map<unsigned char, std::string>& huffmanCode) {
    if (!root) return;
    if (!root->left && !root->right) {
        huffmanCode[root->ch] = str.empty() ? "0" : str;
    }
    generateCodes(root->left, str + "0", huffmanCode);
    generateCodes(root->right, str + "1", huffmanCode);
}

CompressionResult Huffman::Compress(const std::string& input_filepath, const std::string& output_filepath) {
    auto start_time = std::chrono::high_resolution_clock::now();

    std::ifstream infile(input_filepath, std::ios::binary);
    if (!infile) {
        throw std::runtime_error("Could not open input file.");
    }

    // Read to compute frequency
    std::unordered_map<unsigned char, int> freq;
    unsigned char ch;
    long long original_size = 0;
    while (infile.read(reinterpret_cast<char*>(&ch), sizeof(ch))) {
        freq[ch]++;
        original_size++;
    }

    if (original_size == 0) {
        // Handle empty file
        std::ofstream outfile(output_filepath, std::ios::binary);
        return {"", 0, 0, 0.0, 0};
    }

    std::vector<std::pair<unsigned char, int>> sorted_freq(freq.begin(), freq.end());
    std::sort(sorted_freq.begin(), sorted_freq.end(), [](const auto& a, const auto& b) {
        return a.first < b.first;
    });

    int current_id = 0;
    std::priority_queue<std::shared_ptr<HuffNode>, std::vector<std::shared_ptr<HuffNode>>, CompareNode> pq;
    for (auto pair : sorted_freq) {
        pq.push(std::make_shared<HuffNode>(pair.first, pair.second, current_id++));
    }

    while (pq.size() != 1) {
        auto left = pq.top(); pq.pop();
        auto right = pq.top(); pq.pop();
        auto sum = std::make_shared<HuffNode>('\0', left->freq + right->freq, current_id++);
        sum->left = left;
        sum->right = right;
        pq.push(sum);
    }

    auto root = pq.top();
    std::unordered_map<unsigned char, std::string> huffmanCode;
    generateCodes(root, "", huffmanCode);

    // Reset and write compressed output
    infile.clear();
    infile.seekg(0, std::ios::beg);
    
    std::ofstream outfile(output_filepath, std::ios::binary);
    
    // Write frequency table (Header)
    size_t mapSize = freq.size();
    outfile.write(reinterpret_cast<const char*>(&mapSize), sizeof(mapSize));
    for (auto const& pair : freq) {
        outfile.write(reinterpret_cast<const char*>(&pair.first), sizeof(pair.first));
        outfile.write(reinterpret_cast<const char*>(&pair.second), sizeof(pair.second));
    }

    // Write padding info placeholder
    auto padding_pos = outfile.tellp();
    unsigned char padding = 0;
    outfile.write(reinterpret_cast<const char*>(&padding), sizeof(padding));

    unsigned char buffer = 0;
    int bit_count = 0;
    while (infile.read(reinterpret_cast<char*>(&ch), sizeof(ch))) {
        for (char bit : huffmanCode[ch]) {
            buffer <<= 1;
            if (bit == '1') buffer |= 1;
            bit_count++;
            
            if (bit_count == 8) {
                outfile.write(reinterpret_cast<const char*>(&buffer), sizeof(buffer));
                buffer = 0;
                bit_count = 0;
            }
        }
    }

    if (bit_count > 0) {
        buffer <<= (8 - bit_count);
        outfile.write(reinterpret_cast<const char*>(&buffer), sizeof(buffer));
        padding = 8 - bit_count;
        outfile.seekp(padding_pos);
        outfile.write(reinterpret_cast<const char*>(&padding), sizeof(padding));
    }

    outfile.seekp(0, std::ios::end);
    long long compressed_size = outfile.tellp();

    auto end_time = std::chrono::high_resolution_clock::now();
    int time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

    double ratio = original_size > 0 ? (double(compressed_size) / original_size) * 100.0 : 0;

    return {"", original_size, compressed_size, ratio, time_ms};
}

bool Huffman::Decompress(const std::string& input_filepath, const std::string& output_filepath) {
    std::ifstream infile(input_filepath, std::ios::binary);
    if (!infile) return false;

    size_t mapSize;
    if (!infile.read(reinterpret_cast<char*>(&mapSize), sizeof(mapSize))) return false;

    if (mapSize == 0) {
        std::ofstream outfile(output_filepath, std::ios::binary);
        return true;
    }

    std::unordered_map<unsigned char, int> freq;
    for (size_t i = 0; i < mapSize; ++i) {
        unsigned char ch;
        int count;
        infile.read(reinterpret_cast<char*>(&ch), sizeof(ch));
        infile.read(reinterpret_cast<char*>(&count), sizeof(count));
        freq[ch] = count;
    }

    unsigned char padding;
    infile.read(reinterpret_cast<char*>(&padding), sizeof(padding));

    std::vector<std::pair<unsigned char, int>> sorted_freq(freq.begin(), freq.end());
    std::sort(sorted_freq.begin(), sorted_freq.end(), [](const auto& a, const auto& b) {
        return a.first < b.first;
    });

    int current_id = 0;
    std::priority_queue<std::shared_ptr<HuffNode>, std::vector<std::shared_ptr<HuffNode>>, CompareNode> pq;
    for (auto pair : sorted_freq) {
        pq.push(std::make_shared<HuffNode>(pair.first, pair.second, current_id++));
    }

    while (pq.size() != 1) {
        auto left = pq.top(); pq.pop();
        auto right = pq.top(); pq.pop();
        auto sum = std::make_shared<HuffNode>('\0', left->freq + right->freq, current_id++);
        sum->left = left;
        sum->right = right;
        pq.push(sum);
    }

    auto root = pq.top();
    std::ofstream outfile(output_filepath, std::ios::binary);
    if (!outfile) return false;

    auto current = root;
    std::vector<unsigned char> data((std::istreambuf_iterator<char>(infile)), std::istreambuf_iterator<char>());

    if (data.empty()) return true;

    for (size_t i = 0; i < data.size(); ++i) {
        unsigned char byte = data[i];
        int bits_to_read = 8;
        if (i == data.size() - 1) {
            bits_to_read = 8 - padding;
        }

        for (int j = 0; j < bits_to_read; ++j) {
            int bit = (byte >> (7 - j)) & 1;
            if (bit == 0) current = current->left;
            else current = current->right;

            if (!current->left && !current->right) {
                outfile.write(reinterpret_cast<const char*>(&current->ch), sizeof(current->ch));
                current = root;
            }
        }
    }

    return true;
}
