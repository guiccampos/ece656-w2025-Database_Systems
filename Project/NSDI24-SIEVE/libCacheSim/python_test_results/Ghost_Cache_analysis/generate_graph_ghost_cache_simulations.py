import pandas as pd
import matplotlib.pyplot as plt
import os

def plot_line_charts(file_path, output_dir='ghost_cache_charts', trace_file_prefix='simulation'):
    # Ensure output directory exists
    os.makedirs(output_dir, exist_ok=True)

    # Load Excel file
    excel_data = pd.ExcelFile(file_path)
    
    for sheet_name in excel_data.sheet_names:
        df = pd.read_excel(file_path, sheet_name=sheet_name)
       
        # Plot Miss Ratios
        plt.figure(figsize=(10, 6))
        for cache_type in df['Cache Type'].unique():
            subset = df[df['Cache Type'] == cache_type]
            plt.plot(subset['Cache Size'], subset['Miss Ratio'], marker='o', label=cache_type)
        
        plt.title(f'{sheet_name} - Cache Miss Ratios by Cache Size')
        plt.xlabel('Cache Size')
        plt.ylabel('Miss Ratio')
        plt.xticks(rotation=45)
        plt.legend()
        plt.grid()
        plt.tight_layout()
        plt.savefig(os.path.join(output_dir, f'{trace_file_prefix}_{sheet_name}_miss_ratios.png'))
        plt.close()

# Example usage
file_path = 'Simulation Results.xlsx'
plot_line_charts(file_path)
