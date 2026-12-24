# disaster-management-and-relief-distribution-system-
# Disaster Management and Relief Distribution System

A C++ command-line application for a relief headquarters. It serves the most urgent emergency first, assigns a free rescue team, finds the shortest route and sends supplies from stock.

DSA Final Project (CSC 211), COMSATS University Islamabad.

## Features
- Register emergencies (location, disaster type, people affected, severity 1 to 5)
- Serve requests by priority: severity, then people affected, then arrival order
- Assign rescue teams and release them when they finish
- Find the shortest route from the Relief HQ
- Plan a minimum road network linking all locations
- Manage inventory and record shortages
- Save inventory and teams to files, and log every delivery

## Data Structures and Algorithms
All are written by hand, without STL containers.

| Data structure / algorithm | Use in the project |
|---|---|
| Max-Heap | Most urgent emergency first |
| Circular Queue | New requests in arrival order |
| Hash Table (chaining) | Search an emergency by ID |
| Singly Linked List | Rescue teams and delivery records |
| Binary Search Tree | Relief inventory |
| Graph (adjacency list) | Locations and roads |
| Dijkstra's algorithm | Shortest route |
| Prim's algorithm | Minimum spanning tree |

## How to Run
You need a C++11 compiler such as g++.

```bash
g++ -std=c++11 -o disaster_relief disaster_relief.cpp
./disaster_relief
```
On Windows, run `disaster_relief.exe`.

## Quick Demo
1. Choose `11` to load sample data.
2. Choose `2` to move requests into the priority heap.
3. Choose `3` to see the priority order.
4. Choose `4` to dispatch the most urgent emergency (repeat for the next).
5. Choose `8`, then `5` to see the minimum spanning tree.
6. Choose `9` to see the distribution records.

## Sample Output
```
=== Most urgent: Emergency #1004 ===
  Team assigned : Alpha Rescue (ID 1)
  Shortest route: Relief HQ -> Muzaffarabad
  Distance      : 140 km
  Status        : Served
```

## Files Created by the Program
- `inventory.txt`: saved stock
- `teams.txt`: saved rescue teams
- `distribution_log.txt`: delivery history

Delete these files to start again with fresh data.

## Group Members
| Name | Registration Number |
|---|---|
| Muhammad Ali | CIIT/SP25-BED-057/ISB |
| Khawar Shehzad | CIIT/SP25-BED-050/ISB |

**Instructor:** Manahil Khan

