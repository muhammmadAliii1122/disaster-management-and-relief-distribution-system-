/*
 * Disaster Management & Relief Distribution System
 * ------------------------------------------------
 * DSA semester project (C++ command-line application)
 *
 * Data structures / algorithms (all written by hand, no STL containers):
 *   - Graph (adjacency list) + Dijkstra's algorithm ... road map & shortest route
 *   - Prim's algorithm ............................... minimum road network (MST)
 *   - Max-Heap (custom priority queue) ................ most urgent emergency first
 *   - Circular Queue .................................. incoming requests in arrival order
 *   - Singly Linked List .............................. rescue-team records
 *   - Binary Search Tree .............................. relief inventory
 *   - Hash Table (separate chaining) .................. fast lookup by emergency ID
 *   - Linked List ..................................... distribution records
 *
 * Compile:  g++ -std=c++11 -o disaster_relief disaster_relief.cpp
 * Run:      ./disaster_relief
 */

#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
using namespace std;

const int INF         = 1000000000;
const int MAX_NODES   = 20;
const int MAX_HEAP    = 200;
const int QUEUE_CAP   = 200;
const int HASH_SIZE   = 31;
const int ITEM_COUNT  = 4;

const string ITEMS[ITEM_COUNT] = {"Food", "Water", "Medicine", "Blankets"};
const string UNITS[ITEM_COUNT] = {"packs", "litres", "kits", "pieces"};
const string SEVERITY_NAME[6]  = {"", "Low", "Moderate", "High", "Severe", "Critical"};

/* ======================================================================
 *  Small helper functions (input handling and strings)
 * ====================================================================== */

string toLower(string s) {
    for (size_t i = 0; i < s.size(); i++)
        if (s[i] >= 'A' && s[i] <= 'Z') s[i] = s[i] - 'A' + 'a';
    return s;
}

int toInt(const string& s) {
    try { return stoi(s); } catch (...) { return 0; }
}

string readLine(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) {
        cout << "\nInput closed. Exiting.\n";
        exit(0);
    }
    return s;
}

string readText(const string& prompt) {
    while (true) {
        string s = readLine(prompt);
        if (!s.empty() && s.find('|') == string::npos) return s;
        cout << "  Please enter some text (the '|' character is not allowed).\n";
    }
}

int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        string s = readLine(prompt);
        try {
            size_t pos = 0;
            int v = stoi(s, &pos);
            if (pos == s.size() && v >= lo && v <= hi) return v;
        } catch (...) {}
        cout << "  Invalid input. Enter a number from " << lo << " to " << hi << ".\n";
    }
}

/* ======================================================================
 *  Emergency record
 * ====================================================================== */

struct Emergency {
    int    id;
    string location;
    int    node;                 // location number in the graph
    string type;                 // Flood, Earthquake, ...
    int    affected;             // number of people affected
    int    severity;             // 1 (low) ... 5 (critical)
    int    need[ITEM_COUNT];     // supplies requested
    string status;               // In intake queue / Pending / Served / Partially served
};

// Rough estimate of what the affected people need.
void calculateNeeds(Emergency* e) {
    e->need[0] = e->affected;            // food packs
    e->need[1] = e->affected * 2;        // litres of clean water
    e->need[2] = e->affected / 4 + 1;    // medicine kits
    e->need[3] = e->affected / 2 + 1;    // blankets
}

// Priority rule: higher severity first; if equal, more people affected first;
// if still equal, the older request (smaller ID) first.
bool moreUrgent(const Emergency* a, const Emergency* b) {
    if (a->severity != b->severity) return a->severity > b->severity;
    if (a->affected != b->affected) return a->affected > b->affected;
    return a->id < b->id;
}

void printEmergency(const Emergency* e) {
    cout << "  #" << e->id << " | " << e->location << " | " << e->type
         << " | people: " << e->affected
         << " | severity: " << e->severity << " (" << SEVERITY_NAME[e->severity] << ")"
         << " | " << e->status << "\n";
}

/* ======================================================================
 *  1) Max-Heap  (priority queue of emergencies)
 * ====================================================================== */

class MaxHeap {
    Emergency* data[MAX_HEAP];
    int size;

    void swapItems(int a, int b) {
        Emergency* t = data[a]; data[a] = data[b]; data[b] = t;
    }
    void siftUp(int i) {
        while (i > 0) {
            int p = (i - 1) / 2;
            if (moreUrgent(data[i], data[p])) { swapItems(i, p); i = p; }
            else break;
        }
    }
    void siftDown(int i) {
        while (true) {
            int l = 2 * i + 1, r = 2 * i + 2, best = i;
            if (l < size && moreUrgent(data[l], data[best])) best = l;
            if (r < size && moreUrgent(data[r], data[best])) best = r;
            if (best == i) break;
            swapItems(i, best);
            i = best;
        }
    }
public:
    MaxHeap() : size(0) {}
    bool isEmpty() const { return size == 0; }
    bool isFull()  const { return size == MAX_HEAP; }
    int  count()   const { return size; }

    bool push(Emergency* e) {
        if (isFull()) return false;
        data[size] = e;
        siftUp(size);
        size++;
        return true;
    }
    Emergency* pop() {
        if (isEmpty()) return 0;
        Emergency* top = data[0];
        size--;
        data[0] = data[size];
        if (size > 0) siftDown(0);
        return top;
    }
};

/* ======================================================================
 *  2) Circular Queue  (incoming requests, first come first served)
 * ====================================================================== */

class RequestQueue {
    Emergency* data[QUEUE_CAP];
    int front, cnt;
public:
    RequestQueue() : front(0), cnt(0) {}
    bool isEmpty() const { return cnt == 0; }
    bool isFull()  const { return cnt == QUEUE_CAP; }
    int  count()   const { return cnt; }

    bool enqueue(Emergency* e) {
        if (isFull()) return false;
        data[(front + cnt) % QUEUE_CAP] = e;
        cnt++;
        return true;
    }
    Emergency* dequeue() {
        if (isEmpty()) return 0;
        Emergency* e = data[front];
        front = (front + 1) % QUEUE_CAP;
        cnt--;
        return e;
    }
    Emergency* at(int i) const { return data[(front + i) % QUEUE_CAP]; }
};

/* ======================================================================
 *  3) Hash Table  (find an emergency quickly using its ID)
 *     Collisions are handled with separate chaining (linked lists).
 * ====================================================================== */

struct HashNode {
    Emergency* e;
    HashNode*  next;
    HashNode(Emergency* x) : e(x), next(0) {}
};

class HashTable {
    HashNode* table[HASH_SIZE];
    int hashFn(int key) const { return key % HASH_SIZE; }
public:
    HashTable() { for (int i = 0; i < HASH_SIZE; i++) table[i] = 0; }
    ~HashTable() {
        for (int i = 0; i < HASH_SIZE; i++) {
            HashNode* n = table[i];
            while (n) {
                HashNode* nx = n->next;
                delete n->e;       // the table owns every Emergency object
                delete n;
                n = nx;
            }
        }
    }
    void insert(Emergency* e) {
        int h = hashFn(e->id);
        HashNode* n = new HashNode(e);
        n->next = table[h];
        table[h] = n;
    }
    Emergency* find(int id) const {
        for (HashNode* n = table[hashFn(id)]; n; n = n->next)
            if (n->e->id == id) return n->e;
        return 0;
    }
};

/* ======================================================================
 *  4) Linked List  (rescue teams)
 * ====================================================================== */

struct Team {
    int    id;
    string name;
    string specialty;
    bool   available;
    int    assignedTo;   // emergency ID, 0 if free
    Team*  next;
};

class TeamList {
    Team *head, *tail;
    int nextId, cnt;
public:
    TeamList() : head(0), tail(0), nextId(1), cnt(0) {}
    ~TeamList() {
        while (head) { Team* t = head->next; delete head; head = t; }
    }
    int count() const { return cnt; }

    Team* add(const string& name, const string& spec,
              int id = -1, bool avail = true, int assigned = 0) {
        if (id < 0) id = nextId;
        if (id >= nextId) nextId = id + 1;
        Team* t = new Team;
        t->id = id; t->name = name; t->specialty = spec;
        t->available = avail; t->assignedTo = assigned; t->next = 0;
        if (!head) head = tail = t;
        else { tail->next = t; tail = t; }
        cnt++;
        return t;
    }
    Team* firstAvailable() const {
        for (Team* t = head; t; t = t->next) if (t->available) return t;
        return 0;
    }
    Team* findById(int id) const {
        for (Team* t = head; t; t = t->next) if (t->id == id) return t;
        return 0;
    }
    bool release(int id) {
        Team* t = findById(id);
        if (!t) return false;
        t->available = true;
        t->assignedTo = 0;
        return true;
    }
    void display() const {
        if (!head) { cout << "  No rescue teams registered.\n"; return; }
        for (Team* t = head; t; t = t->next) {
            cout << "  Team " << t->id << " | " << t->name << " | " << t->specialty << " | ";
            if (t->available) cout << "Available\n";
            else cout << "Busy (Emergency #" << t->assignedTo << ")\n";
        }
    }
    void save(ostream& out) const {
        for (Team* t = head; t; t = t->next)
            out << t->id << '|' << t->name << '|' << t->specialty << '|'
                << (t->available ? 1 : 0) << '|' << t->assignedTo << '\n';
    }
};

/* ======================================================================
 *  5) Binary Search Tree  (relief inventory, keyed by item name)
 * ====================================================================== */

struct ItemNode {
    string    name;
    int       qty;
    ItemNode *left, *right;
    ItemNode(const string& n, int q) : name(n), qty(q), left(0), right(0) {}
};

class Inventory {
    ItemNode* root;

    ItemNode* insertRec(ItemNode* node, const string& name, int qty) {
        if (!node) return new ItemNode(name, qty);
        string a = toLower(name), b = toLower(node->name);
        if (a == b)      node->qty += qty;
        else if (a < b)  node->left  = insertRec(node->left,  name, qty);
        else             node->right = insertRec(node->right, name, qty);
        return node;
    }
    void inorder(ItemNode* n) const {
        if (!n) return;
        inorder(n->left);
        cout << "  " << n->name << " : " << n->qty << "\n";
        inorder(n->right);
    }
    void saveRec(ItemNode* n, ostream& out) const {
        if (!n) return;
        saveRec(n->left, out);
        out << n->qty << '|' << n->name << '\n';
        saveRec(n->right, out);
    }
    void freeRec(ItemNode* n) {
        if (!n) return;
        freeRec(n->left);
        freeRec(n->right);
        delete n;
    }
public:
    Inventory() : root(0) {}
    ~Inventory() { freeRec(root); }
    bool isEmpty() const { return root == 0; }

    void add(const string& name, int qty) { root = insertRec(root, name, qty); }

    ItemNode* find(const string& name) const {
        string key = toLower(name);
        ItemNode* cur = root;
        while (cur) {
            string k = toLower(cur->name);
            if (key == k) return cur;
            cur = (key < k) ? cur->left : cur->right;
        }
        return 0;
    }
    int quantity(const string& name) const {
        ItemNode* n = find(name);
        return n ? n->qty : 0;
    }
    // Remove up to 'amount' from stock; returns how much was really taken.
    int take(const string& name, int amount) {
        ItemNode* n = find(name);
        if (!n) return 0;
        int t = (n->qty < amount) ? n->qty : amount;
        n->qty -= t;
        return t;
    }
    void display() const {
        if (!root) { cout << "  Inventory is empty.\n"; return; }
        inorder(root);
    }
    void save(ostream& out) const { saveRec(root, out); }
};

/* ======================================================================
 *  6) Graph (adjacency list) + Dijkstra's shortest path
 * ====================================================================== */

struct Edge {
    int   to;
    int   w;       // distance in km
    Edge* next;
};

class Graph {
    string names[MAX_NODES];
    Edge*  adj[MAX_NODES];
    int    n;
public:
    Graph() : n(0) { for (int i = 0; i < MAX_NODES; i++) adj[i] = 0; }
    ~Graph() {
        for (int i = 0; i < n; i++) {
            Edge* e = adj[i];
            while (e) { Edge* nx = e->next; delete e; e = nx; }
        }
    }
    int size() const { return n; }
    string name(int i) const { return names[i]; }

    int findLocation(const string& nm) const {
        for (int i = 0; i < n; i++)
            if (toLower(names[i]) == toLower(nm)) return i;
        return -1;
    }
    // returns new index, -1 if map is full, -2 if the name already exists
    int addLocation(const string& nm) {
        if (n == MAX_NODES) return -1;
        if (findLocation(nm) != -1) return -2;
        names[n] = nm;
        adj[n] = 0;
        return n++;
    }
    bool addRoad(int u, int v, int km) {
        if (u < 0 || v < 0 || u >= n || v >= n || u == v || km <= 0) return false;
        Edge* a = new Edge; a->to = v; a->w = km; a->next = adj[u]; adj[u] = a;
        Edge* b = new Edge; b->to = u; b->w = km; b->next = adj[v]; adj[v] = b;
        return true;
    }
    void display() const {
        for (int i = 0; i < n; i++) {
            cout << "  [" << i << "] " << names[i] << " -> ";
            if (!adj[i]) cout << "(no roads)";
            for (Edge* e = adj[i]; e; e = e->next)
                cout << names[e->to] << "(" << e->w << " km)  ";
            cout << "\n";
        }
    }
    // Dijkstra with an array (O(V^2)). Returns total distance, or -1 if unreachable.
    // path[] receives the location numbers from src to dst, len is its length.
    int shortestPath(int src, int dst, int path[], int& len) const {
        int  dist[MAX_NODES], parent[MAX_NODES];
        bool done[MAX_NODES];
        for (int i = 0; i < n; i++) { dist[i] = INF; parent[i] = -1; done[i] = false; }
        dist[src] = 0;

        for (int k = 0; k < n; k++) {
            int u = -1;
            for (int i = 0; i < n; i++)
                if (!done[i] && dist[i] < INF && (u == -1 || dist[i] < dist[u])) u = i;
            if (u == -1) break;
            done[u] = true;
            for (Edge* e = adj[u]; e; e = e->next) {
                if (!done[e->to] && dist[u] + e->w < dist[e->to]) {
                    dist[e->to] = dist[u] + e->w;
                    parent[e->to] = u;
                }
            }
        }
        if (dist[dst] >= INF) return -1;

        int tmp[MAX_NODES], c = 0;
        for (int v = dst; v != -1; v = parent[v]) tmp[c++] = v;
        len = c;
        for (int i = 0; i < c; i++) path[i] = tmp[c - 1 - i];
        return dist[dst];
    }
    string routeText(const int path[], int len) const {
        string s;
        for (int i = 0; i < len; i++) {
            if (i > 0) s += " -> ";
            s += names[path[i]];
        }
        return s;
    }
    // Prim's MST starting from node 0 (Relief HQ): minimum total km to link locations.
    void printMST() const {
        if (n == 0) {
            cout << "  Map is empty.\n";
            return;
        }
        int parent[MAX_NODES], key[MAX_NODES];
        bool inMST[MAX_NODES];
        for (int i = 0; i < n; i++) {
            parent[i] = -1;
            key[i] = INF;
            inMST[i] = false;
        }
        key[0] = 0;

        for (int count = 0; count < n - 1; count++) {
            int u = -1;
            for (int i = 0; i < n; i++) {
                if (!inMST[i] && key[i] < INF && (u == -1 || key[i] < key[u])) {
                    u = i;
                }
            }
            if (u == -1) break;
            inMST[u] = true;

            for (Edge* e = adj[u]; e; e = e->next) {
                if (!inMST[e->to] && e->w < key[e->to]) {
                    key[e->to] = e->w;
                    parent[e->to] = u;
                }
            }
        }

        int totalCost = 0;
        int connected = 0;
        cout << "\n--- Minimum Spanning Tree (Minimum Network Link Plan) ---\n";
        for (int i = 1; i < n; i++) {
            if (parent[i] != -1) {
                cout << "  " << names[parent[i]] << " -- " << names[i]
                     << " (" << key[i] << " km)\n";
                totalCost += key[i];
                connected++;
            } else {
                cout << "  " << names[i] << " -- (unreachable from MST component)\n";
            }
        }
        cout << "  Total Minimum Network Distance: " << totalCost << " km\n";
        if (connected < n - 1) {
            cout << "  Note: Graph is disconnected; some locations are not reached.\n";
        }
    }
};

/* ======================================================================
 *  7) Linked List  (distribution records)
 * ====================================================================== */

struct Record {
    int    emergencyId;
    string location;
    int    sent[ITEM_COUNT];
    int    shortage[ITEM_COUNT];
    int    remaining[ITEM_COUNT];
    int    distance;
    string route;
    int    teamId;
    string teamName;
    Record* next;
};

class RecordList {
    Record *head, *tail;
public:
    RecordList() : head(0), tail(0) {}
    ~RecordList() {
        while (head) { Record* r = head->next; delete head; head = r; }
    }
    void add(Record* r) {
        r->next = 0;
        if (!head) head = tail = r;
        else { tail->next = r; tail = r; }
    }
    void display() const {
        if (!head) { cout << "  No deliveries recorded yet.\n"; return; }
        for (Record* r = head; r; r = r->next) {
            cout << "  ------------------------------------------\n";
            cout << "  Emergency #" << r->emergencyId << " - " << r->location << "\n";
            cout << "  Team: " << r->teamName << " (ID " << r->teamId << ")\n";
            cout << "  Route: " << r->route << " (" << r->distance << " km)\n";
            for (int i = 0; i < ITEM_COUNT; i++) {
                cout << "    " << ITEMS[i] << ": sent " << r->sent[i] << " " << UNITS[i];
                if (r->shortage[i] > 0) cout << " (shortage " << r->shortage[i] << ")";
                cout << " | stock left " << r->remaining[i] << "\n";
            }
        }
        cout << "  ------------------------------------------\n";
    }
};

/* ======================================================================
 *  Main application
 * ====================================================================== */

class ReliefSystem {
    Graph        graph;
    MaxHeap      heap;
    RequestQueue intake;
    HashTable    registry;
    TeamList     teams;
    Inventory    inventory;
    RecordList   records;
    int          nextEmergencyId;

    /* ---------- setup ---------- */

    void buildDefaultMap() {
        // Location 0 is always the relief headquarters (start of every route).
        graph.addLocation("Relief HQ");      // 0
        graph.addLocation("Nowshera");       // 1
        graph.addLocation("Charsadda");      // 2
        graph.addLocation("Swat");           // 3
        graph.addLocation("Muzaffarabad");   // 4
        graph.addLocation("Sukkur");         // 5
        graph.addLocation("Larkana");        // 6
        graph.addLocation("Dadu");           // 7

        graph.addRoad(0, 1, 120);
        graph.addRoad(0, 4, 140);
        graph.addRoad(1, 2, 30);
        graph.addRoad(2, 3, 110);
        graph.addRoad(1, 3, 160);
        graph.addRoad(4, 3, 190);
        graph.addRoad(0, 5, 780);
        graph.addRoad(5, 6, 60);
        graph.addRoad(6, 7, 90);
        graph.addRoad(5, 7, 170);
    }

    void seedDefaultInventory() {
        inventory.add("Food", 3000);
        inventory.add("Water", 6000);
        inventory.add("Medicine", 600);
        inventory.add("Blankets", 2000);
    }

    /* ---------- file handling ---------- */

    void saveData() {
        ofstream inv("inventory.txt");
        ofstream tm("teams.txt");
        if (!inv || !tm) { cout << "  Could not open the files for writing.\n"; return; }
        inventory.save(inv);
        teams.save(tm);
        cout << "  Inventory and teams saved (inventory.txt, teams.txt).\n";
    }

    void loadData() {
        ifstream inv("inventory.txt");
        if (inv) {
            string q, name;
            while (getline(inv, q, '|') && getline(inv, name))
                inventory.add(name, toInt(q));
        }
        ifstream tm("teams.txt");
        if (tm) {
            string id, name, spec, av, as;
            while (getline(tm, id, '|') && getline(tm, name, '|') &&
                   getline(tm, spec, '|') && getline(tm, av, '|') && getline(tm, as))
                teams.add(name, spec, toInt(id), toInt(av) == 1, toInt(as));
        }
    }

    /* ---------- emergencies ---------- */

    Emergency* createEmergency(int node, const string& type, int affected, int severity) {
        if (intake.isFull()) { cout << "  Intake queue is full.\n"; return 0; }
        Emergency* e = new Emergency;
        e->id = nextEmergencyId++;
        e->node = node;
        e->location = graph.name(node);
        e->type = type;
        e->affected = affected;
        e->severity = severity;
        e->status = "In intake queue";
        calculateNeeds(e);
        registry.insert(e);   // hash table (owner)
        intake.enqueue(e);    // queue (arrival order)
        return e;
    }

    void registerEmergency() {
        if (graph.size() < 2) { cout << "  Add a location first (Map menu).\n"; return; }
        if (intake.isFull())  { cout << "  Intake queue is full. Process it first.\n"; return; }
        cout << "\n--- Register Emergency ---\n";
        for (int i = 1; i < graph.size(); i++)
            cout << "  " << i << ". " << graph.name(i) << "\n";
        int loc = readInt("Affected location: ", 1, graph.size() - 1);

        const string types[4] = {"Flood", "Earthquake", "Landslide", "Other"};
        cout << "  1. Flood   2. Earthquake   3. Landslide   4. Other\n";
        int t = readInt("Disaster type: ", 1, 4);
        int affected = readInt("People affected: ", 1, 1000000);
        int sev = readInt("Severity (1 = Low ... 5 = Critical): ", 1, 5);

        Emergency* e = createEmergency(loc, types[t - 1], affected, sev);
        if (e) {
            cout << "  Registered with ID " << e->id << " (waiting in the intake queue).\n";
        }
    }

    // Queue -> Priority heap
    void processIntake() {
        if (intake.isEmpty()) { cout << "  Intake queue is empty.\n"; return; }
        int moved = 0;
        while (!intake.isEmpty() && !heap.isFull()) {
            Emergency* e = intake.dequeue();
            e->status = "Pending";
            heap.push(e);
            cout << "  Moved #" << e->id << " (" << e->location << ") into the priority heap.\n";
            moved++;
        }
        cout << "  " << moved << " request(s) moved.\n";
    }

    void showPending() {
        cout << "\n--- Intake queue (arrival order) ---\n";
        if (intake.isEmpty()) cout << "  (empty)\n";
        for (int i = 0; i < intake.count(); i++) printEmergency(intake.at(i));

        cout << "\n--- Priority heap (most urgent first) ---\n";
        if (heap.isEmpty()) { cout << "  (empty)\n"; return; }
        MaxHeap copy = heap;                 // work on a copy so the real heap is untouched
        int rank = 1;
        while (!copy.isEmpty()) {
            cout << "  " << rank++ << ".";
            printEmergency(copy.pop());
        }
    }

    void searchEmergency() {
        int id = readInt("Emergency ID: ", 1, 2000000000);
        Emergency* e = registry.find(id);
        if (!e) { cout << "  No emergency with ID " << id << ".\n"; return; }
        printEmergency(e);
        cout << "  Requested: ";
        for (int i = 0; i < ITEM_COUNT; i++)
            cout << ITEMS[i] << " " << e->need[i] << " " << UNITS[i] << "   ";
        cout << "\n";
    }

    // Take the most urgent emergency, pick a team, find the route, send supplies.
    void dispatchNext() {
        if (heap.isEmpty()) {
            cout << "  No pending emergencies. Use option 2 to move requests from the intake queue.\n";
            return;
        }
        Emergency* e = heap.pop();
        cout << "\n=== Most urgent: Emergency #" << e->id << " ===\n";
        printEmergency(e);

        Team* team = teams.firstAvailable();
        if (!team) {
            cout << "  No rescue team is free. Release a team first. Emergency stays pending.\n";
            heap.push(e);
            return;
        }

        int path[MAX_NODES], len = 0;
        int dist = graph.shortestPath(0, e->node, path, len);
        if (dist < 0) {
            cout << "  No road connects the HQ to " << e->location << ". Emergency stays pending.\n";
            heap.push(e);
            return;
        }

        int totalStock = 0;
        for (int i = 0; i < ITEM_COUNT; i++) totalStock += inventory.quantity(ITEMS[i]);
        if (totalStock == 0) {
            cout << "  All relief stock is finished. Add stock first. Emergency stays pending.\n";
            heap.push(e);
            return;
        }

        Record* r = new Record;
        r->emergencyId = e->id;
        r->location = e->location;
        r->distance = dist;
        r->route = graph.routeText(path, len);
        r->teamId = team->id;
        r->teamName = team->name;

        bool shortage = false;
        for (int i = 0; i < ITEM_COUNT; i++) {
            r->sent[i] = inventory.take(ITEMS[i], e->need[i]);
            r->shortage[i] = e->need[i] - r->sent[i];
            r->remaining[i] = inventory.quantity(ITEMS[i]);
            if (r->shortage[i] > 0) shortage = true;
        }

        team->available = false;
        team->assignedTo = e->id;
        e->status = shortage ? "Partially served" : "Served";
        records.add(r);

        cout << "  Team assigned : " << team->name << " (ID " << team->id << ")\n";
        cout << "  Shortest route: " << r->route << "\n";
        cout << "  Distance      : " << dist << " km\n";
        cout << "  Supplies sent :\n";
        for (int i = 0; i < ITEM_COUNT; i++) {
            cout << "    " << ITEMS[i] << ": " << r->sent[i] << " of " << e->need[i] << " " << UNITS[i];
            if (r->shortage[i] > 0) cout << "  (shortage " << r->shortage[i] << ")";
            cout << "   | stock left: " << r->remaining[i] << "\n";
        }
        cout << "  Status        : " << e->status << "\n";

        ofstream log("distribution_log.txt", ios::app);
        if (log) {
            log << "Emergency " << e->id << " | " << e->location << " | team " << team->name
                << " | route " << r->route << " (" << dist << " km) | sent";
            for (int i = 0; i < ITEM_COUNT; i++) log << " " << ITEMS[i] << "=" << r->sent[i];
            log << " | " << e->status << "\n";
        }
    }

    /* ---------- sub menus ---------- */

    void teamMenu() {
        while (true) {
            cout << "\n--- Rescue Teams ---\n"
                 << "  1. Add team\n  2. List teams\n  3. Release a team (mark available)\n  0. Back\n";
            int c = readInt("Choice: ", 0, 3);
            if (c == 0) return;
            if (c == 1) {
                string name = readText("Team name: ");
                string spec = readText("Specialty (e.g. Medical, Water rescue): ");
                Team* t = teams.add(name, spec);
                cout << "  Team added with ID " << t->id << ".\n";
            } else if (c == 2) {
                teams.display();
            } else {
                teams.display();
                if (teams.count() == 0) continue;
                int id = readInt("Team ID to release: ", 1, 1000000);
                if (teams.release(id)) cout << "  Team " << id << " is available again.\n";
                else cout << "  No team with that ID.\n";
            }
        }
    }

    void inventoryMenu() {
        while (true) {
            cout << "\n--- Relief Inventory ---\n"
                 << "  1. Add stock\n  2. Search item\n  3. List all items\n  0. Back\n";
            int c = readInt("Choice: ", 0, 3);
            if (c == 0) return;
            if (c == 1) {
                string name = readText("Item name: ");
                int q = readInt("Quantity to add: ", 1, 10000000);
                inventory.add(name, q);
                cout << "  Stock updated. " << name << " now: " << inventory.quantity(name) << "\n";
            } else if (c == 2) {
                string name = readText("Item name: ");
                ItemNode* n = inventory.find(name);
                if (n) cout << "  " << n->name << " : " << n->qty << "\n";
                else cout << "  Item not found.\n";
            } else {
                inventory.display();
            }
        }
    }

    void mapMenu() {
        while (true) {
            cout << "\n--- Map & Routes ---\n"
                 << "  1. Add location\n  2. Add road\n  3. Show map\n"
                 << "  4. Shortest route between two locations\n"
                 << "  5. Minimum network link plan (MST)\n  0. Back\n";
            int c = readInt("Choice: ", 0, 5);
            if (c == 0) return;
            if (c == 1) {
                string nm = readText("Location name: ");
                int r = graph.addLocation(nm);
                if (r == -1) cout << "  Map is full.\n";
                else if (r == -2) cout << "  That location already exists.\n";
                else cout << "  Added as location " << r << ".\n";
            } else if (c == 2) {
                graph.display();
                int u = readInt("From location number: ", 0, graph.size() - 1);
                int v = readInt("To location number: ", 0, graph.size() - 1);
                int km = readInt("Distance (km): ", 1, 100000);
                if (graph.addRoad(u, v, km)) cout << "  Road added.\n";
                else cout << "  Could not add that road.\n";
            } else if (c == 3) {
                graph.display();
            } else if (c == 5) {
                graph.printMST();
            } else {
                graph.display();
                int u = readInt("Start location number: ", 0, graph.size() - 1);
                int v = readInt("Destination location number: ", 0, graph.size() - 1);
                int path[MAX_NODES], len = 0;
                int d = graph.shortestPath(u, v, path, len);
                if (d < 0) cout << "  No route exists.\n";
                else cout << "  Route: " << graph.routeText(path, len) << "  (" << d << " km)\n";
            }
        }
    }

    void loadSample() {
        if (teams.count() == 0) {
            teams.add("Alpha Rescue", "Water rescue");
            teams.add("Bravo Medical", "Medical aid");
            teams.add("Charlie Logistics", "Supply transport");
        }
        // Sample map names must exist (default map has them).
        int nowshera = graph.findLocation("Nowshera");
        int swat     = graph.findLocation("Swat");
        int sukkur   = graph.findLocation("Sukkur");
        int muz      = graph.findLocation("Muzaffarabad");
        if (nowshera < 0 || swat < 0 || sukkur < 0 || muz < 0) {
            cout << "  Sample locations are missing from the map.\n";
            return;
        }
        createEmergency(nowshera, "Flood", 1200, 4);
        createEmergency(swat, "Landslide", 450, 5);
        createEmergency(sukkur, "Flood", 3000, 3);
        createEmergency(muz, "Earthquake", 800, 5);
        cout << "  Sample teams and 4 sample emergencies loaded (in the intake queue).\n";
    }

public:
    ReliefSystem() : nextEmergencyId(1001) {
        buildDefaultMap();
        loadData();
        if (inventory.isEmpty()) seedDefaultInventory();
    }

    void run() {
        cout << "==============================================\n"
             << "  Disaster Management & Relief Distribution\n"
             << "==============================================\n";
        while (true) {
            cout << "\n========== MAIN MENU ==========\n"
                 << "  1. Register new emergency\n"
                 << "  2. Move intake queue to priority heap\n"
                 << "  3. View pending emergencies\n"
                 << "  4. Dispatch most urgent emergency\n"
                 << "  5. Search emergency by ID\n"
                 << "  6. Rescue teams\n"
                 << "  7. Relief inventory\n"
                 << "  8. Map & routes\n"
                 << "  9. Distribution records\n"
                 << " 10. Save data (inventory & teams)\n"
                 << " 11. Load sample data\n"
                 << "  0. Exit\n";
            int c = readInt("Choice: ", 0, 11);
            switch (c) {
                case 1:  registerEmergency(); break;
                case 2:  processIntake();     break;
                case 3:  showPending();       break;
                case 4:  dispatchNext();      break;
                case 5:  searchEmergency();   break;
                case 6:  teamMenu();          break;
                case 7:  inventoryMenu();     break;
                case 8:  mapMenu();           break;
                case 9:  records.display();   break;
                case 10: saveData();          break;
                case 11: loadSample();        break;
                case 0:
                    cout << "  Stay safe. Goodbye!\n";
                    return;
            }
        }
    }
};

int main() {
    ReliefSystem system;
    system.run();
    return 0;
}
