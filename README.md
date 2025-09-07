# Virtual Memory Simulator

A comprehensive C++ simulator for paged virtual memory systems with automated benchmarking of multiple page replacement algorithms.

## 🎯 Project Overview

This project implements a virtual memory simulator that models a paged memory system with:
- **16-bit virtual address space** (64KB per process)
- **512-byte page size** (128 pages per process)
- **16KB physical memory** (32 frames)
- **Multi-process support** with individual page tables
- **Automated benchmarking** of 6 different page replacement algorithms

## 🔧 Implemented Page Replacement Algorithms

| Algorithm | Description | Performance Rank |
|-----------|-------------|------------------|
| **MostOccupyingV2** | Custom LFU-style algorithm prioritizing clean pages from most memory-consuming processes | 🥇 Best |
| **MostOccupyingV1** | Original most occupying algorithm with LFU selection | 🥈 2nd |
| **LRU** | Least Recently Used - evicts the least recently accessed page | 🥉 3rd |
| **FIFO** | First In, First Out - evicts the oldest loaded page | 4th |
| **Random** | Random page selection for baseline comparison | 5th |
| **PER** | Periodic Reference Reset - uses reference bits with periodic clearing | 6th |

## 📊 Performance Results

### Benchmark Results Summary
*Based on comprehensive testing with multiple input traces*

| Algorithm | Page Faults | Disk References | Dirty Writes | Overall Score |
|-----------|-------------|-----------------|--------------|---------------|
| **MostOccupyingV2** | 3,018 | 5,771 | 2,753 | **0.9411** |
| **MostOccupyingV1** | 3,021 | 5,781 | 2,760 | **0.9395** |
| **LRU** | 3,041 | 5,875 | 2,834 | **0.9263** |
| **FIFO** | 3,063 | 5,936 | 2,873 | **0.9167** |
| **Random** | 3,405 | 6,525 | 3,119 | **0.8294** |
| **PER** | 3,454 | 6,603 | 3,149 | **0.8212** |

**Performance Score Calculation:**
- Page Faults: 40% weight
- Disk References: 40% weight  
- Dirty Writes: 20% weight
- *Lower values indicate better performance*

## 🚀 Quick Start

### Prerequisites
- **C++17 compatible compiler** (g++, clang++, MSVC)
- **Python 3.6+** (for analysis and visualization)
- **Required Python packages:** pandas, matplotlib, seaborn, numpy

### Installation & Setup

1. **Clone/Download the project**
2. **Install Python dependencies:**
   ```bash
   pip install -r requirements.txt
   ```

### Running the Simulator

#### Option 1: Automated Benchmarking (Recommended)
```bash
# Run all algorithms on all input files with analysis
python run_benchmark.py

# On Windows
run_benchmark.bat
```

#### Option 2: Manual Compilation & Execution
```bash
# Compile the simulator
g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o vmsim

# Run all algorithms (automated benchmarking)
./vmsim data/inputs/input1.txt

# Run specific algorithm
./vmsim data/inputs/input1.txt LRU
./vmsim data/inputs/input1.txt MostOccupyingV2
```

#### Option 3: Analysis Only
```bash
# Analyze existing results
python benchmark_analyzer.py benchmark_results_*.csv
```

## 📁 Project Structure

```
virtual-simulator/
├── src/                          # Source code
│   ├── VirtualMemorySimulator.cpp # Main simulator with automated benchmarking
│   ├── CPU.cpp                   # CPU implementation with replacement algorithms
│   └── Process.cpp               # Process and page table management
├── include/vmsim/                # Header files
│   ├── Constants.hpp             # System constants and configuration
│   ├── CPU.hpp                   # CPU class interface
│   └── Process.hpp               # Process class interface
├── data/
│   ├── inputs/                   # Memory trace files
│   │   ├── input1.txt
│   │   └── input2.txt
│   └── results/                  # All generated results (CSV + PNG files)
├── benchmark_analyzer.py         # Python analysis and visualization
├── run_benchmark.py              # Main automation script
├── run_benchmark.bat             # Windows batch file
├── requirements.txt              # Python dependencies
└── README.md                     # This file
```

## 📈 Generated Output

### CSV Results Files (in `data/results/`)
- `benchmark_results_input1.csv` - Detailed results for input1.txt
- `benchmark_results_input2.csv` - Detailed results for input2.txt

### Visualization Files (in `data/results/`)
- `benchmark_comparison.png` - Comprehensive comparison dashboard
- `pagefaults_detailed.png` - Page faults analysis
- `diskreferences_detailed.png` - Disk I/O analysis  
- `dirtywrites_detailed.png` - Dirty page writes analysis

## 🔍 Input File Format

Memory trace files should contain memory accesses in the format:
```
<process_id> <virtual_address> <R|W>
```

**Example:**
```
1    49152    W
1    49156    W  
1    49556    R
2    1024     R
```

Where:
- `process_id`: Process identifier (integer)
- `virtual_address`: 16-bit virtual address (0-65535)
- `R|W`: Read or Write operation

## 🛠️ Advanced Usage

### Command Line Options
```bash
# Clean previous results and run
python run_benchmark.py --clean

# Skip compilation (use existing executable)
python run_benchmark.py --no-compile

# Skip analysis (benchmark only)
python run_benchmark.py --no-analyze

# Custom input/output directories
python run_benchmark.py --input-dir my_inputs --output-dir my_results
```

### Individual Algorithm Testing
```bash
# Test specific algorithms
./vmsim data/inputs/input1.txt MostOccupyingV2
./vmsim data/inputs/input1.txt LRU
./vmsim data/inputs/input1.txt PER
```

## 🧮 Technical Details

### Memory System Configuration
- **Virtual Address Space:** 16 bits (64KB per process)
- **Page Size:** 512 bytes (2^9 bytes)
- **Physical Memory:** 16KB (32 frames)
- **Page Table Entries:** 128 per process
- **Address Translation:** VPN = address >> 9, Offset = address & 0x1FF

### Page Table Structure
Each page table entry contains:
- **Translation:** Physical page number mapping
- **Valid Bit:** Page present in memory
- **Dirty Bit:** Page modified since load
- **Reference Bit:** Page accessed recently
- **Last Used:** Timestamp of last access

### Algorithm Details

#### MostOccupyingV2 (Best Performance)
1. Identifies process using most physical memory
2. Prioritizes evicting clean pages from that process
3. Uses LFU (Least Frequently Used) within clean pages
4. Falls back to dirty pages if no clean pages available

#### LRU (Least Recently Used)
- Tracks last access time for each page
- Evicts page with oldest access time
- Considers dirty bit for tie-breaking

#### FIFO (First In, First Out)
- Maintains circular buffer of page load order
- Evicts oldest loaded page regardless of usage

#### Random
- Randomly selects victim page
- Uses time-based seed for reproducibility

#### PER (Periodic Reference Reset)
- Uses reference bits to track recent access
- Resets all reference bits every 200 memory accesses
- Evicts pages in order: clean unreferenced → dirty unreferenced → clean referenced → dirty referenced

## 🎯 Key Features

✅ **Automated Benchmarking** - No manual policy switching required  
✅ **Comprehensive Analysis** - Statistical summaries and performance rankings  
✅ **Professional Visualizations** - Publication-ready charts and graphs  
✅ **Cross-Platform Support** - Windows, Linux, macOS compatibility  
✅ **Extensible Design** - Easy to add new algorithms or metrics  
✅ **Educational Value** - Clear implementation of virtual memory concepts  

## 🔬 Research Applications

This simulator is ideal for:
- **Operating Systems Education** - Understanding virtual memory concepts
- **Algorithm Research** - Comparing page replacement strategies
- **Performance Analysis** - Benchmarking memory management systems
- **Academic Projects** - Virtual memory system implementation

## 📝 License

Educational use only. This project was developed for academic purposes and demonstrates virtual memory system implementation concepts.

---
