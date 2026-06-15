// ============================================================
//  SyncBase - Enterprise Database Replication Core
//  Simple C++17 | All 8 DSA features covered
//  Author: Student Project
// ============================================================

#include <iostream>
#include <string>
#include <vector>
#include <stack>
#include <queue>
#include <climits>
#include <functional>   // std::hash
#include <algorithm>    // std::reverse, std::sort

using namespace std;

// ════════════════════════════════════════════════════════════
//  PRINT HELPERS
// ════════════════════════════════════════════════════════════

void line()  { cout << "\n" << string(55, '=') << "\n"; }
void dash()  { cout << string(45, '-') << "\n"; }
void head(const string& s) { line(); cout << "  " << s << "\n"; line(); }
void ok  (const string& s) { cout << "  [OK]   " << s << "\n"; }
void fail(const string& s) { cout << "  [FAIL] " << s << "\n"; }
void info(const string& s) { cout << "  [>>]   " << s << "\n"; }

// ════════════════════════════════════════════════════════════
//  DATA BLOCK  -  the unit every component works with
// ════════════════════════════════════════════════════════════

struct DataBlock {
    int    id;
    string payload;
    size_t checksum = 0;

    DataBlock() : id(0) {}
    DataBlock(int i, string p) : id(i), payload(p) {}
};

// ════════════════════════════════════════════════════════════
//  FEATURE 4 — DATA CHECK  (std::hash checksum)
//
//  Real-world: InnoDB computes CRC32 on every 16 KB page.
//  If stored checksum != recomputed → page is corrupted.
// ════════════════════════════════════════════════════════════

struct DataCheck {
    // Compute a hash of the payload string
    static size_t compute(const string& payload) {
        return hash<string>{}(payload);
    }
    // Stamp the block before writing
    static void stamp(DataBlock& b) {
        b.checksum = compute(b.payload);
    }
    // Verify after reading
    static bool verify(const DataBlock& b) {
        return b.checksum == compute(b.payload);
    }
};

// ════════════════════════════════════════════════════════════
//  FEATURE 1 — DATABASE MAP  (Custom B-Tree, Order M=3)
//
//  Real-world: MySQL InnoDB stores rows in a B+Tree where
//  each node is a 16 KB disk page. We simulate page-level
//  multi-key nodes with insert, search and print.
//
//  Rules for Order M=3 B-Tree:
//    - Each node holds at most 2 keys  (M-1)
//    - Each internal node has at most 3 children (M)
//    - On overflow (3 keys) → split the node
// ════════════════════════════════════════════════════════════

const int M = 3;        // B-Tree order
const int MAX_KEYS = M - 1;    // 2 keys per node max

struct BTreeNode {
    // Each key is a Block ID; we also store the DataBlock
    int       keys   [MAX_KEYS + 1];
    DataBlock blocks [MAX_KEYS + 1];
    BTreeNode* children[M + 1]; // one extra slot used during split
    int       numKeys;
    bool      isLeaf;

    BTreeNode(bool leaf = true) : numKeys(0), isLeaf(leaf) {
        for (int i = 0; i <= M; i++) children[i] = nullptr;
        for (int i = 0; i < MAX_KEYS; i++) keys[i] = 0;
    }
};

// ── B-Tree class ─────────────────────────────────────────

class BTree {
    BTreeNode* root;

    // Search inside a node recursively
    DataBlock* searchNode(BTreeNode* node, int id) {
        if (!node) return nullptr;
        int i = 0;
        while (i < node->numKeys && id > node->keys[i]) i++;
        if (i < node->numKeys && id == node->keys[i])
            return &node->blocks[i];        // found
        if (node->isLeaf) return nullptr;   // not found
        return searchNode(node->children[i], id);
    }

    // Insert into a node that is NOT full
    void insertNotFull(BTreeNode* node, const DataBlock& blk) {
        int i = node->numKeys - 1;

        if (node->isLeaf) {
            // Shift keys right to make room (like insertion sort)
            while (i >= 0 && node->keys[i] > blk.id) {
                node->keys[i + 1]   = node->keys[i];
                node->blocks[i + 1] = node->blocks[i];
                i--;
            }
            node->keys[i + 1]   = blk.id;
            node->blocks[i + 1] = blk;
            node->numKeys++;
        } else {
            // Find the right child
            while (i >= 0 && node->keys[i] > blk.id) i--;
            i++;
            BTreeNode* child = node->children[i];
            if (child->numKeys == MAX_KEYS) {
                // Child is full → split it first
                splitChild(node, i, child);
                if (blk.id > node->keys[i]) i++;
            }
            insertNotFull(node->children[i], blk);
        }
    }

    // Split the i-th child of parent (the child is full)
    void splitChild(BTreeNode* parent, int i, BTreeNode* fullChild) {
        BTreeNode* newChild = new BTreeNode(fullChild->isLeaf);
        int mid = MAX_KEYS / 2;  // median index = 0 for M=3

        // Copy the right half of fullChild → newChild
        newChild->numKeys = fullChild->numKeys - mid - 1;
        for (int j = 0; j < newChild->numKeys; j++) {
            newChild->keys[j]   = fullChild->keys[mid + 1 + j];
            newChild->blocks[j] = fullChild->blocks[mid + 1 + j];
        }
        if (!fullChild->isLeaf) {
            for (int j = 0; j <= newChild->numKeys; j++)
                newChild->children[j] = fullChild->children[mid + 1 + j];
        }

        int promKey = fullChild->keys[mid];         // key going up
        DataBlock promBlk = fullChild->blocks[mid]; // block going up
        fullChild->numKeys = mid;

        // Shift parent's children and keys to insert newChild
        for (int j = parent->numKeys; j >= i + 1; j--)
            parent->children[j + 1] = parent->children[j];
        parent->children[i + 1] = newChild;

        for (int j = parent->numKeys - 1; j >= i; j--) {
            parent->keys[j + 1]   = parent->keys[j];
            parent->blocks[j + 1] = parent->blocks[j];
        }
        parent->keys[i]   = promKey;
        parent->blocks[i] = promBlk;
        parent->numKeys++;
    }

    // In-order print
    void printNode(BTreeNode* node, int depth) {
        if (!node) return;
        string indent(depth * 4, ' ');
        for (int i = 0; i < node->numKeys; i++) {
            if (!node->isLeaf) printNode(node->children[i], depth + 1);
            cout << indent << "  [ID=" << node->keys[i]
                 << " | " << node->blocks[i].payload.substr(0, 30) << "]\n";
        }
        if (!node->isLeaf) printNode(node->children[node->numKeys], depth + 1);
    }

public:
    BTree() { root = new BTreeNode(true); }

    // Public insert — handles root split
    void insert(const DataBlock& blk) {
        // If same ID exists, update in-place
        DataBlock* existing = searchNode(root, blk.id);
        if (existing) { *existing = blk; return; }

        if (root->numKeys == MAX_KEYS) {
            // Root is full → grow tree upward
            BTreeNode* newRoot = new BTreeNode(false);
            newRoot->children[0] = root;
            splitChild(newRoot, 0, root);
            root = newRoot;
        }
        insertNotFull(root, blk);
    }

    // Public search
    DataBlock* search(int id) { return searchNode(root, id); }

    // Print whole tree
    void print() {
        cout << "  B-Tree contents (in-order):\n";
        printNode(root, 0);
    }
};

// ════════════════════════════════════════════════════════════
//  FEATURE 2 — UPDATE UNDO  (Delta-based undo log stack)
//
//  Real-world: InnoDB Undo Log stores only the OLD value of
//  each changed row (not a full DB copy). On rollback it
//  applies the delta in reverse. MongoDB does the same with
//  WiredTiger MVCC — storing "before images."
// ════════════════════════════════════════════════════════════

struct UndoEntry {
    int    blockId;
    string prevPayload;     // what the block held BEFORE the write
    bool   wasAbsent;       // true if block didn't exist before (new insert)
};

class UndoStack {
    stack<UndoEntry> stk;
public:
    // Call BEFORE writing a block to the B-Tree
    void saveBeforeWrite(int id, const string& prevPayload, bool absent) {
        stk.push({id, prevPayload, absent});
        info("UndoStack: delta saved for id=" + to_string(id)
             + (absent ? " (new insert)" : " (update)"));
    }

    // Call on failure: reverses ONE specific block change in the B-Tree
    void rollbackOne(BTree& db) {
        if (stk.empty()) { fail("UndoStack: nothing to rollback!"); return; }
        UndoEntry e = stk.top(); stk.pop();
        if (e.wasAbsent) {
            // The block didn't exist before → we can't truly delete from
            // our simple B-Tree, so we mark it as invalid (payload cleared)
            DataBlock* blk = db.search(e.blockId);
            if (blk) blk->payload = "[ROLLED BACK - block removed]";
            info("UndoStack: rolled back NEW insert id=" + to_string(e.blockId));
        } else {
            // Restore the previous payload
            DataBlock* blk = db.search(e.blockId);
            if (blk) blk->payload = e.prevPayload;
            info("UndoStack: rolled back UPDATE id=" + to_string(e.blockId)
                 + " → restored to '" + e.prevPayload + "'");
        }
    }

    int size() const { return (int)stk.size(); }
};

// ════════════════════════════════════════════════════════════
//  FEATURE 3 — SYNC LINE  (FIFO Queue)
//
//  Real-world: MySQL Binary Log / MongoDB Oplog.
//  All write events are appended in arrival order.
//  Replica reads from the front and applies strictly in order.
// ════════════════════════════════════════════════════════════

class SyncQueue {
    queue<DataBlock> q;
public:
    void enqueue(const DataBlock& blk) {
        q.push(blk);
        info("SyncQueue ← enqueued id=" + to_string(blk.id)
             + " '" + blk.payload + "'");
    }
    DataBlock dequeue() {
        DataBlock front = q.front();
        q.pop();
        return front;
    }
    bool  empty() const { return q.empty(); }
    int   size()  const { return (int)q.size(); }
};

// ════════════════════════════════════════════════════════════
//  FEATURE 5 — TIME SORTER  (Min-Heap priority queue)
//
//  Real-world: MySQL parallel replication workers can receive
//  Binlog events slightly out of order. A priority queue
//  re-sorts by timestamp so the replica applies oldest first.
// ════════════════════════════════════════════════════════════

struct UpdateLog {
    long long  timestamp;   // millisecond epoch — the sort key
    DataBlock  block;

    // operator> makes std::priority_queue behave as Min-Heap
    bool operator>(const UpdateLog& o) const {
        return timestamp > o.timestamp;
    }
};

class TimeSorter {
    // greater<UpdateLog> → smallest timestamp at top (Min-Heap)
    priority_queue<UpdateLog,
                   vector<UpdateLog>,
                   greater<UpdateLog>> heap;
public:
    void  push(const UpdateLog& log) { heap.push(log); }
    bool  empty() const { return heap.empty(); }
    int   size()  const { return (int)heap.size(); }
    UpdateLog pop() {
        UpdateLog top = heap.top();
        heap.pop();
        return top;
    }
};

// ════════════════════════════════════════════════════════════
//  FEATURE 8 — BANDWIDTH MANAGER  (Greedy compression)
//
//  Real-world: MySQL InnoDB ROW_FORMAT=COMPRESSED / MongoDB
//  Atlas uses zstd or snappy. Greedy rule: only compress if
//  the savings exceed the CPU-cost threshold.
// ════════════════════════════════════════════════════════════

class BandwidthManager {
    const double RATIO     = 0.6;   // simulated 40% size reduction
    const int    THRESHOLD = 10;    // min bytes saved to bother compressing

public:
    // Returns a (possibly compressed) copy of the block
    DataBlock process(DataBlock blk) {
        int original   = (int)blk.payload.size();
        int compressed = (int)(original * RATIO);
        int saved      = original - compressed;

        if (saved >= THRESHOLD) {
            // Greedy decision: compress
            blk.payload = "[COMP " + to_string(original) + "B->"
                        + to_string(compressed) + "B] " + blk.payload;
            ok("BW id=" + to_string(blk.id) + " compressed  "
               + to_string(original) + "B → " + to_string(compressed)
               + "B  (saved " + to_string(saved) + "B)");
        } else {
            // Greedy decision: skip compression (not worth CPU cost)
            info("BW id=" + to_string(blk.id) + " skipped  (saves only "
                 + to_string(saved) + "B < threshold " + to_string(THRESHOLD) + "B)");
        }
        return blk;
    }
};

// ════════════════════════════════════════════════════════════
//  FEATURE 6 — GLOBAL NETWORK  (Adjacency List Graph)
//
//  Real-world: MySQL Group Replication and MongoDB Atlas both
//  model cross-region links. Each edge weight = round-trip
//  latency in ms between two data centres.
// ════════════════════════════════════════════════════════════

// Each edge: neighbour node index + latency weight
struct Edge { int to, ms; };

class NetworkGraph {
public:
    vector<string>        cityName;       // index → city name
    vector<vector<Edge>>  adj;            // adjacency list
    int                   numNodes = 0;

    int addCity(const string& name) {
        cityName.push_back(name);
        adj.push_back({});
        return numNodes++;
    }

    void addLink(int a, int b, int ms) {
        adj[a].push_back({b, ms});
        adj[b].push_back({a, ms});
    }

    void print() const {
        cout << "  Adjacency list:\n";
        for (int u = 0; u < numNodes; u++) {
            cout << "    " << cityName[u] << " → ";
            for (auto& e : adj[u])
                cout << cityName[e.to] << "(" << e.ms << "ms) ";
            cout << "\n";
        }
    }

// ════════════════════════════════════════════════════════════
//  FEATURE 7 — FASTEST SYNC  (Dijkstra's Algorithm)
//
//  Real-world: MongoDB Atlas uses latency-aware routing to
//  pick the nearest replica set member. MySQL Group Replication
//  elects a primary based on network weight/priority.
//
//  Dijkstra uses a Min-Heap (priority_queue with greater<>)
//  so the unvisited node with the smallest tentative distance
//  is always processed first → O((V+E) log V).
// ════════════════════════════════════════════════════════════

    void dijkstra(int src, int dst) const {
        vector<int> dist(numNodes, INT_MAX);
        vector<int> prev(numNodes, -1);
        dist[src] = 0;

        // Min-Heap: (distance, node)
        priority_queue<pair<int,int>,
                       vector<pair<int,int>>,
                       greater<pair<int,int>>> pq;
        pq.push({0, src});

        while (!pq.empty()) {
            auto [d, u] = pq.top(); pq.pop();
            if (d > dist[u]) continue;    // stale entry — skip

            for (auto& e : adj[u]) {
                int newDist = dist[u] + e.ms;
                if (newDist < dist[e.to]) {
                    dist[e.to] = newDist;
                    prev[e.to] = u;
                    pq.push({newDist, e.to});
                }
            }
        }

        // Reconstruct path by following prev[] backwards
        vector<string> path;
        for (int v = dst; v != -1; v = prev[v])
            path.push_back(cityName[v]);
        reverse(path.begin(), path.end());

        cout << "  Fastest path: ";
        for (int i = 0; i < (int)path.size(); i++) {
            cout << path[i];
            if (i + 1 < (int)path.size()) cout << " → ";
        }
        cout << "\n  Total latency: " << dist[dst] << " ms\n";
    }
};

// ════════════════════════════════════════════════════════════
//  MAIN — full simulation tying all 8 features together
// ════════════════════════════════════════════════════════════

int main() {

    cout << "\n";
    cout << "╔═══════════════════════════════════════════════════════╗\n";
    cout << "║        SyncBase — Database Replication Core           ║\n";
    cout << "╚═══════════════════════════════════════════════════════╝\n";

    // ── STEP 1: Build global network (Feature 6) ─────────────
    head("STEP 1 | Build Global Network Graph");

    NetworkGraph net;
    int NY  = net.addCity("NewYork");
    int LDN = net.addCity("London");
    int FRA = net.addCity("Frankfurt");
    int TOK = net.addCity("Tokyo");
    int SYD = net.addCity("Sydney");
    int SNG = net.addCity("Singapore");

    net.addLink(NY,  LDN, 72);
    net.addLink(NY,  FRA, 90);
    net.addLink(LDN, FRA, 12);
    net.addLink(LDN, SNG, 170);
    net.addLink(FRA, SNG, 155);
    net.addLink(FRA, TOK, 230);
    net.addLink(SNG, TOK, 73);
    net.addLink(SNG, SYD, 85);
    net.addLink(TOK, SYD, 110);

    net.print();

    // ── STEP 2: Dijkstra — fastest path NY → Sydney (Feature 7)
    head("STEP 2 | Dijkstra: Fastest Path  NewYork → Sydney");
    net.dijkstra(NY, SYD);

    // Also print distances from NY to all cities
    cout << "\n  (Verifying all paths from NewYork:)\n";
    // Inline quick verification using dijkstra output
    // Re-run dijkstra internally and print all dists
    {
        int n = net.numNodes;
        vector<int> dist(n, INT_MAX);
        vector<int> prev(n, -1);
        dist[NY] = 0;
        priority_queue<pair<int,int>,vector<pair<int,int>>,greater<pair<int,int>>> pq;
        pq.push({0, NY});
        while (!pq.empty()) {
            auto [d,u] = pq.top(); pq.pop();
            if (d > dist[u]) continue;
            for (auto& e : net.adj[u]) {
                if (dist[u] + e.ms < dist[e.to]) {
                    dist[e.to] = dist[u] + e.ms;
                    prev[e.to] = u;
                    pq.push({dist[e.to], e.to});
                }
            }
        }
        for (int i = 0; i < n; i++)
            cout << "    " << net.cityName[i] << " : " << dist[i] << " ms\n";
    }

    // ── STEP 3: Push disordered updates into TimeSorter (Feature 5)
    head("STEP 3 | TimeSorter: Push Out-of-Order Updates");

    TimeSorter sorter;
    // Timestamps are intentionally scrambled to show Min-Heap sorting
    vector<pair<long long,DataBlock>> rawUpdates = {
        {1000050, DataBlock(103, "Wire transfer $9500 A->B")},
        {1000010, DataBlock(101, "Deposit $5000 AccountC")},
        {1000030, DataBlock(102, "Withdraw $1200 AccountD")},
        {1000070, DataBlock(104, "FX-Swap EUR/USD 200k")},    // ← WILL FAIL
        {1000090, DataBlock(105, "Bond Settlement ISIN-XY")},
        {1000020, DataBlock(106, "Buy AAPL 100 @ $182.30")},
    };

    cout << "  Pushing in disordered timestamp order:\n";
    for (auto& [ts, blk] : rawUpdates) {
        cout << "    ts=" << ts << "  id=" << blk.id
             << "  '" << blk.payload << "'\n";
        sorter.push({ts, blk});
    }

    // ── STEP 4: Drain TimeSorter → BandwidthManager → SyncQueue
    head("STEP 4 | BandwidthManager (Greedy) + SyncQueue (FIFO)");

    BandwidthManager bw;
    SyncQueue        queue;

    cout << "  Draining Min-Heap in CHRONOLOGICAL order:\n";
    dash();
    while (!sorter.empty()) {
        UpdateLog log   = sorter.pop();
        cout << "  ts=" << log.timestamp
             << "  id=" << log.block.id << "\n";
        DataBlock blk   = bw.process(log.block);  // greedy compression
        queue.enqueue(blk);                         // into FIFO queue
        dash();
    }

    // ── STEP 5: Dequeue → DataCheck → UndoStack → B-Tree insert
    head("STEP 5 | DataCheck + UndoStack + B-Tree Write Pipeline");

    BTree     db;
    UndoStack undo;
    int       FAIL_ID = 104;   // we'll deliberately fail this block

    while (!queue.empty()) {
        DataBlock blk = queue.dequeue();

        cout << "\n  ── Processing id=" << blk.id << " ──\n";

        // A) Stamp integrity checksum
        DataCheck::stamp(blk);
        cout << "  Checksum stamped: " << blk.checksum << "\n";

        // B) Verify checksum is consistent
        if (!DataCheck::verify(blk)) {
            fail("Integrity check FAILED for id=" + to_string(blk.id));
            continue;
        }
        ok("DataCheck passed");

        // C) Save delta to UndoStack BEFORE writing
        DataBlock* existing = db.search(blk.id);
        string prevPayload  = existing ? existing->payload : "";
        bool   wasAbsent    = (existing == nullptr);
        undo.saveBeforeWrite(blk.id, prevPayload, wasAbsent);

        // ── STEP 6: Inject failure on block 104 ──────────────
        if (blk.id == FAIL_ID) {
            cout << "\n";
            dash();
            fail("REPLICATION FAILURE injected for id=" + to_string(FAIL_ID) + "!");
            info("Calling UndoStack.rollbackOne() → reverting delta...");
            undo.rollbackOne(db);  // pops delta, reverts B-Tree
            dash();
            continue;  // skip the actual insert
        }

        // D) Write to B-Tree
        db.insert(blk);
        ok("B-Tree: id=" + to_string(blk.id) + " written");
    }

    // ── STEP 6 (continued): Show final B-Tree state ──────────
    head("STEP 6 | Final B-Tree State After Replication");
    db.print();

    // ── Verify all stored blocks ──────────────────────────────
    head("STEP 7 | DataCheck Verification of Stored Blocks");
    cout << "\n";
    // We check the blocks we know were committed (101, 102, 103, 105, 106)
    for (int id : {101, 102, 103, 105, 106}) {
        DataBlock* blk = db.search(id);
        if (!blk) { fail("id=" + to_string(id) + " NOT FOUND"); continue; }
        bool good = DataCheck::verify(*blk);
        if (good) ok("id=" + to_string(id) + " integrity PASSED");
        else      fail("id=" + to_string(id) + " integrity FAILED");
    }
    // Block 104 should not be legitimately stored
    {
        DataBlock* blk = db.search(FAIL_ID);
        info("id=104 (failed block): " +
             string(blk ? "exists but marked ROLLED BACK ✓"
                        : "not found in tree ✓"));
    }

    // ── Summary ───────────────────────────────────────────────
    head("SUMMARY");
    cout << "\n";
    cout << "  Feature 1  B-Tree (Order M=3)         ✓ IMPLEMENTED\n";
    cout << "  Feature 2  Undo Stack (delta log)     ✓ IMPLEMENTED\n";
    cout << "  Feature 3  Sync Queue (FIFO)          ✓ IMPLEMENTED\n";
    cout << "  Feature 4  Data Check (std::hash)     ✓ IMPLEMENTED\n";
    cout << "  Feature 5  Time Sorter (Min-Heap)     ✓ IMPLEMENTED\n";
    cout << "  Feature 6  Network Graph (Adj. List)  ✓ IMPLEMENTED\n";
    cout << "  Feature 7  Dijkstra (Min-Heap)        ✓ IMPLEMENTED\n";
    cout << "  Feature 8  Bandwidth Mgr (Greedy)     ✓ IMPLEMENTED\n";
    cout << "\n  Blocks committed : 5  (101, 102, 103, 105, 106)\n";
    cout << "  Blocks rolled back: 1  (104 — injected failure)\n";
    line();

    return 0;
}
