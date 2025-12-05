import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns
import numpy as np
import os

def plot_mrr_boxplots():
    # Read the CSV file
    df = pd.read_csv('cache_data_with_mrr.csv')
    
    # Get unique cache sizes
    cache_sizes = sorted(df['Cache Size'].unique(), 
                          key=lambda x: float(x.replace('MiB', '')))
    
    # Get unique cache types
    all_cache_types = df['Cache Type'].unique()
    
    # Create organized directory structure
    create_directory_structure()
    
    # Group the traces by prefix
    cluster_traces = [trace for trace in df['Cache Trace'].unique() if 'cluster' in trace]
    meta_traces = [trace for trace in df['Cache Trace'].unique() if 'meta' in trace]
    
    # Filter data for cluster traces
    if cluster_traces:
        cluster_df = df[df['Cache Trace'].isin(cluster_traces)]
        create_plots_for_group(cluster_df, cache_sizes, all_cache_types, 'cluster')
    
    # Filter data for meta traces
    if meta_traces:
        meta_df = df[df['Cache Trace'].isin(meta_traces)]
        create_plots_for_group(meta_df, cache_sizes, all_cache_types, 'meta')

def create_directory_structure():
    """Create the directory structure for organizing plots."""
    # Main directories
    os.makedirs('plots_cluster/mrr_fifo_baseline', exist_ok=True)
    os.makedirs('plots_cluster/mrr_sieve_baseline', exist_ok=True)
    os.makedirs('plots_meta/mrr_fifo_baseline', exist_ok=True)
    os.makedirs('plots_meta/mrr_sieve_baseline', exist_ok=True)

def create_plots_for_group(group_df, cache_sizes, all_cache_types, group_name):
    """Create separate plots for each baseline type within each group."""
    # For each cache size, create separate plots for each baseline
    for size in cache_sizes:
        # Filter data for this cache size
        size_data = group_df[group_df['Cache Size'] == size]
        
        # If no data for this cache size in this group, skip
        if size_data.empty:
            continue
        
        # Create FIFO baseline plot
        create_baseline_plot(size_data, size, all_cache_types, 'MRR_fifo', 'FIFO', group_name)
        
        # Create Sieve baseline plot
        create_baseline_plot(size_data, size, all_cache_types, 'MRR_sieve', 'Sieve', group_name)

def create_baseline_plot(size_data, size, all_cache_types, mrr_column, baseline_type, group_name):
    """Create a plot for a specific baseline type."""
    # Set up the figure
    fig, ax = plt.subplots(figsize=(12, 8))
    fig.suptitle(f'{group_name.capitalize()} Traces - {baseline_type} Baseline - Cache Size: {size}', fontsize=16)
    
    # Select cache types to include (exclude the baseline algorithm)
    plot_cache_types = [ct for ct in all_cache_types if ct != baseline_type]
    
    # Create the box and whisker plot
    plot_mrr_boxwhisker(size_data, mrr_column, baseline_type, plot_cache_types, ax)
    
    # Save the figure to the appropriate directory
    output_dir = f'plots_{group_name}/mrr_{baseline_type.lower()}_baseline'
    output_path = f'{output_dir}/mrr_{baseline_type.lower()}_{size.replace("MiB", "MB")}.png'
    
    plt.tight_layout(rect=[0, 0, 1, 0.96])  # Adjust layout to make room for suptitle
    plt.savefig(output_path, dpi=300)
    print(f"Plot created for {group_name} traces, {baseline_type} baseline, cache size {size}: {output_path}")
    
    plt.close(fig)  # Close the figure to free memory

def plot_mrr_boxwhisker(size_data, mrr_column, baseline_type, cache_types, ax):
    """Create a box and whisker plot comparing MRR values for different algorithms."""
    # Prepare data for the box plot
    plot_data = []
    labels = []
    
    # Get traces to group by
    traces = size_data['Cache Trace'].unique()
    
    # For each cache type (algorithm)
    for cache_type in cache_types:
        # Get data for this algorithm across all traces
        algo_mrr_values = []
        
        for trace in traces:
            trace_data = size_data[(size_data['Cache Type'] == cache_type) & 
                                  (size_data['Cache Trace'] == trace)]
            if not trace_data.empty and not trace_data[mrr_column].isna().all():
                mrr_value = trace_data[mrr_column].values[0]
                if not np.isnan(mrr_value):
                    algo_mrr_values.append(mrr_value)
        
        if algo_mrr_values:
            plot_data.append(algo_mrr_values)
            labels.append(cache_type)
    
    # Create the box plot
    if plot_data:
        boxprops = {'facecolor': 'lightblue', 'alpha': 0.8}
        boxplot = ax.boxplot(plot_data, tick_labels=labels, patch_artist=True, 
                            boxprops=boxprops, showfliers=True)
        
        # Add colors to make the plot more visually appealing
        colors = ['lightblue', 'lightgreen', 'lightcoral', 'lightsalmon', 
                 'palevioletred', 'mediumaquamarine', 'mediumpurple', 'gold']
        for patch, color in zip(boxplot['boxes'], colors[:len(boxplot['boxes'])]):
            patch.set_facecolor(color)
        
        # Add a horizontal line at y=0 to show baseline
        ax.axhline(y=0, color='r', linestyle='-', alpha=0.5, label=f'{baseline_type} Baseline')
        
        # Add labels and title
        ax.set_title(f'Miss Ratio Reduction compared to {baseline_type}', fontsize=14)
        ax.set_xlabel('Cache Algorithms', fontsize=12)
        ax.set_ylabel('Miss Ratio Reduction', fontsize=12)
        
        # Set y-axis limits for better visibility
        y_min = min([min(data) if data else 0 for data in plot_data])
        y_max = max([max(data) if data else 0 for data in plot_data])
        margin = (y_max - y_min) * 0.1 if y_max > y_min else 0.1
        ax.set_ylim([y_min - margin, y_max + margin])
        
        # Rotate x-axis labels for better readability
        plt.setp(ax.get_xticklabels(), rotation=45, ha='right')
        
        # Add grid lines for better readability
        ax.grid(True, linestyle='--', alpha=0.7, axis='y')
        
        # Add a legend
        ax.legend()
        
        # Add number of traces as annotation
        ax.annotate(f'Based on {len(traces)} traces', xy=(0.02, 0.98), 
                   xycoords='axes fraction', fontsize=10, ha='left', va='top',
                   bbox=dict(boxstyle='round,pad=0.3', fc='white', alpha=0.7))
    else:
        ax.text(0.5, 0.5, f"No data available for {baseline_type} baseline", 
                ha='center', va='center', fontsize=14)

if __name__ == "__main__":
    plot_mrr_boxplots() 