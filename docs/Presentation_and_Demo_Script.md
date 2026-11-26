# Presentation and demonstration script
Use this as speaking support. Practice and explain in your own words. Do not claim personal
bugs or development history unless you actually encountered the work described.

## Opening
Hello, my name is Rushikesh Nayak. My assigned project is Package Delivery & Fleet Dispatch
System for Data Structures II at Concordia University Chicago. The application models a
small delivery office using synthetic records. I will explain the design and demonstrate
registration, priority dispatch, delivery retry, persistence, and timing.

## Problem and design
Packages have different service priorities. Drivers and vehicles are limited resources.
The system must select work, prevent conflicting assignments, and preserve delivery history.
The architecture separates menus, domain workflows, custom structures, files, and timing.
Point to each layer in the architecture UML, then connect it to the matching source file.

## OOP explanation
Shipment is the abstract base for Standard, Express, and Fragile shipments. The derived
priority function affects scheduling. Vehicle is the base for Van and Truck.
DispatchCenter uses composition to manage shipments, drivers, vehicles, routes, assignments,
and delivery events. Private members, const getters, and validated setters protect data.
Show the three Shipment operators and the explicit copy constructors.
Explain why DispatchCenter clones polymorphic objects and LinkedList copies its owned nodes.

## Templates and algorithms
Show Queue<string>, LinkedList<T>, and Node<T>. Explain the nested template relationship.
Show hash chaining and heap push/pop in code. Walk through S1, E1, F1, E2 using the trace
in the slides. Do not confuse heap vector order with fully sorted report order.

## Reproducible live demo
Use a NEW data folder so these exact IDs and outcomes are predictable:
Windows: dispatch.exe demo_session_1
Linux: ./dispatch demo_session_1
Choose a different unused folder name on the next rehearsal.

1. Main 7, enter 6. Generate PKG1..PKG6 and resources D001/D002, V001/V002, R001/R002.
2. Main 2, option 1. Show resources and available-driver order. Back 0.
3. Main 1, option 1. Add Standard shipment DEMO100, recipient Demo Learner, address Synthetic
   Campus, weight 2, route R001. Option 2 finds DEMO100. Option 5 updates its recipient/address.
4. Option 6 cancels DEMO100. Option 7 deletes it. Explain retained audit history. Back 0.
5. Main 3, option 1. PKG2 (first Express) dispatches using D001. Show priority and virtual handling.
6. Option 3, PKG2, note Recipient unavailable. Show Failed. Option 4 retries PKG2.
7. Option 1 dispatches PKG2 again. D002 is now first because D001 rejoined the tail.
8. Option 2, PKG2, note Delivered safely. Explain attempts = 2. Back 0.
9. Main 1, option 2, enter NO_SUCH_TRACKING. Explain the error and safe return to main.
10. Main 4 shows status, ranked, driver workload, and history. Back 0.
11. Main 5, Save. Show status. Back 0. Main 0 exits and saves again.
12. Run using the SAME folder. Show successful startup load and PKG2 Delivered / attempts 2.
13. Main 6 runs repeatable benchmarks without modifying the live center. Explain batch units.
14. Main 0 exits safely.

## For the YouTube recording
Use the final PowerPoint and explain both UML diagrams. Show main menu plus at least two
submenus, add/search/update/delete/reports, polymorphism, one operator overload, a custom
and cascading template, getters/setters, invalid input, persistence restart, and timing.
Show your genuine GitHub repository and commit history. Add cross-links after publication.
The supplied assignment does not give a required YouTube duration.

## Class demonstration pacing (approximately eight minutes)
0:00-0:45 problem and architecture.
0:45-2:00 UML, inheritance, structures, and one code example.
2:00-5:30 normal workflow, failure/retry, one invalid operation, save/restart.
5:30-6:45 measured results, complexity, and test evidence.
6:45-8:00 poster, limitations, conclusions, and portfolio links.
Have the fuller YouTube demonstration cover details that do not fit the class time.
Expect about two additional minutes of instructor questions.

## Results explanation
These measurements came from the included GCC/Linux build and should be rerun on my machine.
The hash search batch covers all n tracking numbers. Dispatch time includes the resource scan.
Deletion repairs the heap. File timing includes validation and filesystem work.
The measurements illustrate this implementation; the algorithm reasoning establishes Big-O.

## Recorded design issue in this package
An automated test exposed that the initial file replacement logic could rename a directory
when a user supplied a directory as a save target. The corrected code checks target,
temporary, and backup paths are regular files before replacement. Explain the regression
case in tests/test_main.cpp. Attribute this to preparation/testing of the package, not to
an invented personal development story.

## Closing
The application combines C++ object-oriented design with a heap, a queue, and hashing in
one consistent delivery workflow. Future work could include optimized route planning,
transactional storage, and support for multiple packages on one vehicle. These are proposed
improvements, not implemented features.
