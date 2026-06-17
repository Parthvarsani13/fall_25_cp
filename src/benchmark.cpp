/**
 * @file    benchmark.cpp
 * @author  Parth Varsani
 * @date    Dec 2nd, 2025
 * @brief
 */

#include "benchmark.hpp"
#include "sgl_stack.hpp"
#include "sgl_queue.hpp"
#include "treiber_stack.hpp"
#include "ms_queue.hpp"
#include "fc_stack.hpp"
#include "fc_queue.hpp"

#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

namespace cp_project
{

    template <typename StackType>
    void bench_stack_type(const CLIOptions &opts, const char *ds_name)
    {
        StackType stack;

        const int threads = opts.threads;
        const long iterations = opts.iterations;

        auto worker = [&](int tid)
        {
            // For now: iterations/2 pushes then iterations/2 pops per thread
            long half = iterations / 2;
            for (long i = 0; i < half; ++i)
            {
                stack.push(static_cast<int>(i + tid * 1000000));
            }

            int value;
            for (long i = 0; i < half; ++i)
            {
                stack.pop(value); // ignore success/fail; we measure throughput
            }
        };

        auto start = std::chrono::high_resolution_clock::now();
        std::vector<std::thread> workers;
        workers.reserve(threads);
        for (int t = 0; t < threads; ++t)
        {
            workers.emplace_back(worker, t);
        }
        for (auto &th : workers)
            th.join();
        auto end = std::chrono::high_resolution_clock::now();

        double seconds = std::chrono::duration<double>(end - start).count();
        long total_ops = iterations * threads; // pushes + pops approximated

        double ops_per_sec = (seconds > 0.0) ? (total_ops / seconds) : 0.0;

        std::cout << "DS=" << ds_name
                  << " threads=" << threads
                  << " iterations_per_thread=" << iterations
                  << " total_ops=" << total_ops
                  << " time_sec=" << seconds
                  << " ops_per_sec=" << ops_per_sec
                  << "\n";
    }

    template <typename QueueType>
    void bench_queue_type(const CLIOptions &opts, const char *ds_name)
    {
        QueueType q;

        const int threads = opts.threads;
        const long iterations = opts.iterations;

        auto worker = [&](int tid)
        {
            long half = iterations / 2;
            for (long i = 0; i < half; ++i)
            {
                q.enqueue(static_cast<int>(i + tid * 1000000));
            }

            int value;
            for (long i = 0; i < half; ++i)
            {
                q.dequeue(value);
            }
        };

        auto start = std::chrono::high_resolution_clock::now();
        std::vector<std::thread> v;
        v.reserve(threads);

        for (int t = 0; t < threads; ++t)
            v.emplace_back(worker, t);

        for (auto &th : v)
            th.join();

        auto end = std::chrono::high_resolution_clock::now();

        double sec = std::chrono::duration<double>(end - start).count();
        long total_ops = iterations * threads;
        double ops_per_sec = (sec > 0.0) ? (total_ops / sec) : 0.0;

        std::cout << "name=" << ds_name
                  << " threads=" << threads
                  << " iterations_per_thread=" << iterations
                  << " total_ops=" << total_ops
                  << " time_sec=" << sec
                  << " ops_per_sec=" << ops_per_sec
                  << "\n";
    }

    template <typename FCType>
    void bench_fc_stack(const CLIOptions &opts, const char *name)
    {
        const int threads = opts.threads;
        const long iterations = opts.iterations;

        FCType stack(threads);

        std::vector<std::thread> v;
        v.reserve(threads);

        auto worker = [&](int tid)
        {
            stack.register_thread(tid);

            long half = iterations / 2;

            for (long i = 0; i < half; i++)
            {
                stack.push(i + tid * 1000000, tid);
            }

            int out;
            for (long i = 0; i < half; i++)
            {
                stack.pop(out, tid);
            }
        };

        auto start = std::chrono::high_resolution_clock::now();

        for (int t = 0; t < threads; t++)
            v.emplace_back(worker, t);

        for (auto &th : v)
            th.join();

        auto end = std::chrono::high_resolution_clock::now();
        double sec = std::chrono::duration<double>(end - start).count();
        long total_ops = iterations * threads;
        double ops_per_sec = total_ops / sec;

        std::cout << "name=" << name
                  << " threads=" << threads
                  << " iterations_per_thread=" << iterations
                  << " total_ops=" << total_ops
                  << " time_sec=" << sec
                  << " ops_per_sec=" << ops_per_sec
                  << "\n";
    }

    template <typename FCType>
    void bench_fc_queue(const CLIOptions &opts, const char *name)
    {
        const int threads = opts.threads;
        const long iterations = opts.iterations;

        FCType queue(threads);

        std::vector<std::thread> v;
        v.reserve(threads);

        auto worker = [&](int tid)
        {
            queue.register_thread(tid);

            long half = iterations / 2;

            for (long i = 0; i < half; i++)
            {
                queue.enqueue(i + tid * 1000000, tid);
            }

            int out;
            for (long i = 0; i < half; i++)
            {
                queue.dequeue(out, tid);
            }
        };

        auto start = std::chrono::high_resolution_clock::now();

        for (int t = 0; t < threads; t++)
            v.emplace_back(worker, t);

        for (auto &th : v)
            th.join();

        auto end = std::chrono::high_resolution_clock::now();
        double sec = std::chrono::duration<double>(end - start).count();
        long total_ops = iterations * threads;
        double ops_per_sec = total_ops / sec;

        std::cout << "name=" << name
                  << " threads=" << threads
                  << " iterations_per_thread=" << iterations
                  << " total_ops=" << total_ops
                  << " time_sec=" << sec
                  << " ops_per_sec=" << ops_per_sec
                  << "\n";
    }

    void run_benchmark(const CLIOptions &opts)
    {
        switch (*opts.ds)
        {
        case DataStructure::SGL_STACK:
            bench_stack_type<SGLStack>(opts, SGLStack::name());
            break;

        case DataStructure::SGL_QUEUE:
            bench_queue_type<SGLQueue>(opts, SGLQueue::name());
            break;

        case DataStructure::TREIBER_STACK:
            bench_stack_type<TreiberStack>(opts, TreiberStack::name());
            break;

        case DataStructure::MS_QUEUE:
            bench_queue_type<MSQueue>(opts, MSQueue::name());
            break;

        case DataStructure::FC_STACK:
            bench_fc_stack<FCStack>(opts, FCStack::name());
            break;

        case DataStructure::FC_QUEUE:
            bench_fc_queue<FCQueue>(opts, FCQueue::name());
            break;
        }
    }

} // namespace cp_project
