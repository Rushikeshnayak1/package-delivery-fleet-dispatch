# Requirement-to-evidence matrix
| Requirement | Evidence |
|---|---|
| Assigned shipment and vehicle hierarchies | include/Domain.h, src/Domain.cpp |
| Composition with drivers, vehicles, routes, events | DispatchCenter private members |
| Priority queue, driver queue, tracking hash | PriorityQueue.h, Queue.h, HashTable.h |
| Own course-level structures | Custom algorithms and nodes in include/ |
| Private data / getters / setters / const | Domain.h, LinkedList.h, Application queries |
| Default/parameterized constructors | Domain.h / Domain.cpp |
| At least two copy constructors | Shipment, DispatchCenter, LinkedList |
| Dynamic memory Rule of Three | LinkedList<T> |
| Runtime polymorphism | Shipment priority/handling; Vehicle instructions and clone |
| >=3 operators incl. output and comparison | Shipment <<, ==, < |
| Custom and cascading templates | Queue<T> -> LinkedList<T> -> Node<T>; hash buckets |
| Header guards and file organization | Every header; separate UI/core/file/timing implementations |
| Add/search/update/delete/report | Application submenus and DispatchCenter workflows |
| >=2 search criteria | Tracking-number lookup and status filtering |
| >=3 reports including ranked | Status, ranked shipments, driver workload, history |
| Save/load/export/status, startup and exit | Persistence menu, Application::run, Persistence class |
| Error handling and validation | Input parsers, domain checks, staged snapshot validation |
| >=4 timed operations and multiple sizes | Six benchmark operations at 100/1000/10000 |
| Timestamped log and interpretation | evidence/performance.csv |
| Tests including reload and invalid cases | tests/ and evidence/ |
| Separate architecture UML and class UML | uml/System_Architecture.*, uml/Class_Diagram.* |
| Poster and final PPTX | poster/ and presentation/ |
| YouTube presentation | Script included; student must record/publish |
| LinkedIn post and instructor tag | Draft included; student must publish/tag |
| GitHub >=8 meaningful commits over >=4 days | Future development plan; no historical commits fabricated |
| Three-way cross-linking | Drafts/checklist included; real URLs still required |
| Live explanation | Beginner guide and demo script; student must practice and present |
