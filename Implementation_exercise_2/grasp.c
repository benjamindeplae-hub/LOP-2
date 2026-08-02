#include <stdlib.h>
#include <string.h>
#include <float.h>
#include <limits.h>

#include "grasp.h"
#include "instance.h"
#include "optimization.h"
#include "utilities.h"
#include "timer.h"
#include "vnd.h"

/* =========================================================================
 * GRASP — Greedy Randomized Adaptive Search Procedure
 *
 * Algorithm overview (GRASP for LOP)
 * ---------------------------------------------------------
 *
 * Weight matrix W =
 * [[0 5 2 4]
 *  [1 0 3 6]
 *  [7 2 0 5]
 *  [3 1 4 0]]
 *
 * Goal: Maximize sum_{i < j} W[π_i][π_j]
 *
 * ---------------------------------------------------------
 * Step 1: Construction phase (GRASP)
 * ---------------------------------------------------------
 * Build permutation from left to right.
 * At each step:
 *   - Recompute scores over remaining nodes
 *   - Build RCL
 *   - Randomly select a node
 *   - Append it
 *   - Update scores
 *
 * ---------------------------------------------------------
 * Step 1.1: Initial greedy scores
 *
 * g(i) = sum_j (W[i][j] - sum_j W[j][i])
 *
 * Node   Outgoing        Incoming        Score
 * 0      5+2+4 = 11      1+7+3 = 11      0
 * 1      1+3+6 = 10      5+2+1 = 8       2
 * 2      7+2+5 = 14      2+3+4 = 9       5
 * 3      3+1+4 = 8       4+6+5 = 15      -7
 *
 * Ranking: 2 > 1 > 0 > 3
 *
 * ---------------------------------------------------------
 * Step 1.2: Build RCL (α = 0.5)
 *
 * max = 5, min = -7
 * threshold = max - α * (max - min)
 *           = 5 - 0.5 * (5 - (-7))
 *           = -1
 *
 * RCL = { e : score(e) >= threshold }
 * RCL = {2, 1, 0}
 *
 * ---------------------------------------------------------
 * Step 1.3: Random selection
 *
 * Pick randomly from RCL
 * Suppose we pick: 1
 *
 * Permutation so far:
 * [1]
 *
 * ---------------------------------------------------------
 * Step 1.4: Adaptive construction
 *
 * At each iteration:
 *   - Scores are updated
 *   - RCL is rebuilt
 *   - Node is appended
 *
 * ---------------------------------------------------------
 * Iteration 2
 *
 * Remaining nodes: {0, 2, 3}
 *-
 * Update scores: remove contribution of node 1
 *
 * score(0) = 0 - (W[0][1] - W[1][0]) = 0 - (5 - 1) = -4
 * score(2) = 5 - (2 - 3) = 5 - (-1) = 6
 * score(3) = -7 - (1 - 6) = -7 - (-5) = -2
 *
 * Node   Score
 * 2      6
 * 3      -2
 * 0      -4
 *
 * Build RCL:
 * max = 6, min = -4
 * threshold = 6 - 0.5 * (6 - (-4)) = 1
 *
 * RCL = {2}
 *
 * Select and append:
 * [1, 2]
 *
 * ---------------------------------------------------------
 * Iteration 3
 *
 * Remaining nodes: {0, 3}
 *
 * Update scores: remove contribution of node 2
 *
 * score(0) = -4 - (2 - 7) = -4 - (-5) = 1
 * score(3) = -2 - (4 - 5) = -2 - (-1) = -1
 *
 * Node   Score
 * 0      1
 * 3      -1
 *
 * Build RCL:
 * max = 1, min = -1
 * threshold = 1 - 0.5 * (1 - (-1)) = 0
 *
 * RCL = {0}
 *
 * Select and append:
 * [1, 2, 0]
 *
 * ---------------------------------------------------------
 * Iteration 4
 *
 * Remaining node: {3}
 *
 * Append:
 * [1, 2, 0, 3]
 *
 * ---------------------------------------------------------
 * Final constructed solution:
 *
 * π = [1, 2, 0, 3]
 *
 * ---------------------------------------------------------
 * Step 2: Local Search (VND)
 *
 * Apply neighborhoods in order:
 *   1. Transpose (adjacent swap)
 *   2. Insert (relocation)
 *   3. Exchange (any swap)
 *
 * Use first-improvement strategy.
 *
 * ---------------------------------------------------------
 * Step 3: Update
 *
 * If improved solution is better:
 *   -> update best solution
 *
 * ---------------------------------------------------------
 *
 * 
 * References
 * Feo, T.A. and Resende, M.G.C. (1995). Greedy randomized adaptive search procedures. Journal of Global Optimization, 6, 109-133.
 * Marti, R., Reinelt, G., Duarte, A. (2012). A benchmark library and a
 *   comparison of heuristic methods for the linear ordering problem.
 *   Computational Optimization and Applications, 51(3):1297-1317.
 * ========================================================================= */

static const double GRASP_ALPHA = 0.3;

/* build one solution using the RCL mechanism. */
static void graspConstruct(long int* s) {
    long int n = PSize;
    long int i, e, m;

    /* scores = [s0, s1, s2, ..., s(n - 1)]
     * scores[e] tracks, for each unplaced element e, the contribution of placing e before every other unplaced element.  
     * It is updated incrementally as elements are selected. */
    long long int* scores = malloc(n * sizeof(long long int));
    /* rcl = [c0, c1, c2, ..., c(rcl_size - 1)]
     * Restricted Candidate List: stores the subset of unplaced elements whose
     * scores satisfy the GRASP threshold and are eligible for random selection. */
    long int* rcl = malloc(n * sizeof(long int));
    /* unplaced = [e0, e1, e2, ..., e(unplaced_size - 1)]
     * Contains the elements that have not yet been inserted into the solution.
     * Elements are removed as they are selected during construction. */
    long int* unplaced = malloc(n * sizeof(long int));
    long int unplaced_size = n;

    /* Init */
    for (e = 0; e < n; e++) {
        unplaced[e] = e;

        scores[e] = 0;
        for (m = 0; m < n; m++) {
            if (m != e)
                scores[e] += (long long int)CostMat[e][m] - (long long int)CostMat[m][e];
        }
    }

    /* Build solution */
    for (i = 0; i < n; i++) {

        /* Compute min/max */
        long long int score_max = LLONG_MIN;
        long long int score_min = LLONG_MAX;

        for (int u = 0; u < unplaced_size; u++) {
            e = unplaced[u];
            if (scores[e] > score_max) score_max = scores[e];
            if (scores[e] < score_min) score_min = scores[e];
        }

        /* Build RCL */
        double threshold = (double)score_max - GRASP_ALPHA * ((double)score_max - (double)score_min);

        int rcl_size = 0;

        for (int u = 0; u < unplaced_size; u++) {
            e = unplaced[u];
            if ((double)scores[e] >= threshold)
                rcl[rcl_size++] = e;
        }
        /* Safety check: If RCL is empty, one random unplaced element is selected and inserted into rcl[0]*/
        if (rcl_size == 0) {
            rcl[rcl_size++] = unplaced[randInt(0, unplaced_size - 1)];
        }

        /* Random pick */
        long int chosen = rcl[randInt(0, rcl_size - 1)];

        /* Place in solution */
        s[i] = chosen;

        /* Remove chosen from unplaced list */
        for (int u = 0; u < unplaced_size; u++) {
            if (unplaced[u] == chosen) {
                unplaced[u] = unplaced[unplaced_size - 1];
                unplaced_size--;
                break;
            }
        }

        /* Update scores */
        for (int u = 0; u < unplaced_size; u++) {
            e = unplaced[u];
            scores[e] -= (long long int)CostMat[e][chosen] - (long long int)CostMat[chosen][e];
        }
    }

    free(scores);
    free(rcl);
    free(unplaced);
}

/*
 * grasp: main loop.
 *
 * Runs GRASP iterations until timeLimitSec seconds have elapsed.
 * Returns the cost of the best solution found, which is stored in bestSol.
 */
long long int grasp(long int* bestSol, double timeLimitSec, long long int targetCost, double* timeToTarget) {
    long int n = PSize;
    // s = [ ?, ?, ?, ..., ? ]
    long int* s = (long int*)malloc(n * sizeof(long int));
    long long int bestCost = LLONG_MIN;

    while (elapsed_time(REAL) < timeLimitSec) {
        /* 1. Construction */
        graspConstruct(s);
        long long int cost = computeCost(s);

        /* 2. Local search: VND with order Transpose -> Insert -> Exchange */
        cost = vnd(s, cost, VND_TIE);

        /* 3. Update best */
        if (cost > bestCost) {
            bestCost = cost;
            /* Copies n elements from s into bestSol */
            memcpy(bestSol, s, n * sizeof(long int));

            /* Early exit only if a target was given */
            if (timeToTarget != NULL && bestCost >= targetCost) {
                *timeToTarget = elapsed_time(REAL);
                free(s);
                return bestCost;
            }
        }
    }

    free(s);
    return bestCost;
}