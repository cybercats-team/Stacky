[![C/C++ CI](https://github.com/cybercats-team/Stacky/actions/workflows/ci.yml/badge.svg)](https://github.com/cybercats-team/Stacky/actions/workflows/ci.yml)

![Stacky](./Banner.svg?v=2)

Stacky is a lightweight C++ container library intended for embedded projects. Its containers use compile-time capacities and statically allocated storage. Linked lists and hash maps obtain their nodes from a caller-supplied allocator, so their storage requirements are explicit and can be bounded at compile time.

This guide summarizes the public types and operations documented in the headers. The headers remain the authoritative reference for exact declarations and preconditions.

## Contents

- [Design overview](#design-overview)
- [Default-Constructibility Requirement](#default-constructibility-requirement)
- [Allocator sharing](#allocator-sharing)
- [Headers and interfaces](#headers-and-interfaces)
- [Usage examples](#usage-examples)
- [Important behavior and constraints](#important-behavior-and-constraints)
- [API Documentation](#doxygen-reference)

## Design overview

Stacky provides several complementary building blocks:

- **`Array`** is a fixed-capacity, sequential array with append/remove-at-back operations.
- **`ArrayView`** is a fixed-capacity circular array that supports insertion and removal at both ends.
- **`StackAlloc`** is a fixed-size pool allocator. It is used directly or supplied to node-based containers.
- **`LinkedList`** is a doubly linked list whose nodes come from an external `IStackAlloc` instance.
- **`HashMap`** is a fixed-bucket hash map that resolves collisions with linked lists and uses an external node allocator.
- **`Hash`** provides 32-bit FNV-1a-based hashing helpers and default/customizable type hashing.
- **`Global`** provides access to one statically allocated instance per template specialization.

The container capacities are template parameters. Stacky does not resize containers or allocate their backing storage with `new`/`malloc` in the implementations described here.

## Default-Constructibility Requirement

Due to Stacky's fixed-capacity design and its use of static or stack-allocated storage, some containers require stored elements to be default-constructible.

Simple structures are therefore preferred when working with these containers.

When you need to store more complex classes that depend on other objects, you can use several approaches.

### 1. Wrapper Class

A wrapper structure is a convenient way to manage dependencies when using `Stacky::Global`.

For example, consider a global state containing a linked list and its associated node allocator:

```cpp
#include "Stacky/LinkedList.h"
#include "Stacky/StackAlloc.h"
#include "Stacky/Global.h"

template <uint16_t Capacity>
struct GlobalData {
    using List = Stacky::LinkedList<int>;
    using Node = List::ListItem;

    Stacky::StackAlloc<Node, Capacity> node_pool{};
    List values{node_pool};
};

using AppState = GlobalData<8>;
using GlobalState = Stacky::Global<AppState, AppState>;

void Init() {
    auto& state = GlobalState::Get();

    state.values.Append(1);
    state.values.Append(2);
    // ...
    state.values.Append(8);
}
```

The wrapper owns both the allocator and the linked list. Since members are initialized in declaration order, the allocator is constructed before the list and remains alive for the entire lifetime of the list.

This approach is particularly useful when several objects depend on one another and need to share the same lifetime.

### 2. Passing Dependencies via Pointers

Another approach is to default-construct objects and inject their dependencies afterward.

This works particularly well with containers that require their elements to be default-constructible.

```cpp
#include "Stacky/Array.h"

struct SomeDep {
    void SomeHelper() {}
};

class MyClass {
public:
    void DoSome() {
        if (m_dep != nullptr) {
            m_dep->SomeHelper();
        }
    }

    void SetDep(SomeDep* dep) {
        m_dep = dep;
    }

private:
    SomeDep* m_dep = nullptr;
};

SomeDep util{};
Stacky::Array<MyClass, 8> array{};

for (uint16_t index = 0; index < 8; ++index) {
    array.PushBack(MyClass{});
    array.Back().SetDep(&util);
}
```

Here, `MyClass` is default-constructed when inserted into the array. Its dependency is assigned afterward through `SetDep()`.

The pointer is initialized to `nullptr` to avoid using an uninitialized pointer. `DoSome()` checks whether the dependency has been assigned before accessing it.

**Important:** The dependency must outlive every object that holds a pointer to it. Therefore, `util` is declared before `array`, ensuring that the array is destroyed before its dependency.

If exposing a public `SetDep()` method is undesirable, you can use friendship to grant another class access to the dependency internally.

A good example of this approach can be found in Stacky's own `HashMap` implementation.

## Allocator sharing

A single `StackAlloc` can be shared by multiple containers when they require the **same node type**. This is useful when containers have compatible storage layouts and their combined number of allocated nodes can be managed as one pool.

The allocator type must match exactly: sharing is based on the allocator's `Item` type (`IStackAlloc<Item>`), not merely on the containers having the same key, value, or element type. The allocator capacity is a **shared total** across every container using it. Each container returns its nodes to that same pool when entries are erased, the container is cleared, or it is destroyed.

### Sharing one pool between a hash map and a linked list

A `HashMap<Key, Value, BucketCount>` stores each key-value pair in its public `BucketItem` type. Its node type, `BucketListItem`, is the same node type used by `LinkedList<HashMap::BucketItem>`. That lets both containers use one allocator:

```cpp
#include "Stacky/HashMap.h"
#include "Stacky/LinkedList.h"
#include "Stacky/StackAlloc.h"

using Map = Stacky::HashMap<int, int, 7>;
using Entry = Map::BucketItem;
using List = Stacky::LinkedList<Entry>;
using Node = Map::BucketListItem;

int main() {
    // One pool with 16 nodes shared by both containers.
    Stacky::StackAlloc<Node, 16> shared_nodes;

    // Declare the allocator first so it outlives both containers.
    Map map(shared_nodes);
    List list(shared_nodes);

    map.Emplace(1, 100);          // Consumes one node from shared_nodes.
    list.Append(Entry{2, 200});   // Consumes another node from the same pool.

    // Available() reports the remaining slots for both containers combined.
    const uint16_t available = shared_nodes.Available(); // 14

    return available == 14 ? 0 : 1;
}
```

The same pattern also applies to multiple `LinkedList<T>` instances: create `StackAlloc<LinkedList<T>::ListItem, N>` and pass that allocator to each list. Their combined number of elements cannot exceed `N`.

### Giving a hash map its own entry budget

The third template parameter of `HashMap<Key, Value, BucketCount>` specifies the **number of buckets**, not the maximum number of key-value pairs. The actual number of entries that can be stored is bounded by the capacity of the supplied allocator. If the map should have a dedicated maximum of 32 entries, give it a dedicated pool with 32 `BucketListItem` slots:

```cpp
#include "Stacky/HashMap.h"
#include "Stacky/StackAlloc.h"

using Map = Stacky::HashMap<int, int, 7>; // 7 buckets
constexpr uint16_t MaxEntries = 32;

int main() {
    // This pool is dedicated to the map and can hold 32 entries in total.
    Stacky::StackAlloc<Map::BucketListItem, MaxEntries> map_nodes;
    Map map(map_nodes);

    for (int key = 0; key < MaxEntries; ++key) {
        map.Emplace(key, key * 10);
    }

    // The pool is now full; further Emplace() calls do not insert an entry.
    const uint16_t available = map_nodes.Available(); // 0

    return map.Size() == MaxEntries && available == 0 ? 0 : 1;
}
```

Here, `7` controls how entries are distributed among buckets, while `MaxEntries` controls the map's total node budget. All buckets use the same `map_nodes` allocator; the capacity is not multiplied by the number of buckets. Since `Emplace()` does not return an insertion status, use `Size()` and/or the allocator's `Available()` count when you need to verify whether capacity remains.

## Headers and interfaces

| Header | Main public types | Purpose |
|---|---|---|
| [`Array.h`](Stacky/Array.h) | `IArray<Item>`, `Array<Item, Capacity>` | Fixed-capacity sequential array. |
| [`ArrayView.h`](Stacky/ArrayView.h) | `IArrayView<Item>`, `ArrayView<Item, Capacity>` | Fixed-capacity circular array/deque. |
| [`StackAlloc.h`](Stacky/StackAlloc.h) | `IStackAlloc<Item>`, `StackAlloc<Item, Capacity>` | Fixed-capacity object pool. |
| [`LinkedList.h`](Stacky/LinkedList.h) | `LinkedListTraits<Item>`, `ILinkedList<Item>`, `BasicLinkedList<Item>`, `LinkedList<Item>` | Doubly linked list and its allocator abstraction. |
| [`Hash.h`](Stacky/Hash.h) | `Hash<T>`, `DefaultHashImpl<T>`, `Fnv1a` | Type hashing based on 32-bit FNV-1a. |
| [`HashMap.h`](Stacky/HashMap.h) | `HashMapTraits<Key, Value>`, `IHashMap<Key, Value>`, `HashMap<Key, Value, Capacity>` | Fixed-bucket hash map. |
| [`Global.h`](Stacky/Global.h) | `Global<ImplType, IntfType>` | Statically allocated, globally accessible instance. |

### `Array.h` — fixed-capacity sequential array

`IArray<Item>` defines the array interface. `Array<Item, Capacity>` implements it using an internal `Item[Capacity]` buffer and a current-size counter. The logical elements occupy indices `[0, Size())`.

**Interface operations**

| Method | Description |
|---|---|
| `operator[](index)` | Returns a mutable or const element reference. No bounds check is performed. |
| `At(index)` | Same unchecked indexed access as `operator[]`; call `Has(index)` first when the index may be invalid. |
| `Back()` | Returns the last stored element. The array must not be empty. |
| `Size()` | Number of currently stored elements. |
| `Available()` | Remaining slots: `Capacity - Size()`. |
| `Has(index)` | Tests whether `index < Size()`. |
| `PushBack(item)` | Appends a copy. Does nothing when the array is full. |
| `PopBack()` | Removes the last logical element. Does nothing when empty. |
| `Clear()` | Resets the logical size to zero. |
| `Data()` | Returns a `const Item*` to the beginning of the underlying buffer. It exposes the full storage buffer, including slots beyond `Size()`. |

Use `Array` when a simple contiguous fixed-size sequence is sufficient and elements are only added to or removed from the back.

### `ArrayView.h` — fixed-capacity circular array

`IArrayView<Item>` defines a double-ended sequence interface. `ArrayView<Item, Capacity>` stores elements in a circular buffer. Its logical order is independent of physical positions in the backing array, allowing front/back operations without shifting existing elements.

**Interface operations**

| Method | Description |
|---|---|
| `Size()` / `Available()` | Current element count / remaining capacity. |
| `Has(index)` | Tests whether a logical index refers to a stored element. |
| `PushFront(item)` / `PushBack(item)` | Insert at either end. Both do nothing when full. |
| `PopFront()` / `PopBack()` | Remove from either end. The container must not be empty. |
| `operator[](index)` / `At(index)` | Access by logical index, with no bounds checking. The precondition is `index < Size()`. |
| `Front()` / `Back()` | Access the first or last stored element. The container must not be empty. |
| `Clear()` | Resets the size and starting position. The underlying storage is not cleared. |

Use `ArrayView` for bounded queues, deques, or rolling buffers where both ends need efficient insertion and removal.

### `StackAlloc.h` — fixed-size pool allocator

`IStackAlloc<Item>` abstracts an allocator without exposing its capacity as a template parameter. It declares three operations:

| Method | Description |
|---|---|
| `Available()` | Returns the number of unallocated slots. |
| `Alloc()` | Returns a pointer to one slot, or `nullptr` when the pool is full. |
| `Free(item_ptr)` | Returns a previously allocated slot to the pool. |

`StackAlloc<Item, Capacity>` implements the interface with an internal fixed array and a circular index table. Allocation and release are documented as **O(1)**; allocator construction initializes the index table in **O(Capacity)** time. `Item` must be default-constructible.

The pool is also the storage provider used by `LinkedList` and `HashMap`. Those containers retain a reference to an allocator; they do not own it.

### `LinkedList.h` — doubly linked list

The linked-list header separates the element/node types, the interface, the list algorithm, and the allocator adapter:

- **`LinkedListTraits<Item>`** defines `ListItem` and `Iterator`. A node stores `value`, `prev`, and `next`.
- **`ILinkedList<Item>`** is the abstract list interface and exposes the `Iterator` and `ListItem` aliases.
- **`BasicLinkedList<Item>`** implements the linked-list operations. It remains abstract because derived classes must provide node allocation and release through `Alloc()` and `Free()`.
- **`LinkedList<Item>`** is the concrete adapter that forwards node allocation and release to a supplied `IStackAlloc<ListItem>`.

**Iterator operations**

| Operation | Description |
|---|---|
| `operator bool()` | Tests whether the iterator refers to a node. A default/invalid iterator is represented by a null node pointer. |
| `operator*()` | Returns a mutable reference to the current node's value. The iterator must be valid. |
| `Next()` / `Prev()` | Returns an iterator to the next/previous node, or an invalid iterator at the respective end. |

**List interface operations**

| Method | Description |
|---|---|
| `Size()` | Returns the number of nodes. |
| `Head()` / `Tail()` | Returns an iterator to the first/last node, or an invalid iterator when empty. |
| `Prepend(value)` / `Append(value)` | Inserts at the beginning/end and returns the new iterator. Returns an invalid iterator if allocation fails. |
| `InsertAfter(at, value)` / `InsertBefore(at, value)` | Inserts next to a valid iterator belonging to this list. Returns an invalid iterator if allocation fails. |
| `DeleteHead()` / `DeleteTail()` | Removes an endpoint and returns an iterator to the new endpoint. The list must not be empty. |
| `DeleteAndNext(at)` | Removes the referenced node and returns an iterator to its successor, if any. |
| `DeleteAndPrev(at)` | Removes the referenced node and returns an iterator to its predecessor, if any. |
| `Clear()` | Releases every node and resets the list. All iterators to its nodes become invalid. |

Insertion at either end and insertion/deletion around a valid node are documented as **O(1)**. `Clear()` is **O(n)** in the number of nodes.

Example:

```cpp
#include "Stacky/LinkedList.h"
#include "Stacky/StackAlloc.h"

using List = Stacky::LinkedList<int>;
using Node = List::ListItem;

Stacky::StackAlloc<Node, 8> node_pool;
List values(node_pool);

auto first = values.Append(10);
auto second = values.Append(20);

if (first && second) {
    *first = 11;
    auto next = values.DeleteAndNext(first); // removes 11; points to 20
}
```

### `Hash.h` — 32-bit hashing

`Hash<T>` is the type-level hashing interface used by `HashMap`. Its call operator returns a `uint32_t` hash. The primary template delegates to `DefaultHashImpl<T>`, which hashes the object's raw byte representation with FNV-1a.

The header also contains `Fnv1a`, an internal helper for processing bytes, character sequences, and floating-point values. Its hashing functions are declared private and are used by `Hash`/`DefaultHashImpl`; they are not a public standalone hashing API.

**Provided hashing behavior**

- **General `T`:** hashes `sizeof(T)` bytes from the object's representation. Padding, pointer representations, and platform-specific representation details are included.
- **Arrays of general `T`:** hashes the complete representation of all `N` elements, including zero-valued bytes/elements.
- **`char`:** an individual character is hashed as its representation. A character array is treated as a bounded null-terminated string: processing stops at the first null character or the array boundary, and the terminator is excluded.
- **`const char*`:** hashes a null-terminated string, excluding its terminator. The pointer must refer to a valid null-terminated string.
- **`float_t` and `double_t`:** hashes values element by element after normalizing negative zero to positive zero. Thus `+0` and `-0` hash identically.

For a user-defined type whose raw representation is not an appropriate identity, provide a `Hash<T>` specialization with a `uint32_t operator()(const T&) const noexcept` overload. For example:

```cpp
struct DeviceId {
    uint16_t bus;
    uint16_t address;
};

namespace Stacky {
    template <>
    struct Hash<DeviceId> {
        uint32_t operator()(const DeviceId& id) const noexcept {
            // Example policy: combine the two logical fields.
            return (static_cast<uint32_t>(id.bus) << 16U) | id.address;
        }
    };
}
```

The example illustrates the specialization shape; choose a hash policy suitable for the type and its equality semantics. In particular, keys considered equal by `HashMap` must produce the same hash.

### `HashMap.h` — fixed-bucket hash map

`HashMap<Key, Value, Capacity>` uses a compile-time array of `Capacity` buckets. Each bucket is a linked list, so collisions are resolved by separate chaining. The map uses `Hash<Key>` to select a bucket and an external allocator to obtain bucket-list nodes.

The header exposes these supporting types through `HashMapTraits<Key, Value>` and `HashMap` aliases:

- **`BucketItem`** — stores one `Key` and its associated `Value`.
- **`BucketList`** — linked list used by one bucket.
- **`BucketListItem`** — node type allocated for bucket entries.
- **`Iterator`** — traverses entries, including across bucket boundaries.
- **`KeyType` / `ValueType`** — aliases for the key and value types.

**Map interface (`IHashMap<Key, Value>`)**

| Method | Description |
|---|---|
| `Find(key)` | Finds a key and returns an iterator, or an invalid iterator when absent. |
| `Emplace(key, value)` | Inserts only when the key is absent. Existing values are unchanged. No insertion-status result is provided. |
| `operator[](key)` | Returns a mutable reference to the value for an existing key. It does not insert; a missing key violates the precondition and results in undefined behavior. |
| `Erase(key)` | Removes the matching entry if present; missing keys are ignored. |
| `Entries()` | Returns an iterator to the first entry, searching buckets in ascending index order. |
| `Size()` | Returns the number of stored key-value pairs. |
| `Clear()` | Clears all buckets, releases allocated nodes, and invalidates iterators to entries. |

**Map iterator operations**

| Operation | Description |
|---|---|
| `operator bool()` | Checks whether the iterator references a valid entry. |
| `GetKey()` | Returns a const reference to the current key. |
| `GetValue()` | Returns a mutable reference to the current value. |
| `Next()` | Advances within the current bucket or searches later buckets, skipping empty buckets. Returns invalid at the end. |

The map constructor requires an `IStackAlloc<BucketListItem>&`. The allocator is non-owning and must outlive the map. Copy and move construction/assignment are disabled.

**Important capacity distinction:** `Capacity` is the number of buckets, not the maximum number of entries. The number of entries is limited by the supplied allocator's available nodes (and the `uint16_t` size limits documented by the header). The map does not resize or rehash.

Example:

```cpp
#include "Stacky/HashMap.h"
#include "Stacky/StackAlloc.h"

using Map = Stacky::HashMap<int, int, 7>;
using Node = Map::BucketListItem;

Stacky::StackAlloc<Node, 16> node_pool;
Map scores(node_pool);

scores.Emplace(42, 100);
auto entry = scores.Find(42);
if (entry) {
    entry.GetValue() = 200;
}

scores.Erase(42);
```

### `Global.h` — globally shared static instance

`Global<ImplType, IntfType = ImplType>` owns one static `ImplType` instance for each unique template specialization. It cannot be instantiated; call the static `Get()` method to obtain a mutable reference exposed as `IntfType`.

- `ImplType` must be default-constructible.
- `IntfType` defaults to `ImplType`.
- When `IntfType` differs from `ImplType`, the implementation must be implicitly convertible to `IntfType&` (for example, through public interface inheritance).
- Each specialization has its own instance with static storage duration.

Example:

```cpp
struct ILogger {
    virtual void Write(const char* message) = 0;
};

class SerialLogger : public ILogger {
public:
    void Write(const char* message) override {
        // Send message to the serial port.
    }
};

using Logger = Stacky::Global<SerialLogger, ILogger>;

void Run() {
    Logger::Get().Write("started");
}
```

`Global` does not add synchronization. Concurrent access must be protected by the implementation or its callers. The header also warns that static initialization order across translation units is not guaranteed and that the instance is destroyed during program termination; avoid accessing it from static destructors whose order is uncertain.

## Usage examples

### Sequential array

```cpp
#include "Stacky/Array.h"

Stacky::Array<int, 4> values;
values.PushBack(10);
values.PushBack(20);

if (values.Has(1)) {
    values.At(1) = 25;
}

values.PopBack();
```

### Circular array

```cpp
#include "Stacky/ArrayView.h"

Stacky::ArrayView<int, 8> queue;
queue.PushBack(2);
queue.PushBack(3);
queue.PushFront(1);

int first = queue.Front(); // 1
queue.PopFront();
```

### Pool allocator

```cpp
#include "Stacky/StackAlloc.h"

Stacky::StackAlloc<uint32_t, 4> pool;
uint32_t* slot = pool.Alloc();

if (slot != nullptr) {
    *slot = 123;
    pool.Free(slot);
}
```

## Important behavior and constraints

1. **Check capacity before relying on insertion.** `Array::PushBack()` and `ArrayView::PushFront()`/`PushBack()` silently do nothing when full. Linked-list insertion reports allocation failure with an invalid iterator. `HashMap::Emplace()` has no return status; on allocation failure it simply does not insert. `StackAlloc::Alloc()` reports exhaustion with `nullptr`.
2. **Respect access preconditions.** `Array` and `ArrayView` indexed access is unchecked. `Front()`/`Back()` require a non-empty `ArrayView`; `Array::Back()` requires a non-empty array. Linked-list iterator dereference requires a valid iterator. `HashMap::operator[]` requires an existing key.
3. **Keep external allocators alive.** A `LinkedList` or `HashMap` does not own its allocator. The allocator must outlive the container and its destructor/clear operations.
4. **Return only valid pool allocations.** `StackAlloc::Free()` requires a non-null pointer returned by that same pool and not previously freed. The header explicitly documents undefined behavior for invalid pointers, double-free, or freeing while no slots are allocated.
5. **Understand object lifetime.** `StackAlloc` stores a pre-constructed `Item[Capacity]` array. `Alloc()` does not use placement `new` and does not reset object state; `Free()` does not invoke the item's destructor. Manage any additional object lifetime/state requirements explicitly.
6. **Track iterator invalidation.** A linked-list iterator becomes invalid when its node is deleted or the list is cleared. A hash-map iterator becomes invalid when its entry is erased, the map is cleared, or the map is destroyed.
7. **Keep hashing consistent with key equality.** `HashMap` compares keys using `operator!=`. Keys considered equal must hash to the same value. For types where raw object bytes are not a suitable identity, specialize `Stacky::Hash<T>`.
8. **Do not interpret bucket count as entry capacity.** In `HashMap<Key, Value, Capacity>`, `Capacity` determines the number of buckets. The external pool determines how many nodes can be stored.

## Header dependencies

`Array.h`, `ArrayView.h`, `Hash.h`, and `StackAlloc.h` include `Platform.h`. That dependency was not present in the supplied archive, so ensure the repository's `Platform.h` is available on the compiler's include path. `LinkedList.h` includes `StackAlloc.h`; `HashMap.h` includes `Hash.h` and `LinkedList.h`.

## Doxygen reference

The [API documentation](https://cybercats-team.github.io/Stacky/namespaces.html) is maintained in the corresponding header files. For full declarations, preconditions, and implementation details, consult the links in the [header table](#headers-and-interfaces).