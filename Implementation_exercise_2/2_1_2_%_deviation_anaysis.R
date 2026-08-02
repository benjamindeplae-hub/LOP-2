# Expected CSV format (produced by main_sls.c):
# algorithm, cost, time_in_seconds, deviation_percentage

# Usage in R GUI:
# source("C:\\Users\\benja\\OneDrive\\Bureaublad\\vub\\master_ai\\semester_2\\heuristic\\task 2\\Implementation_exercise_2\\Implementation_exercise_2\\2_1_2_%_deviation_anaysis.R", echo = FALSE)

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

# -----------------------------
# Per algorithm summary
# -----------------------------
algo_summary <- aggregate(
  cbind(deviation_percentage, time_in_seconds) ~ algorithm,
  data = all_results,
  FUN = function(x) c(mean = mean(x), sd = sd(x), total = sum(x))
)

algo_summary_df <- data.frame(
  algorithm = algo_summary$algorithm,
  Mean_Dev_Percent = algo_summary$deviation_percentage[, "mean"],
  SD_Dev_Percent = algo_summary$deviation_percentage[, "sd"],
  Total_Time_s = algo_summary$time_in_seconds[, "total"]
)

print(algo_summary_df)

cat("\n")

# -----------------------------
# Per algorithm + instance summary
# -----------------------------
instance_summary <- aggregate(
  cbind(deviation_percentage, time_in_seconds) ~ algorithm + instance,
  data = all_results,
  FUN = function(x) c(mean = mean(x), total = sum(x))
)

instance_summary_df <- data.frame(
  algorithm = instance_summary$algorithm,
  instance = instance_summary$instance,
  Mean_Dev_Percent = instance_summary$deviation_percentage[, "mean"],
  Total_Time_s = instance_summary$time_in_seconds[, "total"]
)

print(instance_summary_df)