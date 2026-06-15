# SyncBase: Enterprise Database Replication Core

## 2.1 Project Title
SyncBase: Enterprise Database Replication Core utilizing C++ and Applied Data Structures.

## 2.2 Problem Statement
SyncBase is a global database replication system that keeps backup copies of critical business data perfectly synchronized across data centers worldwide. The current replication framework suffers from severe bottlenecks: the data block index is too large for efficient memory storage, failed replications leave backups corrupted without a recovery path, data updates queue randomly causing chronological overwrites, and there is no spatial map to find the lowest-latency synchronization paths across global nodes.

## 2.3 Objectives
* Implement a disk-optimized data storage simulation using a multi-way search tree.
* Ensure strict chronological execution of data updates regardless of network arrival time.
* Develop a reliable transaction rollback mechanism to prevent data corruption during failures.
* Guarantee data payload integrity across the network.
* Calculate the absolute lowest-latency network path between global data centers.
* Optimize bandwidth dynamically using greedy algorithms.

## 2.4 System Overview / Architecture
The architecture operates as a sequential C++ data pipeline:
1. **Network Mapping:** Defines nodes and edges.
2. **Buffer Layer:** Receives out-of-order packets.
3. **Sorting Layer:** Organizes packets chronologically.
4. **Optimization Layer:** Compresses payloads.
5. **Execution Line:** Queues data sequentially.
6. **Safety Net:** Hashes data and logs a pre-mutation state.
7. **Storage Engine:** Inserts the final block into a structured index.

## 2.5 Data Structures and Algorithms Used
* **B-Tree (Order M=3):** Custom multi-way search tree simulating disk-page optimization.
* **Min-Heap (Priority Queue):** Sorts incoming data by chronological timestamp.
* **LIFO Stack:** Maintains a transactional "Undo Log" of previous block states.
* **FIFO Queue:** Manages the strict sequential execution line.
* **Graph (Adjacency List):** Models the physical network of data centers.
* **Dijkstra's Algorithm:** Calculates the shortest network path (lowest latency).
* **Greedy Algorithm:** Evaluates bandwidth compression thresholds.

## 2.6 Implementation Approach
The project is built entirely in standard C++17. It avoids high-level abstractions like `std::map` for core database storage, opting instead to build a custom `BTreeNode` structure with array-based key storage and dynamic child splitting. Standard Template Library (STL) containers are used strictly for their algorithmic properties (e.g., `<stack>` for LIFO, `<queue>` for FIFO, `<priority_queue>` for Min-Heaps).

## 2.7 Time and Space Complexity Analysis
* **Shortest Path (Dijkstra):** Time: O((V + E) log V) | Space: O(V)
* **Chronological Sorting (Min-Heap):** Time: O(log n) per insertion/extraction | Space: O(n)
* **Transaction Reversal (Stack):** Time: O(1) per rollback | Space: O(k) where k is the delta size.
* **Database Storage (B-Tree):** Time: O(log_M n) for search and insert | Space: O(n)

## 2.8 Execution Steps
1. Ensure a C++17 compatible compiler (e.g., GCC/g++) is installed.
2. Clone the repository: `git clone [Your-GitHub-Repo-Link]`
3. Navigate to the directory: `cd SyncBase-DSA-Project`
4. Compile the source code: `g++ -std=c++17 syncbase.cpp -o syncbase`
5. Execute the program: `./syncbase` (or `syncbase.exe` on Windows).

## 2.9 Sample Inputs and Outputs
**Sample Input (Simulated Network Traffic):**
Timestamp: 1000070 | ID: 104 | Payload: "FX-Swap EUR/USD 200k"
Timestamp: 1000010 | ID: 101 | Payload: "Deposit $5000 AccountC"

**Sample Output (Console Simulation):**
[>>] BW id=101 skipped (saves only 8B < threshold 10B)
[OK] B-Tree: id=101 written
[FAIL] REPLICATION FAILURE injected for id=104!
[>>] UndoStack: rolled back NEW insert id=104

## 2.10 Screenshots
<img width="1086" height="629" alt="Screenshot 2026-06-15 at 3 48 00 PM" src="https://github.com/user-attachments/assets/bb101c95-e26b-4d69-8f99-3e63371ac7cb" />

<img width="833" height="685" alt="Screenshot 2026-06-15 at 3 48 12 PM" src="https://github.com/user-attachments/assets/aaf47212-5406-4feb-883e-bd14d050bd85" />

<img width="918" height="672" alt="Screenshot 2026-06-15 at 3 48 20 PM" src="https://github.com/user-attachments/assets/360f114e-fa85-4113-80cc-a21ea4503510" />

<img width="986" height="663" alt="Screenshot 2026-06-15 at 3 48 32 PM" src="https://github.com/user-attachments/assets/f96daa98-b58a-4efd-90b4-a28ecd2c3fcd" />





## 2.11 Results and Observations
The custom B-Tree implementation successfully stored data without massive memory overhead. The integration of a targeted delta-log via a LIFO Stack proved highly resilient, instantly reverting the failed block (ID 104) without cloning or resetting the entire database state.

## 2.12 Conclusion
This implementation effectively demonstrates that complex enterprise features—like replication safety, fast routing, and disk indexing—are fundamentally reliant on selecting the correct foundational data structures.
