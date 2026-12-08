[![C/C++ CI](https://github.com/cybercats-team/Stacky/actions/workflows/ci.yml/badge.svg)](https://github.com/cybercats-team/Stacky/actions/workflows/ci.yml)

![Stacky](./Banner.svg?v=2)

A lightweight container library for embedded projects

- no STL involved
- no heap memory used
- fixed-capacity standard containers replacements with all data located at stack

## Contains

- `StackAlloc` - an malloc/free manager replacement working with equal data blocks of specific type
- `LinkedList` - double linked list implementation. Uses `StackAlloc` to allocate items.
- `Array` - simple dynamic array with fixed maximum capacity.
- `ArrayView` - simple circular double-ended array container with fixed maximum capacity.
- `Hash` - `std::hash<T>` replacement, enabling certain type to be used as the `HashMap<T>`'s key.
- `Global` - singletone-like allocator allowing to place large capacity objects statically (globally) instead creating them on stack.

## Reference

[cybercats-team.github.io/Stacky](https://cybercats-team.github.io/Stacky/namespaces.html)