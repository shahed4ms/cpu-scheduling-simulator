#pragma once
#include <algorithm>
#include <cstdint>
#include <deque>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

namespace cpu {
using Time = std::int64_t;
struct Process { std::string id; Time arrival; Time burst; };
struct Slice { std::string id; Time start; Time end; };
struct Metrics { std::string id; Time completion, turnaround, waiting, response; };
struct Result { std::vector<Slice> timeline; std::vector<Metrics> metrics; };
enum class Policy { FCFS, SJF, RoundRobin, SRTF };

inline Result simulate(const std::vector<Process>& processes, Policy policy, Time quantum = 2) {
    if (processes.empty()) throw std::invalid_argument("at least one process is required");
    if (policy == Policy::RoundRobin && quantum <= 0)
        throw std::invalid_argument("quantum must be positive");
    const auto n = processes.size();
    std::unordered_set<std::string> ids;
    Time total = 0, latest = 0;
    for (const auto& p : processes) {
        if (p.id.empty() || p.id == "IDLE" || !ids.insert(p.id).second)
            throw std::invalid_argument("process IDs must be unique, nonempty and not IDLE");
        if (p.arrival < 0 || p.burst <= 0)
            throw std::invalid_argument("arrival must be nonnegative and burst positive");
        if (p.burst > std::numeric_limits<Time>::max() - total)
            throw std::invalid_argument("total burst is too large");
        total += p.burst;
        latest = std::max(latest, p.arrival);
    }
    if (latest > std::numeric_limits<Time>::max() - total)
        throw std::invalid_argument("schedule time is too large");

    std::vector<std::size_t> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&](auto a, auto b) {
        return processes[a].arrival < processes[b].arrival;
    });
    std::vector<Time> remaining(n), first(n, -1), completion(n, -1);
    for (std::size_t i = 0; i < n; ++i) remaining[i] = processes[i].burst;
    std::deque<std::size_t> ready;
    std::size_t next = 0, done = 0;
    Time now = 0;
    Result result;
    auto enqueue = [&]() {
        while (next < n && processes[order[next]].arrival <= now)
            ready.push_back(order[next++]);
    };
    while (done < n) {
        enqueue();
        if (ready.empty()) {
            Time arrival = processes[order[next]].arrival;
            if (now < arrival) result.timeline.push_back({"IDLE", now, arrival});
            now = arrival;
            enqueue();
        }
        auto selected = ready.begin();
        if (policy == Policy::SJF || policy == Policy::SRTF) {
            selected = std::min_element(ready.begin(), ready.end(), [&](auto a, auto b) {
                if (remaining[a] != remaining[b]) return remaining[a] < remaining[b];
                if (policy == Policy::SRTF) {
                    if (processes[a].arrival != processes[b].arrival)
                        return processes[a].arrival < processes[b].arrival;
                    return a < b;
                }
                return false;
            });
        }
        auto i = *selected;
        ready.erase(selected);
        if (first[i] == -1) first[i] = now;
        Time duration = policy == Policy::RoundRobin ? std::min(quantum, remaining[i]) : remaining[i];
        // SRTF only needs to reconsider the CPU at a new arrival or completion.
        if (policy == Policy::SRTF && next < n)
            duration = std::min(duration, processes[order[next]].arrival - now);
        Time end = now + duration;
        if (policy == Policy::SRTF && !result.timeline.empty() &&
            result.timeline.back().id == processes[i].id)
            result.timeline.back().end = end;
        else
            result.timeline.push_back({processes[i].id, now, end});
        now = end;
        remaining[i] -= duration;
        // Arrivals at the end of a time slice join before the requeued process.
        enqueue();
        if (remaining[i] == 0) {
            completion[i] = now;
            ++done;
        } else ready.push_back(i);
    }
    for (std::size_t i = 0; i < n; ++i) {
        auto turnaround = completion[i] - processes[i].arrival;
        result.metrics.push_back({processes[i].id, completion[i], turnaround,
                                  turnaround - processes[i].burst, first[i] - processes[i].arrival});
    }
    return result;
}
} // namespace cpu
