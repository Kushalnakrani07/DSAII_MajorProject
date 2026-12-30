# Case Study No. 8: Merging Sorted Inventory Records
**Topic:** Linked Lists & Merge Techniques (C++17)

---

## 1. Problem Definition
Two warehouse systems export sorted singly linked lists of integer item IDs (`struct Node { int id; Node* next; }`). The objective is to combine both lists into a single ascending sorted linked list while:
1. Preserving sorted order.
2. Handling duplicate IDs deterministically (**List 1 items before List 2 items on ties**).
3. Avoiding unnecessary heap allocation and data copying.

---

## 2. Algorithm Design & Pseudocode

### Approach A: Two-Pointer In-Place Merge (`mergeInPlace`)
```text
ALGORITHM MergeInPlace(L1, L2)
INPUT:  Heads L1, L2 of two sorted singly linked lists (ascending)
OUTPUT: Head of a single sorted linked list reusing all input nodes

1.  dummy ← new stack Node(0)
2.  tail ← address of dummy
3.  WHILE L1 ≠ NIL AND L2 ≠ NIL DO
4.      IF L1.id ≤ L2.id THEN
5.          tail.next ← L1
6.          L1 ← L1.next
7.      ELSE
8.          tail.next ← L2
9.          L2 ← L2.next
10.     END IF
11.     tail ← tail.next
12. END WHILE
13. tail.next ← (L1 ≠ NIL) ? L1 : L2
14. RETURN dummy.next
```

### Approach B: Copy-to-Vector & Sort (`mergeCopyAndSort`)
Traverses both lists, copies all `id` values into a `std::vector<int>`, sorts with `std::sort`, and allocates new `Node` objects on the heap to construct a new linked list.

---

## 3. Correctness Reasoning (Loop Invariant)
At the start of every `while` iteration, let $S$ be the sublist from `dummy.next` to `tail`:
1. **Sortedness:** $S$ contains all previously selected nodes in non-decreasing order.
2. **Boundary Dominance:** Every `id` in $S$ is $\le$ every remaining `id` in $L_1$ and $L_2$.
3. **Stability:** Whenever $L_1.\text{id} = L_2.\text{id}$, `<=` selects $L_1$ first, ensuring List 1 precedes List 2.

- **Initialization:** $S$ is empty (`dummy.next == nullptr`), satisfying all properties vacuously.
- **Maintenance:** Selecting $\min(L_1.\text{id}, L_2.\text{id})$ preserves sortedness, dominance, and tie-breaking.
- **Termination:** When one list reaches `nullptr`, appending the remaining sorted list in $O(1)$ completes the merge.

---

## 4. Complexity & Validation Summary
- **Approach A (`mergeInPlace`):** $O(n + m)$ time, $O(1)$ auxiliary stack space (`0` heap bytes).
- **Approach B (`mergeCopyAndSort`):** $O((n + m)\log(n + m))$ time, $O(n + m)$ auxiliary heap space.
- **10-Case `<cassert>` Test Suite:** All 10 cases passed, including empty lists, single-element lists, unequal lengths, disjoint/interleaved ranges, intra-list and cross-list duplicates, negative/zero IDs, and `Node*` memory address reuse verification.

---

## 5. Experimental Benchmarks

| Nodes/List | Total Nodes | In-Place Time (us) | Copy+Sort Time (us) | Speedup | In-Place Aux Heap (B) | Copy+Sort Aux Heap (B) |
|---:|---:|---:|---:|---:|---:|---:|
| 100 | 200 | 1.09 | 12.00 | 10.99x | 0 | 4224 |
| 1000 | 2000 | 9.78 | 132.19 | 13.52x | 0 | 40192 |
| 10000 | 20000 | 99.17 | 1161.96 | 11.72x | 0 | 451072 |
| 50000 | 100000 | 418.93 | 4270.08 | 10.19x | 0 | 2124288 |
| 100000 | 200000 | 517.41 | 6148.45 | 11.88x | 0 | 4248576 |

![Runtime Comparison](runtime_comparison.png)
![Memory Comparison](memory_comparison.png)

---

## 6. Scenario-Specific Analysis & Recommendation
- **Assumptions:** Inputs are pre-sorted; destructive pointer rewiring of `l1` and `l2` is acceptable.
- **C++ Edge Cases:** After `mergeInPlace(l1, l2)`, `l1` and `l2` must be set to `nullptr` so `freeList` is only called on the merged head (preventing double-free undefined behavior).
- **Final Recommendation:** Adopt **Approach A (`mergeInPlace`)** for production warehouse merging—it delivers a **10.2x–13.5x speedup** and **zero** auxiliary heap allocation.
