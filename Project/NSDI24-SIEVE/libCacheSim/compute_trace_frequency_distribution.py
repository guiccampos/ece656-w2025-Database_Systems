import pandas as pd
import zstandard as zstd
import struct
import numpy as np
import random
import matplotlib.pyplot as plt
from collections import Counter
from scipy.stats import skew
from scipy.stats import linregress

def decompress_trace_streaming(zst_trace_path, sample_percentage):
    """ Stream decompresses the file and extracts a sample of object IDs. """
    
    with open(zst_trace_path, "rb") as f:
        dctx = zstd.ZstdDecompressor()
        stream_reader = dctx.stream_reader(f)
        
        chunk_size = 24  # Each row is 24 bytes
        object_ids = []
        
        while True:
            chunk = stream_reader.read(chunk_size)
            if not chunk or len(chunk) < chunk_size:
                break  # End of file
            
            # Random sampling: Keep a fraction of the objects
            if random.random() < sample_percentage:
                object_id = struct.unpack('<I Q I q', chunk)[1]  # Extract 2nd field (object ID)
                object_ids.append(object_id)
        
    return np.array(object_ids, dtype=np.uint64)

def compute_frequency_metrics(object_ids):
    """ Computes frequency statistics, including skewness, with a focus on low-frequency objects. """
    
    counter = Counter(object_ids)
    frequencies = np.array(list(counter.values()))

    if len(frequencies) == 0:
        return {
            'unique_objects': 0,
            'total_references': 0,
            'min_frequency': 0,
            'max_frequency': 0,
            'mean_frequency': 0,
            'median_frequency': 0,
            'std_frequency': 0,
            'skewness': 0,
            'low_freq_skewness': 0,
            'percentiles': [],
            'top_objects': []
        }, frequencies

    # Standard frequency metrics
    metrics = {
        'unique_objects': len(counter),
        'total_references': np.sum(frequencies),
        'min_frequency': np.min(frequencies),
        'max_frequency': np.max(frequencies),
        'mean_frequency': np.mean(frequencies),
        'median_frequency': np.median(frequencies),
        'std_frequency': np.std(frequencies),
        'skewness': skew(frequencies),  # Overall skewness
        'percentiles': np.percentile(frequencies, [25, 50, 75, 90, 95, 99]),
        'top_objects': counter.most_common(10)
    }

    # Dynamic cutoff for low-frequency objects (25th percentile or lower)
    low_freq_cutoff = np.percentile(frequencies, 25)
    low_freq_objects = frequencies[frequencies <= low_freq_cutoff]

    # Compute skewness for low-frequency objects
    low_freq_skewness = skew(low_freq_objects) if len(low_freq_objects) > 0 else 0
    metrics['low_freq_skewness'] = low_freq_skewness

    return metrics, frequencies

def print_frequency_metrics(metrics):
    """ Prints summary statistics for frequency distribution, including low-frequency skewness. """
    print("Cache Trace Object Frequency Metrics:")
    print(f"Unique objects: {metrics['unique_objects']}")
    print(f"Total references: {metrics['total_references']}")
    print(f"Min frequency: {metrics['min_frequency']}")
    print(f"Max frequency: {metrics['max_frequency']}")
    print(f"Mean frequency: {metrics['mean_frequency']:.2f}")
    print(f"Median frequency: {metrics['median_frequency']}")
    print(f"Standard deviation: {metrics['std_frequency']:.2f}")
    print(f"Skewness (All Objects): {metrics['skewness']:.2f}")
    print(f"Skewness (Low-Frequency Objects): {metrics['low_freq_skewness']:.2f}")
    print(f"Percentiles (25th, 50th, 75th, 90th, 95th, 99th): {metrics['percentiles']}")
    print("\nTop 10 most frequent objects:")
    for obj_id, freq in metrics['top_objects']:
        print(f"Object ID: {obj_id}, Frequency: {freq}")

def plot_frequency_distribution(frequencies, save_rank_data=False, rank_data_file="rank_frequency_data.csv"):
    """ 
    Plots object frequency distribution and saves rank-frequency points if required.
    Computes correlation for log-transformed values.
    """

    if len(frequencies) == 0:
        print("No data to plot.")
        return

    # Plot histogram of frequencies
    plt.figure(figsize=(10, 6))
    binthres = np.linspace(0, 1000, 100)
    plt.hist(frequencies, bins=100, edgecolor='black', log=True)
    plt.xlabel('Reference Frequency')
    plt.ylabel('Number of Objects')
    plt.title('Cache Trace Object Frequency Distribution (Log Scale)')
    plt.grid(True)
    plt.tight_layout()
    plt.show()
    
    # Create rank-frequency data for log-log plot
    sorted_freq = np.sort(frequencies)[::-1]  # Sort frequencies in descending order
    ranks = np.arange(1, len(sorted_freq) + 1)  # Rank starts from 1

    # Plot rank-frequency (log-log) plot
    plt.figure(figsize=(10, 6))
    plt.loglog(ranks, sorted_freq, 'o', markersize=2)
    plt.xlabel('Object Rank')
    plt.ylabel('Frequency')
    # plt.title('Object Frequency Rank Distribution (Log-Log)')
    plt.grid(True, which="both", linestyle="--")
    plt.tight_layout()
    plt.show()

    # Save rank-frequency points to a CSV file if enabled
    if save_rank_data:
        rank_data = np.column_stack((ranks, sorted_freq))
        np.savetxt(rank_data_file, rank_data, delimiter=',', header="Rank,Frequency", comments='')
        print(f"Rank-Frequency data saved to {rank_data_file}")

    # Compute log-log correlation
    log_correlation = compute_log_correlation(ranks, sorted_freq)
    
    # Return rank and frequency points along with correlation value
    return ranks, sorted_freq, log_correlation

def save_histogram_data(frequencies, metrics, filename="histogram_data.txt"):
    """ Saves frequency distribution data, including low-frequency skewness, for further analysis. """
    
    with open(filename, "w") as f:
        f.write("Cache Trace Object Frequency Data\n")
        f.write("=" * 50 + "\n")
        f.write(f"Unique Objects: {metrics['unique_objects']}\n")
        f.write(f"Total References: {metrics['total_references']}\n")
        f.write(f"Min Frequency: {metrics['min_frequency']}\n")
        f.write(f"Max Frequency: {metrics['max_frequency']}\n")
        f.write(f"Mean Frequency: {metrics['mean_frequency']:.2f}\n")
        f.write(f"Median Frequency: {metrics['median_frequency']}\n")
        f.write(f"Standard Deviation: {metrics['std_frequency']:.2f}\n")
        # f.write(f"Skewness (All Objects): {metrics['skewness']:.2f}\n")
        # f.write(f"Skewness (Low-Frequency Objects): {metrics['low_freq_skewness']:.2f}\n")
        f.write(f"Percentiles (25th, 50th, 75th, 90th, 95th, 99th): {metrics['percentiles']}\n\n")
        
        f.write("Top 10 Most Frequent Objects:\n")
        for obj_id, freq in metrics['top_objects']:
            f.write(f"Object ID: {obj_id}, Frequency: {freq}\n")
        
        f.write("\nAll Object Frequencies:\n")
        for freq in frequencies:
            f.write(f"{freq}\n")
    
    print(f"Histogram data (including skewness for low-frequency objects) saved to {filename}")


def compute_log_correlation(ranks, frequencies):
    """ Computes the correlation of log-transformed rank-frequency values. """
    if len(frequencies) == 0 or len(ranks) == 0:
        print("No valid data for correlation.")
        return 0

    # Apply log transformation to ranks and frequencies
    log_ranks = np.log(ranks)
    log_freqs = np.log(frequencies)

    # Compute correlation using linear regression
    slope, intercept, r_value, p_value, std_err = linregress(log_ranks, log_freqs)

    print(f"Log-Log Correlation (r-value): {r_value:.4f}")
    return r_value
    
# --- Run Analysis ---

trace_path = 'data/meta_reag.oracleGeneral.zst'
sample_percentage = 0.5 # Adjust sample size for better results

# Efficient sampling with streaming decompression
object_ids = decompress_trace_streaming(trace_path, sample_percentage)

# Compute frequency metrics
metrics, frequencies = compute_frequency_metrics(object_ids)
# print_frequency_metrics(metrics)

# Plot the frequency distribution
# plot_frequency_distribution(frequencies)

# Call the function after computing frequency metrics
# save_histogram_data(frequencies, metrics)

# Plot the frequency distribution and save rank-frequency data
ranks, sorted_freq, log_correlation = plot_frequency_distribution(
    frequencies, 
    save_rank_data=True, 
    rank_data_file="rank_frequency_data_meta_reag.oracleGeneral.zst.csv"
)

print(f"Log-Log Correlation for meta_reag.oracleGeneral.zst: {log_correlation:.4f}")