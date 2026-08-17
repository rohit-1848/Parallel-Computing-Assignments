import matplotlib.pyplot as plt
import numpy as np

# Data structure to hold times: results[nx][P] = list of 5 time values
results = {}

with open('timing_data.txt', 'r') as f:
    for line in f:
        line = line.strip()
        if not line:
            continue
        parts = line.split()
        if len(parts) >= 4:
            try:
                P = int(parts[0])
                nx = int(parts[1])
                time_val = float(parts[3])
                
                if nx not in results:
                    results[nx] = {}
                if P not in results[nx]:
                    results[nx][P] = []
                results[nx][P].append(time_val)
            except ValueError:
                pass

fig, ax = plt.subplots(figsize=(10, 6))

colors = {120: 'blue', 240: 'red'}
labels_added = []

for nx, data_by_p in results.items():
    P_vals = sorted(list(data_by_p.keys()))
    plot_data = [data_by_p[P] for P in P_vals]
    
    # Adding a slight offset to separate the 120 and 240 boxes visually
    offset = -2 if nx == 120 else 2
    positions = [P + offset for P in P_vals]
    
    bp = ax.boxplot(plot_data, positions=positions, widths=3, patch_artist=True)
    
    for patch in bp['boxes']:
        patch.set_facecolor(colors[nx])
        patch.set_alpha(0.6)
        
    for median in bp['medians']:
        median.set_color('black')
        median.set_linewidth(1.5)
        
    ax.plot([], [], color=colors[nx], label=f'Data Size {nx}^3', marker='s', linestyle='')

ax.set_xticks(sorted(list(set(P for nx in results for P in results[nx]))))
ax.set_xticklabels(sorted(list(set(P for nx in results for P in results[nx]))))
ax.set_xlabel('Number of Processes (P)')
ax.set_ylabel('Execution Time (seconds)')
ax.set_title('MPI 3D d-Point Stencil Execution Time Scaling')
ax.legend()
plt.grid(True, linestyle='--', alpha=0.7)
plt.savefig('plot.png', dpi=300)
print('Saved plot.png successfully.')
