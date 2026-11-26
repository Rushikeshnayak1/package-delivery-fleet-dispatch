# Package Delivery & Fleet Dispatch System
Rushikesh Nayak • Concordia University Chicago • CSC-3422 / CSC-6021
Instructor: Dr. Victor Govindaswamy

## Abstract
This project implements a menu-driven C++17 application for a synthetic package delivery
office. A DispatchCenter coordinates shipments, drivers, vehicles, routes, active assignments,
and delivery events. Standard, Express, and Fragile shipment classes share an abstract
Shipment interface, while Van and Truck specialize Vehicle. Runtime polymorphism determines
shipment priority and handling instructions. A custom binary heap selects pending work,
a linked FIFO queue manages available drivers, and a separate-chaining hash table supports
tracking-number searches. Custom nested templates, private members, const interfaces,
validated setters, copy constructors, three overloaded operators, and deep-copy behavior
connect the course concepts to operational workflows. The system supports failed-delivery
retry, safe cancellation and deletion, reporting, explicit save/reload/export, and automatic
normal-exit persistence. A versioned text snapshot restores active assignments and driver
order. Reload validates a separate staged center before replacing live state. Testing covers
normal use, invalid inputs, empty structures, duplicate keys, memory-copy independence,
randomized transitions, and restart behavior. Benchmarks use three dataset sizes and five
repetitions, recording six operations with steady-clock timing. The results demonstrate
local implementation behavior and complement complexity analysis. The system is a
single-process educational application, with route optimization and stronger transactional
storage reserved for future work.

Keywords: C++17, polymorphism, templates, binary heap, FIFO queue, hashing, persistence.

## 1. Assignment and scope
Assigned application: Package Delivery & Fleet Dispatch System. The project includes a
200-point technical application and a 100-point professional evidence package. It models
synthetic parcel operations, not a live courier service. The scheduled student demonstration
is Thursday, December 3, 2026. Public repository history, a student-recorded video, a tagged
LinkedIn post, and live oral defense remain student actions.

## 2. Functional workflows
Startup loads saved records. Shipment menus add, find by tracking or status, view, update,
cancel, and delete records. Resource menus manage drivers, vehicles, and routes. Dispatch
uses service priority, original registration sequence, FIFO driver availability, and the
smallest free vehicle that fits. Delivery outcomes release resources. A failed delivery
can return to Pending. Status, ranked-shipment, driver-workload, and permanent-history
reports support review. A separate seed menu generates safe data only for an empty center.

## 3. Domain policies
Express outranks Fragile, which outranks Standard. Ties preserve original registration order,
including retry. Active deliveries reserve one driver and one vehicle. Lower-ranked parcels
do not bypass an infeasible top parcel. This intentional policy makes shortages visible.
Cancelled or delivered records cannot be retried. Busy resources and referenced routes
cannot be deleted. Tracking identifiers cannot be reused even after deletion.

## 4. Architecture
Application separates menu/input responsibilities from DispatchCenter workflow logic.
Domain classes expose public interfaces over private data. Custom structures support lookup,
scheduling, availability, and audit history. Persistence handles files through public snapshot
functions. Performance measures durations and appends CSV logs. The architecture UML and
class UML are separate files and represent the submitted code.

## 5. OOP and memory design
Shipment and Vehicle are abstract bases with virtual destructors. Derived classes override
meaningful behavior and clone themselves without slicing. DispatchCenter composes domain
objects and clones mutable polymorphic objects in its explicit copy constructor.
LinkedList implements the Rule of Three because it owns dynamically allocated nodes.
Its assignment operator uses copy-and-swap. Shipment copies its value state explicitly.
Three operators implement output, identity comparison, and dispatch-rank comparison.
Const getters and reference parameters limit unintended mutation. Public setters and
workflow transitions validate state. Header guards protect every header.

## 6. Custom structures and worked trace
Queue<T> contains LinkedList<T>, which uses Node<T>. HashTable<T> contains a vector of
linked key-value chains. PriorityQueue<T,Higher> implements sift-up, sift-down, removal,
and bottom-up heap restoration. The standard vector is storage, not the heap algorithm.

Trace: S1 Standard seq1, E1 Express seq2, F1 Fragile seq3, E2 Express seq4.
After insertion the heap is [E1,E2,F1,S1]. Removing E1 moves S1 to root and then sifts
E2 upward, leaving [E2,S1,F1]. Complete service order is E1,E2,F1,S1. An internal heap
array is not globally sorted. Ranked reporting separately sorts a temporary vector.

## 7. Persistence and error handling
Snapshots use version DISPATCH 1 and quoted text. NEXT, R, D, V, S, A, Q, E, and END
records preserve all required state. Writers check open/write/flush/close. A temporary file
and previous-version backup support recoverable replacement. Load constructs a separate
center and checks references, unique keys, resource exclusivity, queue contents, heap
contents, registration sequences, and the footer count before swapping it into live state.
A failed reload leaves live data unchanged. A corrupt startup file remains untouched.
If the primary is absent and a backup exists, startup can read the backup.
Invalid menu text and domain values produce readable messages rather than program crashes.
The design assumes a single writer and does not guarantee durability under power loss.

## 8. Testing evidence
The optimized GCC build passed 66 C++ checks and six CLI integration scenarios. Checks
include 10,000 hash entries, randomized heap values compared with independent sorting,
deep copies and self-assignment, dispatch priority, FIFO order, resource conflicts,
failed-delivery retry, cancellation, deletion, permanent history, exact snapshot round-trip,
malformed files, failed-load preservation, and 600 randomized workflow steps with invariant
checks after every step. CLI tests start actual processes and verify menu actions, invalid
numeric input, restart restoration, corrupt-startup preservation, and EOF saving.
AddressSanitizer and UndefinedBehaviorSanitizer passed with leak detection disabled because
LeakSanitizer cannot run under this host's tracing environment. No leak-test claim is made.
Evidence: evidence/test_results.txt, cli_test_results.txt, sanitizer_tests.txt, environment.txt.

## 9. Measured performance
Build: GCC 14.2.0 on Linux x86_64, C++17, -O2. Clock: steady_clock.
Three sizes, five repetitions per size, six measured operations, 90 observations total.
All table values are median batch durations in microseconds. Lookup measures n successful
searches and includes key construction. Dispatch and delete measure one operation each.
Save/load include invariant validation and filesystem/parsing work.

| Operation (median microseconds) | n=100 | n=1,000 | n=10,000 |
|---|---:|---:|---:|
| Create n shipments | 238.048 | 1,857.787 | 21,254.847 |
| Find n tracking numbers | 5.105 | 51.921 | 2,024.056 |
| Dispatch one | 3.089 | 3.621 | 5.855 |
| Save snapshot | 592.895 | 5,353.500 | 46,640.458 |
| Load snapshot | 913.957 | 4,046.330 | 51,994.473 |
| Delete one pending record | 3.873 | 12.450 | 88.232 |

At n=10,000, the median lookup batch is 2,024.056 microseconds,
not one lookup's latency. The small resource population in the benchmark limits conclusions
about fleet-size scaling. The earliest repetition includes allocation/cache/filesystem effects.
These samples do not prove asymptotic complexity and are not cross-machine comparisons.
Raw observations and min/max values are included in evidence/performance.csv and the summary.

## 10. Complexity and interpretation
For n shipments, v vehicles, a active assignments, and e events: hash lookup is expected
O(1) with worst-case O(n) collisions. Heap insert/pop are O(log n). FIFO operations are O(1).
Dispatch includes O(v*a) vehicle availability checks plus O(log n) heap work. Cancel/delete
filter and heapify pending entries, taking O(n). Ranked reporting takes O(n log n), status
filtering O(n), and history filtering O(e). Save/load include O(n log n) invariant work for
shipments and the heap, plus resource checks and O(e) event writing/parsing. For the benchmark,
resource counts are fixed and e grows with n, so this validation cost matters materially.

## 11. Bug found and corrected during preparation
An initial save-path test showed that file replacement could move a directory when it was
passed as the target snapshot path. The corrected Persistence::save checks the target,
temporary, and backup paths are regular files before replacement. The regression test
expects a directory target to throw. This is a documented package-development finding,
not a claim that the student personally discovered or fixed it.

## 12. Limitations and future work
The program uses route labels rather than geographic route computation. One vehicle carries
one active shipment. Dispatch scans fleet resources and can block on an infeasible highest
priority parcel. There is no authentication, networking, concurrent-write locking, database,
or crash-durable transaction protocol. Future improvements include indexed vehicle
availability, explicit scheduling policy alternatives, multi-package trips, route optimization,
and transactional storage. AI, quantum computing, and blockchain are not implemented.

## 13. Conclusion and portfolio completion
The implementation connects required OOP features and custom data structures to a coherent
package-delivery workflow, with tests, persistent state, and real timing evidence. A student
must review and understand the code, make genuine development commits over the required
days, record the final demonstration, publish the portfolio links, tag the instructor, and
complete the Blackboard evidence entry before the professional package is finished.
Prepared with AI assistance. Follow the instructor's assistance and disclosure rules.

## Sources
1. DS2_Individual_Portfolio_Project.pdf, supplied course assignment, sections 1-11.
2. DS2_Further_Instructions_Portfolio.pdf, supplied professional evidence requirements.
3. Submitted source code and actual test/benchmark outputs in this package.
No external benchmark or commercial delivery-policy claim is used.
