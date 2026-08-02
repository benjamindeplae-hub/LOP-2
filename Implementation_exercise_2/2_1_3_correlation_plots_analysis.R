# Expected CSV format (produced by main_sls.c):
# algorithm, cost, time_in_seconds, deviation_percentage

# Usage in R GUI:
# source("C:\\Users\\benja\\OneDrive\\Bureaublad\\vub\\master_ai\\semester_2\\heuristic\\task 2\\Implementation_exercise_2\\Implementation_exercise_2\\2_1_3_correlation_plots_analysis.R", echo = FALSE)

directory <- "C:\\Users\\benja\\OneDrive\\Bureaublad\\vub\\master_ai\\semester_2\\heuristic\\task 2\\Implementation_exercise_2\\x64\\Debug"

# Read and combine all CSV files
files <- list.files(paste0(directory, "\\sls_results"), pattern = "*-sls-result.csv$", full.names = TRUE)

all_results <- do.call(rbind, lapply(files, function(f) {
  df <- read.csv(f)
  # Extract instance name from filename
  df$instance <- gsub("*-sls-result.csv", "", basename(f))
  df
}))

# Filter out rows where deviation is NA (instances without best known)
all_results <- all_results[!is.na(all_results$deviation_percentage), ]
# Ensure numeric
all_results$deviation_percentage <- as.numeric(all_results$deviation_percentage)
all_results$time_in_seconds <- as.numeric(all_results$time_in_seconds)

# Keep only the columns we need
plot_data <- all_results[, c("instance", "algorithm", "deviation_percentage")]

# dcast pivots your data
# Data: 
# instance | algorithm | deviation_percentage
# A        | algo1     | 5.2
# A        | algo2     | 3.1
# After dcast: 
# instance | algo1     | algo2
# A        | 5.2       | 3.1
wide <- reshape(
  plot_data,
  idvar = "instance",
  timevar = "algorithm",
  direction = "wide"
)

# Clean column names:
# deviation_percentage.GRASP -> GRASP
# deviation_percentage.ACO   -> ACO
colnames(wide) <- gsub("deviation_percentage\\.", "", colnames(wide))

# Save as PDF
pdf(paste0(directory, "\\2_1_3_correlation_plot_analysis.pdf"), width = 7, height = 7)

# Compute shared axis range so both axes are on the same scale
axis_min <- min(c(wide$GRASP, wide$ACO), na.rm = TRUE)
axis_max <- max(c(wide$GRASP, wide$ACO), na.rm = TRUE)
padding  <- (axis_max - axis_min) * 0.05

# Correlation plot: GRASP vs ACO
plot(
  wide$GRASP,  #  extracts the GRASP column as x value
  wide$ACO,  #  extracts the ACO  column as y value
  xlim = c(axis_min - padding, axis_max + padding),
  ylim = c(axis_min - padding, axis_max + padding),
  xlab = "GRASP - Relative % Deviation from Best Known",
  ylab = "ACO - Relative % Deviation from Best Known",
  main = "Correlation Plot: GRASP vs ACO",
  pch  = 19,  # Solid circle points
  col  = "steelblue"  # Color of the points
)

# Diagonal line: points on this line mean both algorithms performed equally
abline(a = 0, b = 1, col = "red", lty = 2, lwd = 1.5)  # lty = 2 -> dashed line

legend("topleft",
       legend = c("Instance", "Equal performance"),
       pch    = c(19, NA),
       lty    = c(NA, 2),
       col    = c("steelblue", "red"),
       lwd    = c(NA, 1.5),  # Line width
       bty    = "n")
       
# Stop writing to PDF
dev.off()

cat("\nCorrelation plots saved to 2_1_3_correlation_plot_analysis.pdf\n")