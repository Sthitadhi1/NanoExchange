#ifndef NANOEXCHANGE_MEMORYPOOL_H
#define NANOEXCHANGE_MEMORYPOOL_H

#include <cstddef>
#include <utility>
#include <vector>
#include <memory>
#include <cassert>
#include <mutex>

namespace NanoExchange {

template <typename T, size_t BlockSize = 4096>
class MemoryPool {
private:
    union Node {
        T element;
        Node* next;
        Node() {}
        ~Node() {}
    };

    Node* freeList_{nullptr};
    std::vector<void*> allocatedBlocks_;
    size_t activeAllocations_{0};
    mutable std::mutex mutex_;
    bool threadSafe_{false};

    void allocateBlock() {
        // Allocate a block of memory for BlockSize elements
        size_t bytes = sizeof(Node) * BlockSize;
        void* block = ::operator new(bytes);
        allocatedBlocks_.push_back(block);

        Node* current = static_cast<Node*>(block);
        for (size_t i = 0; i < BlockSize - 1; ++i) {
            current[i].next = &current[i + 1];
        }
        current[BlockSize - 1].next = freeList_;
        freeList_ = current;
    }

public:
    explicit MemoryPool(bool threadSafe = false) : threadSafe_(threadSafe) {
        allocateBlock();
    }

    ~MemoryPool() {
        for (void* block : allocatedBlocks_) {
            ::operator delete(block);
        }
    }

    MemoryPool(const MemoryPool&) = delete;
    MemoryPool& operator=(const MemoryPool&) = delete;
    MemoryPool(MemoryPool&&) = delete;
    MemoryPool& operator=(MemoryPool&&) = delete;

    template <typename... Args>
    T* allocate(Args&&... args) {
        std::unique_lock<std::mutex> lock(mutex_, std::defer_lock);
        if (threadSafe_) lock.lock();

        if (!freeList_) {
            allocateBlock();
        }

        Node* node = freeList_;
        freeList_ = freeList_->next;
        activeAllocations_++;

        T* ptr = ::new (static_cast<void*>(&node->element)) T(std::forward<Args>(args)...);
        return ptr;
    }

    void deallocate(T* ptr) noexcept {
        if (!ptr) return;

        std::unique_lock<std::mutex> lock(mutex_, std::defer_lock);
        if (threadSafe_) lock.lock();

        ptr->~T();
        Node* node = reinterpret_cast<Node*>(ptr);
        node->next = freeList_;
        freeList_ = node;
        activeAllocations_--;
    }

    [[nodiscard]] size_t activeAllocations() const noexcept {
        std::unique_lock<std::mutex> lock(mutex_, std::defer_lock);
        if (threadSafe_) lock.lock();
        return activeAllocations_;
    }

    [[nodiscard]] size_t totalCapacity() const noexcept {
        std::unique_lock<std::mutex> lock(mutex_, std::defer_lock);
        if (threadSafe_) lock.lock();
        return allocatedBlocks_.size() * BlockSize;
    }
};

} // namespace NanoExchange

#endif // NANOEXCHANGE_MEMORYPOOL_H
