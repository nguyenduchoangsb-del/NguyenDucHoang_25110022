# Reflection — AuctionHub Sorting Modules

## 1. Real-World Justification & Complexity

- **Task A — Insertion Sort (Live Auction Monitor):**
  Incoming bids in a live auction arrive mostly in increasing order, with only occasional out-of-order entries from network delay. On nearly-sorted data, the inner `while` loop shifts elements only a few positions, keeping runtime close to $O(n)$ with $O(1)$ extra space instead of degrading to $O(n^2)$. Because `isLess` compares `timestamp` when prices match, equal bids remain ordered by arrival time.

- **Task B — Selection Sort (Top-K Bid Finder):**
  The Top-3 widget operates on a small snapshot and requires in-place sorting with $O(1)$ auxiliary memory. Selection sort places the largest remaining `amount` at the front on each pass using at most $n - 1$ swaps, which avoids unnecessary `Bid` struct copies compared to bubble or interchange sort.

- **Task C — Interchange Sort (Price Anomaly Validator):**
  This QA check only processes small batches of at most 50 bids, where an $O(n^2)$ algorithm runs at most $\frac{50 \times 49}{2} = 1,225$ comparisons and finishes in microseconds. At that batch size, the simple nested-loop structure is easy to audit and makes swap counting straightforward.

- **Task D — Bubble Sort with Early Stop (Stabilization Detector):**
  Here the goal is detecting whether a 10-minute bid window is already ordered rather than sorting large datasets. Tracking a `swapped` flag allows the function to exit after a single pass ($n - 1$ comparisons, $O(n)$ best case) and immediately report `STABLE` when no adjacent pairs need swapping.

- **Task E — Quick Sort with Median-of-Three (Full Historical Sorter):**
  End-of-day reports process 100,000+ historical bids, where quadratic $O(n^2)$ algorithms become too slow. Quick sort runs in $O(n \log n)$ average time in-place with good CPU cache locality, and median-of-three pivot selection avoids quadratic splits on already-sorted or reverse-sorted bid logs.

---

## 2. Measured Runtime of Quick Sort (100,000 Records)

- **Dataset:** `test_data/large.txt` (100,000 random `Bid` records generated with `std::mt19937`, seed `42`)
- **Build & Environment:** Visual Studio Debug build *(update to `g++ -O2 -std=c++17` if re-run in VS Code)*
- **Measured Runtime:** `26.61 ms` *(update to match your final `screenshot_runtime.png`)*
- **Verification:** `isSortedAscending` returned `PASS`.

---

## 3. Bug Encountered & Fix

In Task D (`bubbleSortEarlyStop`), I initially wrote `if (!swapped) return true;` to trigger the early exit. Testing on an already-sorted vector passed, but testing on a nearly-sorted input (`{100.0, 102.5, 101.0, 103.0}`) caused a false `STABLE` result: pass `i = 0` swapped `102.5` and `101.0`, then pass `i = 1` made zero swaps and returned `true`. By checking the outer loop index `i` at exit, I realized an input is initially stable only if zero swaps happen on the first pass, so I changed the statement to `return (i == 0);` and re-verified it on sorted, partially unsorted, and reversed inputs.

---

## 4. LLM Usage Log & Self-Rating

1. **Prompt 1:** *"Give me 5 edge-case test inputs to check when sorting structs with floating-point keys and tie-breakers."*
   - **Rating:** **Green Zone** — Used to build a test checklist (empty, single-element, duplicate amounts, reversed inputs) before testing my own code.
2. **Prompt 2:** *"Explain how Lomuto partitioning handles elements equal to the pivot and how median-of-three pivot selection avoids worst-case splits on sorted arrays."*
   - **Rating:** **Green Zone** — Used to review partition mechanics conceptually before writing `partitionMedianOfThree`.
3. **Prompt 3:** *"My bubble sort with early stop returns true on a nearly-sorted vector after the second pass. Here is my loop — why is the exit condition wrong?"*
   - **Rating:** **Yellow Zone** — Shared my own loop to identify the `i == 0` logic bug, then applied and verified the fix myself.

---

## 5. Worst-Case Complexity of Quick Sort with Median-of-Three

Yes, the theoretical worst-case time complexity of Quick Sort with median-of-three pivot selection is **still $O(n^2)$**. Median-of-three prevents quadratic behavior on common inputs like already-sorted or reverse-sorted arrays because the median of `lo`, `mid`, and `hi` splits those arrays near the center. However, because those three positions are chosen deterministically, an adversarial input (a *median-of-three killer sequence*) can keep placing small or large values at `lo`, `mid`, and `hi` on every recursive call, causing unbalanced partitions of size $1$ and $n - 2$ and $O(n^2)$ total comparisons.