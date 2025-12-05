import pandas as pd
import numpy as np

def calculate_mrr(mr_algo, mr_baseline):
    """
    Calculate Miss Reduction Ratio (MRR) using the formula:
    if mr_algo <= mr_baseline:
        (mr_baseline - mr_algo)/mr_baseline 
    else:
        (mr_baseline - mr_algo)/mr_algo
    
    This metric has a range between -1 and 1
    """
    if mr_algo <= mr_baseline:
        return (mr_baseline - mr_algo) / mr_baseline if mr_baseline != 0 else 0
    else:
        return (mr_baseline - mr_algo) / mr_algo if mr_algo != 0 else 0

def main():
    # Read the CSV file
    print("Reading consolidated_cache_data_cleaned.csv...")
    df = pd.read_csv('consolidated_cache_data_cleaned.csv')
    
    # Create a copy of the dataframe to store results
    result_df = df.copy()
    
    # Initialize new columns for MRR metrics
    result_df['MRR_fifo'] = np.nan
    result_df['MRR_sieve'] = np.nan
    
    # Group by unique combinations of Cache Size and Cache Trace
    groups = df.groupby(['Cache Size', 'Cache Trace'])
    
    # Process each group
    for (cache_size, cache_trace), group in groups:
        # Get FIFO baseline for this cache size and trace
        fifo_baseline = group[group['Cache Type'] == 'FIFO']['Miss Ratio'].values
        
        # Get Sieve baseline for this cache size and trace
        sieve_baseline = group[group['Cache Type'] == 'Sieve']['Miss Ratio'].values
        
        # If either baseline doesn't exist, skip this group
        if len(fifo_baseline) == 0 or len(sieve_baseline) == 0:
            continue
            
        fifo_baseline_mr = fifo_baseline[0]
        sieve_baseline_mr = sieve_baseline[0]
        
        # For each row in this group, calculate MRR metrics
        for idx in group.index:
            algo_mr = group.loc[idx, 'Miss Ratio']
            
            # Calculate MRR_fifo
            mrr_fifo = calculate_mrr(algo_mr, fifo_baseline_mr)
            
            # Calculate MRR_sieve
            mrr_sieve = calculate_mrr(algo_mr, sieve_baseline_mr)
            
            # Store the results
            result_df.loc[idx, 'MRR_fifo'] = mrr_fifo
            result_df.loc[idx, 'MRR_sieve'] = mrr_sieve
    
    # Save the results to a new CSV file
    output_file = 'cache_data_with_mrr.csv'
    result_df.to_csv(output_file, index=False)
    print(f"Results saved to {output_file}")

if __name__ == "__main__":
    main() 