#!/usr/bin/env python3
"""
Virtual Memory Simulator Benchmark Analyzer
===========================================

This script analyzes the results from the automated virtual memory simulator
benchmarking and creates comprehensive visualizations comparing different
page replacement algorithms.

Usage:
    python benchmark_analyzer.py [results_file1.csv] [results_file2.csv] ...

If no files are specified, it will look for benchmark_results_*.csv files
in the current directory.
"""

import pandas as pd
import matplotlib
matplotlib.use('Agg')  # Use non-interactive backend
import matplotlib.pyplot as plt
import seaborn as sns
import numpy as np
import glob
import os
import sys
from pathlib import Path

# Ensure results directory exists
def ensure_results_directory():
    os.makedirs('data/results', exist_ok=True)

# Set style for better-looking plots
plt.style.use('seaborn-v0_8')
sns.set_palette("husl")

class BenchmarkAnalyzer:
    def __init__(self):
        self.data = None
        self.input_files = []
        
    def load_data(self, csv_files=None):
        """Load benchmark results from CSV files"""
        if csv_files is None:
            # Auto-discover CSV files
            csv_files = glob.glob("benchmark_results_*.csv")
            if not csv_files:
                print("No benchmark_results_*.csv files found in current directory")
                return False
        
        all_data = []
        
        for file in csv_files:
            if not os.path.exists(file):
                print(f"Warning: File {file} not found, skipping...")
                continue
                
            try:
                df = pd.read_csv(file)
                # Extract input file name from CSV filename
                input_name = file.replace("benchmark_results_", "").replace(".csv", "")
                df['InputFile'] = input_name
                all_data.append(df)
                self.input_files.append(input_name)
                print(f"Loaded data from {file}")
            except Exception as e:
                print(f"Error loading {file}: {e}")
                continue
        
        if not all_data:
            print("No valid data files found")
            return False
            
        self.data = pd.concat(all_data, ignore_index=True)
        print(f"\nLoaded {len(self.data)} benchmark results")
        return True
    
    def create_comparison_plots(self):
        """Create comprehensive comparison plots"""
        if self.data is None:
            print("No data loaded. Call load_data() first.")
            return
        
        ensure_results_directory()
        
        # Set up the plotting area
        fig = plt.figure(figsize=(20, 15))
        
        # Define colors for each policy
        policy_colors = {
            'MostOccupyingV2': '#1f77b4',
            'MostOccupyingV1': '#ff7f0e', 
            'LRU': '#2ca02c',
            'Random': '#d62728',
            'FIFO': '#9467bd',
            'PER': '#8c564b'
        }
        
        # 1. Page Faults Comparison
        plt.subplot(2, 3, 1)
        self._plot_metric_comparison('PageFaults', 'Page Faults', policy_colors)
        
        # 2. Disk References Comparison  
        plt.subplot(2, 3, 2)
        self._plot_metric_comparison('DiskReferences', 'Disk References', policy_colors)
        
        # 3. Dirty Writes Comparison
        plt.subplot(2, 3, 3)
        self._plot_metric_comparison('DirtyWrites', 'Dirty Page Writes', policy_colors)
        
        # 4. Combined Performance Heatmap
        plt.subplot(2, 3, 4)
        self._create_performance_heatmap()
        
        # 5. Policy Ranking
        plt.subplot(2, 3, 5)
        self._create_policy_ranking()
        
        # 6. Input File Comparison
        plt.subplot(2, 3, 6)
        self._create_input_comparison()
        
        plt.tight_layout()
        plt.savefig('data/results/benchmark_comparison.png', dpi=300, bbox_inches='tight')
        plt.close()  # Close the figure to free memory
        
        # Create individual detailed plots
        self._create_detailed_plots()
    
    def _plot_metric_comparison(self, metric, title, colors):
        """Create bar plot for a specific metric"""
        if len(self.input_files) > 1:
            # Multiple input files - grouped bar chart
            pivot_data = self.data.pivot_table(
                values=metric, 
                index='Policy', 
                columns='InputFile', 
                aggfunc='mean'
            )
            pivot_data.plot(kind='bar', ax=plt.gca(), color=[colors.get(p, '#666666') for p in pivot_data.index])
            plt.legend(title='Input File', bbox_to_anchor=(1.05, 1), loc='upper left')
        else:
            # Single input file - simple bar chart
            policy_data = self.data.groupby('Policy')[metric].mean()
            bars = plt.bar(policy_data.index, policy_data.values, 
                          color=[colors.get(p, '#666666') for p in policy_data.index])
            
            # Add value labels on bars
            for bar, value in zip(bars, policy_data.values):
                plt.text(bar.get_x() + bar.get_width()/2, bar.get_height() + max(policy_data.values)*0.01,
                        f'{int(value)}', ha='center', va='bottom', fontweight='bold')
        
        plt.title(f'{title} Comparison', fontsize=14, fontweight='bold')
        plt.xlabel('Page Replacement Policy', fontweight='bold')
        plt.ylabel(title, fontweight='bold')
        plt.xticks(rotation=45, ha='right')
        plt.grid(axis='y', alpha=0.3)
    
    def _create_performance_heatmap(self):
        """Create a heatmap showing relative performance"""
        # Normalize metrics (lower is better for all metrics)
        metrics = ['PageFaults', 'DiskReferences', 'DirtyWrites']
        normalized_data = self.data.copy()
        
        for metric in metrics:
            # Normalize by dividing by the minimum value (best performance = 1.0)
            min_val = self.data[metric].min()
            normalized_data[f'{metric}_norm'] = self.data[metric] / min_val
        
        # Create heatmap data
        heatmap_data = normalized_data.groupby('Policy')[
            ['PageFaults_norm', 'DiskReferences_norm', 'DirtyWrites_norm']
        ].mean()
        
        # Rename columns for display
        heatmap_data.columns = ['Page Faults', 'Disk References', 'Dirty Writes']
        
        # Create heatmap
        sns.heatmap(heatmap_data.T, annot=True, fmt='.2f', cmap='RdYlGn_r', 
                   cbar_kws={'label': 'Performance Ratio (1.0 = Best)'})
        plt.title('Performance Heatmap\n(Lower values = Better performance)', 
                 fontsize=14, fontweight='bold')
        plt.xlabel('Page Replacement Policy', fontweight='bold')
        plt.ylabel('Performance Metric', fontweight='bold')
    
    def _create_policy_ranking(self):
        """Create a ranking visualization"""
        # Calculate overall score (weighted combination of normalized metrics)
        metrics = ['PageFaults', 'DiskReferences', 'DirtyWrites']
        weights = [0.4, 0.4, 0.2]  # Page faults and disk refs are most important
        
        ranking_data = self.data.copy()
        for i, metric in enumerate(metrics):
            min_val = self.data[metric].min()
            ranking_data[f'{metric}_score'] = min_val / self.data[metric]  # Higher is better
            ranking_data[f'{metric}_score'] *= weights[i]
        
        # Calculate overall score
        ranking_data['Overall_Score'] = sum(ranking_data[f'{metric}_score'] for metric in metrics)
        
        # Get average scores by policy
        policy_scores = ranking_data.groupby('Policy')['Overall_Score'].mean().sort_values(ascending=False)
        
        # Create horizontal bar chart
        bars = plt.barh(policy_scores.index, policy_scores.values, 
                       color=plt.cm.viridis(np.linspace(0, 1, len(policy_scores))))
        
        # Add score labels
        for i, (bar, score) in enumerate(zip(bars, policy_scores.values)):
            plt.text(bar.get_width() + 0.01, bar.get_y() + bar.get_height()/2,
                    f'{score:.3f}', va='center', fontweight='bold')
        
        plt.title('Policy Performance Ranking\n(Higher score = Better overall performance)', 
                 fontsize=14, fontweight='bold')
        plt.xlabel('Overall Performance Score', fontweight='bold')
        plt.ylabel('Page Replacement Policy', fontweight='bold')
        plt.grid(axis='x', alpha=0.3)
    
    def _create_input_comparison(self):
        """Compare performance across different input files"""
        if len(self.input_files) <= 1:
            plt.text(0.5, 0.5, 'Single input file\nNo comparison available', 
                    ha='center', va='center', transform=plt.gca().transAxes,
                    fontsize=12, bbox=dict(boxstyle="round,pad=0.3", facecolor="lightgray"))
            plt.title('Input File Comparison', fontsize=14, fontweight='bold')
            return
        
        # Create grouped bar chart for each metric
        metrics = ['PageFaults', 'DiskReferences', 'DirtyWrites']
        x = np.arange(len(self.data['Policy'].unique()))
        width = 0.25
        
        for i, metric in enumerate(metrics):
            metric_data = self.data.pivot_table(values=metric, index='Policy', columns='InputFile', aggfunc='mean')
            offset = (i - 1) * width
            plt.bar(x + offset, metric_data.iloc[:, 0] if len(metric_data.columns) > 0 else 0, 
                   width, label=metric, alpha=0.8)
        
        plt.xlabel('Page Replacement Policy', fontweight='bold')
        plt.ylabel('Count', fontweight='bold')
        plt.title('Performance Across Input Files', fontsize=14, fontweight='bold')
        plt.xticks(x, self.data['Policy'].unique(), rotation=45, ha='right')
        plt.legend()
        plt.grid(axis='y', alpha=0.3)
    
    def _create_detailed_plots(self):
        """Create detailed individual plots for each metric"""
        ensure_results_directory()
        metrics = ['PageFaults', 'DiskReferences', 'DirtyWrites']
        metric_titles = ['Page Faults', 'Disk References', 'Dirty Page Writes']
        
        for metric, title in zip(metrics, metric_titles):
            plt.figure(figsize=(12, 8))
            
            if len(self.input_files) > 1:
                # Multiple input files
                pivot_data = self.data.pivot_table(values=metric, index='Policy', columns='InputFile', aggfunc='mean')
                
                # Create grouped bar chart
                ax = pivot_data.plot(kind='bar', figsize=(12, 8), width=0.8)
                plt.title(f'{title} - Detailed Comparison', fontsize=16, fontweight='bold')
                plt.xlabel('Page Replacement Policy', fontsize=12, fontweight='bold')
                plt.ylabel(title, fontsize=12, fontweight='bold')
                plt.legend(title='Input File', fontsize=10)
                plt.xticks(rotation=45, ha='right')
                plt.grid(axis='y', alpha=0.3)
                
                # Add value labels
                for container in ax.containers:
                    ax.bar_label(container, fmt='%d', fontweight='bold')
            else:
                # Single input file
                policy_data = self.data.groupby('Policy')[metric].mean().sort_values()
                
                bars = plt.bar(policy_data.index, policy_data.values, 
                              color=plt.cm.viridis(np.linspace(0, 1, len(policy_data))))
                
                # Add value labels
                for bar, value in zip(bars, policy_data.values):
                    plt.text(bar.get_x() + bar.get_width()/2, bar.get_height() + max(policy_data.values)*0.01,
                            f'{int(value)}', ha='center', va='bottom', fontweight='bold')
                
                plt.title(f'{title} - Policy Comparison', fontsize=16, fontweight='bold')
                plt.xlabel('Page Replacement Policy', fontsize=12, fontweight='bold')
                plt.ylabel(title, fontsize=12, fontweight='bold')
                plt.xticks(rotation=45, ha='right')
                plt.grid(axis='y', alpha=0.3)
            
            plt.tight_layout()
            plt.savefig(f'data/results/{metric.lower()}_detailed.png', dpi=300, bbox_inches='tight')
            plt.close()  # Close the figure to free memory
    
    def print_summary(self):
        """Print a summary of the benchmark results"""
        if self.data is None:
            print("No data loaded. Call load_data() first.")
            return
        
        print("\n" + "="*80)
        print("VIRTUAL MEMORY SIMULATOR BENCHMARK SUMMARY")
        print("="*80)
        
        # Overall statistics
        print(f"\nTotal benchmark runs: {len(self.data)}")
        print(f"Input files analyzed: {', '.join(self.input_files)}")
        print(f"Policies tested: {', '.join(self.data['Policy'].unique())}")
        
        # Best performing policy for each metric
        metrics = ['PageFaults', 'DiskReferences', 'DirtyWrites']
        metric_names = ['Page Faults', 'Disk References', 'Dirty Writes']
        
        print(f"\n{'Metric':<20} {'Best Policy':<20} {'Best Value':<15}")
        print("-" * 55)
        
        for metric, name in zip(metrics, metric_names):
            best_policy = self.data.loc[self.data[metric].idxmin(), 'Policy']
            best_value = self.data[metric].min()
            print(f"{name:<20} {best_policy:<20} {best_value:<15}")
        
        # Detailed results table
        print(f"\nDetailed Results:")
        print("-" * 80)
        summary = self.data.groupby('Policy')[metrics].agg(['mean', 'std']).round(2)
        print(summary)
        
        # Performance ranking
        print(f"\nPerformance Ranking (Overall Score):")
        print("-" * 40)
        
        # Calculate overall score
        ranking_data = self.data.copy()
        for metric in metrics:
            min_val = self.data[metric].min()
            ranking_data[f'{metric}_score'] = min_val / self.data[metric]
        
        ranking_data['Overall_Score'] = (ranking_data['PageFaults_score'] * 0.4 + 
                                       ranking_data['DiskReferences_score'] * 0.4 + 
                                       ranking_data['DirtyWrites_score'] * 0.2)
        
        policy_ranking = ranking_data.groupby('Policy')['Overall_Score'].mean().sort_values(ascending=False)
        
        for i, (policy, score) in enumerate(policy_ranking.items(), 1):
            print(f"{i}. {policy:<20} {score:.4f}")

def main():
    """Main function to run the benchmark analyzer"""
    analyzer = BenchmarkAnalyzer()
    
    # Get CSV files from command line arguments or auto-discover
    csv_files = sys.argv[1:] if len(sys.argv) > 1 else None
    
    # Load data
    if not analyzer.load_data(csv_files):
        print("Failed to load data. Exiting.")
        return
    
    # Print summary
    analyzer.print_summary()
    
    # Create visualizations
    print("\nCreating visualizations...")
    analyzer.create_comparison_plots()
    
    print("\nBenchmark analysis complete!")
    print("Generated files in data/results/:")
    print("- benchmark_comparison.png (comprehensive comparison)")
    print("- pagefaults_detailed.png (page faults detailed)")
    print("- diskreferences_detailed.png (disk references detailed)")
    print("- dirtywrites_detailed.png (dirty writes detailed)")

if __name__ == "__main__":
    main()
