# Expected CSV format (produced by main_sls.c):
# algorithm, cost, time_in_seconds, deviation_percentage

# Usage in R GUI:
# source("C:\\Users\\benja\\OneDrive\\Bureaublad\\vub\\master_ai\\semester_2\\heuristic\\task 2\\Implementation_exercise_2\\Implementation_exercise_2\\2_1_4_statistical_tests.R", echo = FALSE)

directory <- "C:\\Users\\benja\\OneDrive\\Bureaublad\\vub\\master_ai\\semester_2\\heuristic\\task 2\\Implementation_exercise_2\\x64\\Debug"

files <- list.files(paste0(directory, "\\sls_results"), pattern = "*-sls-result.csv$", full.names = TRUE)

data <- do.call(rbind, lapply(files, function(f) {
  df <- read.csv(f, stringsAsFactors = FALSE)
  df$instance <- gsub("*-sls-result.csv", "", basename(f))
  df
}))

data <- data[!is.na(data$deviation_percentage), ]
data$deviation_percentage <- as.numeric(data$deviation_percentage)
data$time_in_seconds <- as.numeric(data$time_in_seconds)

cat("Loaded", nrow(data), "rows covering",
  length(unique(data$instance)), "instances and",
  length(unique(data$algorithm)), "algorithms.\n\n")

# --- 1. Summary statistics per algorithm --------------------------------------
cat("=== Mean relative percentage deviation from best known (%) ===\n")
avg_dev <- aggregate(deviation_percentage ~ algorithm, data = data, FUN = mean)
avg_dev <- avg_dev[order(avg_dev$deviation_percentage), ]
print(avg_dev, row.names = FALSE)

cat("\n=== Standard deviation of percentage deviation per algorithm (%) ===\n")
sd_dev <- aggregate(deviation_percentage ~ algorithm, data = data, FUN = sd)
sd_dev <- sd_dev[order(sd_dev$deviation_percentage), ]
print(sd_dev, row.names = FALSE)

cat("\n=== Total computation time per algorithm (seconds) ===\n")
total_time <- aggregate(time_in_seconds ~ algorithm, data = data, FUN = sum)
total_time <- total_time[order(total_time$time_in_seconds), ]
print(total_time, row.names = FALSE)

# --- 2. Build deviation matrix (instances x algorithms) -----------------------
algorithms <- sort(unique(data$algorithm))
instances  <- sort(unique(data$instance))

# Matrix looks like:
#           AlgA   AlgB   AlgC
# inst1      NA     NA     NA
# inst2      NA     NA     NA
# inst3      NA     NA     NA
dev_matrix <- matrix(NA, nrow = length(instances), ncol = length(algorithms),
                     dimnames = list(instances, algorithms))

for (inst in instances) {
  for (alg in algorithms) {
    val <- data$deviation_percentage[data$instance == inst & data$algorithm == alg]
    if (length(val) == 1) 
      dev_matrix[inst, alg] <- val
  }
}

# Paired vectors for the two algorithms
x_grasp <- dev_matrix[, "GRASP"]
x_aco   <- dev_matrix[, "ACO"]
ok      <- complete.cases(x_grasp, x_aco)   # rows where both have data

cat("\nNumber of instances used in paired tests:", sum(ok), "\n")

# --- 3. Statistical tests -----------------------------------------------------

# --- 3a. Paired Student t-test ------------------------------------------------
# H0: mean difference in deviation_percentage between GRASP and ACO is 0
# H1: mean difference != 0  (two-sided)
# paired = TRUE because both algorithms are evaluated on the same instances.
ttest_res <- t.test(x_grasp[ok], x_aco[ok], paired = TRUE)

# --- 3b. Wilcoxon signed-rank test --------------------------------------------
# Non-parametric alternative; does not assume normality of the differences.
# H0: the distribution of differences is symmetric around 0
# H1: it is not
wilcox_res <- wilcox.test(x_grasp[ok], x_aco[ok], paired = TRUE, exact = FALSE)

alpha <- 0.05

# --- 3c. Conclusions ----------------------------------------------------------
cat("\n=== Statistical test conclusions (alpha =", alpha, ") ===\n\n")

# Determine which algorithm is better based on mean deviation
mean_grasp <- mean(x_grasp[ok])
mean_aco   <- mean(x_aco[ok])
better_alg <- ifelse(mean_grasp < mean_aco, "GRASP", "ACO")
worse_alg  <- ifelse(mean_grasp < mean_aco, "ACO",  "GRASP")

# --- Paired t-test conclusion ---
cat("Paired t-test:\n")
if (ttest_res$p.value < alpha) {
  cat(sprintf(
    "  There IS a statistically significant difference between GRASP and ACO\n"
  ))
  cat(sprintf(
    "  (p = %.4f < %.2f). %s performs significantly better, with a mean\n",
    ttest_res$p.value, alpha, better_alg
  ))
  cat(sprintf(
    "  deviation of %.4f%% vs %.4f%% for %s.\n",
    min(mean_grasp, mean_aco), max(mean_grasp, mean_aco), worse_alg
  ))
} else {
  cat(sprintf(
    "  There is NO statistically significant difference between GRASP and ACO\n"
  ))
  cat(sprintf(
    "  (p = %.4f >= %.2f). Both algorithms perform similarly on average\n",
    ttest_res$p.value, alpha
  ))
  cat(sprintf(
    "  (GRASP mean: %.4f%%, ACO mean: %.4f%%).\n",
    mean_grasp, mean_aco
  ))
}

# --- Wilcoxon conclusion ---
cat("\nWilcoxon signed-rank test:\n")
if (wilcox_res$p.value < alpha) {
  cat(sprintf(
    "  There IS a statistically significant difference between GRASP and ACO\n"
  ))
  cat(sprintf(
    "  (p = %.4f < %.2f). %s is consistently closer to the best-known\n",
    wilcox_res$p.value, alpha, better_alg
  ))
  cat(sprintf(
    "  solutions across instances.\n"
  ))
} else {
  cat(sprintf(
    "  There is NO statistically significant difference between GRASP and ACO\n"
  ))
  cat(sprintf(
    "  (p = %.4f >= %.2f). Neither algorithm dominates the other across\n",
    wilcox_res$p.value, alpha
  ))
  cat("  instances in a statistically meaningful way.\n")
}

# If the two tests disagree, flag it
if ((ttest_res$p.value < alpha) != (wilcox_res$p.value < alpha)) {
  cat("\n  Note: the t-test and Wilcoxon test disagree. This may indicate that\n")
  cat("  the differences are not normally distributed. The Wilcoxon result\n")
  cat("  (non-parametric) is generally more reliable in that case.\n")
}

# --- 3d. Full p-values (supporting detail) ------------------------------------
cat("\n=== Paired t-test full results ===\n")
print(ttest_res)

cat("\n=== Wilcoxon signed-rank test full results ===\n")
print(wilcox_res)

# --- 4. Correlation plot: GRASP vs ACO ----------------------------------------
corr_plot_file <- paste0(directory, "\\2_1_4_correlation_plot_analysis.pdf")

pdf(corr_plot_file, width = 7, height = 7)

axis_min <- min(c(x_grasp[ok], x_aco[ok]))
axis_max <- max(c(x_grasp[ok], x_aco[ok]))
padding  <- (axis_max - axis_min) * 0.05

plot(
  x_grasp[ok], x_aco[ok],
  xlim = c(axis_min - padding, axis_max + padding),
  ylim = c(axis_min - padding, axis_max + padding),
  xlab = "GRASP - Relative % Deviation from Best Known",
  ylab = "ACO - Relative % Deviation from Best Known",
  main = "Correlation Plot: GRASP vs ACO",
  pch  = 19,
  col  = "steelblue"
)

abline(a = 0, b = 1, col = "red", lty = 2, lwd = 1.5)

legend("topleft",
       legend = c("Instance", "Equal performance"),
       pch    = c(19, NA),
       lty    = c(NA, 2),
       col    = c("steelblue", "red"),
       lwd    = c(NA, 1.5),
       bty    = "n")

dev.off()
cat("\nCorrelation plot saved to", corr_plot_file, "\n")

# --- 5. Box plot of deviations ------------------------------------------------
box_plot_file <- paste0(directory, "\\2_1_4_deviation_boxplot_analysis.pdf")

if (requireNamespace("ggplot2", quietly = TRUE)) {
  library(ggplot2)

  p <- ggplot(data, aes(x = algorithm, y = deviation_percentage, fill = algorithm)) +
    geom_boxplot(width = 0.5) +
    geom_jitter(width = 0.12, alpha = 0.7, size = 1.5, colour = "black") +
    scale_fill_manual(values = c("GRASP" = "steelblue", "ACO" = "tomato")) +
    labs(
      title = "LOP: % Deviation from Best Known by Algorithm",
      subtitle = paste(length(unique(data$instance)), "instances"),
      x = "Algorithm",
      y = "% Deviation from Best Known"
      ) +
      theme_bw() +
      theme(legend.position = "none",
            plot.title    = element_text(face = "bold"),
            plot.subtitle = element_text(colour = "grey40"))

  ggsave(box_plot_file, p, width = 6, height = 5)

} else {
  pdf(box_plot_file, width = 6, height = 5)
  par(mar = c(5, 4, 4, 2))
  boxplot(deviation_percentage ~ algorithm, data = data,
          col  = c("tomato", "steelblue"),
          main = "LOP: % Deviation from Best Known",
          xlab = "Algorithm",
          ylab = "% Deviation")

  set.seed(42)
  algorithms_box <- sort(unique(data$algorithm))
  for (i in seq_along(algorithms_box)) {
    algo <- algorithms_box[i]
    vals <- data$deviation_percentage[data$algorithm == algo]
    points(jitter(rep(i, length(vals)), amount = 0.12), vals,
           pch = 19, cex = 0.6, col = adjustcolor("black", alpha.f = 0.4))
  }

  dev.off()
}

cat("Boxplot saved to", box_plot_file, "\n")