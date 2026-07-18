# C++23 modernization roadmap

PCS2 is being modernized incrementally. Each stage should leave the program
buildable, and changes to binary formats must be protected by characterization
tests before their implementation changes.

## 1. Establish the baseline

- Require C++23 in Meson.
- Keep Meson and Ninja as the only build system.
- Remove obsolete dependencies as their remaining uses disappear.
- Increase compiler warnings gradually instead of hiding existing diagnostics.

## 2. Standard ownership and algorithms

- Replace Boost ownership types and algorithms with standard C++ facilities.
- Replace owning arrays with values, `std::vector`, or `std::unique_ptr` according
  to their actual lifetime.
- Replace hand-written container operations with standard algorithms and
  container member functions.
- Replace sentinel values with `std::optional` where absence is part of the
  interface.

## 3. Paths and text

- Rework host filesystem traversal around `std::filesystem`.
- Use `std::string_view` for borrowed text.
- Keep case folding explicitly ASCII where file formats and asset names require
  ASCII semantics.
- Retain a small wildcard matcher unless a Linux facility provides a simpler
  and equally clear contract.

## 4. Binary formats

Before changing POF, PMF, COB, or VP serialization, add representative fixtures
covering successful reads, deterministic writes, round trips, truncated input,
invalid lengths, and invalid chunk boundaries.

- Replace unbounded pointer walking with cursors over `std::span<const std::byte>`.
- Represent owned byte buffers with `std::vector<std::byte>`.
- Replace native object dumps with field-wise fixed-width little-endian I/O.
- Use `std::endian`, `std::byteswap`, and `std::bit_cast` where appropriate.
- Propagate I/O and validation failures without publishing partial state.

## 5. Math and model value types

- Replace C arrays with `std::array` where the extent is part of the type.
- Remove `memcpy`, `memset`, and pointer punning from non-trivial value types.
- Default ordinary copy operations and make invalid indexing visible.
- Keep project-specific vector and matrix types when they express real domain
  operations; standardize their storage and contracts rather than forcing an
  unrelated abstraction.

## 6. Asynchronous work and wxWidgets ownership

- Separate wxWidgets parent ownership from ordinary C++ ownership.
- Replace manually transferred heap objects where parent ownership does not
  apply.
- Remove unsynchronized cross-thread access to progress state.
- Send immutable progress snapshots through events and keep GUI work on the GUI
  thread.
- Remove self-deletion and make worker shutdown and cancellation explicit.

## 7. Verification and cleanup

- Add focused unit tests for extracted parsers and value types.
- Add regression tests for each corrected boundary or ownership defect.
- Remove deprecated wxWidgets and pugixml calls.
- Raise the warning level and retire warning suppressions as their causes are
  fixed.

## Discovered follow-ups

- `main_panel::ImportGeometry` takes a snapshot of the destination texture list,
  adds missing textures to the model, but does not add them to the snapshot.
  Its subsequent remapping therefore assigns `-1` to newly imported textures.
  Correct this with a focused import test rather than as part of mechanical
  algorithm replacement.
