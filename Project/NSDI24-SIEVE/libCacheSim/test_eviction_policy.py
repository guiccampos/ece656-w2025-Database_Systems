import subprocess
import pandas as pd
import matplotlib.pyplot as plt
import os
import argparse

# Set up command line argument parsing
parser = argparse.ArgumentParser(description='Cache simulation script.')
parser.add_argument('trace_file', type=str, help='Path to the trace file')
parser.add_argument('--no-display', action='store_true', help='Do not display plots (still saves them)')
args = parser.parse_args()

# Create the output directory if it doesn't exist
output_dir = 'python_test_results'
os.makedirs(output_dir, exist_ok=True)

# Define the command and cache sizes
command_template = "./_build/bin/cachesim {} oracleGeneral {} {}"
cache_sizes = ["50mb", "100mb", "250mb", "500mb", "1gb", "2gb", "4gb", "8gb", "16gb", "32gb", "64gb"]
eviction_polices = [
    "sieve",
    "sieve_Size",
    "belady",
    #"beladySize",
]

# Extract the base name of the trace file and combine with eviction policies for prefixing
trace_file_prefix = os.path.splitext(os.path.basename(args.trace_file))[0]
policies_str = "_".join(eviction_polices)
trace_file_prefix = f"{trace_file_prefix}_{policies_str}"

# Initialize a list to store results
results = []

# Run the command for each cache size
for size in cache_sizes:
    eviction_polices_str = ",".join(eviction_polices)
    command = command_template.format(args.trace_file, eviction_polices_str, size)
    print(f"Running command: {command}")
    
    # Execute the command and capture the output
    result = subprocess.run(command, shell=True, capture_output=True, text=True)
    
    # Process the output to extract relevant information
    for line in result.stdout.splitlines():
        if "miss ratio" in line:
            parts = line.split(',')
            cache_type      = parts[0].strip().split()[1]
            miss_ratio      = float(parts[2].split(' ')[-1])  # Extract miss ratio
            byte_miss_ratio = float(parts[3].split(' ')[-1])
            results.append((size, cache_type, miss_ratio, byte_miss_ratio))

# Create a DataFrame from the results
df = pd.DataFrame(results, columns=["Cache Size", "Cache Type", "Miss Ratio", "Byte Miss Ratio"])

# Print the results in a table format
print("\nResults Table:")
print(df)

# Plotting the results
plt.figure(figsize=(10, 6))
for cache_type in df['Cache Type'].unique():
    subset = df[df['Cache Type'] == cache_type]
    plt.plot(subset['Cache Size'], subset['Miss Ratio'], marker='o', label=cache_type)

plt.title('Cache Miss Ratios by Cache Size')
plt.xlabel('Cache Size')
plt.ylabel('Miss Ratio')
plt.xticks(rotation=45)
plt.legend()
plt.grid()
plt.tight_layout()

# Save the figure for Miss Ratios
plt.savefig(os.path.join(output_dir, f'{trace_file_prefix}_trace_miss_ratios.png'))
if not args.no_display:
    plt.show()
else:
    plt.close()

plt.figure(figsize=(10, 6))
for cache_type in df['Cache Type'].unique():
    subset = df[df['Cache Type'] == cache_type]
    plt.plot(subset['Cache Size'], subset['Byte Miss Ratio'], marker='o', label=cache_type)

plt.title('Cache Byte Miss Ratios by Cache Size')
plt.xlabel('Cache Size')
plt.ylabel('Byte Miss Ratio')
plt.xticks(rotation=45)
plt.legend()
plt.grid()
plt.tight_layout()

# Save the figure for Byte Miss Ratios
plt.savefig(os.path.join(output_dir, f'{trace_file_prefix}_trace_byte_miss_ratios.png'))
if not args.no_display:
    plt.show()
else:
    plt.close()

# Save the DataFrame to a CSV file
df.to_csv(os.path.join(output_dir, f'{trace_file_prefix}_trace_results.csv'), index=False)