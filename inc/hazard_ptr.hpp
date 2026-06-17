#pragma once

#include <atomic>
#include <array>
#include <vector>
#include <algorithm>
#include <stdexcept>
#include <cstddef>

namespace cp_project::hp
{

    /**
     * Simple hazard pointer implementation for lock-free structures.
     *
     * Model:
     *  - Each thread gets a small number of hazard slots (e.g., 2).
     *  - Before dereferencing a shared pointer, the thread "protects" it by
     *    publishing the pointer in its slot.
     *  - Nodes removed from the data structure are not deleted immediately.
     *    Instead, they are "retired".
     *  - Periodically, the retire list is scanned: any retired node that is not
     *    currently protected by any hazard pointer is safely deleted.
     *
     * This implementation is intentionally minimal and tailored for this project
     * (Treiber stack + MSQueue).
     */

    constexpr std::size_t MAX_HAZARD_THREADS = 64;     // supports up to 64 threads
    constexpr std::size_t HAZARD_SLOTS_PER_THREAD = 2; // e.g., head + tail in MSQueue
    constexpr std::size_t MAX_HAZARD_POINTERS = MAX_HAZARD_THREADS * HAZARD_SLOTS_PER_THREAD;

    // After this many retired nodes for a thread, we trigger a scan.
    constexpr std::size_t RETIRE_THRESHOLD = 32;

    /**
     * Global table of hazard pointers.
     *
     * Layout:
     *  - thread 0 uses indices [0, 1]
     *  - thread 1 uses indices [2, 3]
     *  - ...
     */
    inline std::array<std::atomic<void *>, MAX_HAZARD_POINTERS> g_hazard_ptrs;

    /**
     * Global counter for assigning thread "hazard IDs".
     * Each thread that uses hazard pointers must call register_thread()
     * (or use get_thread_id()) once.
     */
    inline std::atomic<std::size_t> g_thread_count{0};

    /**
     * thread_local state for each participating thread:
     *  - thread_id: index into hazard pointer table
     *  - retire_list: list of nodes pending safe deletion
     */
    thread_local std::size_t tl_thread_id = static_cast<std::size_t>(-1);
    thread_local std::vector<void *> tl_retire_list;

    /**
     * Returns the current thread's hazard "thread id", registering it if needed.
     * Thread IDs go from 0..MAX_HAZARD_THREADS-1.
     */
    inline std::size_t get_thread_id()
    {
        if (tl_thread_id != static_cast<std::size_t>(-1))
        {
            return tl_thread_id;
        }

        std::size_t id = g_thread_count.fetch_add(1, std::memory_order_acq_rel);
        if (id >= MAX_HAZARD_THREADS)
        {
            throw std::runtime_error("Exceeded MAX_HAZARD_THREADS in hazard_ptr.hpp");
        }

        tl_thread_id = id;
        return tl_thread_id;
    }

    /**
     * Returns the global hazard slot index for this thread and local slot number.
     *
     * Example:
     *   thread_id = 1, slot = 0  => index = 2
     *   thread_id = 1, slot = 1  => index = 3
     */
    inline std::size_t hazard_index(std::size_t thread_id, std::size_t slot)
    {
        return thread_id * HAZARD_SLOTS_PER_THREAD + slot;
    }

    /**
     * Clear all hazard pointers for this thread.
     * Call this at the end of an operation if you want to be explicit.
     */
    inline void clear_hazard_slots(std::size_t thread_id)
    {
        for (std::size_t s = 0; s < HAZARD_SLOTS_PER_THREAD; ++s)
        {
            std::size_t idx = hazard_index(thread_id, s);
            g_hazard_ptrs[idx].store(nullptr, std::memory_order_release);
        }
    }

    /**
     * Protect a pointer loaded from an atomic<T*>.
     *
     * Usage pattern:
     *   std::size_t tid = hp::get_thread_id();
     *   Node* p = hp::protect(head_, tid, 0);
     *
     * This ensures:
     *  1. Published hazard pointer matches the value we are about to use.
     *  2. If the pointer changes between load and publish, we retry until stable.
     */
    template <typename T>
    inline T *protect(std::atomic<T *> &atomic_ptr, std::size_t thread_id, std::size_t slot)
    {
        std::size_t idx = hazard_index(thread_id, slot);

        T *p = nullptr;
        while (true)
        {
            // Load the pointer we *intend* to protect.
            p = atomic_ptr.load(std::memory_order_acquire);
            // Publish it as a hazard pointer.
            g_hazard_ptrs[idx].store(p, std::memory_order_release);
            // Reload the atomic to ensure it has not changed.
            T *again = atomic_ptr.load(std::memory_order_acquire);
            if (p == again)
            {
                break; // stable
            }
            // else, someone changed it; retry with the new value.
        }

        return p;
    }

    /**
     * Simple helper: mark a hazard slot as null.
     */
    inline void clear_slot(std::size_t thread_id, std::size_t slot)
    {
        std::size_t idx = hazard_index(thread_id, slot);
        g_hazard_ptrs[idx].store(nullptr, std::memory_order_release);
    }

    /**
     * Scan the global hazard pointers and free any retired nodes for this thread
     * that are *not* currently protected by any hazard pointer.
     *
     * The RetireList stores void*, but we delete them as T*.
     */
    template <typename T>
    inline void scan(std::size_t thread_id)
    {
        // 1. Collect globally active hazard pointers.
        std::vector<void *> active;
        active.reserve(MAX_HAZARD_POINTERS);

        for (std::size_t i = 0; i < MAX_HAZARD_POINTERS; ++i)
        {
            void *p = g_hazard_ptrs[i].load(std::memory_order_acquire);
            if (p != nullptr)
            {
                active.push_back(p);
            }
        }

        // 2. For each retired node, delete it if it's not active.
        auto &retire_list = tl_retire_list;
        std::vector<void *> survivors;
        survivors.reserve(retire_list.size());

        for (void *v : retire_list)
        {
            // If this pointer is not protected by any hazard pointer, free it.
            if (std::find(active.begin(), active.end(), v) == active.end())
            {
                delete static_cast<T *>(v);
            }
            else
            {
                survivors.push_back(v);
            }
        }

        retire_list.swap(survivors);
    }

    /**
     * Retire a node: place it on this thread's retire list.
     * After RETIRE_THRESHOLD nodes are accumulated, perform a scan.
     */
    template <typename T>
    inline void retire(T *node, std::size_t thread_id)
    {
        (void)thread_id; // currently unused; kept for symmetry & possible extensions
        tl_retire_list.push_back(static_cast<void *>(node));

        if (tl_retire_list.size() >= RETIRE_THRESHOLD)
        {
            scan<T>(get_thread_id());
        }
    }

} // namespace cp_project::hp
