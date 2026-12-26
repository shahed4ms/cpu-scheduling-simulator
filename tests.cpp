#include "scheduler.hpp"
#include <iostream>
#include <random>
#include <map>

using namespace cpu;
void check(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}
template<class F> void rejects(F fn) {
    try { fn(); } catch (const std::invalid_argument&) { return; }
    throw std::runtime_error("expected invalid_argument");
}
void validate(const std::vector<Process>& ps, const Result& result) {
    std::map<std::string, Time> executed, first, last;
    Time cursor = 0;
    for (const auto& s : result.timeline) {
        check(s.start == cursor && s.end > s.start, "timeline must be contiguous and positive");
        cursor = s.end;
        if (s.id == "IDLE") {
            for (const auto& p : ps)
                check(p.arrival >= s.end || executed[p.id] == p.burst, "idle while a job is ready");
            continue;
        }
        auto p = std::find_if(ps.begin(), ps.end(), [&](const auto& x) { return x.id == s.id; });
        check(p != ps.end() && s.start >= p->arrival, "unknown or early process");
        if (!first.count(s.id)) first[s.id] = s.start;
        executed[s.id] += s.end - s.start;
        last[s.id] = s.end;
    }
    check(result.metrics.size() == ps.size(), "metric count");
    for (std::size_t i = 0; i < ps.size(); ++i) {
        const auto& p = ps[i]; const auto& m = result.metrics[i];
        check(executed[p.id] == p.burst && m.id == p.id, "burst conservation");
        check(m.completion == last[p.id] && m.turnaround == m.completion - p.arrival, "completion and turnaround");
        check(m.waiting == m.turnaround - p.burst && m.waiting >= 0, "waiting");
        check(m.response == first[p.id] - p.arrival && m.response >= 0, "response");
    }
}
int main() {
    try {
        const std::vector<Process> ps{{"A",0,5},{"B",1,2},{"C",1,1}};
        auto f = simulate(ps, Policy::FCFS);
        check(f.metrics[0].completion == 5 && f.metrics[1].completion == 7 && f.metrics[2].completion == 8, "FCFS order");
        auto s = simulate(ps, Policy::SJF);
        check(s.timeline[1].id == "C" && s.timeline[2].id == "B", "SJF ordering");
        auto r = simulate(ps, Policy::RoundRobin, 2);
        check(r.timeline[0].id == "A" && r.timeline[1].id == "B" && r.timeline[2].id == "C" && r.metrics[0].completion == 8, "RR ready queue");
        auto idle = simulate({{"X",5,1}}, Policy::FCFS);
        check(idle.timeline[0].id == "IDLE" && idle.timeline[0].end == 5, "initial idle");
        auto tie = simulate({{"B",0,2},{"A",0,2}}, Policy::SJF);
        check(tie.timeline[0].id == "B", "stable input order tie");
        rejects([]{simulate({}, Policy::FCFS);});
        rejects([]{simulate({{"A",-1,1}}, Policy::FCFS);});
        rejects([]{simulate({{"A",0,0}}, Policy::FCFS);});
        rejects([]{simulate({{"A",0,1},{"A",1,1}}, Policy::FCFS);});
        rejects([]{simulate({{"A",0,1}}, Policy::RoundRobin,0);});
        rejects([]{simulate({{"IDLE",0,1}}, Policy::FCFS);});
        rejects([]{simulate({{"A",std::numeric_limits<Time>::max(),1}}, Policy::FCFS);});
        std::mt19937 rng(42);
        for (int t = 0; t < 100; ++t) {
            std::vector<Process> input;
            int n = 1 + rng()%12;
            for (int i=0;i<n;++i) input.push_back({"P"+std::to_string(i),static_cast<Time>(rng()%20),static_cast<Time>(rng()%10+1)});
            for (auto policy : {Policy::FCFS,Policy::SJF,Policy::RoundRobin})
                validate(input, simulate(input,policy,1+rng()%5));
        }
        std::cout << "12 targeted checks and 300 randomized schedule validations passed.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
