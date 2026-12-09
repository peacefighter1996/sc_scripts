#include "local_hasher.h"
#include <iostream>
#include <string>

int main() {
    // Test 1: SHA-256 of "abc" should match known value
    std::string input = "abc";
    std::string got = LocalHasher::hash_to_hex(LocalHasher::sha256(input));
    std::string expect = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    if (got != expect) {
        std::cerr << "sha256(" << input << ") mismatch:\n  got:    " << got << "\n  expect: " << expect << "\n";
        return 2;
    }

    // Test 2: derive_seed is deterministic across multiple calls
    uint64_t s1 = LocalHasher::derive_seed("server-1");
    uint64_t s2 = LocalHasher::derive_seed("server-1");
    if (s1 != s2) {
        std::cerr << "derive_seed not deterministic: " << s1 << " != " << s2 << "\n";
        return 3;
    }

    std::cout << "All tests passed\n";
    return 0;
}
