# C++ OOP Assignments

A curated collection of C++ programming assignments focused on object-oriented design, resource management, operator overloading, templates, STL containers, and polymorphism.

This repository highlights practical C++ work across multiple assignments, from data structure design and copy control to inheritance, generic programming, and multidimensional views.

## Highlights

- Object-oriented design with encapsulated domain classes
- Manual resource management, copy constructors, destructors, and assignment operators
- Reference counting and copy-on-write style data sharing
- Operator overloading and custom stream output
- STL containers, sorting, searching, and filtering
- Inheritance, virtual methods, cloning, and polymorphic equality
- Template metaprogramming and multidimensional tensor views
- Assertion-based test scenarios included in the source files

## Assignments

| Assignment | Topic | Main Concepts |
| --- | --- | --- |
| [01 - VAT Register](assignments/01-vat-register/solution.cpp) | Company registry and invoice tracking | Sorted vectors, binary search, case-insensitive lookup, median calculation |
| [02 - Date Class](assignments/02-date-class/solution.cpp) | Date arithmetic and formatting | Operator overloading, validation, exceptions, stream parsing/printing |
| [03 - Versioned File](assignments/03-versioned-file/solution.cpp) | In-memory file abstraction | Dynamic memory, snapshots, copy control, copy-on-write |
| [04 - Mailbox](assignments/04-mailbox/solution.cpp) | E-mail storage model | Deep/shallow copy decisions, reference-counted attachments, ordered queries |
| [05 - Audit Log](assignments/05-audit-log/solution.cpp) | Visitor and access log processing | Filtering API, date/time logic, collections, query composition |
| [06 - DNS Zone](assignments/06-dns-zone/solution.cpp) | DNS record storage | Class design, record lookup, custom output |
| [06 - DNS Zone v2](assignments/06-dns-zone-v2/solution.cpp) | Extended DNS zone model | Inheritance, virtual clone, polymorphism, record comparison |
| [07 - Tensor](assignments/07-tensor/solution.cpp) | Generic multidimensional tensor | Templates, views, slicing, iterators, variadic constructors |

## Repository Structure

```text
assignments/
|-- 01-vat-register/
|   `-- solution.cpp
|-- 02-date-class/
|   `-- solution.cpp
|-- 03-versioned-file/
|   `-- solution.cpp
|-- 04-mailbox/
|   `-- solution.cpp
|-- 05-audit-log/
|   `-- solution.cpp
|-- 06-dns-zone/
|   `-- solution.cpp
|-- 06-dns-zone-v2/
|   |-- ipaddress.h
|   `-- solution.cpp
`-- 07-tensor/
    `-- solution.cpp
```

## Building

Each assignment is self-contained and can be compiled separately with a C++20 compiler.

Example:

```bash
g++ -std=c++20 -Wall -Wextra -pedantic assignments/01-vat-register/solution.cpp -o vat-register
```

You can also use the included CMake configuration:

```bash
cmake -S . -B build
cmake --build build
```

## Notes

- The files follow a Progtest-style structure, where test-only includes and assertions are guarded by `#ifndef __PROGTEST__`.
- Each assignment is kept in its original single-file style to preserve the problem-solving context and make the implementations easy to inspect.

## Author

**Aylin Kars**

Czech Technical University in Prague, Faculty of Information Technology
