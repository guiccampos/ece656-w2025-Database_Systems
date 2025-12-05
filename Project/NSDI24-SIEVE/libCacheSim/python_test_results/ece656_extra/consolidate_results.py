import pandas as pd

def consolidate_cache_data(file_path, output_path):
    # Load the Excel file
    xls = pd.ExcelFile(file_path)
    
    consolidated_data = []
    
    # Iterate through each sheet in the Excel file
    for sheet_name in xls.sheet_names:
        df = pd.read_excel(xls, sheet_name=sheet_name)
        
        # Ensure columns are named correctly (handling different formats)
        df.columns = df.columns.astype(str).str.strip()
        
        # Extract relevant columns, filling missing ones with NaN
        relevant_columns = ['Cache Size', 'Cache Type', 'Miss Ratio', 'Byte Miss Ratio', 'Requests']
        
        df = df.reindex(columns=relevant_columns)
        
        # Add a column for the cache trace source (sheet name)
        df['Cache Trace'] = sheet_name
        
        # Filter out irrelevant pages (Define your own filtering condition if needed)
        if df['Cache Size'].notna().sum() == 0:
            continue
        
        # Append to the consolidated list
        consolidated_data.append(df)
    
    # Combine all data
    consolidated_df = pd.concat(consolidated_data, ignore_index=True)
    
    # Save to a CSV file
    consolidated_df.to_csv(output_path, index=False)
    print(f"Consolidated data saved to {output_path}")

# Example usage
consolidate_cache_data('Simulation_Results 2.xlsx', 'consolidated_cache_data.csv')
