# Beginner guide for Rushikesh Nayak
## What you are building
Think of a small delivery office. It receives packages, gives work to drivers, records the
outcome, and remembers what happened after closing. The computer program models that office.
It does not connect to a real courier, GPS system, payment service, or online tracking API.

## How the files connect
`main.cpp` includes `Application.h`. The Application owns a DispatchCenter and calls its
public functions. `Application.cpp` contains menus, while `DispatchCenter.cpp` contains
business rules. DispatchCenter includes Domain.h and the custom structure headers.
`Domain.h` declares classes. `Domain.cpp` defines their non-template functions.
`Persistence.cpp` calls the center's public snapshot functions. `Performance.cpp` times
operations and saves CSV measurements. The linker joins the compiled .cpp files.

A header tells another file what a class or function looks like. A .cpp file normally gives
the implementation. A template stays in its header because the compiler needs its definition
when making, for example, Queue<string>. Header guards prevent duplicate definitions.
You must compile all implementation files together, not only main.cpp.

## The main workflow, step by step
1. main constructs Application with a data-directory path.
2. Application::run checks for a saved snapshot and loads it before showing the main menu.
3. Choose a submenu. Application reads a whole line so invalid input does not poison cin.
4. Application calls DispatchCenter. The center validates IDs, states, and resource rules.
5. The center updates domain objects and its data structures, and adds a history event.
6. A report uses getters and the output operator to display results.
7. Save writes a complete snapshot. The next execution reconstructs the workflow.

## Shipment inheritance
Shipment holds shared information: tracking number, recipient, address, weight, route,
registration sequence, status, and attempt count. It is abstract because type, priority,
handling, and clone are pure virtual functions.
StandardShipment, ExpressShipment, and FragileShipment inherit that shared state.
An ExpressShipment returns priority 3. Fragile returns 2. Standard returns 1.
Calling `s.priority()` through a Shipment reference selects the actual derived implementation.
That is runtime polymorphism. The result affects which shipment goes first.
The public virtual destructor makes destruction through the base class safe.
Van and Truck use the same pattern for vehicle instructions and cloning.

## Private, public, getters, setters, and const
Private means another class cannot directly modify that member.
`getRecipient() const` reads a recipient and promises not to change the Shipment.
`setRecipient(const string& value)` validates and replaces it.
A const reference avoids copying a read-only argument.
DispatchCenter owns the workflow and exposes const Shipment references for reading.
Application cannot change a live shipment's status through findShipment.
Domain objects expose validated transition functions for dispatch, finish, retry, cancel.
The center coordinates those transitions with driver/vehicle assignments.
Node also exposes getters/setters rather than allowing another class to reach into its state.

## Why three data structures?
PriorityQueue chooses which package to serve, Queue chooses which available driver comes
first, and HashTable finds a known tracking number. These are different jobs.
A vector is used as the heap's storage, but our code implements the heap algorithms.
A vector holds hash buckets, but our linked nodes implement separate chaining.
Using standard storage does not replace the custom algorithms.

## LinkedList<T> and Queue<T>
A node contains data and a pointer to the next node. The list stores head, tail, and count.
pushBack creates a node. If empty, it becomes both head and tail. Otherwise the old tail
points to the new node and tail changes. popFront removes head and deletes that node.
Removing the last node must also set tail to null. Otherwise tail would dangle.
Queue<T> contains LinkedList<T>. enqueue calls pushBack; dequeue calls popFront.
Queue<string> contains LinkedList<string>, which uses Node<string>. This is cascading templates.
Enqueue/dequeue take O(1) because head and tail are stored.
remove walks the list, so removing an arbitrary available driver is O(d).

## PriorityQueue<T,Higher>
The heap is a complete binary tree stored in a vector. For index i, the parent is (i-1)/2,
left child is 2*i+1, and right child is 2*i+2. The highest-priority entry stays at index 0.
push adds at the end, then swaps upward while the child outranks the parent.
pop saves root, moves the last entry to root, removes the last slot, and sifts downward.
Push and pop each cross at most the tree height, which is O(log n).
removeIf filters entries and then heapifies from the final parent back to root, taking O(n).
DispatchEntry stores an immutable tracking key, priority, and registration sequence.
Its comparator gives higher priority first and earlier registration first for ties.

Worked trace:
- Add S1 Standard seq 1: heap [S1].
- Add E1 Express seq 2: E1 rises above S1, heap [E1, S1].
- Add F1 Fragile seq 3: heap [E1, S1, F1].
- Add E2 Express seq 4: swaps above S1 but not older E1, heap [E1, E2, F1, S1].
- Pop E1: move S1 to root, compare E2/F1, swap E2 upward, heap [E2, S1, F1].
Service order is E1, E2, F1, S1. The vector is a heap, not a fully sorted array.

## HashTable<T>
A string hash selects a bucket. Each bucket is a LinkedList of key-value pairs.
Find walks the selected chain and compares keys. Collisions are normal: multiple keys can
belong to one bucket. Insert rejects duplicates. Erase removes a matching chain node.
When the load factor would exceed 0.75, rehash makes more buckets and redistributes records.
Expected lookup is O(1) with good distribution, but a worst-case chain can take O(n).
Do not claim hashing is always constant time.
The second hash table remembers tracking numbers after record deletion so they cannot be reused.

## Memory and copying
LinkedList owns raw node pointers. Its destructor deletes every node.
Its copy constructor allocates independent nodes. Its assignment operator first makes a copy,
then swaps it with the destination. If copying fails, the original destination remains valid.
These are the Rule of Three. Copying a raw head pointer would make two lists own the same nodes,
leading to shared changes and double deletion.

Shipment's copy constructor copies its value fields. Strings manage their own storage.
DispatchCenter's copy constructor calls virtual clone on every shipment and vehicle.
Copying shared_ptr alone would share the same mutable objects, so cloning is essential here.
The structures holding heap keys and available driver strings copy by value.
Most other classes use value members or smart pointers and rely on automatic cleanup.
This demonstrates why not every class needs a handwritten destructor.

## The three operators
`cout << shipment` calls operator<< to print a useful complete record.
`a == b` compares tracking identity.
`a < b` means a has lower dispatch rank, with later registration lower for ties.
The ranked report uses `*b < *a` to sort from highest to lowest rank.
The heap comparator applies the same policy to DispatchEntry values.

## Dispatch and delivery
Dispatch first reads the top pending entry without removing it.
It checks for an available driver and a free vehicle that fits the weight.
The smallest fitting vehicle wins. If either resource is missing, it throws before changing queues.
It creates an assignment, changes status, increments attempts, removes driver and heap entry,
and records the event. FinishDelivery releases driver/vehicle and records Delivered or Failed.
A retry changes Failed to Pending and reinserts the dispatch key.
The original sequence is retained, which is a documented tie policy.
One driver/vehicle serves one active shipment. Routes are labels, not computed road paths.

## Saving and loading
Save uses std::quoted for text and an explicit format version. Saving every object and queue
in one snapshot avoids mismatched files after an ordinary partial edit.
The temporary file is fully written before the previous snapshot becomes a backup.
Reload builds a separate DispatchCenter, checks duplicate IDs and references, confirms the
END count, verifies driver and heap invariants, and only then swaps it into the live application.
A broken reload must not destroy the records already in memory.
Startup refuses to overwrite an existing corrupt primary snapshot.
A backup provides recovery assistance, but this is not a power-loss-proof database.

## Exceptions and menus
An invalid operation throws an exception with a readable explanation.
Application catches it, prints the message, and returns to the main menu.
Numbers are read from complete lines using istringstream. The code checks that the entire
line was consumed. Input '2abc' therefore does not silently become option 2.
EOF has a separate path that attempts to save and returns an error if saving fails.

## Timing and Big-O
steady_clock measures elapsed time between two points.
The benchmark times six operations, repeats each workload five times, and uses three sizes.
The CSV stores actual measurements. The summary takes the median to reduce sensitivity
to one unusually slow run. Find batch includes n searches and key construction.
Full delete remains O(n) because it repairs the heap. Full dispatch also scans vehicles.
Save/load include validation. Measured numbers depend on hardware, caches, and filesystem.
A few timing values do not prove a complexity bound.

## How to study this project
First run the menus and recognize the data. Then read Domain.h and Domain.cpp.
Next study LinkedList, Queue, the heap, and hashing. Work through DispatchCenter::dispatchNext.
After that, read Persistence and the snapshot code, then Application input handling.
Use the UML to connect the classes. Run the tests and change one rule only when you can
predict its effect. Regenerate your documentation if the final code changes.

## Questions your professor may ask
1. Why is Shipment abstract? Which runtime call changes dispatch order?
2. How are inheritance and composition different in this application?
3. What is copied by LinkedList, and what is cloned by DispatchCenter?
4. Where is cascading templating visible in real code?
5. Why is delete O(n) even though tracking lookup is fast?
6. How does a failed delivery return its driver to the queue?
7. What prevents deleting a vehicle used by a delivery?
8. What happens if loading fails halfway through a file?
9. What is the difference between a benchmark batch and one lookup?
10. Which requested portfolio tasks still need your own recording and publication?
Answers are in the preceding sections and the implementation. Practice explaining in your own words.
