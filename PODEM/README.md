# ECE 6140 Final Project - PODEM

## 1. Overview

This project implements the Path-Oriented Decision Making (PODEM)
algorithm for generating test vectors for single stuck-at faults
in combinational logic circuits.

The generated test vectors are verified using the deductive fault
simulator developed in Project Part 2.

The implementation supports:
- Fault activation
- D-frontier selection
- Objective selection
- Backtrace
- Forward implication
- X-path checking
- Recursive backtracking
- Undetectable fault identification
- Deductive fault verification

A conservative primary input search is used when a suitable
PODEM objective cannot be determined.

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
| podem.cpp | PODEM implementation |
| required_faults.txt | List of 32 required faults |
| run_all.ps1 | Automated batch execution script |
| redundant_test.txt | Small circuit for undetectable fault testing |
| s27.txt | S27 benchmark circuit |
| s298f_2.txt | S298 benchmark circuit |
| s344f_2.txt | S344 benchmark circuit |
| s349f_2.txt | S349 benchmark circuit |
| podem_results.txt | Generated batch simulation results |
| README.md | Compilation and execution instructions |

The PODEM program reuses the original netlist parser and deductive
fault simulation functions from:

../Deductive_FS/part2_simulator.cpp

The PODEM and Deductive_FS folders must therefore remain in the
same parent directory.

## 4. Compilation

Open a PowerShell terminal in the PODEM folder.

Compile the program using:

```powershell
g++ -std=c++11 -O2 -Wall -Wextra podem.cpp -o podem.exe
```

Successful compilation generates podem.exe.

## 5. Netlist Format

The circuit netlist contains gate descriptions, primary inputs,
and primary outputs.

Each gate is specified using its type, input nets, and output net.

Example:

```text
INV 1 2
AND 1 2 3
INPUT 1 -1
OUTPUT 3 -1
```

The -1 value indicates the end of the primary input or output list.

Supported gate types include AND, NAND, OR, NOR, INV, NOT,
BUF, XOR, and XNOR.

## 6. Running PODEM for a Single Fault

The command format is:

```powershell
.\podem.exe <netlist> <fault_net> <stuck_at_value>
```

The stuck-at value must be either 0 or 1.

Example:

```powershell
.\podem.exe s27.txt 16 0
```

Expected output:

```text
Fault: 16 SA0
Search nodes: 5
Vector: 0001000
Good outputs: 0100
Deductive verification: PASS
```

The generated test vector follows the primary input order
specified in the circuit netlist.

Unassigned primary inputs are assigned logic 0 before
deductive fault verification.

## 7. Running All Required Faults

The required_faults.txt file contains the circuit filename,
fault net number, and stuck-at value for each required fault.

Example:

```text
s27.txt 16 0
s27.txt 10 1
s27.txt 12 0
```

Run the automated batch script using:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\run_all.ps1
```

The script executes PODEM for all 32 required faults and saves
the results to podem_results.txt.

The expected final summary is:

```text
========== FINAL SUMMARY ==========
Verified faults: 32
Failed verification: 0
Undetectable faults: 0
Results saved to podem_results.txt
```

## 8. Undetectable Fault Testing

The redundant_test.txt file contains the following circuit:

```text
INV 1 2
AND 1 2 3
INPUT 1 -1
OUTPUT 3 -1
```

The circuit implements Y = A AND NOT(A), which always produces 0.

Run:

```powershell
.\podem.exe redundant_test.txt 3 0
```

Expected output:

```text
Fault: 3 SA0
Search nodes: 3
UNDETECTABLE
```

To test a detectable fault on the same circuit, run:

```powershell
.\podem.exe redundant_test.txt 3 1
```

Expected output:

```text
Fault: 3 SA1
Search nodes: 2
Vector: 0
Good outputs: 0
Deductive verification: PASS
```

## 9. Output Description

For a detectable fault, the program reports:

- Fault: Target net and stuck-at value.
- Search nodes: Number of recursive search calls.
- Vector: Generated binary test vector.
- Good outputs: Fault-free primary output values.
- Deductive verification: PASS or FAIL.

If no detecting test vector exists, the program reports
UNDETECTABLE.

Single fault results are displayed in the terminal.
Batch execution results are also saved in podem_results.txt.

## 10. Validation Results

| Circuit | Required Faults | Verified Faults |
|---|---:|---:|
| S27 | 8 | 8 |
| S298 | 8 | 8 |
| S344 | 8 | 8 |
| S349 | 8 | 8 |
| Total | 32 | 32 |

All 32 required faults were successfully detected and verified
using the deductive fault simulator.

Manual test vector comparisons were also performed for two
faults in S27, and undetectable fault handling was validated
using a separate redundant circuit.