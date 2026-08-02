# LOP Project – Build & Run Instructions

---

# 1. Compiling the Project

## 1. Windows 11

### Option 1: GCC (MinGW-w64 via MSYS2)

#### Step 1: Install MSYS2

Download and install MSYS2 from: [https://www.msys2.org](https://www.msys2.org)

#### Step 2: Install GCC

Open the MSYS2 app/terminal and run:

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc
```

#### Step 3: Add GCC to PATH

Add the following directory to your system PATH: `C:\msys64\ucrt64\bin`

Instructions:

- In Windows Search, type "system variables" and select "Edit the system environment variables."
- Click "Environment Variables…". In the System variables section, scroll down and select "Path."
- Make sure you edit the existing Path variable, creating a new one will not work. Windows must update the existing PATH to find the command.
- Click "Edit" -> "New", then add: `C:\msys64\ucrt64\bin`.
- Click "OK" on all windows to save and close.

#### Step 4: Verify Installation

Open a new Command Prompt and run:

```bash
gcc --version
```

#### Step 5: Compile the Project

Run the following command inside the `./Implementation_exercise_2/Implementation_exercise_2` directory, where all the C source files referenced in the command are located:

```bash
gcc instance.c optimization.c timer.c utilities.c algorithms.c cw.c vnd.c main_lop.c main_vnd.c main.c grasp.c aco.c main_sls.c -o Implementation_exercise_2
```

After the build is complete, the executable (`Implementation_exercise_2.exe`) will be located in the same `./Implementation_exercise_2/Implementation_exercise_2` directory where you ran the gcc command.

---

### Option 2: Visual Studio

#### Step 1: Install Visual Studio

Download and install Visual Studio from: [https://visualstudio.microsoft.com/downloads/](https://visualstudio.microsoft.com/downloads/)

#### Step 2: Open Project

Open the `Implementation_exercise_2.slnx` project file in Visual Studio. (You can find it in the root Implementation_exercise_2 folder.)

#### Step 3: Build Project

In the top menu, click "Build", then select "Rebuild Solution" from the dropdown.

After the build is complete, the executable (`Implementation_exercise_2.exe`) will be generated in the `./Implementation_exercise_2/x64/Debug/` directory.

---

## 2. macOS

To compile C code on macOS using GCC (Apple Clang):

1. Open a Terminal and install the Xcode Command Line Tools by running:
   ```bash
   xcode-select --install
   ```
2. Follow the popup instructions to complete the installation.
3. Verify the installation by opening a new Terminal and running:
   ```bash
   gcc --version
   ```
   You should see output like: "Apple clang version ...".

Run the following command inside the `./Implementation_exercise_2/Implementation_exercise_2` directory (on macOS, the top-level folder may be `Implementation_exercise_2-main` depending on how the project was extracted):

```bash
gcc instance.c optimization.c timer.c utilities.c algorithms.c cw.c vnd.c main_lop.c main_vnd.c main.c grasp.c aco.c main_sls.c -o Implementation_exercise_2
```

After the build completes, the executable (`Implementation_exercise_2`) will be located in the same `./Implementation_exercise_2/Implementation_exercise_2` (or `./Implementation_exercise_2-main/Implementation_exercise_2`) directory where you ran the gcc command.

---

## 3. Linux

To compile C code on Linux, you need to install GCC (GNU Compiler Collection).

1. Install GCC. Depending on your distribution, use one of the following commands:

   - **Ubuntu / Debian:**
     ```bash
     sudo apt update
     sudo apt install build-essential
     ```
   - **Fedora:**
     ```bash
     sudo dnf install gcc
     ```
   - **Arch Linux:**
     ```bash
     sudo pacman -S base-devel
     ```

2. Verify the installation by opening a new Terminal and running:
   ```bash
   gcc --version
   ```

Run the following command inside the `./Implementation_exercise_2/Implementation_exercise_2` directory:

```bash
gcc instance.c optimization.c timer.c utilities.c algorithms.c cw.c vnd.c main_lop.c main_vnd.c main.c grasp.c aco.c main_sls.c -o Implementation_exercise_2
```

After the build completes, the executable (`Implementation_exercise_2`) will be located in the same `./Implementation_exercise_2/Implementation_exercise_2` directory where you ran the gcc command.

---

# 2. Running the Project

## 1. Run a Single Instance

### Command Format

```bash
./Implementation_exercise_2(.exe) -m sls -i <input_file> [-b <best_known_value>]
```

### Notes

- `-m sls`: Runs the two SLS algorithms:
  - **GRASP** (Greedy Randomized Adaptive Search Procedure): a simple SLS method that iterates a randomised greedy construction phase followed by VND local search.
  - **ACO** (Ant Colony Optimisation, Ant System variant): a population-based SLS method where a colony of ants construct solutions guided by pheromone trails and a greedy heuristic.
- Replace `<input_file>` with the path to your instance file.
- Replace `<best_known_value>` with the most optimal known cost for that instance.
  - This is optional but allows the program to calculate deviation from the best known.
  - The optimal costs can be found in `./Implementation_exercise_2/data/best_known/best_known.txt`.
- The command must be executed from the directory containing the executable (see above).

### Termination Criterion

The time limit is computed automatically for each instance:

```
time_limit = 500 × (average VND time on that instance)
```

The average VND time is measured empirically by running VND 5 times on a CW-initialised solution at the start of each run. This means no manual time limit needs to be set, the program handles it per instance.

### Example (Windows – Command Prompt)

```bash
C:\Implementation_exercise_2\x64\Debug> ./Implementation_exercise_2.exe -m sls -i ..\..\data\instances\N-be75eec_150 -b 3482828
```

### Linux / macOS

```bash
./Implementation_exercise_2/Implementation_exercise_2> ./Implementation_exercise_2 -m sls -i ../data/instances/N-be75eec_150 -b 3482828
```

> **Warning:** If you compile using Visual Studio, the `.exe` will be in `./Implementation_exercise_2/x64/Debug/`, so paths use `..\..\data\instances`. If you compile with gcc, the executable is in `./Implementation_exercise_2/Implementation_exercise_2/`, so paths use `..\data\instances` (Windows) or `../data/instances` (Linux/macOS).

---

## 2. Run All Instances of Size 150 with Best Known Values

### Windows (PowerShell)

```powershell
$best = @{}
Get-Content "..\..\data\best_known\best_known.txt" | ForEach-Object {
    $parts = $_ -split "\s+"
    if ($parts.Count -ge 2) { $best[$parts[0]] = $parts[1] }
}
Get-ChildItem "..\..\data\instances" -File | Where-Object { $_.Name -like "*150*" } | ForEach-Object {
    $b = $best[$_.Name]
    if ($b) { ./Implementation_exercise_2.exe -m sls -i $_.FullName -b $b }
    else     { ./Implementation_exercise_2.exe -m sls -i $_.FullName }
}
```

### Linux / macOS

```bash
for f in ../../data/instances/*150*; do
    name=$(basename "$f")
    b=$(awk -v n="$name" '$1 == n {print $2}' ../../data/best_known/best_known.txt)
    if [ -n "$b" ]; then
        ./Implementation_exercise_2 -m sls -i "$f" -b "$b"
    else
        ./Implementation_exercise_2 -m sls -i "$f"
    fi
done
```

Each instance produces a `<instance-name>-sls-result.csv` file with columns:
```
algorithm, cost, time_in_seconds, deviation_percentage
```

---

## 3. Run-Time Distribution (RTD) Analysis

Instead of running each algorithm once, RTD mode repeats each algorithm independently 25 times on the same instance to measure how quickly and how reliably it reaches a target solution quality.

### Additional Flags

| Flag | Description |
|------|-------------|
| `-r <target_cost>` | The cost threshold the algorithm must reach |
| `-R <repetitions>` | Number of independent repetitions (25 as per assignment) |

The cut-off time per repetition is automatically set to `10 × mean_vnd_time`.

### Choosing a Target

The target is derived from the best known value in `best_known.txt`, relaxed by a small percentage:

| Target quality | Multiplier |
|----------------|------------|
| Best known exactly | `$b × 1.0` |
| 0.1% worse | `$b × 0.999` |
| 0.25% worse | `$b × 0.9975` |
| 0.5% worse | `$b × 0.995` |

### Run RTD on the First Two Instances of Size 150

#### Windows (PowerShell)

```powershell
$best = @{}
Get-Content "..\..\data\best_known\best_known.txt" | ForEach-Object {
    $parts = $_ -split "\s+"
    if ($parts.Count -ge 2) { $best[$parts[0]] = $parts[1] }
}

$first2 = Get-ChildItem "..\..\data\instances" -File |
          Where-Object { $_.Name -like "*150*" } |
          Sort-Object Name |
          Select-Object -First 2

foreach ($f in $first2) {
    $b = $best[$f.Name]
    if ($b) {
        # Target = 0.5% worse than best known
        $target = [math]::Floor([long]$b * 0.995)
        Write-Host "Instance: $($f.Name)  best_known: $b  target: $target"
        ./Implementation_exercise_2.exe -m sls -i $f.FullName -b $b -r $target -R 25
    }
}
```

#### Linux / macOS

```bash
first2=$(ls ../../data/instances/*150* | sort | head -2)
for f in $first2; do
    name=$(basename "$f")
    b=$(awk -v n="$name" '$1 == n {print $2}' ../../data/best_known/best_known.txt)
    if [ -n "$b" ]; then
        # Target = 0.5% worse than best known
        target=$(echo "$b * 0.995" | awk '{printf "%d", $1}')
        echo "Instance: $name  best_known: $b  target: $target"
        ./Implementation_exercise_2 -m sls -i "$f" -b "$b" -r "$target" -R 25
    fi
done
```

Each instance produces a `<instance-name>-rtd.csv` file with columns:
```
algorithm, repetition, time_to_target, cost
```
Where `time_to_target` is `NA` if the target was not reached within the cut-off.

---

# 3. Project Structure Overview

In addition to the executable file located in `./Implementation_exercise_2/x64/Debug/`, the project includes the following results directories:

## 2. Results

This directory contains all files related to Exercise 2.1 (SLS algorithms: GRASP and ACO).

### `sls_results/`
Contains performance results for the SLS algorithms.
* **Instance result files (`.csv`)**: Named `<instance-name>-sls-result.csv`. Each file contains two results (one for GRASP and one for ACO).
* **command-output-sls.txt**: A text file capturing the command-line output from running the SLS algorithms on all instances of size 150 using the best-known values.
* **combine_csv_results.py**: A Python script that aggregates all CSV result files in the directory into a single text file.
* **combined-results.txt**: The final aggregated results produced by the Python script.

### `rtd_results/`
Contains data for Run-Time Distributions (RTD), produced using the `-r` and `-R` flags.
* **RTD result files (`.csv`)**: Named `<instance-name>-rtd.csv`. Contains 25 repetitions per algorithm, recording the time required to reach the target cost.
* **command-output-rtd.txt**: A text file capturing the command-line output from running the RTD tests.
* **combine_csv_results.py**: A Python script that aggregates all RTD CSV files in the directory.
* **combined-results.txt**: The final aggregated RTD results.

### `Debug/..._analysis_results/`
Contains the output from statistical analysis and visualization scripts.
* **Statistical Plots (.pdf)**: Graphical visualizations generated by R statistical test scripts.
* **R Output (.txt)**: A text file containing the console output and statistical summaries from the R GUI.

---

## Source Code Location

The main source code is organized within a Visual Studio solution (`.slnx`). Since the project is named Implementation_exercise_2, all source files are located in `./Implementation_exercise_2/Implementation_exercise_2/`. On macOS, this may instead be `./Implementation_exercise_2-main/Implementation_exercise_2/`.

This directory contains:

- All C source files (`.c`), including the new `grasp.c`, `aco.c`, and `main_sls.c`
- All C header files (`.h`), including the new `grasp.h` and `aco.h`
- All R scripts used for statistical testing (`2_1_2_%_deviation_anaysis.R`, `2_1_3_correlation_plots_analysis.R`, `2_1_4_statistical_tests.R`)

---
