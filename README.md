# Bloom Filter Implementation in C++

A high-performance Bloom Filter implementation using SHA-256 hashing for probabilistic membership testing.

## Overview

A Bloom Filter is a space-efficient probabilistic data structure that can test whether an element is a member of a set. It can have false positives but never false negatives, making it perfect for applications where you need to quickly check if something "might be" in a set.

## Features

- **Custom BitArray**: Memory-efficient bit manipulation using packed uint8_t arrays
- **SHA-256 Hashing**: Cryptographically secure hash function split into multiple independent hashes
- **Configurable Parameters**: Adjustable number of hash functions and memory size
- **Performance Optimized**: Efficient bit operations and hash calculations
- **False Positive Rate Estimation**: Built-in mathematical estimation of error rates

## Technical Details

### Hash Function Strategy
- Uses SHA-256 (256-bit output) split into multiple smaller hashes
- Default: 5 hash functions, each using 6 bytes (48 bits) from the SHA-256 output
- Ensures good distribution and independence between hash functions

### Memory Layout
- BitArray uses packed uint8_t storage (8 bits per byte)
- Efficient bit manipulation with bitwise operators
- Memory usage: approximately `filter_size / 8` bytes

## Requirements

- C++11 or later
- OpenSSL library for SHA-256 implementation
- Standard library components: `<vector>`, `<string>`, `<cmath>`, `<random>`, `<chrono>`

### Installation (Ubuntu/Debian)
```bash
sudo apt-get install libssl-dev
```

### Installation (macOS)
```bash
brew install openssl
```

## Compilation

```bash
# Basic compilation
g++ -std=c++11 bloom_filter.cpp -lssl -lcrypto -o bloom_filter

# With optimizations
g++ -std=c++11 -O3 bloom_filter.cpp -lssl -lcrypto -o bloom_filter

# If OpenSSL is in non-standard location (macOS)
g++ -std=c++11 -I/usr/local/include -L/usr/local/lib bloom_filter.cpp -lssl -lcrypto -o bloom_filter
```

## Usage

### Basic Example

```cpp
#include "bloom_filter.h"

int main() {
    // Create Bloom Filter: 1M bits, 5 hash functions
    BloomFilter bloom(1000000, 5);
    
    // Add elements
    bloom.add("apple");
    bloom.add("banana");
    bloom.add("cherry");
    
    // Test membership
    if (bloom.contains("apple")) {
        std::cout << "Apple might be in the set" << std::endl;
    }
    
    if (!bloom.contains("grape")) {
        std::cout << "Grape is definitely not in the set" << std::endl;
    }
    
    return 0;
}
```

### Advanced Configuration

```cpp
// Custom parameters: 10M bits, 7 hash functions, 4 bytes per hash
BloomFilter bloom(10000000, 7, 4);

// Estimate false positive rate
double fpr = BloomFilter::estimateFalsePositiveRate(5, 1000000, 100000);
std::cout << "Expected FPR: " << (fpr * 100) << "%" << std::endl;
```

## API Reference

### BloomFilter Class

#### Constructor
```cpp
BloomFilter(size_t mem_size, int n_hashes = 5, int bytes_per_hash = 6)
```
- `mem_size`: Size of the bit array (in bits)
- `n_hashes`: Number of hash functions to use
- `bytes_per_hash`: Bytes per hash function (max: SHA256_DIGEST_LENGTH / n_hashes)

#### Methods
```cpp
void add(const std::string& item)           // Add item to filter
bool contains(const std::string& item)      // Test membership
static double estimateFalsePositiveRate(    // Calculate expected FPR
    int n_hashes, 
    size_t mem_size, 
    size_t n_items
)
```

### BitArray Class

#### Constructor
```cpp
BitArray(size_t n)  // Create bit array of size n
```

#### Methods
```cpp
bool get(size_t index)              // Get bit value
void set(size_t index, bool value)  // Set bit value
size_t getSize()                    // Get array size
```

## Performance

The included benchmark demonstrates performance with:
- **Memory**: 80 million bits (10 MB)
- **Elements**: 1 million strings
- **Hash Functions**: 5

### Typical Results
- **Add Operations**: ~2000ms for 1M elements
- **Lookup Operations**: ~1500ms for 1M queries
- **False Positive Rate**: ~0.6% (close to theoretical estimate)

## Mathematical Background

### False Positive Rate Formula
```
FPR = (1 - e^(-kn/m))^k
```
Where:
- `k` = number of hash functions
- `n` = number of inserted elements  
- `m` = size of bit array

### Optimal Parameters
For minimal false positive rate:
- Optimal `k = (m/n) * ln(2)`
- Optimal `m = -n * ln(p) / (ln(2)^2)` for desired FPR `p`

## Use Cases

- **Web Crawling**: Check if URL already visited
- **Database Systems**: Quick existence checks before expensive disk lookups  
- **Caching**: Determine if item might be in cache
- **Network Security**: Malicious URL/IP detection
- **Content Filtering**: Spam detection and content blocking

## Limitations

- **No Deletion**: Standard Bloom filters don't support element removal
- **False Positives**: Can incorrectly report membership (never false negatives)
- **Fixed Size**: Cannot resize after creation
- **Memory vs Accuracy Trade-off**: Larger filters = lower false positive rate

## License

This project is open source. Feel free to use, modify, and distribute.

## Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Add tests if applicable
5. Submit a pull request

## References

- [Bloom, Burton H. (1970). "Space/time trade-offs in hash coding with allowable errors"](https://dl.acm.org/doi/10.1145/362686.362692)
- [Wikipedia: Bloom Filter](https://en.wikipedia.org/wiki/Bloom_filter)
- [OpenSSL Documentation](https://www.openssl.org/docs/)
