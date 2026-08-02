/*
 * To run C code with GCC on Windows, you need to install MinGW-w64 (Minimalist GNU for Windows), which includes GCC.
 * 1. Go to msys2.org and download the installer
 * 2. Run the installer and follow the setup steps
 * 3. Open the MSYS2 terminal and run:
 *    $ pacman -S mingw-w64-ucrt-x86_64-gcc
 * 4. Add GCC to your system PATH: C:\msys64\ucrt64\bin
 * Then verify if it works by opening Command Prompt and typing:
 *    $ gcc --version
 *
 * You need to edit the existing Path variable instead. A new variable won't help Windows find the command.
 * Under "System variables", scroll down and find the existing Path variable
 * Click on Path -> click "Edit" -> Click "New" and paste: "C:\msys64\ucrt64\bin"
 * Then you can open a fresh Command Prompt and run gcc --version.
 */

/*
 * To compile the project, use the following command:
 *   $ gcc instance.c optimization.c timer.c utilities.c algorithms.c cw.c vnd.c main_teacher.c main_lop.c main_vnd.c main.c -o LOP
 *
 * The above GCC command silently fails with a linkage error; I couldn’t find a fix.
 * However, you can build the solution using Visual Studio instead.
 * This will create a .exe file in the folder ./LOP/x64/Debug.
 * For example:
 * C:\Users\user\vub\master_ai\semester_2\heuristic\task\LOP\x64\Debug
 */
 
/*
 * ============================
 * HOW TO RUN THE PROGRAM
 * ============================
 *
 * General format:
 *   ./LOP(.exe) -m <lop|vnd|sls> -i <instance_file> [-b <best_known_value>] [SLS OPTIONS]
 *
 * ------------------------------------------------------------
 * 1. COMMON OPTIONS (ALL MODES)
 * ------------------------------------------------------------
 *
 * -m <lop|vnd|sls>
 *      Selects which algorithm to run:
 *        - lop : Iterative improvement (12 combinations of:
 *                initial solution × neighbourhood × pivot rule)
 *
 *        - vnd : Variable Neighbourhood Descent (CW start solution,
 *                two neighbourhood orderings tested)
 *
 *        - sls : Stochastic Local Search (see extra options below)
 *
 * -i <instance_file>
 *      Path to the input instance file.
 *
 * -b <best_known_value>   (optional)
 *      Known optimal/best cost for the instance.
 *      Used to compute deviation from optimum.
 *      Values are available in:
 *        ./LOP/data/best_known/best_known.txt
 *
 * ------------------------------------------------------------
 * 2. SLS-SPECIFIC OPTIONS (ONLY FOR -m sls)
 * ------------------------------------------------------------
 *
 * -r <target_cost>
 *      Target solution cost to reach.
 *      The algorithm stops early if this cost is achieved.
 *
 * -R <repetitions>
 *      Number of independent runs of the algorithm.
 *      Each run:
 *        - starts from scratch (new random seed)
 *        - runs until target is reached OR cutoff time is exceeded
 *
 * ------------------------------------------------------------
 * 3. SLS TERMINATION RULE
 * ------------------------------------------------------------
 *
 * Each run stops when:
 *   1) target_cost is reached, OR
 *   2) time limit is exceeded
 *
 * Time limit definition:
 *   time_limit = 500 × (average VND time for this instance size)
 *
 * Maximum runtime per repetition:
 *   cutoff = 10 × time_limit
 *
 * ------------------------------------------------------------
 * 4. OUTPUT
 * ------------------------------------------------------------
 *
 * Results are printed to stdout and saved to:
 *   <instance_name>-sls-result.csv   (SLS only)
 *
 * ------------------------------------------------------------
 * 5. EXAMPLES
 * ------------------------------------------------------------
 *
 * LOP:
 *   ./LOP(.exe) -m lop -i data/instances/N-be75eec_150 -b 3482828
 *
 * VND:
 *   ./LOP -m vnd -i data/instances/N-be75eec_150
 *
 * SLS:
 *   ./LOP -m sls -i data/instances/N-be75eec_150 -r 3500000 -R 20
 *
 * ------------------------------------------------------------
 * 6. BATCH EXECUTION (SLS)
 * ------------------------------------------------------------
 *
 * To instantly run sls for all instance files in the instances folder:
 * Windows (PowerShell):
 *   Get-ChildItem "..\..\data\instances" | ForEach-Object {
 *       ./Implementation_exercise_2.exe -m sls -i $_.FullName -r <target> -R <reps>
 *   }
 *
 * Linux/Mac:
 *   for f in ../../data/instances/*; do
 *       ./Implementation_exercise_2 -m sls -i "$f" -r <target> -R <reps>
 *   done
 *
 * ------------------------------------------------------------
 * 7. BATCH EXECUTION (SLS) WITH BEST KNOWN COST
 * ------------------------------------------------------------
 * 
 * To instantly run for all instance files in the instances folder with the associated optimal cost:
 * Windows (PowerShell):
 * $ $best = @{}
   Get-Content "..\..\data\best_known\best_known.txt" | ForEach-Object {
       $parts = $_ -split "\s+"
       if ($parts.Count -ge 2) { $best[$parts[0]] = $parts[1] }
   }
   Get-ChildItem "..\..\data\instances" -File| Where-Object { $_.Name -like "*150*" } | ForEach-Object {
       $b = $best[$_.Name]
       if ($b) { ./Implementation_exercise_2.exe -m sls -i $_.FullName -b $b -r <target> -R <reps>}
       else     { ./Implementation_exercise_2.exe -m sls -i $_.FullName -r <target> -R <reps>}
   }
 *
 * Linux/Mac:
   $ for f in ../../data/instances/*150*; do
       name=$(basename "$f")
       b=$(awk -v n="$name" '$1 == n {print $2}' ../../data/best_known/best_known.txt)
       if [ -n "$b" ]; then
           ./Implementation_exercise_2 -m <lop|vnd|sls> -i "$f" -b "$b" -r <target> -R <reps>
       else
           ./Implementation_exercise_2 -m <lop|vnd|sls> -i "$f" -r <target> -R <reps>
       fi
   done
 */

#include <stdio.h>
#include <string.h>

// Forward declarations
int main_lop(int argc, char** argv);
int main_vnd(int argc, char** argv);
int main_sls(int argc, char** argv);

int main(int argc, char** argv) {
    if (argc < 2) {
        printf("Usage: %s -m <lop|vnd> -i <file> [-b <value>]\n", argv[0]);
        return 1;
    }

    // Find and consume the -m flag, build a new argv without it
    char* mode = NULL;
    char* filtered[64];
    int filteredCount = 0;
    filtered[filteredCount++] = argv[0];

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-m") == 0 && i + 1 < argc) {
            mode = argv[++i];  // consume both -m and its value
        }
        else {
            filtered[filteredCount++] = argv[i];
        }
    }

    if (mode == NULL) {
        printf("Error: -m <lop|vnd> is required.\n");
        printf("Usage: %s -m <lop|vnd|sls> -i <file> [-b <value>]\n", argv[0]);
        return 1;
    }

    if (strcmp(mode, "lop") == 0) {
        return main_lop(filteredCount, filtered);
    }
    else if (strcmp(mode, "vnd") == 0) {
        return main_vnd(filteredCount, filtered);
    }
    else if (strcmp(mode, "sls") == 0) {
        return main_sls(filteredCount, filtered);
    }
    else {
        printf("Unknown mode: %s. Use 'lop', 'vnd', or 'sls'.\n", mode);
        return 1;
    }
}