#!/bin/bash
#SBATCH --job-name=lacam_exp_asp
#SBATCH --partition=kr-def
#SBATCH --account=default
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=4
#SBATCH --exclusive
#SBATCH --time=12:00:00
#SBATCH --array=0-42
#SBATCH --output=~/slurm/%x-%a-%j.out
#SBATCH --error=~/slurm/%x-%a-%j.err

# Make julia available (juliaup / manual PATH set in .bashrc)
source ~/.bashrc

# Ensure the slurm log directory exists (must exist before sbatch submission)
mkdir -p /home/$USER/slurm

# Clingo runtime library via conda
source ~/miniconda3/bin/activate
conda activate clingo

cd ~/asp-lacam

CONFIG_DIR=scripts/config/exp_asp
COMMON=$CONFIG_DIR/common.yaml

VARIANTS=(
  pibt
  asp-heu-pibt
  asp-heu-pibt-swap-pibt
  asp-heu-pibt-swap-shortest
  asp-heu-sum
  asp-heu-sum-swap-pibt
  asp-heu-sum-swap-shortest
  asp-opt-pibt
  asp-opt-pibt-swap-pibt
  asp-opt-pibt-swap-shortest
  asp-opt-sum
  asp-opt-sum-swap-pibt
  asp-opt-sum-swap-shortest
  asp-heu-sum-random
  asp-heu-sum-static
  asp-heu-sum-swap-pibt-random
  asp-heu-sum-swap-pibt-static
  asp-heu-sum-swap-shortest-random
  asp-heu-sum-swap-shortest-static
  asp-heu-pibt-reuse
  asp-heu-pibt-swap-pibt-reuse
  asp-heu-pibt-swap-shortest-reuse
  asp-heu-sum-reuse
  asp-heu-sum-swap-pibt-reuse
  asp-heu-sum-swap-shortest-reuse
  asp-opt-pibt-reuse
  asp-opt-pibt-swap-pibt-reuse
  asp-opt-pibt-swap-shortest-reuse
  asp-opt-sum-reuse
  asp-opt-sum-swap-pibt-reuse
  asp-opt-sum-swap-shortest-reuse
  asp-heu-pibt-reuse-static
  asp-heu-pibt-swap-pibt-reuse-static
  asp-heu-pibt-swap-shortest-reuse-static
  asp-heu-sum-reuse-static
  asp-heu-sum-swap-pibt-reuse-static
  asp-heu-sum-swap-shortest-reuse-static
  asp-opt-pibt-reuse-static
  asp-opt-pibt-swap-pibt-reuse-static
  asp-opt-pibt-swap-shortest-reuse-static
  asp-opt-sum-reuse-static
  asp-opt-sum-swap-pibt-reuse-static
  asp-opt-sum-swap-shortest-reuse-static
)

VARIANT=${VARIANTS[$SLURM_ARRAY_TASK_ID]}
echo "=== Running variant: $VARIANT ==="

srun julia --project=scripts --threads="$SLURM_CPUS_PER_TASK" -e "
  include(\"scripts/eval.jl\")
  main(\"$COMMON\", \"$CONFIG_DIR/$VARIANT.yaml\")
"
