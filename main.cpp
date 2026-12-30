#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <unordered_set>
#include <vector>

// ============================================================================
// 1. Data Structure & Linked List Helpers
// ============================================================================

struct Node {
    int id;
    Node* next;

    explicit Node(int val, Node* nxt = nullptr) : id(val), next(nxt) {}
};

/// Builds a singly linked list on the heap from a vector of integers.
Node* buildList(const std::vector<int>& values) {
    Node dummy(0);
    Node* tail = &dummy;
    for (int val : values) {
        tail->next = new Node(val);
        tail = tail->next;
    }
    return dummy.next;
}

/// Extracts all node IDs from a linked list into a std::vector<int>.
std::vector<int> toVector(const Node* head) {
    std::vector<int> result;
    for (const Node* curr = head; curr != nullptr; curr = curr->next) {
        result.push_back(curr->id);
    }
    return result;
}

/// Captures raw Node* memory addresses in traversal order.
std::vector<Node*> captureAddresses(Node* head) {
    std::vector<Node*> addrs;
    for (Node* curr = head; curr != nullptr; curr = curr->next) {
        addrs.push_back(curr);
    }
    return addrs;
}

/// Safely deallocates all nodes in a linked list and nulls the head pointer.
void freeList(Node*& head) {
    while (head != nullptr) {
        Node* temp = head;
        head = head->next;
        delete temp;
    }
}

// ============================================================================
// 2. Merge Approaches
// ============================================================================

/// Approach A: Two-Pointer In-Place Linked List Merge
/// Time Complexity:  O(n + m)
/// Space Complexity: O(1) auxiliary stack space, 0 heap bytes allocated.
/// Stability:        On ties (l1->id == l2->id), List 1 nodes precede List 2.
/// Note:             Mutates input list pointers; caller must only free the
///                   returned head (and null out l1/l2) to avoid double-free.
Node* mergeInPlace(Node* l1, Node* l2) {
    Node dummy(0);
    Node* tail = &dummy;

    while (l1 != nullptr && l2 != nullptr) {
        if (l1->id <= l2->id) {
            tail->next = l1;
            l1 = l1->next;
        } else {
            tail->next = l2;
            l2 = l2->next;
        }
        tail = tail->next;
    }

    // Attach remaining non-empty tail in O(1)
    tail->next = (l1 != nullptr) ? l1 : l2;
    return dummy.next;
}

/// Approach B: Copy-to-Vector, std::sort, and Rebuild on Heap
/// Time Complexity:  O((n + m) log(n + m))
/// Space Complexity: O(n + m) auxiliary heap space (vector buffer + new Nodes).
Node* mergeCopyAndSort(const Node* l1, const Node* l2,
                       std::size_t* outAuxHeapBytes = nullptr) {
    std::vector<int> values;
    for (const Node* curr = l1; curr != nullptr; curr = curr->next) {
        values.push_back(curr->id);
    }
    for (const Node* curr = l2; curr != nullptr; curr = curr->next) {
        values.push_back(curr->id);
    }

    std::sort(values.begin(), values.end());

    Node* mergedHead = buildList(values);

    if (outAuxHeapBytes != nullptr) {
        const std::size_t vectorBufferBytes = values.capacity() * sizeof(int);
        const std::size_t newNodesBytes = values.size() * sizeof(Node);
        *outAuxHeapBytes = vectorBufferBytes + newNodesBytes;
    }

    return mergedHead;
}

// ============================================================================
// 3. Comprehensive 10-Case Test Suite (<cassert>)
// ============================================================================

/// Helper to test both merge approaches on a given pair of input vectors.
void verifyMergeCase(const std::vector<int>& v1,
                     const std::vector<int>& v2,
                     const std::vector<int>& expectedValues) {
    // --- Test Approach A (In-Place) ---
    Node* l1A = buildList(v1);
    Node* l2A = buildList(v2);
    Node* mergedA = mergeInPlace(l1A, l2A);
    l1A = nullptr; // Ownership transferred to mergedA
    l2A = nullptr;
    assert(toVector(mergedA) == expectedValues);
    freeList(mergedA);

    // --- Test Approach B (Copy & Sort) ---
    Node* l1B = buildList(v1);
    Node* l2B = buildList(v2);
    Node* mergedB = mergeCopyAndSort(l1B, l2B);
    assert(toVector(mergedB) == expectedValues);
    freeList(l1B);
    freeList(l2B);
    freeList(mergedB);
}

void runTests() {
    // Case 1: Both lists empty (nullptr)
    verifyMergeCase({}, {}, {});

    // Case 2: One list empty, one populated (both directions)
    verifyMergeCase({}, {101, 205, 309}, {101, 205, 309});
    verifyMergeCase({101, 205, 309}, {}, {101, 205, 309});

    // Case 3: Single-element lists
    verifyMergeCase({50}, {25}, {25, 50});
    verifyMergeCase({25}, {50}, {25, 50});

    // Case 4: Unequal lengths (2 nodes vs. 10 nodes)
    verifyMergeCase({5, 50},
                    {1, 2, 3, 10, 20, 30, 40, 60, 70, 80},
                    {1, 2, 3, 5, 10, 20, 30, 40, 50, 60, 70, 80});

    // Case 5: Disjoint ranges (all elements of List 1 < List 2)
    verifyMergeCase({10, 20, 30}, {40, 50, 60}, {10, 20, 30, 40, 50, 60});

    // Case 6: Interleaved ranges
    verifyMergeCase({1, 3, 5, 7, 9}, {2, 4, 6, 8, 10},
                    {1, 2, 3, 4, 5, 6, 7, 8, 9, 10});

    // Case 7: Duplicate values within the same list
    verifyMergeCase({10, 10, 20, 20}, {15, 15, 30},
                    {10, 10, 15, 15, 20, 20, 30});

    // Case 8: Duplicate values across both lists (List 1 must precede List 2 on ties)
    {
        Node* l1 = buildList({10, 20, 30});
        Node* l2 = buildList({10, 20, 30});
        std::vector<Node*> addr1 = captureAddresses(l1);
        std::vector<Node*> addr2 = captureAddresses(l2);

        Node* merged = mergeInPlace(l1, l2);
        l1 = nullptr;
        l2 = nullptr;

        std::vector<Node*> mergedAddrs = captureAddresses(merged);
        std::vector<Node*> expectedOrder = {
            addr1[0], addr2[0],
            addr1[1], addr2[1],
            addr1[2], addr2[2]
        };
        assert(toVector(merged) == (std::vector<int>{10, 10, 20, 20, 30, 30}));
        assert(mergedAddrs == expectedOrder);
        freeList(merged);
    }

    // Case 9: Negative and zero item IDs
    verifyMergeCase({-100, -5, 0, 12}, {-50, 0, 7},
                    {-100, -50, -5, 0, 0, 7, 12});

    // Case 10: Pointer / Memory Reuse verification
    {
        std::vector<int> v1 = {2, 6, 10, 14};
        std::vector<int> v2 = {1, 6, 11, 15};

        // Approach A: Output Node* addresses must exactly match input Node* addresses
        Node* l1A = buildList(v1);
        Node* l2A = buildList(v2);
        std::vector<Node*> addrs1A = captureAddresses(l1A);
        std::vector<Node*> addrs2A = captureAddresses(l2A);

        std::unordered_set<Node*> inputSetA;
        inputSetA.insert(addrs1A.begin(), addrs1A.end());
        inputSetA.insert(addrs2A.begin(), addrs2A.end());

        Node* mergedA = mergeInPlace(l1A, l2A);
        l1A = nullptr;
        l2A = nullptr;

        std::vector<Node*> mergedAddrsA = captureAddresses(mergedA);
        std::unordered_set<Node*> outputSetA(mergedAddrsA.begin(), mergedAddrsA.end());
        assert(mergedAddrsA.size() == addrs1A.size() + addrs2A.size());
        assert(outputSetA == inputSetA);
        freeList(mergedA);

        // Approach B: Output Node* addresses must be completely disjoint from input addresses
        Node* l1B = buildList(v1);
        Node* l2B = buildList(v2);
        std::vector<Node*> addrs1B = captureAddresses(l1B);
        std::vector<Node*> addrs2B = captureAddresses(l2B);

        std::unordered_set<Node*> inputSetB;
        inputSetB.insert(addrs1B.begin(), addrs1B.end());
        inputSetB.insert(addrs2B.begin(), addrs2B.end());

        Node* mergedB = mergeCopyAndSort(l1B, l2B);
        std::vector<Node*> mergedAddrsB = captureAddresses(mergedB);
        assert(mergedAddrsB.size() == addrs1B.size() + addrs2B.size());
        for (Node* ptr : mergedAddrsB) {
            assert(inputSetB.find(ptr) == inputSetB.end());
        }

        freeList(l1B);
        freeList(l2B);
        freeList(mergedB);
    }

    std::cout << "[PASS] All 10 test cases passed successfully.\n\n";
}

// ============================================================================
// 4. Benchmarking & CSV Export
// ============================================================================

std::vector<int> generateSortedIds(std::size_t count, std::mt19937& rng) {
    std::vector<int> data;
    data.reserve(count);
    std::uniform_int_distribution<int> stepDist(0, 5);
    int current = 0;
    for (std::size_t i = 0; i < count; ++i) {
        current += stepDist(rng);
        data.push_back(current);
    }
    return data;
}

struct BenchmarkRow {
    std::size_t nodesPerList;
    std::size_t totalNodes;
    double inPlaceTimeUs;
    double copySortTimeUs;
    std::size_t inPlaceAuxHeapBytes;
    std::size_t copySortAuxHeapBytes;
};

void runBenchmarks() {
    const std::vector<std::size_t> sizes = {100, 1000, 10000, 50000, 100000};
    constexpr int trials = 5;
    std::mt19937 rng(42); // Deterministic seed for reproducibility

    std::vector<BenchmarkRow> results;
    results.reserve(sizes.size());

    for (std::size_t n : sizes) {
        double totalInPlaceUs = 0.0;
        double totalCopySortUs = 0.0;
        std::size_t copySortBytes = 0;

        for (int t = 0; t < trials; ++t) {
            std::vector<int> v1 = generateSortedIds(n, rng);
            std::vector<int> v2 = generateSortedIds(n, rng);

            // Benchmark Approach A: mergeInPlace
            {
                Node* l1 = buildList(v1);
                Node* l2 = buildList(v2);

                auto start = std::chrono::high_resolution_clock::now();
                Node* merged = mergeInPlace(l1, l2);
                auto end = std::chrono::high_resolution_clock::now();

                l1 = nullptr;
                l2 = nullptr;
                totalInPlaceUs += std::chrono::duration<double, std::micro>(end - start).count();
                freeList(merged);
            }

            // Benchmark Approach B: mergeCopyAndSort
            {
                Node* l1 = buildList(v1);
                Node* l2 = buildList(v2);
                std::size_t auxBytes = 0;

                auto start = std::chrono::high_resolution_clock::now();
                Node* merged = mergeCopyAndSort(l1, l2, &auxBytes);
                auto end = std::chrono::high_resolution_clock::now();

                totalCopySortUs += std::chrono::duration<double, std::micro>(end - start).count();
                copySortBytes = auxBytes;

                freeList(l1);
                freeList(l2);
                freeList(merged);
            }
        }

        results.push_back({
            n,
            2 * n,
            totalInPlaceUs / trials,
            totalCopySortUs / trials,
            0, // mergeInPlace allocates 0 heap bytes
            copySortBytes
        });
    }

    // Print Markdown Table to Console
    std::cout << "### Benchmark Results (Averaged over " << trials << " trials)\n\n";
    std::cout << "| Nodes/List | Total Nodes | In-Place Time (us) | Copy+Sort Time (us) | "
              << "Speedup | In-Place Aux Heap (B) | Copy+Sort Aux Heap (B) |\n";
    std::cout << "|---:|---:|---:|---:|---:|---:|---:|\n";

    std::cout << std::fixed << std::setprecision(2);
    for (const auto& row : results) {
        double speedup = row.copySortTimeUs / std::max(row.inPlaceTimeUs, 0.001);
        std::cout << "| " << row.nodesPerList
                  << " | " << row.totalNodes
                  << " | " << row.inPlaceTimeUs
                  << " | " << row.copySortTimeUs
                  << " | " << speedup << "x"
                  << " | " << row.inPlaceAuxHeapBytes
                  << " | " << row.copySortAuxHeapBytes << " |\n";
    }

    // Export CSV
    std::ofstream csv("benchmark_results.csv");
    csv << "nodes_per_list,total_nodes,in_place_us,copy_sort_us,"
        << "in_place_aux_heap_bytes,copy_sort_aux_heap_bytes\n";
    csv << std::fixed << std::setprecision(2);
    for (const auto& row : results) {
        csv << row.nodesPerList << ","
            << row.totalNodes << ","
            << row.inPlaceTimeUs << ","
            << row.copySortTimeUs << ","
            << row.inPlaceAuxHeapBytes << ","
            << row.copySortAuxHeapBytes << "\n";
    }
    csv.close();

    std::cout << "\n[INFO] Exported results to benchmark_results.csv\n";
}

int main() {
    runTests();
    runBenchmarks();
    return 0;
}
