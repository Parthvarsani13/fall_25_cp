/**
 * @file    no_spurious_cv.hpp
 * @author  Parth Varsani
 * @date    Dec 5th, 2025
 * @brief   
 */

#pragma once
#include <condition_variable>
#include <mutex>
#include <atomic>

namespace cp_project
{

    // A wrapper around std::condition_variable that prevents spurious wakeups.
    class NoSpuriousCV
    {
    public:
        NoSpuriousCV() : generation_(0) {}

        // Wait until predicate becomes true
        template <typename Predicate>
        void wait(std::unique_lock<std::mutex> &lk, Predicate pred)
        {
            // If predicate already true, return immediately
            if (pred())
                return;

            // Capture the current generation
            auto local_gen = generation_.load(std::memory_order_acquire);

            while (!pred())
            {
                cv_.wait(lk); // may spuriously wake
                // Only return when the generation changes OR pred() becomes true
                if (generation_changed(local_gen) || pred())
                {
                    return;
                }
            }
        }

        // Notify one waiting thread
        void notify_one()
        {
            increment_generation();
            cv_.notify_one();
        }

        // Notify all waiting threads
        void notify_all()
        {
            increment_generation();
            cv_.notify_all();
        }

    private:
        std::condition_variable cv_;
        std::atomic<size_t> generation_;

        void increment_generation()
        {
            generation_.fetch_add(1, std::memory_order_release);
        }

        bool generation_changed(size_t local_gen) const
        {
            return generation_.load(std::memory_order_acquire) != local_gen;
        }
    };

} // namespace cp_project
