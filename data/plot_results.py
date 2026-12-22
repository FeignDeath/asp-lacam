"""Plot solver comparison over number of agents.

Reads all exp/*/result.csv files and writes a 2x4 PDF:
top row = random-32-32-20, bottom row = ost003d.
Columns: success ratio | sum of costs | grounding time | solving time.
"""
import glob

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import pandas as pd

# --- load and clean -------------------------------------------------------
df = pd.concat(
    (pd.read_csv(f) for f in sorted(glob.glob("exp/*/result.csv"))),
    ignore_index=True,
)
# a run "happened" only if it produced ASP output; crashed runs (comp_time==0)
# count as failed, and zero ASP times are never plotted as time points
df["map"] = df["map_name"].str.replace(".map", "", regex=False)
df["grounding_time"] = df["asp_total_time"] - df["asp_solving_time"]

MAPS = ["random-32-32-20", "ost003d"]  # top row, bottom row
solved = df[df["solved"] == 1]
timed = solved[solved["asp_total_time"] > 0].copy()  # ASP solvers only
timed = timed[timed["asp_calls"] > 0]  # avoid division by zero
timed["grounding_per_call"] = timed["grounding_time"] / timed["asp_calls"] * 1000  # ms
timed["solving_per_call"] = timed["asp_solving_time"] / timed["asp_calls"] * 1000  # ms

# fixed solver -> color mapping so colors are consistent across all subplots
SOLVERS = sorted(df["solver"].unique())
COLORS = dict(zip(SOLVERS, plt.cm.tab10.colors * (len(SOLVERS) // 10 + 1)))

METRICS = [
    # success ratio over ALL runs (crashed = 0)
    ("success ratio", df.groupby(["solver", "map", "num_agents"])["solved"].mean()),
    # cost / times only over solved runs -> lines stop where the solver failed
    ("sum of costs (solved only)",
     solved.groupby(["solver", "map", "num_agents"])["soc"].mean()),
    ("grounding time per ASP call [ms]",
     timed.groupby(["solver", "map", "num_agents"])["grounding_per_call"].mean()),
    ("solving time per ASP call [ms]",
     timed.groupby(["solver", "map", "num_agents"])["solving_per_call"].mean()),
]

# --- plot -----------------------------------------------------------------
fig, axes = plt.subplots(2, 4, figsize=(20, 8), sharex="col")
for row, m in enumerate(MAPS):
    for col, (title, series) in enumerate(METRICS):
        ax = axes[row, col]
        sub = series.xs(m, level="map")
        for solver, g in sub.groupby(level="solver"):
            g = g.droplevel("solver").sort_index()
            ax.plot(g.index, g.values, marker="o", ms=3, lw=1.2,
                    color=COLORS[solver], label=solver)
        if row == 1:
            ax.set_xlabel("num_agents")
        if col == 0:
            ax.set_ylabel(f"{m}\n{title}")
        else:
            ax.set_title(title, fontsize=10)
        ax.grid(alpha=0.3)
        if row == 0 and col == 0:
            ax.set_title(title, fontsize=10)

from matplotlib.lines import Line2D
handles = [Line2D([0], [0], color=COLORS[s], lw=1.2, marker="o", ms=3, label=s)
           for s in SOLVERS]
fig.legend(handles=handles, loc="upper right", fontsize=8, ncol=2,
           bbox_to_anchor=(1.0, 1.02))
fig.suptitle("Solver comparison over number of agents", y=1.04)
fig.tight_layout()
fig.savefig("results.pdf", bbox_inches="tight")
print("wrote results.pdf")
