#pragma once

#include <vector>
#include <mutex>
#include <atomic>
#include <thread>
#include "sgl_stack.hpp"

namespace cp_project {

enum class FCOp {
    NONE,
    PUSH,
    POP
};

struct FCRequest {
    std::atomic<bool> pending;
    FCOp op;
    int value;        // for PUSH
    int result;       // for POP
    std::atomic<bool> done;

    FCRequest()
        : pending(false),
          op(FCOp::NONE),
          value(0),
          result(0),
          done(false) {}
};

class FCStack {
public:
    explicit FCStack(size_t max_threads = 64)
        : requests_(max_threads, nullptr)
    {
    }

    static const char* name() { return "FlatCombiningStack"; }

    void register_thread(size_t tid) {
        // each thread gets its own slot
        if (!requests_[tid]) {
            requests_[tid] = new FCRequest();
        }
    }

    // public API: push for thread tid
    void push(int value, size_t tid) {
        FCRequest* req = requests_[tid];
        req->op = FCOp::PUSH;
        req->value = value;
        req->done.store(false, std::memory_order_relaxed);
        req->pending.store(true, std::memory_order_release);

        help_combine(req, tid);
    }

    // public API: pop for thread tid
    bool pop(int& out, size_t tid) {
        FCRequest* req = requests_[tid];
        req->op = FCOp::POP;
        req->done.store(false, std::memory_order_relaxed);
        req->pending.store(true, std::memory_order_release);

        help_combine(req, tid);

        // result set by combiner
        out = req->result;
        // we treated empty-as-OK previously; if you want, could encode a flag
        return true;
    }

private:
    std::vector<FCRequest*> requests_;
    SGLStack internal_;       // only combiner touches this
    std::mutex combine_lock_; // protects combine() only

    // core: repeatedly try to become combiner until our request is handled
    void help_combine(FCRequest* my_req, size_t /*tid*/) {
        while (!my_req->done.load(std::memory_order_acquire)) {
            // Try to become combiner
            std::unique_lock<std::mutex> lk(combine_lock_, std::try_to_lock);
            if (lk.owns_lock()) {
                // We are the combiner now
                combine();
                // lock released at end of scope
            }
            std::this_thread::yield();
        }
    }

    void combine() {
        // Scan all request slots and handle pending ones
        for (auto* req : requests_) {
            if (!req) continue;
            if (!req->pending.load(std::memory_order_acquire)) continue;

            if (req->op == FCOp::PUSH) {
                internal_.push(req->value);
                req->pending.store(false, std::memory_order_relaxed);
                req->done.store(true, std::memory_order_release);
            } else if (req->op == FCOp::POP) {
                int tmp = -1;
                bool ok = internal_.pop(tmp);
                req->result = ok ? tmp : -1;
                req->pending.store(false, std::memory_order_relaxed);
                req->done.store(true, std::memory_order_release);
            }
        }
    }
};

} // namespace cp_project
