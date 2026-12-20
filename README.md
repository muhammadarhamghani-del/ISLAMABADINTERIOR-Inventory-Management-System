# ISLAMABADINTERIOR (I²) — Inventory & Warehouse Management System

**Course:** Data Structures Lab (BSCS-III, Section C) — Air University Islamabad  
**Group Members:**
1. Muhammad Arham Ghani
2. Sharjeel Ahmad
3. Aymal Khan

---

## Overview
A complete, native **C++17 + Qt6 Widgets** desktop inventory and warehouse management application built for **ISLAMABADINTERIOR (I²)**, covering 15 interior finishing product categories (PVC/WPC/Solid wall panels, Jumbolon sheets, Gypsum boards & ceiling materials, PVC ceilings, Cement boards, Thermopore sheets, Wallpapers & fabric wallpapers, PU stone, PVC doors, Artificial grass, Wooden & vinyl flooring, UV sheets, Formica sheets, and Ceiling accessories).

## Custom Data Structures (100% From Scratch — Zero STL Containers)
| Data Structure | File | Role | Time Complexity |
|---|---|---|---|
| **Singly Linked List** | `Source_Code/datastructures/SinglyLinkedList.h` | Master product records | Insert Head/Tail `O(1)`, Search/Delete `O(n)` |
| **Hash Table (Separate Chaining)** | `Source_Code/datastructures/HashTable.h` | Fast Product ID lookup | Search/Insert/Delete `O(1)` avg, `O(n)` worst |
| **Queue (FIFO Linked)** | `Source_Code/datastructures/OrderQueue.h` | Pending Purchase Orders | Enqueue `O(1)`, Dequeue `O(1)`, Peek `O(1)` |
| **Binary Search Tree (BST)** | `Source_Code/datastructures/ProductBST.h` | Products by Price / Quantity | Insert/Search/Delete `O(log n)` avg, `O(n)` worst |
| **Sorting Algorithms** | `Source_Code/datastructures/SortingAlgorithms.h` | Bubble, Selection, Insertion Sort | `O(n²)` avg/worst (`O(n)` best Bubble/Insertion) |
| **Dynamic Array** | `Source_Code/datastructures/DynamicArray.h` | Custom contiguous container | Random Access `O(1)`, Push `O(1)` amortized |

## Quick Start (Windows 10/11)
### Option 1: Run Pre-Built Executable (No Installation Required)
Double-click `Executable/IslamabadInteriorIMS.exe` (or `Executable/Run_IslamabadInterior.bat`).

### Option 2: Build from Source (Qt Creator or Command Line)
```powershell
cmake -S Source_Code -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
.\build\IslamabadInteriorIMS.exe
```
Or simply double-click `Running_Guide/build_and_run.bat`. See `Running_Guide/HOW_TO_RUN_THE_PROJECT.pdf` for complete beginner-friendly setup instructions.

## Running Automated Unit Tests
```powershell
.\Testing\ds_tests.exe
```
Result: **32 PASSED, 0 FAILED** (see `Testing/Testing_Report.pdf`).
