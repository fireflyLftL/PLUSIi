// Stack Allocator: большой кусок памяти + указатель на "вершину стека".
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>

class StackArena {
public:
    explicit StackArena(std::size_t size) : size_(size) {
        begin_ = static_cast<char*>(std::malloc(size));  // один раз берём память у ОС
        if (!begin_) throw std::bad_alloc();
        top_ = begin_;                                   // стек пустой
    }

#ifndef LEAK_TEST
    ~StackArena() {
        std::free(begin_);
    }
#endif

    StackArena(const StackArena&) = delete;
    StackArena& operator=(const StackArena&) = delete;

    // Выделить = сдвинуть вершину вперёд (malloc не вызывается)
    void* allocate(std::size_t bytes, std::size_t align) {
        std::uintptr_t cur     = reinterpret_cast<std::uintptr_t>(top_);
        std::uintptr_t aligned = (cur + align - 1) & ~(std::uintptr_t(align) - 1);
        std::uintptr_t end     = reinterpret_cast<std::uintptr_t>(begin_) + size_;
        if (aligned + bytes > end) throw std::bad_alloc();   // место кончилось
        top_ = reinterpret_cast<char*>(aligned + bytes);
        return reinterpret_cast<void*>(aligned);
    }

    // Освободить можно только последний блок (LIFO): опускаем вершину назад.
    // Если блок не на вершине - ничего не делаем.
    void deallocate(void* p, std::size_t bytes) {
        char* c = static_cast<char*>(p);
        if (c + bytes == top_) top_ = c;
    }

private:
    char*       begin_ = nullptr;
    char*       top_   = nullptr;
    std::size_t size_  = 0;
};

// Обёртка, которую понимает std::vector
template <class T>
class StackAllocator {
public:
    using value_type = T;

    explicit StackAllocator(StackArena& arena) : arena_(&arena) {}

    template <class U>
    StackAllocator(const StackAllocator<U>& other) : arena_(other.arena_) {}

    T* allocate(std::size_t n) {
        return static_cast<T*>(arena_->allocate(n * sizeof(T), alignof(T)));
    }
    void deallocate(T* p, std::size_t n) { arena_->deallocate(p, n * sizeof(T)); }

    template <class U> bool operator==(const StackAllocator<U>& o) const { return arena_ == o.arena_; }
    template <class U> bool operator!=(const StackAllocator<U>& o) const { return arena_ != o.arena_; }

private:
    template <class U> friend class StackAllocator;
    StackArena* arena_;
};