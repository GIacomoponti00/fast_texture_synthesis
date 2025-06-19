import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns
import matplotlib.ticker as ticker

sns.set_theme(style="white") 

df = pd.read_csv("merged_bench_results.csv")
df = df.dropna(subset=["Total", "seconds"])
df["OPs_per_second"] = df["Total"] / df["seconds"]

plt.figure(figsize=(10, 6))
ax = sns.lineplot(data=df, x="size", y="OPs_per_second", hue="version", marker="o")

ax.yaxis.set_major_formatter(ticker.FuncFormatter(lambda x, pos: f'{x / 1e9:.0f}'))

for spine in ax.spines.values():
    spine.set_color("white")

plt.legend().remove()

label_offsets = {
    "v6_64x": {"x_offset": -140, "y_offset": 0.15e9 },
    "v6_32x": {"x_offset": -200, "y_offset": -0.26e9},
    "v6_16x": {"x_offset": -200, "y_offset": 0.15e9}, 
    "v6_8x_bad":{"x_offset": -200, "y_offset": 0.19e9}, 
    "v6_8x":{"x_offset": -200, "y_offset": 0.15e9}, 
    "v5": {"x_offset": -300, "y_offset": 0.25e9}, 
    "v3": {"x_offset": -450, "y_offset": -0.25e9},
    "v2": {"x_offset": -600, "y_offset": 0.25e9},
    "v1": {"x_offset": -800, "y_offset": -0.25e9},
}

version_display_names = {
    "v6_64x":"v6_x64",
    "v6_32x":"v6_x32",
    "v6_16x": "v6_x16",
    "v6_8x_bad":"v6 bad conversion",
    "v6_8x":"v6_x8",
    "v5": "v5",
    "v4": "",
    "v3": "v3-v4",
    "v2": "v2",
    "v1": "baseline (v1)"
}

for line, name in zip(ax.lines, df['version'].unique()):
    x = line.get_xdata()[-1]  
    y = line.get_ydata()[-1]
    
    offsets = label_offsets.get(name, {"x_offset": 0, "y_offset": 0})
    plt.text(
        x + offsets["x_offset"],
        y + offsets["y_offset"],
        version_display_names[name],  
        color=line.get_color(),
        fontsize=12,
        fontfamily='Calibri',
        fontweight='bold',
        style='italic',
        va='center',
        ha='center'
    )



plt.suptitle("Performance [GOPs/s] vs. input size", fontfamily='Calibri', fontsize=16, fontweight='bold', x=0.21, y=0.95)
plt.title("Intel Core i7-13700H, 2.4GHz", fontfamily='Calibri', fontsize=12, x=0.087)

plt.gca().patch.set_facecolor("#f0f0f0")
plt.grid(axis='y', linewidth=2, color="white")

plt.xlabel("Output Size (pixels)", fontfamily='Calibri', fontsize=14)
plt.ylabel("Performance (GOPs/s)", fontfamily='Calibri', fontsize=14)

plt.ylim(bottom=0, top=13e9)

plt.tight_layout()
plt.show()
