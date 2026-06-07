#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <string>

struct CompressionResult {
    std::string filename;
    long long original_size_bytes;
    long long compressed_size_bytes;
    double compression_ratio;
    int processing_time_ms;
};

class Huffman {
public:
    static CompressionResult Compress(const std::string& input_filepath, const std::string& output_filepath);
    static bool Decompress(const std::string& input_filepath, const std::string& output_filepath);
};

#endif // HUFFMAN_H
