/**
 * @file    sgl_stack.hpp
 * @date    December 2nd, 2025
 * @author  Parth Varsani
 * @brief
 */

#pragma once

#include <mutex>
#include <vector>

namespace cp_project
{

    class SGLStack
    {
    public:
        SGLStack() = default;
        ~SGLStack() = default;

        SGLStack(const SGLStack &) = delete;
        SGLStack &operator=(const SGLStack &) = delete;

        static const char *name() { return "SGLStack"; }

        void push(int value)
        {
            std::lock_guard<std::mutex> lock(mtx_);
            data_.push_back(value);
        }

        // returns true if pop succeeded, false if empty
        bool pop(int &out)
        {
            std::lock_guard<std::mutex> lock(mtx_);
            if (data_.empty())
                return false;
            out = data_.back();
            data_.pop_back();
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
        std::vector<int> data_;
    };

} // namespace cp_project
