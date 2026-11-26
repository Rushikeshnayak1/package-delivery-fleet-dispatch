# Package Delivery & Fleet Dispatch System
**Student:** Rushikesh Nayak  
**Course:** CSC-3422 / CSC-6021, Data Structures II  
**Institution:** Concordia University Chicago  
**Instructor:** Dr. Victor Govindaswamy  
**Assigned name in project sheet:** Rushikesh Pareshkumar Nayak  
**Scheduled class demonstration:** Thursday, December 3, 2026

A C++17 terminal application for synthetic package registration, priority dispatch,
driver/vehicle assignment, delivery outcomes, retries, and persistent delivery history.

## Start here on Ubuntu
This is a complete, self-contained implementation. Its interfaces and submenus are more
complete than the incremental version you have been typing. Extract into its own folder
and use this folder as a whole. Keep your existing MyDispatchProject for learning.

1. Install tools if necessary: `sudo apt update` then `sudo apt install build-essential python3 unzip`.
2. Extract the ZIP. Open a terminal inside `Rushikesh_Dispatch_Ubuntu`.
3. Run `bash build_ubuntu.sh`, then `./dispatch`.
4. The included sample snapshot loads 12 synthetic shipments automatically. Route R001,
   drivers D001/D002, and vehicles V001/V002 already exist.
5. Run `bash test_ubuntu.sh` for C++ checks and real-process integration tests.
6. Read `UBUNTU_START.md` for the exact menus and demonstration steps.

## Optional Windows instructions
1. Extract the entire ZIP to a normal folder. Keep `include`, `src`, and `data` together.
2. Use a recent MinGW-w64 GCC compiler with C++17 support. Open a terminal in this folder.
3. Run `build_windows.bat`. If `g++` is not recognized, install/configure your compiler first.
4. Run `dispatch.exe`. The included `data/dispatch.txt` contains 12 synthetic shipments,
   two available drivers, two vehicles, and two routes.
5. Main menu 2, option 1 shows the resource IDs. Main menu 4 shows reports.
6. To start a completely separate demo, run `dispatch.exe demo_data`, choose 7 and enter 6.
   The program will create that folder when saving. Demo seeding only accepts an empty center.

PowerShell may require `./dispatch.exe` and `./build_windows.bat`.
Do not compile just `main.cpp`: the implementation is spread across several `.cpp` files.
No third-party C++ libraries are required. GCC 9 or newer is a practical baseline.
This package was compiled/tested using Linux GCC 14.2, not executed on Windows here.

## Build commands
Linux/macOS with a suitable g++: `make` then `./dispatch`.

Direct build, on one line:
```sh
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude src/Domain.cpp src/DispatchCenter.cpp src/Persistence.cpp src/Performance.cpp src/Application.cpp src/main.cpp -o dispatch
```
On Windows, change the output to `dispatch.exe`.
C++17 is needed for `std::filesystem`. The program intentionally uses explicit standard
headers rather than `bits/stdc++.h`.

## Tests and benchmarks
- `make test`: 66 C++ checks, including randomized workflows and independent heap ordering checks.
- `python3 tests/test_cli.py`: six integration scenarios that launch real processes.
- Windows: `test_windows.bat`; Python integration tests are optional if Python is unavailable.
- `./dispatch --benchmark evidence`: isolated synthetic benchmarks. Does not change live records.
- Menu 6 runs benchmarks into the current data folder's `benchmarks` subfolder.
- Each benchmark run appends 90 measurements: 3 sizes x 5 repetitions x 6 operations.
  To compare a new run alone, use a fresh output folder.
- `evidence/` contains actual results collected for this package and environment notes.
- AddressSanitizer and UndefinedBehaviorSanitizer passed with leak detection disabled.
  LeakSanitizer cannot run under this host's tracing environment. This is not a leak-test claim.

## Menu map
0 Save and Exit
1 Shipments: Add / Find by tracking / Find by status / View all / Update / Cancel / Delete
2 Resources: View / Add, rename, delete driver / Add, delete vehicle / Add, delete route
3 Dispatch: Dispatch next / Mark delivered / Mark failed / Retry / View assignments
4 Reports: Status summary / Ranked shipments / Driver workload / Permanent delivery history
5 Persistence: Save / Load-reload / Export backup / Status
6 Isolated benchmark
7 Generate synthetic seed data into an empty center

## Architecture and files
- `src/main.cpp`: argument handling and application entry.
- `Application`: menus, input validation, and user-facing timing.
- `DispatchCenter`: workflow rules and composition of domain objects and custom structures.
- `Shipment`: abstract base. Standard, Express, and Fragile classes override priority, handling, clone.
- `Vehicle`: abstract base. Van and Truck override vehicle instructions and clone.
- `Driver`, `Route`, `Assignment`, `DeliveryEvent`: private state and public interfaces.
- `LinkedList<T>` / `Node<T>`: owned custom nodes with deep copy and Rule of Three.
- `Queue<T>`: custom FIFO composed of `LinkedList<T>`.
- `PriorityQueue<T,Higher>`: custom binary heap, backed by a vector.
- `HashTable<T>`: custom separate chaining using `vector<LinkedList<pair<string,T>>>`.
- `Persistence`: versioned text snapshot and recoverable file replacement.
- `Performance`: steady-clock measurements and CSV logs.
Templates are defined in headers so the compiler can instantiate them.
All headers use guards. UI, domain, persistence, and timing have separate responsibilities.

## Dispatch rules and assumptions
Express priority = 3, Fragile = 2, Standard = 1. Equal priority uses original registration
sequence, including a retried shipment. The first available driver is assigned first.
A driver returns to the tail after success or failure. Select the smallest free vehicle
that can carry the top shipment. One driver and one vehicle carry one active shipment.
The system does not bypass the highest-priority package if no available vehicle fits it.
This intentionally exposes capacity shortages. Add a suitable vehicle or cancel the parcel.
This is a classroom policy, not an optimization of commercial route planning.

States: Pending -> Dispatched -> Delivered or Failed. Failed -> Pending for retry.
Pending/Failed -> Cancelled. Edits are permitted only while Pending/Failed.
An active shipment cannot be deleted or cancelled. Busy resources cannot be deleted.
Routes cannot be deleted while any current shipment references them.
Tracking numbers are unique, case-sensitive, immutable, and never reused after deletion.
History remains after deletion and can be queried in Reports without a current record.
Shipment type, route, and weight stay fixed after registration to preserve dispatch rules.
Text accepts 1-200 nonblank characters and rejects control characters. Values are synthetic.

## OOP evidence
- Private members, getters, validated setters, const-reference parameters, and const queries.
- Default and parameterized constructors for domain classes.
- Explicit copy constructors in Shipment, DispatchCenter, and LinkedList.
- DispatchCenter clones polymorphic objects so copies do not share mutable shipments/vehicles.
- LinkedList owns raw nodes and implements destructor, copy constructor, and copy assignment.
- `Shipment::operator<<`, `operator==`, and `operator<` have distinct meanings.
- Runtime virtual behavior affects heap priority, handling text, and vehicle output.
- Queue< string > contains LinkedList< string >, which uses Node< string >.
- HashTable< shared_ptr<Shipment> > also contains nested templated bucket types.

## Persistence format
`data/dispatch.txt` begins `DISPATCH 1`. Records are whitespace-separated, with
`std::quoted` for string fields and 17-digit double precision. Quote/backslash escaping
round-trips through `std::quoted`. Multi-line text is rejected at input.
`NEXT` stores the next registration sequence.
`R`: route ID, destination. `D`: driver ID, name. `V`: type, ID, capacity.
`S`: type, tracking, recipient, address, weight, route, sequence, status, attempts.
`A`: shipment, driver, vehicle. `Q`: available driver in FIFO order.
`E`: UTC timestamp, tracking, action, detail. `END`: current shipment count.
The exact implementation is in DispatchCenter::writeSnapshot/readSnapshot.

Save writes `.tmp`, checks write/flush/close, retains old target as `.bak`, then renames
new target into place. Failed replacement attempts to restore old target.
Normal exit saves automatically. EOF also attempts to save. Startup loads existing data.
If the primary is absent but a backup exists, startup restores backup data in memory.
If an existing primary is corrupt, startup stops and preserves it. Repair it or use a
separate data directory. There is no silent overwrite of a corrupt primary.
Reload parses and validates a separate center before swapping with the live one.
Export writes the same complete format to a user-chosen path.
This single-process design has no concurrent writer locking, fsync guarantee, or database
transaction protocol. A power failure can require manual backup recovery.

## Performance interpretation
Definitions: n shipments, v vehicles, a active assignments, e events.
- Hash lookup expected O(1), worst O(n) for collisions. Rehash is occasional O(n).
- Heap insert/pop O(log n). Queue enqueue/dequeue O(1).
- Dispatch includes vehicle scan and busy-assignment checks: expected O(log n + v*a).
- Full delete/cancel filters the pending heap and heapifies: O(n), even with fast hash erase.
- Ranked report O(n log n). Status filtering O(n). History filtering O(e).
- Save/load include invariant validation using sets and a copied heap, so they are not
  claimed to be simple O(n) file operations. Validation includes O(n log n + v*a)
  shipment/heap work; events are serialized/parsed in O(e). Resource checks add their own costs.
- Benchmark lookup values measure n successful lookups, including key construction.
  They are batch durations, not per-lookup latency.
- `save_snapshot` includes full validation and filesystem operations. `load_snapshot`
  includes parsing, heap construction, and validation. Workload here holds resources small.
- Interactive timing may include terminal I/O. Dedicated benchmarks exclude menu printing
  from timed operations. Very short operations are sensitive to timer and scheduling noise.
See `docs/Technical_Report.pdf` and `evidence/performance_summary.csv` for measured values.

## Portfolio artifacts
- [Final poster PowerPoint](poster/Dispatch_Project_Poster.pptx)
- [Updated architecture UML](uml/Dispatch_System_Architecture_Professional.pdf)
- [Updated class UML](uml/Dispatch_Class_UML_Professional.pdf)
- Architecture UML: `uml/System_Architecture.pdf` and `.png` plus editable `.dot` source.
- Class UML: `uml/Class_Diagram.pdf` and `.png` plus editable `.dot` source.
- Presentation: `presentation/Rushikesh_Dispatch_Presentation.pptx`.
- Poster: `poster/Rushikesh_Dispatch_Poster.pdf`.
- Report and study guide: `docs/Technical_Report.pdf`, `docs/Beginner_Guide.pdf`.
- Video/demo script: `docs/Presentation_and_Demo_Script.md`.
- LinkedIn and YouTube drafts: `docs/Publishing_Drafts.md`.
- Blackboard checklist: `docs/Submission_Checklist.md`.

## Public links - complete after publishing
GitHub repository: PENDING PUBLICATION  
YouTube presentation: PENDING YOUR RECORDING AND PUBLICATION  
LinkedIn post: PENDING PUBLICATION

Replace these entries with your real links and cross-link all three locations.
This local package does not supply a video recording, a LinkedIn tag, a public repository,
or the required eight meaningful commits over four real development days.
Use `docs/Development_Plan.md` for honest future milestones. Do not backdate commits.

## Understanding and assistance
Prepared with AI assistance at the student's request. Study, run, modify, verify, and be
able to explain every submitted element. Follow your instructor's rules on assistance and
include any disclosure required by the course. Do not claim tests ran on your Windows
laptop until you run them there. This package does not guarantee a grade.
