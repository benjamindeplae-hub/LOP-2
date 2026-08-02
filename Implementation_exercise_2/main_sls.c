/*
 * To run the project, use the following command format::
 *   ./Implementation_exercise_2(.exe) -m sls -i <instance_file> [-b <best_known_value>]
 * 
 * To instantly run for all instance files in the instances folder:
 * Windows (PowerShell):
 * $ Get-ChildItem "..\..\data\instances" | ForEach-Object {
 *      ./Implementation_exercise_2.exe -m sls -i $_.FullName [-b <best_known_value>]
 *   }
 *
 * Linux/Mac:
 * $ for f in ../../data/instances/*; do ./Implementation_exercise_2 -m sls -i "$f" [-b <best_known_value>]; done
 *
 * To instantly run for all instance files in the instances folder with the associated optimal cost:
 * Windows (PowerShell):
 * $ $best = @{}
   Get-Content "..\..\data\best_known\best_known.txt" | ForEach-Object {
       $parts = $_ -split "\s+"
       if ($parts.Count -ge 2) { $best[$parts[0]] = $parts[1] }
   }
   Get-ChildItem "..\..\data\instances" -File | Where-Object { $_.Name -like "*150*" } | ForEach-Object {
       $b = $best[$_.Name]
       if ($b) { ./Implementation_exercise_2.exe -m sls -i $_.FullName -b $b }
       else     { ./Implementation_exercise_2.exe -m sls -i $_.FullName }
   }
 *
 * Linux/Mac:
   $ for f in ../../data/instances/*150*; do
       name=$(basename "$f")
       b=$(awk -v n="$name" '$1 == n {print $2}' ../../data/best_known/best_known.txt)
       if [ -n "$b" ]; then
           ./Implementation_exercise_2 -m sls -i "$f" -b "$b"
       else
           ./Implementation_exercise_2 -m sls -i "$f"
       fi
   done
 * 
 * 
 * 
 * The termination criterion follows the assignment specification:
 *   time_limit = 500 * (average VND time on this instance size)
 *
 * VND average time is measured empirically by running VND NUM_VND_SAMPLES
 * times on CW-initialised solutions and taking the mean.
 *
 * Output is written both to stdout and to <instancename>-sls-result.csv.
 *
 *
 * Instead of running the algorithm just once, we run it multiple times
 * (independent repetitions) to see how fast and how often it reaches
 * a desired solution quality.
 *
 * Usage:
 *   -r <target_cost>   -> the cost we want the algorithm to reach
 *   -R <repetitions>   -> how many times we repeat the experiment
 *
 * For each repetition:
 *   - The algorithm starts from scratch (new random seed)
 *   - It runs until either:
 *       1) It reaches the target_cost -> we record the time it took
 *       2) It runs too long           -> we stop and mark it as "not reached"
 *
 * The maximum allowed time per run is:
 *   cutoff = 10 x mean_vnd_time
 *
 * This mode helps us understand:
 *   - How quickly the algorithm finds good solutions
 *   - How reliable it is (how often it succeeds)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "instance.h"
#include "utilities.h"
#include "timer.h"
#include "optimization.h"
#include "cw.h"
#include "vnd.h"
#include "grasp.h"
#include "aco.h"

/* Number of VND runs used to estimate the mean VND time */
#define NUM_VND_SAMPLES 5
/* Multiplier for the termination criterion */
#define TIME_MULTIPLIER 500
/* Multiplier for the RTD cut-off */
#define RTD_CUTOFF_MULT 10

extern long int Seed;

static void fmtDev(char* buf, size_t sz,
    long long int cost, long long int bk, int hasBk) {
    if (hasBk && bk != 0) {
        double dev = 100.0 * ((double)bk - (double)cost) / (double)bk;
#ifdef _WIN32
        sprintf_s(buf, sz, "%+.4f", dev);
#else
        snprintf(buf, sz, "%+.4f", dev);
#endif
    }
    else {
#ifdef _WIN32
        strcpy_s(buf, sz, "N/A");
#else
        snprintf(buf, sz, "N/A");
#endif
    }
}

/* -------------------------------------------------------------------------
 * Estimate mean VND time (seconds) on this instance.
 * Uses CW initial solution for each sample.
 * ------------------------------------------------------------------------- */
static double estimateVndTime(void) {
    long int n = PSize;
    long int* sol = (long int*)malloc(n * sizeof(long int));
    long int* tmp = (long int*)malloc(n * sizeof(long int));
    long int i;

    /* Build CW solution once */
    cwSolution(sol);
    long long int cwCost = computeCost(sol);

    double total = 0.0;
    for (i = 0; i < NUM_VND_SAMPLES; i++) {
        /* copy so each run starts from the same point */
        memcpy(tmp, sol, n * sizeof(long int));
        double t0 = elapsed_time(REAL);
        vnd(tmp, cwCost, VND_TEI);
        total += elapsed_time(REAL) - t0;
    }

    free(sol);
    free(tmp);
    return total / NUM_VND_SAMPLES;
}

static void parseArgs(int argc, char** argv, char** instanceFile,
    long long int* bestKnown, int* hasBestKnown, long long int* targetCost, int* hasTarget, int* rtdReps) {

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-i") == 0 && i + 1 < argc) {
            *instanceFile = argv[++i];
        }
        else if (strcmp(argv[i], "-b") == 0 && i + 1 < argc) {
            *bestKnown = atoll(argv[++i]);
            *hasBestKnown = 1;
        }
        else if (strcmp(argv[i], "-r") == 0 && i + 1 < argc) {
            *targetCost = atoll(argv[++i]);
            *hasTarget = 1;
        }
        else if (strcmp(argv[i], "-R") == 0 && i + 1 < argc) {
            *rtdReps = atoi(argv[++i]);
        }
        else {
            printf("Unknown or incomplete argument: %s\n", argv[i]);
            exit(1);
        }
    }
    if (*instanceFile == NULL) {
        printf("Usage: LOP -m sls -i <file> [-b <value>] [-r <target> -R <reps>]\n");
        exit(1);
    }
}

static void buildCsvName(const char* instanceFile, char* out, size_t sz,
    const char* suffix) {
    const char* base = instanceFile;
    const char* p = instanceFile;
    while (*p) {
        if (*p == '/' || *p == '\\') base = p + 1;
        p++;
    }
#ifdef _WIN32
    sprintf_s(out, sz, "%s%s", base, suffix);
#else
    snprintf(out, sz, "%s%s", base, suffix);
#endif
}

/* =========================================================================
 * RTD measurement
 *
 * For one algorithm, run `reps` independent restarts from scratch,
 * each with a fresh seed offset.  Record the first time the target
 * cost is reached (or -1.0 if the cut-off expires).
 * ========================================================================= */
static void measureRTD(const char* algName, long long int (*algFn)(long int*, double, long long int, double*),
    long long int targetCost, long long int bestKnown, int hasBestKnown, int reps, double cutoff, FILE* csv) {

    long int n = PSize;
    long int* best = (long int*)malloc(n * sizeof(long int));
    int r;
    long int baseSeed = Seed;

    printf("\n  RTD for %s  (target=%lld, cutoff=%.2f s, reps=%d)\n",
        algName, targetCost, cutoff, reps);

    int successCount = 0;
    double sumTime = 0.0;

    /* Deviation of target from best-known, same for all reps */
    char devBuf[16];
    fmtDev(devBuf, sizeof(devBuf), targetCost, bestKnown, hasBestKnown);

    for (r = 0; r < reps; r++) {
        /* Vary seed per repetition so runs are independent */
        /* 1000003 is a large prime number. Using it as a stride between seeds prevents overlap and patterns */
        Seed = baseSeed + r * 1000003LL;

        /* Reset the real-time reference so elapsed_time starts from 0 */
        start_timers();

        /* Run the algorithm up to best solution improvement */
        double timeToTarget = -1.0;
        long long int cost = algFn(best, cutoff, targetCost, &timeToTarget);

        if (timeToTarget >= 0.0) {
            successCount++;
            sumTime += timeToTarget;
            printf("    rep %3d: reached %.4f s\n", r + 1, timeToTarget);
            if (csv) fprintf(csv, "%s,%d,%.6f,%lld,%lld,%s\n", algName, r + 1, timeToTarget, cost, targetCost, devBuf);
        }
        else {
            printf("    rep %3d: NOT reached (best=%lld)\n", r + 1, cost);
            if (csv) fprintf(csv, "%s,%d,NA,%lld,%lld,%s\n", algName, r + 1, cost, targetCost, devBuf);
        }
    }

    /* Summary */
    printf("  ----------------------------------------\n");
    printf("  Success rate : %d / %d\n", successCount, reps);
    if (successCount > 0)
        printf("  Avg time-to-target (successful only): %.4f s\n", sumTime / successCount);
    else
        printf("  Avg time-to-target (successful only): N/A\n");

    /* restore */
    Seed = baseSeed;
    free(best);
}

/* =========================================================================
 * main_sls
 * ========================================================================= */
int main_sls(int argc, char** argv) {
    long int i, j;
    long long int bestKnown = 0;
    int hasBestKnown = 0;
    long long int targetCost = 0;
    int hasTarget = 0;
    int rtdReps = 25; /* default as requested in assignment */

    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);
    
    /* Parse Argument flafs */
    char* instanceFile = NULL;
    parseArgs(argc, argv, &instanceFile,
        &bestKnown, &hasBestKnown,
        &targetCost, &hasTarget,
        &rtdReps);

    /* Read instance */
    CostMat = readInstance(instanceFile);
    printf("Instance loaded. n = %ld\n\n", PSize);

    /* Deterministic seed from instance */
    Seed = 0;
    for (i = 0; i < PSize; i++)
        for (j = 0; j < PSize; j++)
            Seed += (long int)CostMat[i][j];
    printf("RNG seed: %ld\n\n", Seed);

    /* Start global timer (used by estimateVndTime) */
    start_timers();

    /* Estimate VND time and compute termination criterion */
    printf("Estimating average VND time (%d samples)...\n", NUM_VND_SAMPLES);
    double avgVndTime = estimateVndTime();
    double timeLimit = (double)TIME_MULTIPLIER * avgVndTime;
    printf("  avg VND time : %.4f s\n", avgVndTime);
    printf("  time limit   : %.4f s  (%d x avg VND)\n\n",
        timeLimit, TIME_MULTIPLIER);

    /* Allocate best-solution buffers */
    long int* graspBest = (long int*)malloc(PSize * sizeof(long int));
    long int* acoBest = (long int*)malloc(PSize * sizeof(long int));

    /* ---- Run GRASP ---- */
    printf("Running GRASP...\n");
    start_timers();
    // Normal run, no early exit desired
    long long int graspCost = grasp(graspBest, timeLimit, LLONG_MIN, NULL);
    double graspTime = elapsed_time(REAL);

    /* ---- Run ACO ---- */
    printf("Running ACO...\n");
    start_timers();
    // Normal run, no early exit desired
    long long int acoCost = aco(acoBest, timeLimit, LLONG_MIN, NULL);
    double acoTime = elapsed_time(REAL);

    /* ---- Print results ---- */
    char devGrasp[16], devAco[16];
    fmtDev(devGrasp, sizeof(devGrasp), graspCost, bestKnown, hasBestKnown);
    fmtDev(devAco, sizeof(devAco), acoCost, bestKnown, hasBestKnown);

    printf("\n%-6s  %14s  %10s  %9s\n",
        "Alg", "Cost", "Time (s)", "Dev (%)");
    printf("------  --------------  ----------  ---------\n");
    printf("%-6s  %14lld  %10.4f  %9s\n",
        "GRASP", graspCost, graspTime, devGrasp);
    printf("%-6s  %14lld  %10.4f  %9s\n",
        "ACO", acoCost, acoTime, devAco);

    /* ---- Write CSV ---- */
    char csvName[512];
    buildCsvName(instanceFile, csvName, sizeof(csvName), "-sls-result.csv");
    FILE* csv = fopen(csvName, "w");
    if (csv) {
        fprintf(csv, "algorithm,cost,time_in_seconds,deviation_percentage\n");
        fprintf(csv, "GRASP,%lld,%.6f,%s\n",
            graspCost, graspTime, hasBestKnown ? devGrasp : "NA");
        fprintf(csv, "ACO,%lld,%.6f,%s\n",
            acoCost, acoTime, hasBestKnown ? devAco : "NA");
        fclose(csv);
        printf("\nResults written to %s\n", csvName);
    }

    /* ---- RTD measurement ---- */
    if (hasTarget) {
        double cutoff = (double)RTD_CUTOFF_MULT * avgVndTime;
        printf("\n--- Run-Time Distribution Analysis ---\n");
        printf("Target: %lld   Cut-off: %.2f s   Reps: %d\n\n",
            targetCost, cutoff, rtdReps);

        char rtdCsvName[512];
        buildCsvName(instanceFile, rtdCsvName, sizeof(rtdCsvName),
            "-rtd.csv");
        FILE* rtdCsv = fopen(rtdCsvName, "w");
        if (rtdCsv)
            fprintf(rtdCsv, "algorithm,repetition,time_to_target,cost,target_cost,deviation_percentage\n");

        measureRTD("GRASP", grasp, targetCost, bestKnown, hasBestKnown, rtdReps, cutoff, rtdCsv);
        measureRTD("ACO", aco, targetCost, bestKnown, hasBestKnown, rtdReps, cutoff, rtdCsv);

        if (rtdCsv) {
            fclose(rtdCsv);
            printf("\nRTD data written to %s\n", rtdCsvName);
        }
    }

    free(graspBest);
    free(acoBest);
    return 0;
}