#!/usr/bin/env python3
"""
Virtual Memory Simulator Automated Benchmarking System
=====================================================

This script automates the entire benchmarking process:
1. Compiles the C++ simulator
2. Runs all page replacement policies on all input files
3. Analyzes results and generates comprehensive visualizations

Usage:
    python run_benchmark.py [options]

Options:
    --input-dir DIR     Directory containing input files (default: data/inputs)
    --output-dir DIR    Directory for output files (default: data/results)
    --clean            Clean previous results before running
    --no-compile       Skip compilation (assumes vmsim already exists)
    --no-analyze       Skip analysis and visualization
"""

import subprocess
import os
import sys
import glob
import argparse
import time
from pathlib import Path

class BenchmarkRunner:
    def __init__(self, input_dir="data/inputs", output_dir="data/results"):
        self.input_dir = Path(input_dir)
        self.output_dir = Path(output_dir)
        self.executable = "vmsim"
        self.results_files = []
        
    def clean_previous_results(self):
        """Clean previous benchmark results"""
        print("Cleaning previous results...")
        
        # Ensure results directory exists
        os.makedirs("data/results", exist_ok=True)
        
        # Remove old CSV files
        csv_files = glob.glob("data/results/benchmark_results_*.csv")
        for file in csv_files:
            os.remove(file)
            print(f"Removed {file}")
        
        # Remove old plot files
        plot_files = glob.glob("data/results/*_detailed.png") + glob.glob("data/results/benchmark_comparison.png")
        for file in plot_files:
            os.remove(file)
            print(f"Removed {file}")
        
        print("Cleanup complete.\n")
    
    def compile_simulator(self):
        """Compile the C++ virtual memory simulator"""
        print("Compiling virtual memory simulator...")
        
        try:
            # Compile command
            compile_cmd = [
                "g++", "-std=c++17", "-Wall", "-Wextra", 
                "-Iinclude", "src/*.cpp", "-o", self.executable
            ]
            
            result = subprocess.run(compile_cmd, capture_output=True, text=True)
            
            if result.returncode == 0:
                print("✓ Compilation successful!")
                return True
            else:
                print("✗ Compilation failed!")
                print("Error output:")
                print(result.stderr)
                return False
                
        except FileNotFoundError:
            print("✗ g++ compiler not found. Please install g++ or use --no-compile option.")
            return False
        except Exception as e:
            print(f"✗ Compilation error: {e}")
            return False
    
    def find_input_files(self):
        """Find all input files in the input directory"""
        if not self.input_dir.exists():
            print(f"✗ Input directory {self.input_dir} does not exist!")
            return []
        
        input_files = list(self.input_dir.glob("*.txt"))
        if not input_files:
            print(f"✗ No .txt files found in {self.input_dir}")
            return []
        
        print(f"Found {len(input_files)} input files:")
        for file in input_files:
            print(f"  - {file}")
        
        return input_files
    
    def run_benchmark(self, input_file):
        """Run benchmark for a single input file"""
        print(f"\nRunning benchmark for {input_file.name}...")
        
        try:
            # Run the simulator with all policies
            cmd = [f"./{self.executable}", str(input_file)]
            
            print(f"Executing: {' '.join(cmd)}")
            result = subprocess.run(cmd, capture_output=True, text=True)
            
            if result.returncode == 0:
                print("✓ Benchmark completed successfully!")
                
                # Find the generated results file
                expected_results_file = f"data/results/benchmark_results_{input_file.stem}.csv"
                if os.path.exists(expected_results_file):
                    self.results_files.append(expected_results_file)
                    print(f"✓ Results saved to {expected_results_file}")
                else:
                    print(f"⚠ Warning: Expected results file {expected_results_file} not found")
                
                # Print summary from stdout
                if result.stdout:
                    print("\nBenchmark Summary:")
                    print("-" * 50)
                    # Extract the final summary lines
                    lines = result.stdout.strip().split('\n')
                    for line in lines[-6:]:  # Last 6 lines should contain the policy results
                        if "Policy:" in line:
                            print(line)
                
            else:
                print("✗ Benchmark failed!")
                print("Error output:")
                print(result.stderr)
                return False
                
        except Exception as e:
            print(f"✗ Error running benchmark: {e}")
            return False
        
        return True
    
    def run_all_benchmarks(self):
        """Run benchmarks for all input files"""
        input_files = self.find_input_files()
        if not input_files:
            return False
        
        # Ensure results directory exists
        os.makedirs("data/results", exist_ok=True)
        
        print(f"\nStarting automated benchmarking...")
        print(f"Input directory: {self.input_dir}")
        print(f"Output directory: {self.output_dir}")
        
        success_count = 0
        total_count = len(input_files)
        
        for input_file in input_files:
            if self.run_benchmark(input_file):
                success_count += 1
            else:
                print(f"✗ Failed to benchmark {input_file.name}")
        
        print(f"\nBenchmarking Summary:")
        print(f"✓ Successful: {success_count}/{total_count}")
        print(f"✗ Failed: {total_count - success_count}/{total_count}")
        
        return success_count > 0
    
    def analyze_results(self):
        """Run the Python analysis script"""
        if not self.results_files:
            print("No results files found for analysis.")
            return False
        
        print(f"\nAnalyzing results...")
        print(f"Results files: {', '.join(self.results_files)}")
        
        try:
            # Run the Python analyzer
            cmd = ["python", "benchmark_analyzer.py"] + self.results_files
            
            print(f"Executing: {' '.join(cmd)}")
            result = subprocess.run(cmd, capture_output=True, text=True)
            
            if result.returncode == 0:
                print("✓ Analysis completed successfully!")
                print("\nAnalysis Output:")
                print("-" * 50)
                print(result.stdout)
                return True
            else:
                print("✗ Analysis failed!")
                print("Error output:")
                print(result.stderr)
                return False
                
        except FileNotFoundError:
            print("✗ Python3 not found. Please install Python 3.")
            return False
        except Exception as e:
            print(f"✗ Error running analysis: {e}")
            return False
    
    def run_complete_benchmark(self, clean=False, no_compile=False, no_analyze=False):
        """Run the complete benchmarking process"""
        start_time = time.time()
        
        print("="*80)
        print("VIRTUAL MEMORY SIMULATOR AUTOMATED BENCHMARKING")
        print("="*80)
        
        # Clean previous results if requested
        if clean:
            self.clean_previous_results()
        
        # Compile simulator
        if not no_compile:
            if not self.compile_simulator():
                print("Compilation failed. Exiting.")
                return False
        else:
            if not os.path.exists(self.executable):
                print(f"✗ Executable {self.executable} not found. Please compile first or remove --no-compile flag.")
                return False
            print("✓ Using existing executable (--no-compile specified)")
        
        # Run benchmarks
        if not self.run_all_benchmarks():
            print("Benchmarking failed. Exiting.")
            return False
        
        # Analyze results
        if not no_analyze:
            if not self.analyze_results():
                print("Analysis failed, but benchmarks completed successfully.")
                print("You can run the analysis manually with:")
                print(f"python benchmark_analyzer.py {' '.join(self.results_files)}")
        
        # Final summary
        end_time = time.time()
        duration = end_time - start_time
        
        print("\n" + "="*80)
        print("BENCHMARKING COMPLETE!")
        print("="*80)
        print(f"Total time: {duration:.2f} seconds")
        print(f"Results files: {len(self.results_files)}")
        
        if self.results_files:
            print("\nGenerated files in data/results/:")
            for file in self.results_files:
                print(f"  - {file}")
            
            if not no_analyze:
                print("  - benchmark_comparison.png")
                print("  - pagefaults_detailed.png")
                print("  - diskreferences_detailed.png")
                print("  - dirtywrites_detailed.png")
        
        print("\nTo run individual policies:")
        print(f"  ./{self.executable} <input_file> <policy_name>")
        print("  Available policies: MostOccupyingV2, MostOccupyingV1, LRU, Random, FIFO, PER")
        
        return True

def main():
    """Main function"""
    parser = argparse.ArgumentParser(
        description="Automated Virtual Memory Simulator Benchmarking",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python run_benchmark.py                    # Run complete benchmark
  python run_benchmark.py --clean           # Clean and run benchmark
  python run_benchmark.py --no-compile      # Skip compilation
  python run_benchmark.py --no-analyze      # Skip analysis
  python run_benchmark.py --input-dir my_inputs --output-dir my_results
        """
    )
    
    parser.add_argument("--input-dir", default="data/inputs",
                       help="Directory containing input files (default: data/inputs)")
    parser.add_argument("--output-dir", default="data/results", 
                       help="Directory for output files (default: data/results)")
    parser.add_argument("--clean", action="store_true",
                       help="Clean previous results before running")
    parser.add_argument("--no-compile", action="store_true",
                       help="Skip compilation (assumes vmsim already exists)")
    parser.add_argument("--no-analyze", action="store_true",
                       help="Skip analysis and visualization")
    
    args = parser.parse_args()
    
    # Create benchmark runner
    runner = BenchmarkRunner(args.input_dir, args.output_dir)
    
    # Run complete benchmark
    success = runner.run_complete_benchmark(
        clean=args.clean,
        no_compile=args.no_compile,
        no_analyze=args.no_analyze
    )
    
    sys.exit(0 if success else 1)

if __name__ == "__main__":
    main()
