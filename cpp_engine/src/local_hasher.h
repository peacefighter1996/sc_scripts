#pragma once

#include <string>
#include <vector>
#include <cstdint>

// LocalHasher: small utility providing a stable SHA-256 hex digest
// Use LocalHasher::sha256_hex("text") to get a deterministic hex digest.
 
using hash_digest = std::vector<uint32_t>;

class LocalHasher {
public:
    static inline uint32_t rotr(uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); }
    static hash_digest sha256(const std::string& input);
    static hash_digest sha256(const std::string& input, const hash_digest& k);
    static std::string hash_to_hex(const hash_digest& input);
    static uint64_t derive_seed(const std::string& input);
};
