# ECE 6140 - Deductive Fault Simulator

## 1. Overview

This program implements a deductive fault simulator for
combinational logic circuits.

The simulator identifies single stuck-at faults detected by
specified input test vectors using fault-list propagation.

The implementation accounts for reconvergent paths by
simultaneously evaluating the affected gate inputs for
each candidate fault.

The simulator supports:

- Simulation of all modeled single stuck-at faults.
- Simulation of a user-specified fault list.
- Specified input vector simulation.
- Random test vector generation.
- Cumulative fault coverage calculation.
- Detection of unique faults across multiple test vectors.

This simulator is also used to verify test vectors generated
by the PODEM algorithm in the final project.

## 2. Simulation Environment

- Operating System: Windows
- Programming Language: C++11
- Compiler: MinGW GCC 6.3.0
- IDE: Visual Studio Code
- Terminal: PowerShell

No additional external libraries are required.

Check the compiler installation using:

```powershell
g++ --version
```

## 3. Files

| File | Description |
|---|---|
| part2_simulator.cpp | Deductive fault simulator source code |
| s27.txt | S27 benchmark circuit |
| s298f_2.txt | S298 benchmark circuit |
| s344f_2.txt | S344 benchmark circuit |
| s349f_2.txt | S349 benchmark circuit |
| detected_faults.txt | Specified-vector fault simulation results |
| README.md | Compilation and execution instructions |

## 4. Compilation

Open a PowerShell terminal in the Deductive_FS folder.

Compile the program using:

```powershell
g++ -std=c++11 -O2 -Wall -Wextra part2_simulator.cpp -o part2_simulator.exe
```

Successful compilation generates part2_simulator.exe.

## 5. Running the Simulator

Execute the simulator using:

```powershell
.\part2_simulator.exe
```

The program prompts the user to enter the circuit filename,
fault simulation mode, experiment type, and input vectors.

## 6. Circuit Netlist Format

The netlist specifies the logic gates, primary input nets,
and primary output nets.

Example:

```text
INV 1 2
AND 1 2 3
INPUT 1 -1
OUTPUT 3 -1
```

The supported gate types are AND, NAND, OR, NOR, INV, NOT,
BUF, XOR, and XNOR.

The gates are evaluated in topological order, which is
automatically determined by the program.

## 7. Specified Test Vector Simulation

Run:

```powershell
.\part2_simulator.exe
```

Enter the following responses when prompted:

```text
Circuit filename: s27.txt
Fault mode: 1
Experiment: 1
How many vectors? 2
Input vector 1: 1000100
Input vector 2: 0100000
```

Here, fault mode 1 selects all modeled stuck-at faults,
and experiment 1 selects specified input test vectors.

The expected results are:

```text
Output=1001, detected=10
Output=0011, detected=13
Wrote detected_faults.txt (total unique detected: 21)
```

The input vector bits must follow the primary input order
specified in the circuit netlist.

## 8. Viewing Simulation Results

The simulator generates detected_faults.txt.

View the results using:

```powershell
Get-Content .\detected_faults.txt
```

The output file contains:

- Applied input test vectors.
- Fault-free primary output values.
- Faults detected by each test vector.
- Number of faults detected by each vector.
- Unique faults detected across all vectors.

For the example in Section 7, test vector 1000100 detects
net 12 stuck-at-0, and test vector 0100000 detects
net 11 stuck-at-0.

These results verify the manually derived test vectors
and the corresponding PODEM-generated test vectors.

## 9. User-Specified Fault List

To simulate only selected faults, create a text file
containing the desired net numbers and stuck-at values.

For example, create faults.txt containing:

```text
12 0
11 0
```

Each line specifies a net number followed by its stuck-at value.

Run the simulator:

```powershell
.\part2_simulator.exe
```

Enter the following responses:

```text
Circuit filename: s27.txt
Fault mode: 2
Fault-list filename: faults.txt
Experiment: 1
How many vectors? 2
Input vector 1: 1000100
Input vector 2: 0100000
```

The simulator considers only the faults specified in faults.txt.

The results are written to detected_faults.txt.

## 10. Random Fault Coverage Simulation

The simulator also supports random test vector generation.

Run:

```powershell
.\part2_simulator.exe
```

Example input:

```text
Circuit filename: s27.txt
Fault mode: 1
Experiment: 2
Maximum number of random vectors: 10000
Random seed: 6140
```

The program generates random binary test vectors and
calculates cumulative fault coverage.

Fault coverage is calculated as:

Fault Coverage (%) = 100 x Unique Detected Faults / Total Faults

The following output files are generated:

- coverage.csv: Cumulative coverage after each test vector.
- coverage_summary.txt: Final coverage, detected fault list,
  and test counts required to exceed 75% and 90% coverage.

## 11. Output Files

| Output File | Description |
|---|---|
| detected_faults.txt | Fault lists for specified test vectors |
| coverage.csv | Cumulative random test coverage |
| coverage_summary.txt | Summary of random coverage experiment |

The output files are generated in the current working directory.

Existing output files with the same names are overwritten
when the corresponding experiment is executed again.

## 12. Integration with PODEM

The PODEM implementation reuses the netlist parser and
deductive simulation functions from part2_simulator.cpp.

Each generated PODEM test vector is passed to the deductive
fault simulator to verify that the target fault is detected
at a primary output.

All 32 required faults in the final project were
successfully verified using this simulator.