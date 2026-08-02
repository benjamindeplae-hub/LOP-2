#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>

#include "aco.h"
#include "instance.h"
#include "optimization.h"
#include "utilities.h"
#include "timer.h"
#include "vnd.h"

/* =========================================================================
 *  ACO — Ant Colony Optimisation for the Linear Ordering Problem
 *
 * Algorithm overview (ACO for LOP)
 * ---------------------------------------------------------
 * 
 * Weight matrix W =
 * [[0 5 2 4]
 *  [1 0 3 6]
 *  [7 2 0 5]
 *  [3 1 4 0]]
 *
 * Goal: Maximize sum_{i < j} W[π_i][π_j] */


/* =========================================================================
 * First we'll explain how a single ant constructs a permutation.
 * =========================================================================
 * 
 * ---------------------------------------------------------
 * STEP 1: Initial pheromone
 * ---------------------------------------------------------
 *
 * tau(i,j) = 1.0 for all i != j
 *
 * Interpretation:
 *   tau(i,j) represents the desirability of placing i before j
 * 
 * So initially all edges are equally likely
 *
 * ---------------------------------------------------------
 * STEP 2: Heuristic values (eta)
 * ---------------------------------------------------------
 *
 * eta(i) = sum_{j != i} (W[i][j] - W[j][i])
 *        = sum_{j != i} W[i][j] - sum_{j != i} W[j][i]
 *
 * Interpretation:
 *   net advantage of placing i early in the permutation
 * 
 * Compute:
 * Node 0: (5+2+4) - (1+7+3) = 11 - 11 = 0
 * Node 1: (1+3+6) - (5+2+1) = 10 - 8  = 2
 * Node 2: (7+2+5) - (2+3+4) = 14 - 9  = 5
 * Node 3: (3+1+4) - (4+6+5) = 8  - 15 = -7
 *
 * So: η = [0, 2, 5, -7]
 *
 * Important:
 *   shift values to make them positive:
 *   eta'(i) = eta(i) - min(eta) + 1
 *
 * shifted η:
 * Node 0: 0 - (-7) + 1 = 8
 * Node 1: 2 - (-7) + 1 = 10
 * Node 2: 5 - (-7) + 1 = 13
 * Node 3: -7 - (-7) + 1 = 1
 *
 * ---------------------------------------------------------
 * STEP 3: Ant solution construction
 * ---------------------------------------------------------
 *
 * Build permutation step by step.
 *
 * At each step:
 *   - maintain set of unplaced nodes U
 *   - choose next node probabilistically
 * 
 * Probability of selecting node i ∈ U:
 *   P(i) = (pher(i)^α * eta(i)^β)  / sum_{k ∈ U} (pher(k)^α * eta(k)^β)
 *
 * where:
 *   pher(i) = sum_{j ∈ U, j != i} tau(i,j)
 *
 * (aggregate pheromone encouraging i before remaining nodes)
 *
 * Parameters:
 *   α = 1.0  (pheromone influence)
 *   β = 2.0  (heuristic influence)
 * 
 * ---------------------------------------------------------
 * STEP 4: Example construction
 * ---------------------------------------------------------
 *
 * Unplaced: {0, 1, 2, 3}
 *
 * Since tau = 1:
 *   pher(i) = 3 for all i
 *
 * Using shifted eta:
 * Node 0: w(0) = 3^1 * 8^2 = 192
 * Node 1: w(1) = 3 * 10^2 = 300
 * Node 2: w(2) = 3 * 13^2 = 507
 * Node 3: w(3) = 3 * 1^2 = 3
 *
 * Total = 1002
 *
 * -----------------------------------------
 * Random selection:
 * -----------------------------------------
 *
 * probabilities:
 *   P(0) = 192 / 1002
 *   P(1) = 300 / 1002
 *   P(2) = 507 / 1002   <- highest
 *   P(3) = 3   / 1002
 *
 * Suppose random pick selects: 2
 * Partial solution: π = [2]
 *
 * ---------------------------------------------------------
 * STEP 5: Continue construction
 * ---------------------------------------------------------
 *
 * Important:
 *   eta values DO NOT change.
 *   Only the candidate set U shrinks.
 * 
 * Unplaced: {0,1,3}
 *
 * pher(i) = 2 for each remaining node
 *
 * Node 0: w(0) = 2 * 8^2  = 128
 * Node 1: w(1) = 2 * 10^2 = 200   <- highest
 * Node 3: w(3) = 2 * 1^2  = 2
 *
 * Suppose node 1 is selected:
 * π = [2, 1]
 *
 * ---------------------------------------------------------
 * STEP 6: Continue construction
 * ---------------------------------------------------------
 *
 * Unplaced: {0,3}
 *
 * pher(i) = 1 for each remaining node
 * 
 * Node 0: w(0) = 1 * 8^2 = 64   <- highest
 * Node 3: w(3) = 1 * 1^2 = 1
 *
 * Suppose node 0 is selected:
 * π = [2, 1, 0]
 * 
 * last node: 3
 * 
 * ---------------------------------------------------------
 * Final constructed solution:
 * 
 * π = [2, 1, 0, 3]
 *
 * ---------------------------------------------------------
 * STEP 7: Local Search (VND)
 * ---------------------------------------------------------
 *
 * Apply neighborhoods in order:
 *   1. Transpose (adjacent swap)
 *   2. Insert (relocation)
 *   3. Exchange (any swap)
 *
 * Use first-improvement strategy.
 * 
 * ---------------------------------------------------------
 * STEP 8: Pheromone update (global step)
 * ---------------------------------------------------------
 *
 * After all ants construct solutions:
 *
 *   - Evaporate pheromone:
 *       tau(i,j) ← (1 - ρ) * tau(i,j)
 *
 *   - Reinforce good solutions:
 *       increase tau(i,j) for pairs (i before j)
 *       appearing in high-quality permutations
 *
 * --------------------------------------------------------- */

/*
 * =========================================================================
 *  Global View: Full ACO iteration
 * =========================================================================
 *
 * The previous example explained how a single ant constructs a permutation.
 * However, the full ACO algorithm operates in iterations with multiple ants.
 * Each iteration consists of the following steps:
 * 
 * For example:
 * Supose:
 * 2 ants (NUM_ANTS = 2)
 * evaporation (RHO = 0.1)
 * deposit rule (Q = 1.0)
 * 
 * ---------------------------------------------------------
 *  STEP 1: Solution construction (NUM_ANTS ants)
 * ---------------------------------------------------------
 *
 * For k = 1..NUM_ANTS:
 *     - Each ant builds a full permutation independently   
 *     - Selection uses:
 *         weight(e) = pher(e)^α * eta(e)^β
 *          - Do NOT pick the best deterministically
 *          - Instead spin a roulette wheel, higher weight = higher chance
 * Result: multiple different candidate solutions per iteration
 * 
 * For example:
 * ANT 1:
 * π(1) = [2,0,1,3]
 * cost1​ = 20
 * 
 * ANT 2:
 * π(2) = [2,1,0,3]
 * cost2​ = 25
 * 
 * ---------------------------------------------------------
 *  STEP 2: Local search (VND)
 * ---------------------------------------------------------
 *
 * Each constructed solution is improved using Variable Neighborhood Descent.
 *
 * ---------------------------------------------------------
 *  STEP 3: Pheromone evaporation (RHO)
 * ---------------------------------------------------------
 *
 * All pheromone values are reduced:
 *     tau(i,j) <- (1 - RHO) * tau(i,j)
 * 
 * For example:
 * tau(i,j) <- 1.0 * (1 − 0.1) = 0.9 for all i != j
 *
 * ---------------------------------------------------------
 *  STEP 4: Pheromone deposit (Q rule)
 * ---------------------------------------------------------
 * 
 * We define normalized fitness (minimalization <-> maximization):
 *     f_norm = cost / max_cost
 * 
 * where:
 *     max_cost = max(cost1, cost2)
 * 
 * Deposit rule:
 *     delta_tau = Q * f_norm
 * 
 * For example:
 * ANT 1:
 * cost1 = 20
 * ANT 2:
 * cost2 = 25
 *
 * max_cost = 25
 * 
 * So:
 * ANT 1:
 * f_norm = 20 / 25 = 0.8
 * delta_tau = 1.0 * 0.8 = 0.8
 *
 * ANT 2:
 * f_norm = 25 / 25 = 1.0
 * delta_tau = 1.0 * 1.0 = 1.0
 *
 * 
 * Then for every pair (p < q):
 *     tau(s[p], s[q]) += deposit
 * 
 * Important: 
 *      pheromone bounds
 *      Real ACO implementations often include: tau_min, tau_max
 * 
 * ---------------------------------------------------------
 * STEP 5: Example pheromone updates
 * ---------------------------------------------------------
 *
 * Start from:
 * tau(i,j) = 0.9 for all i != j
 * 
 * ANT 1 = [2, 0, 1, 3] adds +0.8 to:
 * (2 -> 0)
 * (2 -> 1)
 * (2 -> 3)
 * (0 -> 1)
 * (0 -> 3)
 * (1 -> 3)
 *
 * ANT 2 = [2, 1, 0, 3] adds +1.0 to:
 * (2 -> 1)
 * (2 -> 0)
 * (2 -> 3)
 * (1 -> 0)
 * (1 -> 3)
 * (0 -> 3)
 *
 * ---------------------------------------------------------
 *  STEP 5: Combine everything
 * ---------------------------------------------------------
 *
 * Edge (2 -> 0)
 * Ant 1: +0.8
 * Ant 2: +1.0
 * tau(2,0) = 0.9 + 1.0 + 0.8 = 2.7
 *
 * Edge (2 -> 1)
 * Ant 1: +0.8
 * Ant 2: +1.0
 * tau(2,1) = 2.7
 *
 * Edge (1 -> 0)
 * Only Ant 2:
 * tau(1,0) = 0.9 + 1.0 = 1.9
 *
 * Edge (0 -> 1)
 * Only Ant 1:
 * tau(0,1) = 0.9 + 0.8 = 1.7
 *
 * Edge (0 -> 3)
 * Both ants:
 * tau(0,3) = 2.7
 * 
 * ---------------------------------------------------------
 *  FINAL INTUITION AFTER 1 ITERATION
 * ---------------------------------------------------------
 *
 * Higher cost solutions contribute more pheromone,
 * increasing probability of selecting their edges in future iterations.
 *
 * Edge strength after update:
 *
 * (2 -> 0) strongest
 * (2 -> 1) strongest
 * (0 -> 3) strongest
 * (1 -> 0) medium
 * (0 -> 1) weaker
 * 
 * ========================================================================= */


/* =========================================================================
 * References
 * Dorigo, M. and Stutzle, T. (2004). Ant Colony Optimization. MIT Press.
 * Marti, R., Reinelt, G., Duarte, A. (2012). A benchmark library and a
 *   comparison of heuristic methods for the linear ordering problem.
 *   Computational Optimization and Applications, 51(3):1297-1317.
 * ========================================================================= */

static const size_t NUM_ANTS = 10;

static const double TAU_MIN = 0.01;
static const double TAU_MAX = 10.0;

static const double ACO_ALPHA = 1.0;
static const double ACO_BETA = 2.0;

static const double RHO = 0.1;
static const double Q = 1.0;

/* -------------------------------------------------------------------------
 * matrix stored as a flat 1-D array for cache efficiency.
 * tau(i,j) = tau_mat[i*n + j]
 * ------------------------------------------------------------------------- */
static double* tau_mat = NULL;
static long int aco_n = 0;

/* MACRO */
#define TAU(i,j) tau_mat[(i)*aco_n + (j)]

static void initPheromone(void) {
    long int i, j;
    for (i = 0; i < aco_n; i++)
        for (j = 0; j < aco_n; j++)
            TAU(i, j) = 1.0;
}

static void evaporate(void) {
    long int i, j;
    for (i = 0; i < aco_n; i++)
        for (j = 0; j < aco_n; j++) {
            TAU(i, j) *= (1.0 - RHO);
            if (TAU(i, j) < TAU_MIN) TAU(i, j) = TAU_MIN;
        }
}

static void depositAnt(const long int* s, long long int cost, long long int bestCost) {
    long int p, q;

    /* Normalized fitness (minimalization <-> maximization) */
    double deposit = 0.0;
    if (bestCost > 0)
        deposit = Q * ((double)cost / (double)bestCost);

    /*
     * For each pair (p < q) in the permutation, element s[p] appears
     * before s[q], so reinforce tau[ s[p] ][ s[q] ].
     */
    for (p = 0; p < aco_n - 1; p++) {
        for (q = p + 1; q < aco_n; q++) {
            TAU(s[p], s[q]) += deposit;

            if (TAU(s[p], s[q]) > TAU_MAX)
                TAU(s[p], s[q]) = TAU_MAX;

            if (TAU(s[p], s[q]) < TAU_MIN)
                TAU(s[p], s[q]) = TAU_MIN;
        }
    }
}

/*
 * build one permutation with probabilistic selection.
 *
 * At each step the selection probability for unplaced element e is:
 *   p(e) = (pher(i)^α * eta(i)^β) / sum_{k ∈ U} (pher(k)^α * eta(k)^β)
 *                                    |-> divided by the total count.
 * where:
 *   pher(e) = sum_{u in U \ {e}} tau[e][u]
 *   eta(i)  = sum_j W[i][j] - sum_j W[j][i], j != i
 *             (shifted so it is strictly positive)
 *
 * We use roulette-wheel selection.
 */
static void constructAnt(long int* s) {
    long int n = aco_n;
    long int e, m, i;

    int* placed = (int*)malloc(n * sizeof(int));
    long long int* eta_raw = (long long int*)malloc(n * sizeof(long long int));

    /* Initialise eta_raw = sum_{j != e} (c[e][j] - c[j][e]) */
    for (e = 0; e < n; e++) {
        placed[e] = 0;
        eta_raw[e] = 0;
        for (m = 0; m < n; m++) {
            if (m != e)
                eta_raw[e] += (long long int)CostMat[e][m] - (long long int)CostMat[m][e];
        }
    }

    for (i = 0; i < n; i++) {
        /* Find min eta among unplaced for shifting */
        long long int eta_min = LLONG_MAX;
        for (e = 0; e < n; e++)
            if (!placed[e] && eta_raw[e] < eta_min)
                eta_min = eta_raw[e];

        /* Build probability weights */
        double* weight = (double*)malloc(n * sizeof(double));
        double total = 0.0;

        for (e = 0; e < n; e++) {
            if (placed[e]) { weight[e] = 0.0; continue; }

            /* Pheromone sum over unplaced successors */
            double pher = 0.0;
            for (m = 0; m < n; m++)
                if (!placed[m] && m != e)
                    pher += TAU(e, m);
            if (pher < 1e-12) pher = 1e-12;

            /* Heuristic: shift to be strictly positive */
            double eta = (double)(eta_raw[e] - eta_min) + 1.0;

            weight[e] = pow(pher, ACO_ALPHA) * pow(eta, ACO_BETA);
            total += weight[e];
        }

        /* Roulette-wheel selection */
        double r = ran01(&Seed) * total;
        double cumul = 0.0;
        long int chosen = -1;
        for (e = 0; e < n; e++) {
            if (placed[e]) continue;
            cumul += weight[e];
            if (cumul >= r) { chosen = e; break; }
        }
        /* Fallback: pick last unplaced (can happen due to floating-point) */
        if (chosen < 0)
            for (e = n - 1; e >= 0; e--)
                if (!placed[e]) { chosen = e; break; }

        free(weight);

        s[i] = chosen;
        placed[chosen] = 1;

        /* Update eta_raw: remove chosen's contribution from remaining elements */
        for (e = 0; e < n; e++) {
            if (!placed[e]) {
                eta_raw[e] -= (long long int)CostMat[e][chosen] - (long long int)CostMat[chosen][e];
            }
        }
    }

    free(placed);
    free(eta_raw);
}

/*
 * aco: main loop.
 *
 * Runs ACO iterations (each covering NUM_ANTS constructions + VND + update)
 * until timeLimitSec seconds have elapsed.
 * Returns the cost of the best solution found, stored in bestSol.
 */
long long int aco(long int* bestSol, double timeLimitSec, long long int targetCost, double* timeToTarget) {
    long int n = PSize;
    aco_n = n;

    tau_mat = (double*)malloc(n * n * sizeof(double));
    initPheromone();

    /* Allocate ant solutions */
    long int** antSols = (long int**)malloc(NUM_ANTS * sizeof(long int*));
    long long int* antCosts = (long long int*)malloc(NUM_ANTS * sizeof(long long int));
    int k;
    for (k = 0; k < NUM_ANTS; k++)
        antSols[k] = (long int*)malloc(n * sizeof(long int));

    long long int bestCost = LLONG_MIN;

    while (elapsed_time(REAL) < timeLimitSec) {
        /* --- Construction + local search for each ant --- */
        for (k = 0; k < NUM_ANTS; k++) {
            constructAnt(antSols[k]);
            antCosts[k] = computeCost(antSols[k]);
            antCosts[k] = vnd(antSols[k], antCosts[k], VND_TIE);

            if (antCosts[k] > bestCost) {
                bestCost = antCosts[k];
                /* Copies n elements from antSols[k] into bestSol */
                memcpy(bestSol, antSols[k], n * sizeof(long int));

                /* Early exit only if a target was given */
                if (timeToTarget != NULL && bestCost >= targetCost) {
                    *timeToTarget = elapsed_time(REAL);
                    /* Cleanup */
                    int kk;
                    for (kk = 0; kk < NUM_ANTS; kk++) free(antSols[kk]);
                    free(antSols);
                    free(antCosts);
                    free(tau_mat);
                    tau_mat = NULL;
                    return bestCost;
                }
            }
        }

        /* --- Pheromone update --- */
        evaporate();
        for (k = 0; k < NUM_ANTS; k++)
            depositAnt(antSols[k], antCosts[k], bestCost);
    }

    /* Cleanup */
    for (k = 0; k < NUM_ANTS; k++) free(antSols[k]);
    free(antSols);
    free(antCosts);
    free(tau_mat);
    tau_mat = NULL;

    return bestCost;
}