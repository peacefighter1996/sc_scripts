#include "local_hasher.h"

#include <vector>
#include <cstdint>
#include <array>
#include <sstream>
#include <iomanip>
#ifdef SCOUT_USE_LIBSODIUM
#include <sodium.h>
#endif



static const hash_digest const_keys() {
    static const hash_digest k = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
    };
    return k;
}

std::vector<uint32_t> LocalHasher::sha256(const std::string& input) {
    return sha256(input, const_keys());
}

std::vector<uint32_t> LocalHasher::sha256(const std::string& input, const hash_digest& k) {
    // Minimal SHA-256 implementation (self-contained) used for deterministic hashing.
#ifdef SCOUT_USE_LIBSODIUM
    if (sodium_init() >= 0) {
        unsigned char out[32];
        crypto_hash_sha256(out, reinterpret_cast<const unsigned char*>(input.data()), static_cast<unsigned long long>(input.size()));
        std::vector<uint32_t> res;
        res.reserve(8);
        for (int i = 0; i < 32; i += 4) {
            uint32_t v = (static_cast<uint32_t>(out[i]) << 24) | (static_cast<uint32_t>(out[i+1]) << 16) | (static_cast<uint32_t>(out[i+2]) << 8) | static_cast<uint32_t>(out[i+3]);
            res.push_back(v);
        }
        return res;
    }
#endif

    std::vector<uint8_t> data(input.begin(), input.end());
    uint64_t bitlen = static_cast<uint64_t>(data.size()) * 8ULL;
    data.push_back(0x80);
    while ((data.size() % 64) != 56) data.push_back(0x00);
    for (int i = 7; i >= 0; --i) data.push_back(static_cast<uint8_t>((bitlen >> (i * 8)) & 0xFF));

    uint32_t h0 = 0x6a09e667;
    uint32_t h1 = 0xbb67ae85;
    uint32_t h2 = 0x3c6ef372;
    uint32_t h3 = 0xa54ff53a;
    uint32_t h4 = 0x510e527f;
    uint32_t h5 = 0x9b05688c;
    uint32_t h6 = 0x1f83d9ab;
    uint32_t h7 = 0x5be0cd19;

    for (size_t chunk = 0; chunk < data.size(); chunk += 64) {
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            size_t off = chunk + i * 4;
            w[i] = (static_cast<uint32_t>(data[off]) << 24) | (static_cast<uint32_t>(data[off+1]) << 16) | (static_cast<uint32_t>(data[off+2]) << 8) | (static_cast<uint32_t>(data[off+3]));
        }
        for (int i = 16; i < 64; ++i) {
            uint32_t s0 = rotr(w[i-15], 7) ^ rotr(w[i-15], 18) ^ (w[i-15] >> 3);
            uint32_t s1 = rotr(w[i-2], 17) ^ rotr(w[i-2], 19) ^ (w[i-2] >> 10);
            w[i] = w[i-16] + s0 + w[i-7] + s1;
        }

        uint32_t a = h0, b = h1, c = h2, d = h3, e = h4, f = h5, g = h6, hh = h7;
        for (int i = 0; i < 64; ++i) {
            uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            uint32_t ch = (e & f) ^ ((~e) & g);
            uint32_t temp1 = hh + S1 + ch + k[i] + w[i];
            uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t temp2 = S0 + maj;

            hh = g; g = f; f = e; e = d + temp1; d = c; c = b; b = a; a = temp1 + temp2;
        }

        h0 += a; h1 += b; h2 += c; h3 += d; h4 += e; h5 += f; h6 += g; h7 += hh;
    }
    return std::vector<uint32_t>{h0, h1, h2, h3, h4, h5, h6, h7};
}

std::string LocalHasher::hash_to_hex(const hash_digest& input) {
    std::ostringstream oss;
    for (uint32_t val : input) {
        oss << std::hex << std::setw(8) << std::setfill('0') << val;
    }
    return oss.str();
}

uint64_t LocalHasher::derive_seed(const std::string& input) {
    uint64_t seed = 0;
#ifdef SCOUT_USE_LIBSODIUM
    static bool sodium_ok = (sodium_init() >= 0);
    if (sodium_ok) {
        unsigned char out[8];
        crypto_generichash(out, sizeof(out),
                           reinterpret_cast<const unsigned char*>(input.data()), input.size(),
                           NULL, 0);
        for (int i = 0; i < 8; ++i) seed = (seed << 8) | static_cast<uint64_t>(out[i]);
        return seed;
    }
#endif
    // fallback: use SHA-256 hex -> take first 8 bytes (16 hex chars)
    std::string hex = hash_to_hex(sha256(input));
    for (int i = 0; i < 16 && i + 1 < (int)hex.size(); i += 2) {
        uint8_t b = static_cast<uint8_t>(std::stoul(hex.substr(i,2), nullptr, 16));
        seed = (seed << 8) | b;
    }
    return seed;
}
