# SmartHeap 6.01

The memory manager of the game, by MicroQuill. `malloc` and `operator new` of
the original are its functions: they take blocks from pools, and the pools
take their memory from Windows in large pieces.

The game's makers got the library finished, and its source is not public. The
files here are reconstructed from the program, like the game itself. They hold
the functions that the program has of the library, 141 of them, not the whole
library.

| File | What it does |
| --- | --- |
| `shmalloc.c`, `shmaljmp.c` | `malloc` and its family, and the table of these functions |
| `shnew.cpp`, `shi_new.cpp`, `shnewhnd.cpp` | `operator new` and `delete`, and the handler for lack of memory |
| `defpool.c`, `defsizfs.c`, `defpagsz.c`, `defflags.c` | the pool that both use, and its settings |
| `pool.c` | how pools begin and end |
| `heap.c` | the blocks of a pool: taken, given back, changed in size |
| `region.c` | the memory from Windows, cut into segments |
| `syswin32.c` | memory, locks and shared pools, as Windows gives them |
| `info.c` | the size of a pool, and the walk through its blocks |
| `check.c`, `error.c`, `iowinapi.c`, `task.c` | the search for damage, the handler of errors and its message box |

- Every comment and every declaration is ours. The names of the functions are
  nearly all the maker's, which the DLLs of other versions show.
- The campaign editor is linked with the library, too, and with its part for
  programs with MFC. What stands under `SHI_MFC` belongs to that.
- `Dropped:` stands above a function that the original's linker left out,
  because nothing calls it. `Dropped here:` names more of them.
- The original's library was compiled with Visual C++ 5.0, and so it is in the
  [exact build](../../docs/exact-build.md). The usual build takes Visual C++
  6.0 for it. The number of names in front of a function decides some of its
  instructions with Visual C++ 5.0, so the exact build needs every
  declaration of the headers, also those that nobody uses.
