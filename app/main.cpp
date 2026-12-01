#include <print>

#include "hft/version.hpp"

int main() {
    std::println("hft-matching-engine v{}", hft::version());
    return 0;
}
