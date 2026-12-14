#pragma once
#include <Async.h>
#include <functional>
#include <utility>

// Used only from the network task, like its owning Async.
class ApShutdownTimer {
public:
    ApShutdownTimer(Async& timers, std::function<bool()> canStop, std::function<bool()> stop)
        : timers_(timers), canStop_(std::move(canStop)), stop_(std::move(stop)) {}
    ApShutdownTimer(const ApShutdownTimer&) = delete;
    ApShutdownTimer& operator=(const ApShutdownTimer&) = delete;
    ~ApShutdownTimer() { reset(); }

    void update(bool connectedWithAp) {
        if (!connectedWithAp) { reset(); return; }
        if (connected_) return;
        connected_ = true;
        job_ = timers_.delay(10000, [this] {
            // Recheck the live connection: the periodic Wi-Fi poll may be delayed.
            if (!canStop_()) { reset(); return; }
            if (!stop_()) { reset(); update(true); }
        });
    }

    void reset() {
        job_.breakFn();
        connected_ = false;
    }

private:
    Async& timers_;
    std::function<bool()> canStop_, stop_;
    Job job_;
    bool connected_ = false;
};
