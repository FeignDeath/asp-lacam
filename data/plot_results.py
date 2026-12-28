"""Plot solver comparison over number of agents, split into sections.

Reads all exp/*/result.csv files and writes one 2x4 PNG per section:
top row = random-32-32-20, bottom row = ost003d.
Columns: success ratio | sum of costs | grounding time | solving time.

Sections:
  1 basics : pibt, just heu, just opt, heu-sum, opt-sum
  2 opt    : all opt approaches (swap handling comparison)
  3 heu    : all heu approaches (swap handling comparison)
  4        : heu-sum + heu-sum-swap-shortest, each with static/random on top
  5 reuse  : heu-pibt/heu-sum/opt-pibt/opt-sum vs their -reuse counterparts
  6        : heu-sum vs its reuse variants

Approaches with static, random, or reuse flags are excluded in sections 1-4;
section 4 adds static/random on top of the base heu-sum approaches,
section 5 compares the reuse variants with their non-reuse counterparts.
"""

import glob

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import pandas as pd
from matplotlib.lines import Line2D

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

# fixed solver -> color mapping so colors are consistent across all sections
SOLVERS = sorted(df["solver"].unique())
COLORS = dict(zip(SOLVERS, plt.cm.tab10.colors * (len(SOLVERS) // 10 + 1)))

METRICS = [
    # success ratio over ALL runs (crashed = 0)
    ("success ratio", df.groupby(["solver", "map", "num_agents"])["solved"].mean()),
    # cost / times only over solved runs -> lines stop where the solver failed
    (
        "sum of costs (solved only)",
        solved.groupby(["solver", "map", "num_agents"])["soc"].mean(),
    ),
    (
        "grounding time per ASP call [ms]",
        timed.groupby(["solver", "map", "num_agents"])["grounding_per_call"].mean(),
    ),
    (
        "solving time per ASP call [ms]",
        timed.groupby(["solver", "map", "num_agents"])["solving_per_call"].mean(),
    ),
]


# --- sections ---------------------------------------------------------------
# each section: (output image, figure title, solvers to include)
def no_flags(solvers):
    return [
        s
        for s in solvers
        if "static" not in s and "random" not in s and "reuse" not in s
    ]


SECTIONS = [
    (
        "results_1_basics.png",
        "Basics: pibt vs heu/opt vs heu-sum/opt-sum",
        ["pibt", "asp-heu-pibt", "asp-opt-pibt", "asp-heu-sum", "asp-opt-sum"],
    ),
    (
        "results_2_opt.png",
        "All opt approaches (swap handling)",
        no_flags([s for s in SOLVERS if "-opt" in s]),
    ),
    (
        "results_3_heu.png",
        "All heu approaches (swap handling)",
        no_flags([s for s in SOLVERS if "-heu" in s]),
    ),
    (
        "results_4_heu_sum_flags.png",
        "heu-sum and heu-sum-swap-shortest + static/random variants",
        [
            "asp-heu-sum",
            "asp-heu-sum-swap-shortest",
            "asp-heu-sum-static",
            "asp-heu-sum-random",
            "asp-heu-sum-swap-shortest-static",
            "asp-heu-sum-swap-shortest-random",
        ],
    ),
    (
        "results_5_reuse.png",
        "Grounding reuse vs non-reuse",
        [
            "asp-heu-pibt",
            "asp-heu-pibt-reuse",
            "asp-heu-sum",
            "asp-heu-sum-reuse",
            "asp-opt-pibt",
            "asp-opt-pibt-reuse",
            "asp-opt-sum",
            "asp-opt-sum-reuse",
        ],
    ),
    (
        "results_6_heu_sum_reuse.png",
        "heu-sum vs its reuse variants",
        [
            "asp-heu-sum",
            "asp-heu-sum-reuse",
            "asp-heu-sum-swap-pibt-reuse",
            "asp-heu-sum-swap-shortest-reuse",
        ],
    ),
]


def plot_section(out_pdf, suptitle, solvers):
    fig, axes = plt.subplots(2, 4, figsize=(20, 8), sharex="col")
    for row, m in enumerate(MAPS):
        for col, (title, series) in enumerate(METRICS):
            ax = axes[row, col]
            sub = series.xs(m, level="map")
            present = set(sub.index.get_level_values("solver"))
            for solver in solvers:
                if solver not in present:
                    continue
                g = sub.xs(solver, level="solver").sort_index()
                ax.plot(
                    g.index,
                    g.values,
                    marker="o",
                    ms=3,
                    lw=1.2,
                    color=COLORS[solver],
                    label=solver,
                )
            if row == 1:
                ax.set_xlabel("num_agents")
            if col == 0:
                ax.set_ylabel(f"{m}\n{title}")
            else:
                ax.set_title(title, fontsize=10)
            ax.grid(alpha=0.3)
            if row == 0 and col == 0:
                ax.set_title(title, fontsize=10)

    handles = [
        Line2D([0], [0], color=COLORS[s], lw=1.2, marker="o", ms=3, label=s)
        for s in solvers
    ]
    fig.legend(
        handles=handles,
        loc="upper right",
        fontsize=8,
        ncol=2,
        bbox_to_anchor=(1.0, 1.02),
    )
    fig.suptitle(suptitle, y=1.04)
    fig.tight_layout()
    fig.savefig(out_pdf, bbox_inches="tight", dpi=150)
    plt.close(fig)
    print(f"wrote {out_pdf}")


for out_pdf, suptitle, solvers in SECTIONS:
    plot_section(out_pdf, suptitle, solvers)
