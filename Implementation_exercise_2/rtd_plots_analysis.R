# ============================================================
#  Run-Time Distribution (RTD) Analysis
#  Instances: N-be75eec and N-be75np
#  Algorithms: GRASP vs ACO | 25 repetitions
#  Base R only
# Usage in R GIU: 
# source("C:\\Users\\benja\\OneDrive\\Bureaublad\\vub\\master_ai\\semester_2\\heuristic\\task 2\\Implementation_exercise_2\\Implementation_exercise_2\\rtd_plots_analysis.R", echo = FALSE)
# ============================================================

setwd("C:\\Users\\benja\\OneDrive\\Bureaublad\\vub\\master_ai\\semester_2\\heuristic\\task 2\\Implementation_exercise_2\\x64\\Debug")

# ── 1. Load data ─────────────────────────────────────────────
eec <- read.csv(paste0("rtd_results", "\\N-be75eec_150-rtd.csv"), na.strings = "NA")
np  <- read.csv(paste0("rtd_results", "\\N-be75np_150-rtd.csv"),  na.strings = "NA")

eec$instance <- "N-be75eec"
np$instance  <- "N-be75np"

rtd <- rbind(eec, np)

# ── 2. Derived metrics ────────────────────────────────────────
rtd$gap_pct        <- (rtd$target_cost - rtd$cost) / rtd$target_cost * 100
rtd$reached_target <- rtd$cost <= rtd$target_cost
rtd$group          <- paste(rtd$instance, rtd$algorithm, sep = " | ")

# ── 3. Summary table ─────────────────────────────────────────
instances  <- unique(rtd$instance)
algorithms <- unique(rtd$algorithm)

summary_rows <- list()
for (inst in instances) {
  for (algo in algorithms) {
    sub <- rtd[rtd$instance == inst & rtd$algorithm == algo, ]
    summary_rows[[length(summary_rows) + 1]] <- data.frame(
      instance      = inst,
      algorithm     = algo,
      n_reps        = nrow(sub),
      target_cost   = sub$target_cost[1],
      mean_cost     = round(mean(sub$cost), 1),
      sd_cost       = round(sd(sub$cost), 1),
      min_cost      = min(sub$cost),
      median_cost   = median(sub$cost),
      max_cost      = max(sub$cost),
      mean_gap_pct  = round(mean(sub$gap_pct), 4),
      sd_gap_pct    = round(sd(sub$gap_pct), 4),
      best_gap_pct  = round(min(sub$gap_pct), 4),
      pct_reached   = round(mean(sub$reached_target) * 100, 1)
    )
  }
}
summary_tbl <- do.call(rbind, summary_rows)

cat("\n========== RTD Summary ==========\n\n")
print(summary_tbl, row.names = FALSE)

# ── 4. Wilcoxon rank-sum tests ───────────────────────────────
cat("\n\n========== Wilcoxon Tests (cost: GRASP vs ACO) ==========\n\n")

for (inst in instances) {
  sub   <- rtd[rtd$instance == inst, ]
  grasp <- sub$cost[sub$algorithm == "GRASP"]
  aco   <- sub$cost[sub$algorithm == "ACO"]
  wt    <- wilcox.test(grasp, aco, exact = FALSE)
  sig   <- ifelse(wt$p.value < 0.05, "(significant)", "(not significant)")
  cat(sprintf("Instance: %s\n  W = %.0f,  p-value = %.4f  %s\n\n",
              inst, wt$statistic, wt$p.value, sig))
}

# ── 5. Plots ─────────────────────────────────────────────────
col_grasp <- "#2166AC"
col_aco   <- "#D6604D"
col_alpha <- function(col, alpha) adjustcolor(col, alpha.f = alpha)
algo_color <- function(algo) ifelse(algo == "GRASP", col_grasp, col_aco)

png("rtd_plots.png", width = 1400, height = 1000, res = 110)
layout(matrix(c(1, 2, 3, 4), nrow = 2, byrow = TRUE))
par(oma = c(0, 0, 3, 0))

## ── Plot 2: Mean gap +/- 1 SD bar chart ─────────────────────
par(mar = c(5, 6, 4, 2))

group_order <- as.vector(outer(instances, algorithms, paste, sep = " | "))
means <- sapply(group_order, function(g) mean(rtd$gap_pct[rtd$group == g]))
sds   <- sapply(group_order, function(g) sd(rtd$gap_pct[rtd$group == g]))

bar_cols <- rep(c(col_grasp, col_aco), length(instances))
bar_pos  <- barplot(means,
                    col       = col_alpha(bar_cols, 0.8),
                    border    = bar_cols,
                    names.arg = rep("", length(means)),
                    ylab      = "Mean Gap to Target (%)",
                    main      = "Mean Gap-to-Target (%) +/- 1 SD",
                    ylim      = c(0, max(means + sds) * 1.15),
                    las       = 1,
                    cex.lab   = 1.1)

arrows(bar_pos, means - sds, bar_pos, means + sds,
       angle = 90, code = 3, length = 0.07, lwd = 1.8, col = "black")

grp_at <- tapply(bar_pos, rep(seq_along(instances), each = length(algorithms)), mean)
mtext(instances, side = 1, at = grp_at, line = 3, font = 2, cex = 0.85)
mtext(rep(algorithms, length(instances)), side = 1,
      at = bar_pos, line = 1.5, cex = 0.8)

legend("topright",
       legend = algorithms,
       fill   = col_alpha(c(col_grasp, col_aco), 0.8),
       border = c(col_grasp, col_aco),
       bty    = "n", cex = 0.85)

## ── Plot 3: Density of gap_pct ───────────────────────────────
par(mar = c(5, 6, 4, 2))

xlim     <- range(rtd$gap_pct) + c(-0.05, 0.05)
ylim_max <- 0
dens_list <- list()

for (inst in instances) {
  for (algo in algorithms) {
    vals <- rtd$gap_pct[rtd$instance == inst & rtd$algorithm == algo]
    d    <- density(vals, bw = "SJ")
    key  <- paste(inst, algo)
    dens_list[[key]] <- list(d = d, inst = inst, algo = algo)
    ylim_max <- max(ylim_max, d$y)
  }
}

plot(NA, xlim = xlim, ylim = c(0, ylim_max * 1.1),
     xlab = "Gap to Target (%)", ylab = "Density",
     main = "Density of Gap-to-Target (%)",
     las  = 1, cex.lab = 1.1)

lty_inst <- setNames(c(1, 2), instances)

for (key in names(dens_list)) {
  item <- dens_list[[key]]
  polygon(c(item$d$x, rev(item$d$x)),
          c(item$d$y, rep(0, length(item$d$y))),
          col    = col_alpha(algo_color(item$algo), 0.18),
          border = NA)
  lines(item$d$x, item$d$y,
        col = algo_color(item$algo),
        lty = lty_inst[item$inst],
        lwd = 2)
}

for (inst in instances) {
  for (algo in algorithms) {
    vals <- rtd$gap_pct[rtd$instance == inst & rtd$algorithm == algo]
    rug(vals, col = col_alpha(algo_color(algo), 0.5), ticksize = 0.03)
  }
}

legend("topright",
       legend = c("GRASP", "ACO",
                  paste("-", instances[1]),
                  paste("--", instances[2])),
       col    = c(col_grasp, col_aco, "black", "black"),
       lty    = c(1, 1, 1, 2),
       lwd    = c(3, 3, 1, 1),
       bty    = "n", cex = 0.82)

## ── Plot 4: Empirical CDF of gap_pct ────────────────────────
par(mar = c(5, 6, 4, 2))

plot(NA, xlim = xlim, ylim = c(0, 1),
     xlab = "Gap to Target (%)",
     ylab = "P(gap <= x)",
     main = "Empirical CDF of Gap-to-Target",
     las  = 1, cex.lab = 1.1)

abline(h = seq(0, 1, 0.25), col = "grey85")
abline(v = seq(floor(xlim[1] * 10) / 10,
               ceiling(xlim[2] * 10) / 10, 0.1),
       col = "grey85")

for (inst in instances) {
  for (algo in algorithms) {
    vals  <- sort(rtd$gap_pct[rtd$instance == inst & rtd$algorithm == algo])
    n     <- length(vals)
    cdf_y <- seq_len(n) / n
    sx    <- c(vals[1], vals)
    sy    <- c(0, cdf_y)
    lines(sx, sy,
          col = algo_color(algo),
          lty = lty_inst[inst],
          lwd = 2, type = "s")
    points(vals, cdf_y,
           col = col_alpha(algo_color(algo), 0.55),
           pch = 16, cex = 0.55)
  }
}

legend("bottomright",
       legend = c("GRASP", "ACO",
                  paste("-", instances[1]),
                  paste("--", instances[2])),
       col    = c(col_grasp, col_aco, "black", "black"),
       lty    = c(1, 1, 1, 2),
       lwd    = c(3, 3, 1, 1),
       bty    = "n", cex = 0.82)

# ── Overall title ─────────────────────────────────────────────
mtext("RTD Analysis - GRASP vs ACO  |  N-be75eec (EEC) & N-be75np (NP)",
      outer = TRUE, cex = 1.3, font = 2, line = 1)

dev.off()
cat("\nPlot saved to: rtd_plots.png\n")

# ── 6. Export summary table ──────────────────────────────────
write.csv(summary_tbl, "rtd_summary.csv", row.names = FALSE)
cat("Summary saved to: rtd_summary.csv\n")