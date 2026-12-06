# Educational Cache Simulator

An interactive, command-line CPU cache simulator written in C++. It is designed for learning: you configure a small cache, feed it memory addresses one at a time, and watch how each address is split into tag, index, and offset, whether it hits or misses, and how the cache contents change.

## Features

- Supports **Direct-Mapped**, **N-Way Set-Associative**, and **Fully-Associative** caches
- **LRU (Least Recently Used)** replacement policy
- Breaks every address into **Tag / Index / Offset** bits and shows them in binary
- Color-coded table after every access:
  - **Green**: the hit line
  - **Red**: the line that was just filled after a miss
  - **Yellow**: other lines in the set that was searched
- Running **hit / miss counts and hit rate**
- Built-in **glossary** of cache terms (valid bit, tag, index, offset, LRU, etc.)
- Abstracted **8-bit address space** (addresses 0 to 255) so binary values stay easy to read

## Requirements

- A C++11 (or newer) compiler, such as `g++` or `clang++`
- A terminal that supports ANSI escape codes (most Linux/macOS terminals, Windows Terminal, and recent Windows 10+ consoles)

## Build

```bash
g++ -std=c++11 -o cache_sim cache_sim.cpp
```

(Replace `cache_sim.cpp` with whatever you named the source file.)

## Run

```bash
./cache_sim
```

## Usage

1. Choose whether to view the glossary (`y`/`n`).
2. Enter the **total number of cache blocks** (power of 2, e.g. `4` or `8`).
3. Enter the **block size in bytes** (power of 2, e.g. `2` or `4`).
4. Select a **mapping style**:
   - `1` Direct-Mapped (1-way)
   - `2` Set-Associative (you will be asked for the number of ways, e.g. `2` or `4`)
   - `3` Fully-Associative (one set containing all blocks)
5. Enter memory addresses (0-255) one at a time. Enter `-1` to quit.

### Important input rules

- Number of blocks, block size, and (for set-associative) the number of ways must be **powers of 2**.
- Ways must divide the number of blocks evenly, and should not exceed it.
- The offset and index bits together must fit within the 8-bit address, so keep the configuration small.

The simulator does not validate these values, so invalid input can produce incorrect results.

## How It Works

For a cache with `num_blocks` blocks, `block_size` bytes per block, and `associativity` ways:

| Quantity | Formula |
|---|---|
| Number of sets | `num_blocks / associativity` |
| Offset bits | `log2(block_size)` |
| Index bits | `log2(num_sets)` |
| Tag bits | `addr_bits - (index_bits + offset_bits)` |

On each access the simulator:

1. Splits the address into tag, index, and offset using bit masks and shifts.
2. Searches every way in the indexed set for a valid line with a matching tag.
   - **Hit**: increments the hit count and refreshes that line's LRU timestamp.
   - **Miss**: increments the miss count, then fills the first empty (invalid) way. If the set is full, it evicts the way with the smallest LRU timestamp (the least recently used).
3. Prints the updated cache table and statistics.

### Reading the table

| Column | Meaning |
|---|---|
| Set | Row of the cache selected by the index bits |
| Way | Position within the set |
| Valid | `1` if the line holds data, `0` if empty |
| Tag | Stored tag in binary (`-` if invalid) |
| LRU Age | Timestamp of last use; higher means more recently used |

## Example Session

Configuration: 4 blocks, block size 2, direct-mapped.

```
Address Width: 8 bits -> [ Tag: 5b | Index: 2b | Offset: 1b ]
Total Blocks: 4 | Sets: 4 | Ways per Set: 1
```

Accessing address `12` (`00001100`) gives tag `00001`, index `10`, offset `0`. The first access to it is a miss (cold cache); accessing it again is a hit.

## Limitations

- Models only tags and metadata; no actual data is stored
- Read accesses only (no write policies such as write-back or write-through)
- LRU is the only replacement policy
- Fixed 8-bit address width
- No input validation for non-power-of-2 or inconsistent parameters

## Possible Extensions

- Add FIFO and random replacement policies
- Add write policies and dirty bits
- Load an address trace from a file
- Make the address width configurable
- Validate user input

## License

Free to use for educational purposes.
