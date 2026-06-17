#pragma once

#include <atomic>
#include <cstddef>
#include "hazard_ptr.hpp"

namespace cp_project
{

    class TreiberStack
    {
    private:
        struct Node
        {
            int value;
            Node *next;
            Node(int v) : value(v), next(nullptr) {}
        };

        std::atomic<Node *> head_{nullptr};

    public:
        static const char *name() { return "TreiberStack"; }

        TreiberStack() = default;
        ~TreiberStack() = default; // nodes reclaimed by HP scheme

        // push does not reclaim memory, so HP not needed here
        void push(int value)
        {
            Node *new_node = new Node(value);

            Node *old_head = head_.load(std::memory_order_relaxed);
            do
            {
                new_node->next = old_head;
            } while (!head_.compare_exchange_weak(
                old_head,
                new_node,
                std::memory_order_release,
                std::memory_order_acquire));
        }

        bool pop(int &out)
        {
            using namespace cp_project::hp;

            std::size_t tid = get_thread_id();

            while (true)
            {
                // Protect head under hazard pointer slot 0
                Node *old_head = protect(head_, tid, 0);

                if (old_head == nullptr)
                {
                    clear_slot(tid, 0);
                    return false;
                }

                Node *next = old_head->next;

                // Attempt CAS
                if (head_.compare_exchange_weak(
                        old_head, // expected
                        next,     // desired
                        std::memory_order_acquire,
                        std::memory_order_acquire))
                {
                    out = old_head->value;

                    // Node logically removed → send to retire list
                    retire(old_head, tid);

                    clear_slot(tid, 0);
                    return true;
                }

                // CAS failed, retry; hazard slot still valid
            }
        }
    };

} // namespace cp_project
