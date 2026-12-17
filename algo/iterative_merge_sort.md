# Iterative merge sort with DTU gather views

The implementation in [`run_RecordIterativeSort`](../../sort.hpp) sorts a
permutation of record indices while leaving the original records unchanged.
The DTU exposes a dense key view where `keys[i] = records[indices[i]].key`.
Refreshing this view between merge passes lets the CPU read adjacent positions
in each partially sorted run instead of repeatedly comparing scattered record
IDs through a fixed view.

## Algorithm

1. Initialize an identity permutation and publish its gathered key view.
2. Sort blocks of 4,096 positions using `std::sort`, writing the corresponding
   original record indices into a second permutation buffer. Break equal-key
   ties by original position, then publish the completed runs.
3. Merge adjacent runs into the inactive permutation buffer. Read each input
   run sequentially through the current gathered view and retain its head key
   until that run advances. Equal keys take the left entry first.
4. Publish the completed permutation, swap input/output roles, and double the
   run length. Repeat until one sorted run remains.

The result is a stable sorted permutation and its gathered key view, not a
physically reordered array of full records. With 500,000 records, the current
configuration performs seven merge passes and nine publications: identity,
initial sorted runs, and seven merged results.

## Metadata publication

Two independent permutation objects feed two gathered key views that share
immutable record backing storage. This uses four DTU configurations. During a
pass, the active permutation is read-only; the CPU writes only the inactive
buffer. After the pass, publication performs a memory fence, calls `Sync()` on
the **metadata resource handle**, fences again, and retrieves the refreshed
key-view pointer. Dependency propagation updates the consumer view when the
metadata's shadow physical address changes. Syncing only the key view would
not publish the updated indices through this dependency path.

## Locality and costs

Sequential reads within each gathered run improve use of gathered cache lines.
Underlying record accesses can still be scattered; the method does not make
the original records physically contiguous. It adds permutation writes,
publication overhead, and two O(N) index buffers. Overall sorting work remains
O(N log N), so the benefit depends on locality gains outweighing these costs.

The benchmark includes all publications and the final sortedness check in the
DTU timing. Its CPU baseline uses the same iterative algorithm with ordinary
indirect record reads. Outside timing, both permutations and every final DTU
key are checked against an independently generated stable ordering.
