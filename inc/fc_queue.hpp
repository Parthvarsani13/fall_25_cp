#pragma once

#include <vector>
#include <mutex>
#include <atomic>
#include <thread>
#include "sgl_queue.hpp"

namespace cp_project {

enum class FCQOp {
    NONE,
    ENQ,
    DEQ
};

struct FCQRequest {
    std::atomic<bool> pending;
    FCQOp op;
    int value;        // for ENQ
    int result;       // for DEQ
    std::atomic<bool> done;

    FCQRequest()
        : pending(false),
          op(FCQOp::NONE),
          value(0),
          result(0),
          done(false) {}
};

class FCQueue {
public:
    explicit FCQueue(size_t max_threads = 64)
        : requests_(max_threads, nullptr)
    {
    }

    static const char* name() { return "FlatCombiningQueue"; }

    void register_thread(size_t tid) {
        if (!requests_[tid]) {
            requests_[tid] = new FCQRequest();
        }
    }

    void enqueue(int value, size_t tid) {
        FCQRequest* req = requests_[tid];
        req->op = FCQOp::ENQ;
        req->value = value;
        req->done.store(false, std::memory_order_relaxed);
        req->pending.store(true, std::memory_order_release);

        help_combine(req, tid);
    }

    bool dequeue(int& out, size_t tid) {
        FCQRequest* req = requests_[tid];
        req->op = FCQOp::DEQ;
        req->done.store(false, std::memory_order_relaxed);
        req->pending.store(true, std::memory_order_release);

        help_combine(req, tid);

        out = req->result;
        return true;
    }

private:
    std::vector<FCQRequest*> requests_;
    SGLQueue internal_;       // only combiner touches this
    std::mutex combine_lock_;

    void help_combine(FCQRequest* my_req, size_t /*tid*/) {
        while (!my_req->done.load(std::memory_order_acquire)) {
            std::unique_lock<std::mutex> lk(combine_lock_, std::try_to_lock);
            if (lk.owns_lock()) {
                combine();
            }
            std::this_thread::yield();
        }
    }

    void combine() {
        for (auto* req : requests_) {
            if (!req) continue;
            if (!req->pending.load(std::memory_order_acquire)) continue;

            if (req->op == FCQOp::ENQ) {
                internal_.enqueue(req->value);
                req->pending.store(false, std::memory_order_relaxed);
                req->done.store(true, std::memory_order_release);
            } else if (req->op == FCQOp::DEQ) {
                int tmp = -1;
                bool ok = internal_.dequeue(tmp);
                req->result = ok ? tmp : -1;
                req->pending.store(false, std::memory_order_relaxed);
                req->done.store(true, std::memory_order_release);
            }
        }
    }
};

} // namespace cp_project
