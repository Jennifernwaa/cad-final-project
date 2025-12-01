# parse_result.py
# Single-file script to parse gem5 stats.txt files and generate CSV summary.

# Provides file system operations for checking paths and reading files.
import os
# Provides CSV writing functionality for structured output.
import csv

# --- Configuration ---

# List of workload names to process.
# Must match the folder names inside m5out directory.
workloads = [
    "matrix_multiplication", 
    "quicksort", 
    "breadth_first_search", 
    "streaming"
]

# List of cache replacement policies to process.
policies = ["LRU", "FIFO", "Random", "RRIP"]

# Output CSV filename for consolidated results.
output_file = "final_results.csv"

# Mapping of CSV column names to gem5 stats.txt keys.
# Maps friendly names for CSV output to actual stat keys in gem5 output files.
stat_map = {
    "IPC": "system.cpu.ipc",
    "L2_Miss_Rate": "system.l2cache.overallMissRate::total",
    "Avg_Latency_ns": "system.l2cache.overallAvgMissLatency::total",
    "Exec_Time_sec": "simSeconds",
    "L1_Hits": "system.cpu.dcache.overallHits::total",
    "L2_Hits": "system.l2cache.overallHits::total"
}

# --- Parsing Logic ---

# Scan stats.txt file and return the value for the given key.
# Returns "0" if file is missing or key is not found; returns "Error" on read failure.
def get_stat_value(filepath, search_key):
    # Check if the stats file exists.
    if not os.path.exists(filepath):
        # Return "0" if file is missing, indicating simulation may have failed.
        return "0"

    try:
        # Open stats file for reading.
        with open(filepath, 'r') as f:
            # Scan each line in the file.
            for line in f:
                # Check if line starts with the search key.
                # gem5 stats lines format: "system.cpu.ipc    1.24555   # comment"
                if line.startswith(search_key):
                    # Split line into parts separated by whitespace.
                    parts = line.split()
                    # Ensure line has at least key and value.
                    if len(parts) >= 2:
                        # Return the value which is the second item.
                        return parts[1]
    except Exception as e:
        # Return "Error" if file reading fails.
        return "Error"
    
    # Return "0" if key was not found in file.
    return "0"

# Print processing information.
print(f"--- Processing 16 Simulations ---")
print(f"Looking for data in: {os.getcwd()}/m5out/")

# Open CSV file for writing results.
with open(output_file, 'w', newline='') as csvfile:
    # Create CSV headers by combining fixed columns with stat names and calculated columns.
    headers = ["Workload", "Policy"] + list(stat_map.keys()) + ["L1_Hit_Percent", "L2_Hit_Percent"]
    # Create CSV writer object.
    writer = csv.writer(csvfile)
    # Write header row to CSV.
    writer.writerow(headers)

    # Iterate over all workloads.
    for w in workloads:
        # Iterate over all policies for each workload.
        for p in policies:
            # Construct path to stats.txt file: m5out/WORKLOAD/POLICY/stats.txt
            stats_path = os.path.join("m5out", w, p, "stats.txt")
            
            # Initialize row with workload name and policy name.
            row = [w, p]
            
            # Dictionary to store extracted stat values for later calculations.
            raw_data = {}
            # Extract each stat from the stats.txt file.
            for friendly_name, gem5_key in stat_map.items():
                # Get stat value from file.
                val = get_stat_value(stats_path, gem5_key)
                # Store in dictionary for later use.
                raw_data[friendly_name] = val
                # Append to CSV row.
                row.append(val)

            # Calculate hit distribution percentages.
            try:
                # Convert L1 hits to float for calculation.
                l1 = float(raw_data["L1_Hits"])
                # Convert L2 hits to float for calculation.
                l2 = float(raw_data["L2_Hits"])
                # Calculate total hits.
                total = l1 + l2
                # Check if total is non-zero to avoid division by zero.
                if total > 0:
                    # Calculate L1 hit percentage.
                    l1_pct = f"{(l1/total)*100:.2f}%"
                    # Calculate L2 hit percentage.
                    l2_pct = f"{(l2/total)*100:.2f}%"
                else:
                    # Set to 0% if no hits recorded.
                    l1_pct = "0%"
                    l2_pct = "0%"
            except ValueError:
                # Set to error if conversion fails.
                l1_pct = "Err"
                l2_pct = "Err"

            # Append calculated percentages to row.
            row.append(l1_pct)
            row.append(l2_pct)
            
            # Write row to CSV file.
            writer.writerow(row)
            # Print progress message.
            print(f"Extracted: {w} / {p}")

# Print completion information.
print(f"------------------------------------------")
print(f"Done! Data saved to: {output_file}")