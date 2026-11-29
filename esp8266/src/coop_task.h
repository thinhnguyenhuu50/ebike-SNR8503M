/**
 * @file    coop_task.h
 * @brief   Minimal cooperative scheduler + bounded queue.
 *
 * Why not FreeRTOS: the Arduino ESP8266 core runs on the NON-OS SDK. There is
 * exactly one application context (loop()); Wi-Fi/lwIP and the async web
 * server callbacks run in the SDK "system" context, which only gets the CPU
 * when loop() returns or calls yield()/delay(). Consequently:
 *   - every task below must return quickly (never block, never delay());
 *   - web callbacks can never preempt a task (and vice versa), so data shared
 *     between them needs no mutex - a queue is used to keep modules decoupled.
 * On an ESP32 each CoopTask::run() would become the body of a FreeRTOS task
 * and RingQueue would map 1:1 onto xQueueSend/xQueueReceive.
 */
#pragma once

#include <Arduino.h>

/** Fixed-capacity FIFO (no heap). Single-context use (see above). */
template <typename T, size_t N>
class RingQueue {
public:
    bool push(const T &item)
    {
        if (count_ == N) {
            dropped_++;
            return false;
        }
        buf_[(head_ + count_) % N] = item;
        count_++;
        return true;
    }

    /** Pushes, discarding the oldest element when full (latest value wins). */
    void pushOverwrite(const T &item)
    {
        if (count_ == N) {
            head_ = (head_ + 1) % N;
            count_--;
            dropped_++;
        }
        push(item);
    }

    bool pop(T &out)
    {
        if (count_ == 0) return false;
        out = buf_[head_];
        head_ = (head_ + 1) % N;
        count_--;
        return true;
    }

    size_t size() const { return count_; }
    bool empty() const { return count_ == 0; }
    uint32_t dropped() const { return dropped_; }

private:
    T        buf_[N];
    size_t   head_ = 0;
    size_t   count_ = 0;
    uint32_t dropped_ = 0;
};

/** Base class of a cooperative task. run() is called every periodMs
 *  (0 = on every scheduler pass) and must not block. */
class CoopTask {
public:
    CoopTask(const char *name, uint32_t periodMs) : name_(name), periodMs_(periodMs) {}
    virtual ~CoopTask() = default;

    virtual void begin() {}
    virtual void run(uint32_t nowMs) = 0;

    const char *name() const { return name_; }
    uint32_t maxRunUs() const { return maxRunUs_; }

private:
    friend class Scheduler;
    const char *name_;
    uint32_t    periodMs_;
    uint32_t    lastRunMs_ = 0;
    uint32_t    maxRunUs_ = 0;
};

class Scheduler {
public:
    static constexpr size_t kMaxTasks = 8;

    bool add(CoopTask *t)
    {
        if (count_ >= kMaxTasks) return false;
        tasks_[count_++] = t;
        return true;
    }

    void begin()
    {
        for (size_t i = 0; i < count_; i++) tasks_[i]->begin();
    }

    /** One pass over all tasks; call from loop(). */
    void runOnce()
    {
        for (size_t i = 0; i < count_; i++) {
            CoopTask *t = tasks_[i];
            const uint32_t now = millis();
            if (t->periodMs_ != 0 && (now - t->lastRunMs_) < t->periodMs_) continue;
            t->lastRunMs_ = now;
            const uint32_t t0 = micros();
            t->run(now);
            const uint32_t dt = micros() - t0;
            if (dt > t->maxRunUs_) t->maxRunUs_ = dt;
        }
    }

    size_t count() const { return count_; }
    CoopTask *task(size_t i) const { return (i < count_) ? tasks_[i] : nullptr; }

private:
    CoopTask *tasks_[kMaxTasks] = {};
    size_t    count_ = 0;
};
