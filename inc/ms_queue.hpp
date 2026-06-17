#pragma once

#include <atomic>
#include <cstddef>
#include "hazard_ptr.hpp"

namespace cp_project
{

    /**
     * Michael & Scott lock-free queue with hazard-pointer based
     * memory reclamation for dequeued nodes.
     */
    class MSQueue
    {
    private:
        struct Node
        {
            std::atomic<Node *> next;
            int value;

            explicit Node(int v)
                : next(nullptr), value(v) {}
        };

        std::atomic<Node *> head_;
        std::atomic<Node *> tail_;

    public:
        static const char *name() { return "MSQueue"; }

        MSQueue()
        {
            // Create a dummy/sentinel node
            Node *dummy = new Node(0);
            head_.store(dummy, std::memory_order_relaxed);
            tail_.store(dummy, std::memory_order_relaxed);
        }

        ~MSQueue() = default; // remaining nodes cleaned by OS at exit

        // Enqueue: standard M&S algorithm, no hazard pointers needed
        void enqueue(int value)
        {
            Node *new_node = new Node(value);

            while (true)
            {
                Node *tail = tail_.load(std::memory_order_acquire);
                Node *next = tail->next.load(std::memory_order_acquire);

                if (tail == tail_.load(std::memory_order_acquire))
                {
                    if (next == nullptr)
                    {
                        // Tail is really last node, try to link new_node
                        if (tail->next.compare_exchange_weak(
                                next,
                                new_node,
                                std::memory_order_release,
                                std::memory_order_acquire))
                        {
                            // Try to swing tail to the new node
                            tail_.compare_exchange_strong(
                                tail,
                                new_node,
                                std::memory_order_release,
                                std::memory_order_relaxed);
                            return;
                        }
                    }
                    else
                    {
                        // Tail was not pointing to the last node, help advance it
                        tail_.compare_exchange_strong(
                            tail,
                            next,
                            std::memory_order_release,
                            std::memory_order_relaxed);
                    }
                }
            }
        }

        // Dequeue with hazard pointers protecting the old head node.
        bool dequeue(int &out)
        {
            using namespace cp_project::hp;

            std::size_t tid = get_thread_id();

            while (true)
            {
                // Protect current head under hazard slot 0.
                Node *head = protect(head_, tid, 0);
                Node *tail = tail_.load(std::memory_order_acquire);
                Node *next = head->next.load(std::memory_order_acquire);

                // Validate snapshot
                if (head != head_.load(std::memory_order_acquire))
                {
                    // Head changed; retry with new snapshot
                    continue;
                }

                if (next == nullptr)
                {
                    // Queue empty (only dummy node present)
                    clear_slot(tid, 0);
                    return false;
                }

                if (head == tail)
                {
                    // Tail is falling behind; help advance it
                    tail_.compare_exchange_strong(
                        tail,
                        next,
                        std::memory_order_release,
                        std::memory_order_relaxed);
                    continue;
                }

                int value = next->value;

                // Try to swing head to next
                if (head_.compare_exchange_weak(
                        head,
                        next,
                        std::memory_order_acquire,
                        std::memory_order_acquire))
                {
                    out = value;
                    // Old head is no longer reachable -> safe to retire
                    retire(head, tid);
                    clear_slot(tid, 0);
                    return true;
                }

                // CAS failed; retry. Hazard pointer still valid.
            }
        }
    };

} // namespace cp_project
