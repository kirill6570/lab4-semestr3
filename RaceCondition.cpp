#include "RaceCondition.h"
#include "Common.h"
#include <atomic>
#include <condition_variable>
#include <functional>
#include <future>
#include <mutex>
#include <numeric>
#include <random>
#include <thread>

using namespace std;

namespace {
// Реализации C++17: библиотечные semaphore и barrier появились в C++20.
class Semaphore {
    mutex mutex_;
    condition_variable cv_;
    int count_ = 1;

  public:
    void lock() {
        unique_lock<mutex> l(mutex_);
        cv_.wait(l, [&] { return count_ > 0; });
        --count_;
    }
    void unlock() {
        {
            lock_guard<mutex> l(mutex_);
            ++count_;
        }
        cv_.notify_one();
    }
};
class Barrier {
    mutex mutex_;
    condition_variable cv_;
    int parties_, arrived_ = 0, generation_ = 0;

  public:
    explicit Barrier(int n) : parties_(n) {}
    void wait() {
        unique_lock<mutex> l(mutex_);
        int g = generation_;
        if (++arrived_ == parties_) {
            arrived_ = 0;
            ++generation_;
            cv_.notify_all();
        } else
            cv_.wait(l, [&] { return g != generation_; });
    }
};
class SpinLock {
    atomic_flag flag_ = ATOMIC_FLAG_INIT;

  public:
    void lock() {
        while (flag_.test_and_set(memory_order_acquire)) {
        }
    }
    void unlock() {
        flag_.clear(memory_order_release);
    }
};
class SpinWait {
    atomic_flag flag_ = ATOMIC_FLAG_INIT;

  public:
    void lock() {
        unsigned attempts = 0;
        while (flag_.test_and_set(memory_order_acquire))
            if (++attempts < 32)
                this_thread::yield();
            else
                this_thread::sleep_for(chrono::microseconds(1));
    }
    void unlock() {
        flag_.clear(memory_order_release);
    }
};
struct Event {
    int worker;
    char symbol;
};
// Монитор объединяет защищенные данные и методы доступа к ним.
class Monitor {
    mutex mutex_;
    vector<Event> events_;

  public:
    explicit Monitor(size_t size) {
        events_.reserve(size);
    }
    void append(Event e) {
        lock_guard<mutex> l(mutex_);
        events_.push_back(e);
    }
    vector<Event> take() {
        return move(events_);
    } // После get всех задач.
};
struct Run {
    double ms;
    vector<Event> events;
};
enum SyncMode {
    ModeMutex = 0,
    ModeSemaphore,
    ModeBarrier,
    ModeSpinLock,
    ModeSpinWait,
    ModeMonitor,
    ModeCount
};

const char *names[] = {"Mutex", "Semaphore", "Barrier", "SpinLock", "SpinWait", "Monitor"};
Run race(int mode, int n, int steps) {
    // Одинаковые входы для всех способов; генерация и печать не входят в замер.
    vector<string> lanes(n);
    for (int id = 0; id < n; ++id) {
        mt19937 gen(42 + id);
        for (int k = 0; k < steps; ++k)
            lanes[id] += char(33 + gen() % 94);
    }
    vector<Event> events;
    events.reserve(size_t(n) * steps);
    mutex resourceMutex;
    Semaphore sem;
    SpinLock spin;
    SpinWait adaptive;
    Barrier barrier(n), start(n + 1);
    Monitor monitor(size_t(n) * steps);
    vector<char> cells(n);
    vector<future<void>> tasks;
    tasks.reserve(n);
    auto work = [&](int id) {
        start.wait();
        for (int k = 0; k < steps; ++k) {
            Event e{id, lanes[id][k]};
            if (mode == ModeMutex) {
                lock_guard<mutex> l(resourceMutex);
                events.push_back(e);
            } else if (mode == ModeSemaphore) {
                lock_guard<Semaphore> l(sem);
                events.push_back(e);
            } else if (mode == ModeBarrier) {
                // Барьер не заменяет mutex: каждый пишет в собственную ячейку.
                cells[id] = e.symbol;
                barrier.wait();
                if (id == 0)
                    for (int j = 0; j < n; ++j)
                        events.push_back({j, cells[j]});
                barrier.wait(); // Никто не перезаписывает ячейку до чтения.
            } else if (mode == ModeSpinLock) {
                lock_guard<SpinLock> l(spin);
                events.push_back(e);
            } else if (mode == ModeSpinWait) {
                lock_guard<SpinWait> l(adaptive);
                events.push_back(e);
            } else
                monitor.append(e);
        }
    };
    for (int id = 0; id < n; ++id)
        tasks.push_back(async(launch::async, work, id));
    auto begin = chrono::steady_clock::now();
    start.wait();
    for (auto &task : tasks)
        task.get();
    double elapsed = milliseconds(begin);
    if (mode == ModeMonitor)
        events = monitor.take();
    if (events.size() != size_t(n) * steps)
        throw runtime_error("Потеря событий");
    vector<int> positions(n);
    for (auto e : events)
        if (e.symbol != lanes[e.worker][positions[e.worker]++])
            throw runtime_error("Нарушен порядок дорожки");
    return {elapsed, move(events)};
}
} // namespace
void runRaceCondition() {
    cout << "\nЗадание 1. Гонка потоков и шесть способов синхронизации\n";
    int n = readInt("Число потоков [1..32]: ", 1, 32),
        steps = readInt("Символов на поток [1..20000]: ", 1, 20000);
    int repeats = readInt("Повторов замера [1..20]: ", 1, 20);
    cout << "Время: миллисекунды; без генерации данных и печати.\n";
    for (int mode = 0; mode < ModeCount; ++mode) {
        race(mode, n, min(steps, 100)); // Прогрев не включается в статистику.
        vector<double> times;
        Run last;
        for (int k = 0; k < repeats; ++k) {
            last = race(mode, n, steps);
            times.push_back(last.ms);
        }
        sort(times.begin(), times.end());
        double median = (times[(times.size() - 1) / 2] + times[times.size() / 2]) / 2;
        cout << "\n"
             << names[mode] << " | min=" << times.front() << " | median=" << median
             << " | событий=" << last.events.size() << '\n';
        vector<string> lanes(n);
        vector<int> finish;
        for (auto e : last.events) {
            lanes[e.worker] += e.symbol;
            if (int(lanes[e.worker].size()) == steps)
                finish.push_back(e.worker);
        }
        for (int id = 0; id < n; ++id)
            cout << "Дорожка " << id << " |" << lanes[id].substr(0, 60) << (steps > 60 ? "..." : "")
                 << "|\n";
        cout << "Порядок финиша: ";
        for (int id : finish)
            cout << id << ' ';
        cout << '\n';
    }
    cout << "Barrier синхронизирует этапы: его время нельзя трактовать как цену блокировки.\n";
}
bool testRace() {
    for (int mode = 0; mode < ModeCount; ++mode)
        for (int n : {1, 2, 4})
            race(mode, n, 31);
    return true;
}
