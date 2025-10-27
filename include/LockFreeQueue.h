#pragma once

#include <atomic>
#include <memory>
#include <array>

namespace HFT {

template<typename T, size_t SIZE = 1024 * 1024>
class LockFreeQueue {
private:
    struct alignas(64) Node {  // Cache line alignment
        std::atomic<T*> data{nullptr};
    };
    
    static constexpr size_t CACHE_LINE_SIZE = 64;
    static constexpr size_t MASK = SIZE - 1;
    
    // Ensure SIZE is power of 2
    static_assert((SIZE & (SIZE - 1)) == 0, "SIZE must be a power of 2");
    
    alignas(CACHE_LINE_SIZE) std::atomic<size_t> head_{0};
    alignas(CACHE_LINE_SIZE) std::atomic<size_t> tail_{0};
    alignas(CACHE_LINE_SIZE) std::array<Node, SIZE> buffer_;
    
public:
    LockFreeQueue() = default;
    ~LockFreeQueue() {
        // Clean up remaining items
        T* item;
        while (try_dequeue(item)) {
            delete item;
        }
    }
    
    // Non-copyable, non-movable
    LockFreeQueue(const LockFreeQueue&) = delete;
    LockFreeQueue& operator=(const LockFreeQueue&) = delete;
    LockFreeQueue(LockFreeQueue&&) = delete;
    LockFreeQueue& operator=(LockFreeQueue&&) = delete;
    
    bool try_enqueue(T* item) {
        const size_t tail = tail_.load(std::memory_order_relaxed);
        const size_t next_tail = (tail + 1) & MASK;
        
        if (next_tail == head_.load(std::memory_order_acquire)) {
            return false;  // Queue is full
        }
        
        buffer_[tail].data.store(item, std::memory_order_relaxed);
        tail_.store(next_tail, std::memory_order_release);
        return true;
    }
    
    bool try_dequeue(T*& item) {
        const size_t head = head_.load(std::memory_order_relaxed);
        
        if (head == tail_.load(std::memory_order_acquire)) {
            return false;  // Queue is empty
        }
        
        item = buffer_[head].data.load(std::memory_order_relaxed);
        head_.store((head + 1) & MASK, std::memory_order_release);
        return true;
    }
    
    size_t size() const {
        const size_t tail = tail_.load(std::memory_order_acquire);
        const size_t head = head_.load(std::memory_order_acquire);
        return (tail >= head) ? (tail - head) : (SIZE - head + tail);
    }
    
    bool empty() const {
        return head_.load(std::memory_order_acquire) == tail_.load(std::memory_order_acquire);
    }
    
    bool full() const {
        const size_t tail = tail_.load(std::memory_order_acquire);
        const size_t next_tail = (tail + 1) & MASK;
        return next_tail == head_.load(std::memory_order_acquire);
    }
};

} // namespace HFT
