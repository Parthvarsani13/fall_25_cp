/**
 * @file    sgl_queue.hpp
 * @author  Parth Varsani
 * @date    Dec 3rd, 2025
 * @brief
 */

#pragma once

#include <mutex>
#include <deque>

namespace cp_project
{

    class SGLQueue
    {
    public:
        SGLQueue() = default;
        ~SGLQueue() = default;

        SGLQueue(const SGLQueue &) = delete;
        SGLQueue &operator=(const SGLQueue &) = delete;

        static const char *name() { return "SGLQueue"; }

        // FIFO enqueue
        void enqueue(int value)
        {
            std::lock_guard<std::mutex> lock(mtx_);
            data_.push_back(value);
        }

        // FIFO dequeue: returns true if value dequeued, false if empty
        bool dequeue(int &out)
        {
            std::lock_guard<std::mutex> lock(mtx_);
            if (data_.empty())
                return false;
            out = data_.front();
            data_.pop_front();
            return true;
        }

        bool empty() const
        {
            std::lock_guard<std::mutex> lock(mtx_);
            return data_.empty();
        }

        std::size_t size() const
        {
            std::lock_guard<std::mutex> lock(mtx_);
            return data_.size();
        }

    private:
        mutable std::mutex mtx_;
        std::deque<int> data_;
    };

} // namespace cp_project
