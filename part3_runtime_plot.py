import time
import random
import statistics
import csv
from pathlib import Path
import matplotlib
matplotlib.use('Agg')  # non-interactive backend (safe anywhere)
import matplotlib.pyplot as plt

# ---------- Configuration ----------
SIZES = [500, 1500, 2500]   # array sizes n
TRIALS = 400                 # more trials -> smoother averages
RANDOM_SEED = 42
random.seed(RANDOM_SEED)

# ---------- In-place reversal (two-pointer swap) ----------
def reverse_in_place(a):
    i, j = 0, len(a) - 1
    while i < j:
        a[i], a[j] = a[j], a[i]
        i += 1
        j -= 1

# ---------- Measure ----------
rows = []
for n in SIZES:
    times_ms = []
    for _ in range(TRIALS):
        arr = [random.randint(-10**9, 10**9) for _ in range(n)]
        t0 = time.perf_counter_ns()
        reverse_in_place(arr)
        t1 = time.perf_counter_ns()
        times_ms.append((t1 - t0) / 1_000_000)  # milliseconds
    rows.append({
        'n': n,
        'avg_ms': statistics.mean(times_ms),
        'stdev_ms': statistics.pstdev(times_ms),
        'min_ms': min(times_ms),
        'max_ms': max(times_ms),
        'trials': TRIALS
    })

# ---------- Save CSV ----------
csv_path = Path('inplace_reverse_runtime_python.csv')
with csv_path.open('w', newline='') as f:
    w = csv.DictWriter(f, fieldnames=['n','avg_ms','stdev_ms','min_ms','max_ms','trials'])
    w.writeheader()
    for r in rows:
        w.writerow(r)

# ---------- Plot ----------
fig, ax = plt.subplots(figsize=(8,5))
ns = [r['n'] for r in rows]
avg = [r['avg_ms'] for r in rows]
stdev = [r['stdev_ms'] for r in rows]
ax.errorbar(ns, avg, yerr=stdev, fmt='o-', capsize=6, color='#1f77b4', label='Average runtime (±σ)')
ax.set_title('In-place array reversal: runtime vs n (Python)')
ax.set_xlabel('Array size n (ints)')
ax.set_ylabel('Runtime (ms)')
ax.grid(True, linestyle='--', alpha=0.5)
ax.legend()
plt.tight_layout()
png_path = Path('inplace_reverse_runtime_python.png')
plt.savefig(png_path)

print(f'Wrote {csv_path} and {png_path}')
for r in rows:
    print(f"n={r['n']}: avg={r['avg_ms']:.3f} ms, stdev={r['stdev_ms']:.3f} ms, "
          f"min={r['min_ms']:.3f} ms, max={r['max_ms']:.3f} ms (trials={r['trials']})")
