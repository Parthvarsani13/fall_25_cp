#include "no_spurious_cv.hpp"
#include <mutex>
#include <thread>
#include <iostream>
#include <cassert>

using namespace cp_project;

int main()
{
    NoSpuriousCV cv;
    std::mutex m;
    bool ready = false;

    std::thread t([&]
                  {
        std::unique_lock<std::mutex> lk(m);
        cv.wait(lk, [&]{ return ready; });
        std::cout << "[TEST] Thread woke correctly.\n"; });

    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    {
        std::lock_guard<std::mutex> lk(m);
        ready = true;
    }
    cv.notify_one();

    t.join();
    return 0;
}
