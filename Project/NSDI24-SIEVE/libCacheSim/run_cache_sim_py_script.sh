#!/bin/bash

# Define the directory containing trace files
TRACE_DIR="../mydata"
# Define the Python script to run
PYTHON_SCRIPT="test_eviction_policy.py"

# Check if the directory exists
if [ ! -d "$TRACE_DIR" ]; then
    echo "Error: Directory $TRACE_DIR does not exist."
    exit 1
fi

# Count total number of files for progress reporting
TOTAL_FILES=$(find "$TRACE_DIR" -type f -name "*.zst" | wc -l)
if [ "$TOTAL_FILES" -eq 0 ]; then
    echo "No .zst files found in $TRACE_DIR"
    exit 1
fi

echo "Found $TOTAL_FILES trace files to process"
echo "Starting simulations..."

# Initialize counter
COUNT=0

# Find all .zst files and run the Python script on each
find "$TRACE_DIR" -type f -name "*.zst" | while read -r trace_file; do
    COUNT=$((COUNT + 1))
    echo "[$COUNT/$TOTAL_FILES] Processing: $trace_file"
    
    # Run the Python script
    python3 "$PYTHON_SCRIPT" "$trace_file" --no-display
    
    # Check if the command succeeded
    if [ $? -eq 0 ]; then
        echo "✅ Successfully processed: $trace_file"
    else
        echo "❌ Error processing: $trace_file"
    fi
    
    echo "-------------------------------------"
done

echo "All simulations completed!"