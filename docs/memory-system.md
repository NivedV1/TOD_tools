# Memory System

**Engine:** KapowSystems v34.7.1925  
**Reconstructed from:** `TOD.exe` (Total Overdose, Deadline Games, 2005)  
**Source:** `TOD1/AllocatorBase.h`, `TOD1/BestFitAllocator.h/.cpp`, `TOD1/MemoryManager.h`

---

## Overview

KapowSystems uses a **fixed-pool, arena-based memory model**. At startup, `MemoryManager` carves a
single large OS allocation into ten named sub-arenas. Each arena is backed by a `BestFitAllocator`
instance. No arena ever grows; if an allocation fails, it is a fatal error.

All runtime allocations go through `MemoryManager::AllocatorsList[index]`, where `index` is an
`AllocatorIndex` enum value.

---

## AllocatorIndex — Named Arenas

| Index | Name | Purpose |
|---|---|---|
| 0 | `DEFAULT` | General-purpose fallback |
| 1 | `MAIN_ASSETS` | Persistent scene assets (geometry, textures loaded once per map) |
| 2 | `MISSION_ASSETS` | Mission-scoped assets; freed on mission end |
| 3 | `CUTSCENE_OR_REWIND` | Cutscene data or rewind-buffer storage (mutually exclusive uses) |
| 4 | `PLAYER_DATA` | Player character, weapons, inventory — persists across scenes |
| 5 | `TEMP` | Temporary per-frame scratch; must be fully freed each frame |
| 6 | `RENDERLIST` | Frame render lists and command buffers |
| 7 | `SCRATCHPAD` | Very short-lived scratch (single function scope); aligned 64-byte |
| 8 | `COLLISION_CACHE_ENTRIES` | Collision cache; managed separately from main assets |
| 9 | `DEFRAGMENTING` | Defragmentator working set |

**Key rule:** Never hold a pointer from `SCRATCHPAD` or `TEMP` across a frame boundary.

---

## Class Hierarchy

```
Allocator  (AllocatorBase.h — abstract base, 36 bytes)
└── BestFitAllocator  (BestFitAllocator.h — 292 bytes)
```

`MemoryManager` holds a static array of `Allocator*` pointers (`AllocatorsList[TOTAL]`), one per
`AllocatorIndex`. In the shipped binary only `BestFitAllocator` is used.

---

## BestFitAllocator

### Block layout

Every allocation is preceded by an **8-byte block header**:

```
Offset  Field          Description
+0      next_physical  Raw address of next physical block (wraps to pool end when <= this ptr)
+4      flags          Bit 30: in-use; bit 31: special (set on first sentinel block)
+8      bucket_next    Next block in same free-list bucket (0 = tail)
+12     bucket_prev    Prev block in same free-list bucket (0 = bucket head)
+16     sublist_next   Next block with equal data size (sub-list chain)
+20     sublist_prev   0 = this IS the bucket anchor; non-zero = demoted to sub-list
```

The **data area** starts at `header + 8`. All sizes and pointers are computed from this layout.

### Free-list structure

The allocator maintains **20 buckets** (`field_24[20]`), each covering a size range:

```cpp
struct BlockInfo {
    uint32_t *DataPtr;   // head of bucket free-list (nullptr = empty)
    uint32_t  field_4;   // size threshold for this bucket (upper bound)
    uint32_t  field_8;   // count of distinct size groups (anchors) in this bucket
};
```

- Bucket selection: binary search via `FindSuitableBlock(size)` (`@479780`).
- Within a bucket, free blocks are sorted by ascending data size.
- **Same-size sub-list:** When two free blocks have equal data sizes, the newer one becomes the
  bucket-list anchor (`sublist_prev = 0`); the older is demoted to sub-list only
  (`sublist_prev = anchor_ptr`). LIFO allocation within a size class.

### Key internal functions

| Address | Name | Description |
|---|---|---|
| `@479780` | `FindSuitableBlock` | Binary search on bucket `field_4` thresholds |
| `@479290` | `_479290` | Split a block into two; returns the tail (remainder) |
| `@478E80` | `_478E80` | Remove a block from its free-list bucket |
| `@478F70` | `_478F70` | Insert a block into its free-list bucket |
| `@478910` | `_478910` | Rebalance bucket `field_8` count after insert |
| `@4790C0` | `_4790C0` | Merge block with adjacent free blocks (coalesce) |
| `@479180` | `_479180` | Auxiliary merge helper |

### Public API

```cpp
void* Allocate_A(size_t size, const char* file, unsigned int line);
void* AllocateAligned(size_t size, size_t alignment, const char* file, unsigned int line);
void  Free(void* ptr);
void  FreeAligned(void* ptr);

// WARNING: frees oldptr on allocation failure (non-standard behavior)
void* Realloc(void* oldptr, size_t newsize, const char* file, unsigned int line);

// Attempt in-place expansion via adjacent merge; probe-alloc fallback
char TryExpandBy(uint8_t* ptr, uint32_t size);

int PlacementNew(uint32_t* ptr, size_t size, const char* file, unsigned int line);
int PlacementNewAligned(uint32_t* ptr, size_t size, const char* file, unsigned int line, int alignment);
```

### Stats fields

| Field | Type | Description |
|---|---|---|
| `BytesAvailable` | `uint32_t` | Bytes in free blocks |
| `BlocksFree` | `uint32_t` | Free block count |
| `BlocksUsed` | `uint32_t` | Allocated block count |
| `DataPtr` | `uint32_t*` | First physical block (sentinel) |

---

## MemoryManager

Static singleton at `MemoryManager::Instance` (`@A3B0CC`).

### Initialization sequence

```
MemoryManager()                @478040
  InitAllocatorsBuffers()      @4776A0  -- OS-allocates the master buffer
    CreateAllocators()         @478440  -- partitions into 10 arenas
      InitAllocator() x10      @477630  -- wires each BestFitAllocator
```

### Utility functions

```cpp
static void ReleaseMemory(void* ptr, bool aligned);              // @4778D0
static Allocator* GetAllocatorByMemoryPointer(void* ptr);       // @4777B0
static void* Realloc(void* oldptr, size_t newsize, bool);       // @477940
static char CheckIfCanExpandMemoryBySize(void* ptr, int size);  // @477BC0
```

---

## Known quirks

- **`Realloc` frees on failure** — if the new alloc fails, the old pointer is freed and `nullptr`
  returned. Callers must not touch the old pointer after a failed `Realloc`.
- **`PlacementNewAligned` alignment math** — the 8-byte header offsets the data area, so pad
  calculation is `padData = (alignment - modulo) - 8`, then bumped to `MinimumSize` as needed.
- **`BlocksFree` vs `field_8`** — `BlocksFree` = total free blocks; `field_8` per bucket = distinct
  size-group anchors only. Do not confuse them.