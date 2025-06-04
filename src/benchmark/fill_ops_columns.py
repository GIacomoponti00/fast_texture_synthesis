
import pandas as pd

# Load the CSV
df = pd.read_csv("benchmark_results.csv")

# Example: Fill IOPs, FLOPs, Conversions using custom formulas
# You can customize these per version using if-statements or masks
for i, row in df.iterrows():
    size = row["size"]
    size4 = size**4
    version = row["version"]

    # Replace these with your actual formulas
    IOPs = 0  # e.g., 527 * size**4
    FLOPs = 0  # e.g., 157 * size**4
    Conversions = 0  # e.g., 104.5 * size**4

    if (version == "v1" or version == "v2"):
        IOPs = ((15.0/8.0) * (size4) * 1253) + ((size4/16.0) * 963)
        FLOPs = ((15.0/8.0) * (size4) * 441) + ((size4/16.0) * 360)
        Conversions = ((15.0/8.0) * (size4) * 294) + ((size4/16.0) * 280)
    elif (version == "v3" or version == "v4" or version == "v5"):
        IOPs = ((15.0/8.0) * (size4) * 718) + ((size4/16.0) * 563)
        FLOPs = ((15.0/8.0) * (size4) * 441) + ((size4/16.0) * 360)
        Conversions = ((15.0/8.0) * (size4) * 294) + ((size4/16.0) * 280)
    else: 
        IOPs = ((15.0/8.0) * (size4) * 718) + ((size4/16.0) * 563)
        #DO THESE STAY THE SAME FOR AVX COMPUTATIONS?
        FLOPs = ((15.0/8.0) * (size4) * 441) + ((size4/16.0) * 360)
        Conversions = ((15.0/8.0) * (size4) * 294) + ((size4/16.0) * 280)


    df.at[i, "IOPs"] = IOPs
    df.at[i, "FLOPs"] = FLOPs
    df.at[i, "Conversions"] = Conversions
    df.at[i, "Total"] = IOPs + FLOPs + Conversions

# Save the updated CSV
df.to_csv("benchmark_results_filled.csv", index=False)
print("Saved to benchmark_results_filled.csv")
