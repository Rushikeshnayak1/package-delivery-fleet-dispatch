# Ubuntu quick start for Rushikesh Nayak

This archive is the complete application, supplied separately from your learning folder.
The same assigned domain is implemented, with expanded classes, functions and submenus.
Use the included source files together. The class APIs differ from the partial tutorial.

## Build and run
Extract the ZIP, open Terminal inside `Rushikesh_Dispatch_Ubuntu`, then run:

```bash
bash build_ubuntu.sh
./dispatch
```

If needed, install the tools first:

```bash
sudo apt update
sudo apt install build-essential python3 unzip
```

Direct compilation alternative (one command):

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude src/Domain.cpp src/DispatchCenter.cpp src/Persistence.cpp src/Performance.cpp src/Application.cpp src/main.cpp -o dispatch
```

There are 15 application source/header files: 9 headers in include/ and 6 .cpp files
in src/. Template definitions are in headers. Tests and evidence are additional.
The instructor does not prescribe the number 15; it is this implementation's organization.

## Existing demo records
Startup loads data/dispatch.txt, which contains 12 synthetic shipments PKG1..PKG12,
drivers D001 and D002, van V001 (100 kg), truck V002 (1000 kg), and routes R001/R002.
These sample names and addresses are fictional. Keep the sample snapshot in data/.

## Main menu and first workflow
1 Shipments: add / tracking search / status search / view all / update / cancel / delete.
2 Drivers, vehicles and routes: view / add / rename driver / delete resources.
3 Dispatch and delivery: dispatch next / delivered / failed / retry / assignments.
4 Reports: status summary / ranked shipments / driver workload / history.
5 Persistence: save / load-reload / export / status.
6 Isolated performance benchmark.
7 Generate demo records, only in an empty center.
0 Save and exit.

To inspect the included sample, use main 2, submenu 1, then 0 to return.
Use main 1, submenu 2, enter PKG2 to search, then 0 to return.
Use main 3, submenu 1 to dispatch. Initially PKG2 wins because it is the earliest
Express shipment. D001 is the first driver and V001 is the smallest fitting free vehicle.
In the same dispatch submenu, choose 3, tracking PKG2, and note `Recipient unavailable`.
This marks it Failed and releases resources. Choose 4 and enter PKG2 to retry.
Choose 1 to dispatch again. D002 is now first in the available-driver queue.
Choose 2, tracking PKG2, and note `Delivered safely`. Return with 0.
Main 4 provides the reports. Main 0 saves and exits. Run ./dispatch again and find PKG2
under Shipments to verify Delivered and two attempts.

## Register a new shipment
Use main 1, submenu 1. Enter Standard, Express, or Fragile exactly as shown, then a
unique tracking number, synthetic recipient, synthetic address, positive weight,
and existing route ID R001 or R002. IDs are case sensitive. Avoid leading/trailing
spaces. This version asks for an address as well as the fields used in the lessons.

## Start a separate clean rehearsal

```bash
./dispatch rehearsal_data
```

Use a new, unused folder name for a clean start. Main 7 seeds demo records when empty.
The current data folder's records are kept separate. A seed operation does not overwrite
existing records. Explicit Save/Load and normal exit persistence use that folder.

## Tests and benchmarks

```bash
bash test_ubuntu.sh
./dispatch --benchmark my_benchmark_results
```

The benchmark uses 100, 1,000 and 10,000 synthetic shipments, five repetitions, and
six measured operations. Timing values are microseconds. The find batch measures n
lookups, not one lookup. Very short timings are host dependent. Do not claim they prove
Big-O. The command appends results; use a new folder to isolate a new run.
The benchmark uses separate synthetic state and does not edit your live delivery records.

## Files to study
Begin with docs/Beginner_Guide.pdf. Then read src/main.cpp, include/Domain.h,
src/Domain.cpp, the custom structures, src/DispatchCenter.cpp, src/Persistence.cpp,
and finally the menu code in src/Application.cpp. The full source listing is in
 docs/Source_Code_Listing.pdf. The diagram sources are editable Graphviz .dot files.

## Remaining course deliverables
The ZIP includes poster and presentation drafts with publication-pending text.
Add your real GitHub, YouTube, and LinkedIn URLs after publishing. Your recording,
actual instructor tag, genuine commit history, live demonstration and Blackboard
submission are still required. See docs/Submission_Checklist.md.

The included technical report's timing table uses the original preserved benchmark
run in evidence/performance.csv. New Ubuntu verification output is stored separately
under evidence/ubuntu_verification/ so the two runs are not confused.
