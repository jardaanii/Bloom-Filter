#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <random>
#include <chrono>
#include <cassert>
#include <openssl/sha.h>

class BitArray {
private:
    std::vector<uint8_t> data;
    size_t size;

public:
    BitArray(size_t n) : size(n) {
        size_t arr_size = (n + 7) / 8;  // Round up division
        data.resize(arr_size, 0);
    }

    bool get(size_t index) const {
        if (index >= size) throw std::out_of_range("Index out of range");
        
        size_t arr_idx = index / 8;
        size_t bit_idx = index % 8;
        return (data[arr_idx] >> bit_idx) & 1;
    }

    void set(size_t index, bool value) {
        if (index >= size) throw std::out_of_range("Index out of range");
        
        size_t arr_idx = index / 8;
        size_t bit_idx = index % 8;
        
        if (value) {
            data[arr_idx] |= (1 << bit_idx);   // Set bit
        } else {
            data[arr_idx] &= ~(1 << bit_idx);  // Clear bit
        }
    }

    size_t getSize() const { return size; }
};

class BloomFilter {
private:
    BitArray memory;
    int num_hashes;
    int bytes_per_hash;

    // Split SHA256 hash into multiple smaller hashes
    std::vector<uint64_t> calcHashes(const std::string& item) const {
        unsigned char hash[SHA256_DIGEST_LENGTH];
        SHA256_CTX sha256;
        SHA256_Init(&sha256);
        SHA256_Update(&sha256, item.c_str(), item.length());
        SHA256_Final(hash, &sha256);

        std::vector<uint64_t> hashes;
        
        // Split the first 240 bits (30 bytes) into 5 chunks of 48 bits (6 bytes) each
        for (int i = 0; i < num_hashes; i++) {
            uint64_t h = 0;
            for (int j = 0; j < bytes_per_hash; j++) {
                h = (h << 8) | hash[i * bytes_per_hash + j];
            }
            hashes.push_back(h);
        }
        
        return hashes;
    }

public:
    BloomFilter(size_t mem_size, int n_hashes = 5, int b_per_hash = 6) 
        : memory(mem_size), num_hashes(n_hashes), bytes_per_hash(b_per_hash) {
        
        // Validate that we have enough hash bits
        if (SHA256_DIGEST_LENGTH < num_hashes * bytes_per_hash) {
            throw std::invalid_argument("Not enough hash bits available");
        }
    }

    void add(const std::string& item) {
        auto hashes = calcHashes(item);
        for (uint64_t h : hashes) {
            size_t index = h % memory.getSize();
            memory.set(index, true);
        }
    }

    bool contains(const std::string& item) const {
        auto hashes = calcHashes(item);
        for (uint64_t h : hashes) {
            size_t index = h % memory.getSize();
            if (!memory.get(index)) {
                return false;  // Definitely not in set
            }
        }
        return true;  // Possibly in set
    }

    static double estimateFalsePositiveRate(int n_hashes, size_t mem_size, size_t n_items) {
        double exp_part = -static_cast<double>(n_hashes * n_items) / mem_size;
        return std::pow(1.0 - std::exp(exp_part), n_hashes);
    }
};

// Simple timer class
class Timer {
private:
    std::chrono::high_resolution_clock::time_point start_time;
    std::string message;

public:
    Timer(const std::string& msg) : message(msg) {
        std::cout << message << ": ";
        start_time = std::chrono::high_resolution_clock::now();
    }

    ~Timer() {
        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        std::cout << duration.count() << "ms" << std::endl;
    }
};

// Generate random string
std::string randomString(int length) {
    const std::string chars = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, chars.size() - 1);
    
    std::string result;
    result.reserve(length);
    for (int i = 0; i < length; i++) {
        result += chars[dis(gen)];
    }
    return result;
}

int main() {
    const size_t mem_size = 80000000;      // 80 million bits (10 MB)
    const size_t elem_count = 1000000;     // 1 million elements (reduced for demo)
    const int n_hashes = 5;
    
    BloomFilter bloom(mem_size, n_hashes);
    
    std::vector<std::string> test_strings;
    
    // Generate and add strings
    {
        Timer timer("Generating and adding strings");
        test_strings.reserve(elem_count);
        
        for (size_t i = 0; i < elem_count; i++) {
            std::string s = randomString(16);
            test_strings.push_back(s);
            bloom.add(s);
        }
    }
    
    // Check for false negatives (should be 0)
    {
        Timer timer("Checking for false negatives");
        size_t false_negatives = 0;
        for (const auto& s : test_strings) {
            if (!bloom.contains(s)) {
                false_negatives++;
            }
        }
        std::cout << "False negatives: " << false_negatives << std::endl;
        assert(false_negatives == 0);
    }
    
    // Check false positive rate
    {
        Timer timer("Checking false positive rate");
        size_t false_positives = 0;
        
        for (size_t i = 0; i < elem_count; i++) {
            std::string random_str = randomString(15);  // Different length to avoid collisions
            if (bloom.contains(random_str)) {
                false_positives++;
            }
        }
        
        double fpr_estimated = BloomFilter::estimateFalsePositiveRate(n_hashes, mem_size, elem_count);
        double fpr_empirical = static_cast<double>(false_positives) / elem_count;
        
        std::cout << "False positive estimate: " << (fpr_estimated * 100) << "%" << std::endl;
        std::cout << "False positives: " << false_positives 
                  << " (" << (fpr_empirical * 100) << "%)" << std::endl;
    }
    
    return 0;
}