# Deque implementation

`deque.hpp` implements the assignment interface without STL containers.
Each linked block owns a circular array of pointers to individually owned
elements. This supports non-default-constructible and non-assignable values;
moving pointers during splits never copies an element. Copy construction and
assignment create independent elements, with cleanup if an element copy throws.

Blocks hold at most `2B` elements. Inserting into a full interior block splits
it into two blocks of size `B`. After interior deletion, a block smaller than
`B/2` merges with its right neighbor if they fit; otherwise it borrows enough
elements to divide their combined contents evenly. Endpoint blocks may be
smaller; empty blocks are removed immediately.

`B` starts at 32. When the size exceeds `B*B`, it doubles; when size falls below
`B*B/16`, it halves, with a minimum of 32. A size change rebuilds the block list,
packing `B` pointers per block. The separated thresholds prevent oscillation.
Thus there are O(sqrt(n)) blocks, and normal indexing, iterator arithmetic,
insertion, and erasure take O(sqrt(n)) time. A threshold rebuild takes O(n),
amortized over Omega(n) size changes. Endpoint operations take amortized O(1);
interior mutations take amortized O(sqrt(n)), with an O(n) worst case at a
rebuild. This is a limitation relative to the assignment's strict worst-case
bound for interior mutations. Storage is O(n).

Iterators store container identity, block, and offset. Increment/decrement is
O(1), while distance and larger jumps scan blocks. Structural mutations can
invalidate iterators; element references survive pointer rearrangements.

Build and run the local differential and lifetime tests:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

The official judge accepts the C++ header and supplies its own test drivers.
The repository's `code` target is the local test driver, not a separate
stdin/stdout protocol, since this assignment defines a container interface.
