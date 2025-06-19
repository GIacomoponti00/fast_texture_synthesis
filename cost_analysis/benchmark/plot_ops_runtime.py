import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns

df = pd.read_csv("merged_bench_results.csv")
sns.set_theme(style="white")
plt.figure(figsize=(10, 6))
ax = sns.lineplot(data=df, x="size", y="seconds", hue="version", marker="o")
for spine in ax.spines.values():
    spine.set_color("white")
    
plt.legend().remove()


label_offsets = {
    "v6_64x": {"x_offset": -60, "y_offset": 50},
    "v6_32x": {"x_offset": 10, "y_offset": 80},
    "v6_16x": {"x_offset": -100, "y_offset": -170}, 
    "v6_8x_bad":{"x_offset": -50, "y_offset": 0},  
    "v6_8x":{"x_offset": -45, "y_offset": -100},
    "v5": {"x_offset": -100, "y_offset": -270}, 
    "v3": {"x_offset": -150, "y_offset": -205},
    "v2": {"x_offset": -100, "y_offset": -200},
    "v1": {"x_offset": -100, "y_offset": -200},
}

version_display_names = {
    "v6_64x":"v6_64x",
    "v6_32x":"v6_32x",
    "v6_16x": "v6_16x",
    "v6_8x_bad":"v6(bad)",
    "v6_8x":"v6_8x",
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

plt.suptitle("Runtime [s] vs. input size", fontfamily='Calibri', fontsize=16, fontweight='bold', x=0.17, y=0.95)
plt.title("Intel Core i7-13700H, 2.4GHz", fontfamily='Calibri', fontsize=12, x=0.075)

plt.gca().patch.set_facecolor("#f0f0f0")  
plt.grid(axis='y', linewidth=2, color="white")

plt.xlabel("Output Size (pixels)",fontfamily='Calibri', fontsize=14)
plt.ylabel("Runtime (s)",fontfamily='Calibri', fontsize=14)  
plt.tight_layout()
plt.show()