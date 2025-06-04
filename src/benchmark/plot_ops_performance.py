
import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns

# Load the CSV file
df = pd.read_csv("benchmark_results_filled.csv")

# Drop rows with missing total OPs or seconds
df = df.dropna(subset=["Total", "seconds"])

# Compute OPs per second
df["OPs_per_second"] = df["Total"] / df["seconds"]

# Plot
plt.figure(figsize=(10, 6))
sns.lineplot(data=df, x="size", y="OPs_per_second", hue="version", marker="o")

plt.title("Performance: Total OPs per Second vs Output Size")
plt.xlabel("Output Size (pixels)")
plt.ylabel("OPs per Second")
plt.grid(True)
plt.tight_layout()
plt.show()
