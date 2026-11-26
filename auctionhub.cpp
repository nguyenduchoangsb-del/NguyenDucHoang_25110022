#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <chrono>
#include <algorithm>
#include <random>
#include <iomanip>

using namespace std;
using namespace std::chrono;

struct Bid {
    string bidderId;
    double amount;       // bid price
    long long timestamp; // Unix ms
    int auctionId;
};

// ---------- Utilities ----------
void printBids(const vector<Bid>& v, size_t limit = 10) {
    for (size_t i = 0; i < min(v.size(), limit); ++i)
        cout << "[" << v[i].bidderId << "] $" << fixed << setprecision(2) << v[i].amount
        << " @ " << v[i].timestamp << "\n";
    if (v.size() > limit) cout << "... (" << v.size() << " total)\n";
}

bool loadBids(const string& path, vector<Bid>& out) {
    ifstream f(path);
    if (!f) return false;
    out.clear();
    Bid b;
    while (f >> b.bidderId >> b.amount >> b.timestamp >> b.auctionId)
        out.push_back(b);
    return true;
}

// Helper: ascending comparison by amount, breaking ties by timestamp ascending
bool isLess(const Bid& a, const Bid& b) {
    if (a.amount != b.amount) return a.amount < b.amount;
    return a.timestamp < b.timestamp;
}

// Helper: verify ascending sort order (amount, then timestamp)
bool isSortedAscending(const vector<Bid>& v) {
    for (size_t i = 1; i < v.size(); ++i) {
        if (isLess(v[i], v[i - 1])) return false;
    }
    return true;
}

// Helper: generate large random dataset using std::mt19937 and save to file
void generateLargeDataset(const string& path, size_t count) {
    mt19937 rng(42); // Fixed seed for reproducibility
    uniform_real_distribution<double> priceDist(10.0, 10000.0);
    uniform_int_distribution<long long> timeDist(1700000000000LL, 1700086400000LL);
    uniform_int_distribution<int> auctionDist(1, 500);

    ofstream out(path);
    for (size_t i = 0; i < count; ++i) {
        double amt = static_cast<int>(priceDist(rng) * 100) / 100.0;
        out << "user" << (i % 10000) << " "
            << fixed << setprecision(2) << amt << " "
            << timeDist(rng) << " "
            << auctionDist(rng) << "\n";
    }
}

// ---------- Task A: Insertion Sort (Ascending by amount, then timestamp) ----------
void insertionSort(vector<Bid>& v) {
    for (size_t i = 1; i < v.size(); ++i) {
        Bid key = v[i];
        int j = static_cast<int>(i) - 1;
        while (j >= 0 && isLess(key, v[j])) {
            v[j + 1] = v[j];
            --j;
        }
        v[j + 1] = key;
    }
}

// ---------- Task B: Selection Sort (Descending by amount, in-place) ----------
void selectionSort(vector<Bid>& v) {
    size_t n = v.size();
    for (size_t i = 0; i + 1 < n; ++i) {
        size_t maxIdx = i;
        for (size_t j = i + 1; j < n; ++j) {
            if (v[j].amount > v[maxIdx].amount) {
                maxIdx = j;
            }
        }
        if (maxIdx != i) {
            swap(v[i], v[maxIdx]);
        }
    }
}

// ---------- Task C: Interchange Sort (Ascending by amount, counts swaps) ----------
void interchangeSort(vector<Bid>& v) {
    size_t n = v.size();
    long long swapCount = 0;
    for (size_t i = 0; i + 1 < n; ++i) {
        for (size_t j = i + 1; j < n; ++j) {
            if (v[i].amount > v[j].amount) {
                swap(v[i], v[j]);
                ++swapCount;
            }
        }
    }
    cout << "Interchange Sort total swaps: " << swapCount << "\n";
}

// ---------- Task D: Bubble Sort with Early Stop ----------
// Returns true if no swaps occurred on the first full pass (already sorted / stable).
bool bubbleSortEarlyStop(vector<Bid>& v) {
    size_t n = v.size();
    if (n <= 1) return true;

    for (size_t i = 0; i + 1 < n; ++i) {
        bool swapped = false;
        for (size_t j = 0; j + 1 < n - i; ++j) {
            if (v[j].amount > v[j + 1].amount) {
                swap(v[j], v[j + 1]);
                swapped = true;
            }
        }
        if (!swapped) {
            return (i == 0); // True only if stable on the very first pass
        }
    }
    return false;
}

// ---------- Task E: Quick Sort (Median-of-Three + Lomuto Partition) ----------
int partitionMedianOfThree(vector<Bid>& v, int lo, int hi) {
    int mid = lo + (hi - lo) / 2;

    // Order v[lo], v[mid], v[hi] so the median sits at v[mid]
    if (isLess(v[mid], v[lo])) swap(v[lo], v[mid]);
    if (isLess(v[hi], v[lo]))  swap(v[lo], v[hi]);
    if (isLess(v[hi], v[mid])) swap(v[mid], v[hi]);

    // Move median to hi to use as pivot in Lomuto partition
    swap(v[mid], v[hi]);
    Bid pivot = v[hi];

    int i = lo - 1;
    for (int j = lo; j < hi; ++j) {
        // v[j] <= pivot  <==>  !(pivot < v[j])
        if (!isLess(pivot, v[j])) {
            ++i;
            swap(v[i], v[j]);
        }
    }
    swap(v[i + 1], v[hi]);
    return i + 1;
}

void quickSort(vector<Bid>& v, int lo, int hi) {
    if (lo < hi) {
        int p = partitionMedianOfThree(v, lo, hi);
        quickSort(v, lo, p - 1);
        quickSort(v, p + 1, hi);
    }
}

void quickSortWrapper(vector<Bid>& v) {
    if (!v.empty()) {
        quickSort(v, 0, static_cast<int>(v.size()) - 1);
    }
}

// ---------- Driver ----------
int main() {
    vector<Bid> smallData;
    if (!loadBids("test_data/small.txt", smallData)) {
        // Fallback sample data if file not found
        smallData = {
            {"alice", 100.0, 1000, 1},
            {"bob",   102.5, 1005, 1},
            {"carol", 101.0, 1003, 1},
            {"dave",  103.0, 1010, 1}
        };
    }

    // --- Test Task A: Insertion Sort ---
    cout << "=== Task A: Insertion Sort (Ascending) ===\n";
    vector<Bid> taskA = smallData;
    insertionSort(taskA);
    printBids(taskA);

    // --- Test Task B: Selection Sort (Top 3) ---
    cout << "\n=== Task B: Selection Sort (Top 3 Bidders) ===\n";
    vector<Bid> taskB = smallData;
    selectionSort(taskB);
    printBids(taskB, 3);

    // --- Test Task C: Interchange Sort ---
    cout << "\n=== Task C: Interchange Sort (Ascending) ===\n";
    vector<Bid> taskC = smallData;
    interchangeSort(taskC);
    printBids(taskC);

    // --- Test Task D: Bubble Sort Early Stop ---
    cout << "\n=== Task D: Bubble Sort Early Stop ===\n";
    vector<Bid> sortedCase = taskA; // Already sorted
    bool stable1 = bubbleSortEarlyStop(sortedCase);
    cout << "Already-sorted input -> " << (stable1 ? "STABLE" : "UNSTABLE") << "\n";

    vector<Bid> reversedCase = taskB; // Descending (reversed)
    bool stable2 = bubbleSortEarlyStop(reversedCase);
    cout << "Reversed input       -> " << (stable2 ? "STABLE" : "UNSTABLE") << "\n";

    // --- Test Task E: Quick Sort on 100,000 Random Bids ---
    cout << "\n=== Task E: Quick Sort (100,000 Random Bids) ===\n";
    const string largePath = "test_data/large.txt";
    vector<Bid> largeData;
    if (!loadBids(largePath, largeData)) {
        cout << "Generating 100,000 random bids to " << largePath << "...\n";
        generateLargeDataset(largePath, 100000);
        loadBids(largePath, largeData);
    }

    auto start = high_resolution_clock::now();
    quickSortWrapper(largeData);
    auto stop = high_resolution_clock::now();

    double elapsedMs = duration<double, milli>(stop - start).count();
    cout << "Sorted " << largeData.size() << " bids in "
        << fixed << setprecision(2) << elapsedMs << " ms\n";
    cout << "Verification (isSortedAscending): "
        << (isSortedAscending(largeData) ? "PASS" : "FAIL") << "\n";
    printBids(largeData, 5);

    return 0;
}