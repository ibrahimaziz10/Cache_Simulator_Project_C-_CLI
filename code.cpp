#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <iomanip>
#include <bitset>

// ANSI Color Codes for CLI Visualization
#define RESET   "\033[0m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define CYAN    "\033[36m"
#define BOLD    "\033[1m"

struct CacheLine {
    bool valid = false;
    int tag = -1;
    int lru_counter = 0; // Higher means more recently used
};

void printGlossary() {
    std::cout << CYAN << BOLD << "\n=== CACHE MEMORY GLOSSARY ===" << RESET << "\n";
    std::cout << BOLD << "1. Valid Bit (V): " << RESET << "1 if the cache block holds actual data, 0 if empty (cold).\n";
    std::cout << BOLD << "2. Block Offset:  " << RESET << "Bits used to locate the exact byte inside a cache block. Formula: offset_bits = log2(block_size).\n";
    std::cout << BOLD << "3. Set Index:     " << RESET << "Bits used to pick which Set (row) in the cache to check. Formula: num_sets = total_blocks / associativity; index_bits = log2(num_sets).\n";
    std::cout << BOLD << "4. Tag:           " << RESET << "Remaining upper bits stored to verify if the cached block matches the requested address. Formula: tag_bits = addr_bits - (index_bits + offset_bits).\n";
    std::cout << BOLD << "5. Direct-Mapped: " << RESET << "Each memory block maps to exactly ONE specific cache line (1-Way).\n";
    std::cout << BOLD << "6. Set-Associative:" << RESET << "Cache is divided into Sets; a block can go into any 'Way' within its assigned Set.\n";
    std::cout << BOLD << "7. Fully-Associative:" << RESET << "Only 1 Set exists; a memory block can be placed in ANY available cache line.\n";
    std::cout << BOLD << "8. Hit / Miss:    " << RESET << "Hit = Valid is 1 and Tags match. Miss = Not found, must fetch from RAM.\n";
    std::cout << BOLD << "9. LRU:           " << RESET << "Least Recently Used replacement policy. When a set is full on a miss, it evicts the block unused for the longest time (smallest LRU counter/timestamp); hits refresh a block's recency.\n";
    std::cout << CYAN << "=============================\n\n" << RESET;
}

std::string toBinary(int val, int bits) {
    if (bits <= 0) return "";
    std::string s = "";
    for (int i = bits - 1; i >= 0; --i) {
        s += ((val >> i) & 1) ? '1' : '0';
    }
    return s;
}

class CacheSimulator {
private:
    int addr_bits;
    int num_blocks;
    int block_size;
    int associativity; // 1 = Direct, N = N-way, num_blocks = Fully
    int num_sets;

    int offset_bits;
    int index_bits;
    int tag_bits;

    int hits = 0;
    int misses = 0;
    int timer = 0;

    // 2D Grid: cache[set][way]
    std::vector<std::vector<CacheLine>> cache;

public:
    CacheSimulator(int a_bits, int n_blocks, int b_size, int assoc)
        : addr_bits(a_bits), num_blocks(n_blocks), block_size(b_size), associativity(assoc) {
        
        num_sets = num_blocks / associativity;
        offset_bits = static_cast<int>(std::log2(block_size));
        index_bits = static_cast<int>(std::log2(num_sets));
        tag_bits = addr_bits - (offset_bits + index_bits);

        cache.resize(num_sets, std::vector<CacheLine>(associativity));
    }

    void printConfig() {
        std::cout << "\n" << BOLD << "--- Abstracted Cache Layout ---" << RESET << "\n";
        std::cout << "Address Width: " << addr_bits << " bits -> "
                  << "[ Tag: " << tag_bits << "b | Index: " << index_bits << "b | Offset: " << offset_bits << "b ]\n";
        std::cout << "Total Blocks: " << num_blocks << " | Sets: " << num_sets << " | Ways per Set: " << associativity << "\n\n";
    }

    void displayTable(int highlight_set = -1, int highlight_way = -1, bool is_hit = false) {
        std::cout << "+-------+-------+-------+----------+----------+\n";
        std::cout << "|  Set  |  Way  | Valid |   Tag    | LRU Age  |\n";
        std::cout << "+-------+-------+-------+----------+----------+\n";

        for (int s = 0; s < num_sets; ++s) {
            for (int w = 0; w < associativity; ++w) {
                bool is_target = (s == highlight_set && w == highlight_way);
                if (is_target) {
                    std::cout << (is_hit ? GREEN : RED) << BOLD;
                } else if (s == highlight_set) {
                    std::cout << YELLOW; // Highlight the searched set
                }

                std::cout << "| " << std::setw(5) << s << " "
                          << "| " << std::setw(5) << w << " "
                          << "| " << std::setw(5) << (cache[s][w].valid ? 1 : 0) << " "
                          << "| " << std::setw(8) << (cache[s][w].valid ? toBinary(cache[s][w].tag, tag_bits) : "-") << " "
                          << "| " << std::setw(8) << cache[s][w].lru_counter << " |"
                          << RESET << "\n";
            }
            if (s < num_sets - 1) {
                std::cout << "+-------+-------+-------+----------+----------+\n";
            }
        }
        std::cout << "+-------+-------+-------+----------+----------+\n";

        int total = hits + misses;
        double hit_rate = (total > 0) ? (static_cast<double>(hits) / total) * 100.0 : 0.0;
        std::cout << "Stats -> " << GREEN << "Hits: " << hits << RESET
                  << " | " << RED << "Misses: " << misses << RESET
                  << " | Hit Rate: " << std::fixed << std::setprecision(1) << hit_rate << "%\n\n";
    }

    void accessAddress(int address) {
        timer++;
        // Extract Offset, Index, and Tag using bitwise operations
        int offset_mask = (1 << offset_bits) - 1;
        int index_mask = (1 << index_bits) - 1;

        int offset = address & offset_mask;
        int index = (index_bits > 0) ? ((address >> offset_bits) & index_mask) : 0;
        int tag = address >> (offset_bits + index_bits);

        std::cout << "\nAddress " << address << " (" << toBinary(address, addr_bits) << ") -> "
                  << "Tag: " << CYAN << toBinary(tag, tag_bits) << RESET << " | "
                  << "Index: " << YELLOW << (index_bits > 0 ? toBinary(index, index_bits) : "N/A") << RESET << " | "
                  << "Offset: " << toBinary(offset, offset_bits) << "\n";

        // 1. Check for a HIT in the target set
        for (int w = 0; w < associativity; ++w) {
            if (cache[index][w].valid && cache[index][w].tag == tag) {
                hits++;
                cache[index][w].lru_counter = timer;
                std::cout << GREEN << BOLD << ">>> CACHE HIT! (Set " << index << ", Way " << w << ")" << RESET << "\n";
                displayTable(index, w, true);
                return;
            }
        }

        // 2. CACHE MISS: Look for an empty (invalid) way first
        misses++;
        int target_way = -1;
        for (int w = 0; w < associativity; ++w) {
            if (!cache[index][w].valid) {
                target_way = w;
                break;
            }
        }

        // 3. If set is full, evict using LRU (lowest lru_counter)
        bool evicted = false;
        if (target_way == -1) {
            evicted = true;
            target_way = 0;
            for (int w = 1; w < associativity; ++w) {
                if (cache[index][w].lru_counter < cache[index][target_way].lru_counter) {
                    target_way = w;
                }
            }
        }

        cache[index][target_way].valid = true;
        cache[index][target_way].tag = tag;
        cache[index][target_way].lru_counter = timer;

        std::cout << RED << BOLD << ">>> CACHE MISS! " << RESET;
        if (evicted) {
            std::cout << RED << "(Evicted LRU block in Set " << index << ", Way " << target_way << ")" << RESET << "\n";
        } else {
            std::cout << "(Placed in empty Set " << index << ", Way " << target_way << ")\n";
        }
        displayTable(index, target_way, false);
    }
};

int main() {
    char choice;
    std::cout << BOLD << "Welcome to the Educational Cache Simulator!\n" << RESET;
    std::cout << "Would you like to review the basic cache terms before starting? (y/n): ";
    std::cin >> choice;

    if (choice == 'y' || choice == 'Y') {
        printGlossary();
    }

    int addr_bits = 8; // Abstracted 8-bit address space (0 to 255)
    int num_blocks, block_size, style, assoc;

    std::cout << "Enter total number of cache blocks (power of 2, e.g., 4 or 8): ";
    std::cin >> num_blocks;

    std::cout << "Enter block size in bytes (power of 2, e.g., 2 or 4): ";
    std::cin >> block_size;

    std::cout << "\nSelect Mapping Style:\n"
              << "1. Direct-Mapped (1-Way)\n"
              << "2. Set-Associative (N-Way)\n"
              << "3. Fully-Associative\n"
              << "Choice: ";
    std::cin >> style;

    if (style == 1) {
        assoc = 1;
    } else if (style == 2) {
        std::cout << "Enter number of Ways per set (e.g., 2 or 4): ";
        std::cin >> assoc;
    } else {
        assoc = num_blocks;
    }

    CacheSimulator sim(addr_bits, num_blocks, block_size, assoc);
    sim.printConfig();
    sim.displayTable();

    int addr;
    while (true) {
        std::cout << "Enter memory address to access (0-" << (1 << addr_bits) - 1 << ", or -1 to quit): ";
        std::cin >> addr;
        if (addr < 0) break;
        if (addr >= (1 << addr_bits)) {
            std::cout << RED << "Address out of bounds! Keep it under " << (1 << addr_bits) << ".\n" << RESET;
            continue;
        }
        sim.accessAddress(addr);
    }

    return 0;
}