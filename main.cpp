#include "scheduler.hpp"
#include <iomanip>
#include <iostream>
#include <sstream>

int main(int argc, char* argv[]) {
    try {
        if (argc < 2 || argc > 3) throw std::invalid_argument("usage: cpu-scheduler fcfs|sjf|srtf|rr [quantum]");
        const std::string name = argv[1];
        cpu::Policy policy;
        if (name == "fcfs") policy = cpu::Policy::FCFS;
        else if (name == "sjf") policy = cpu::Policy::SJF;
        else if (name == "srtf") policy = cpu::Policy::SRTF;
        else if (name == "rr") policy = cpu::Policy::RoundRobin;
        else throw std::invalid_argument("unknown policy: " + name);
        cpu::Time quantum = 2;
        if (argc == 3) {
            if (policy != cpu::Policy::RoundRobin) throw std::invalid_argument("quantum is only for rr");
            std::size_t consumed = 0;
            quantum = std::stoll(argv[2], &consumed);
            if (consumed != std::string(argv[2]).size()) throw std::invalid_argument("invalid quantum");
        }
        std::vector<cpu::Process> processes;
        std::string line;
        int lineNo = 0;
        while (std::getline(std::cin, line)) {
            ++lineNo;
            auto first = line.find_first_not_of(" \t\r");
            if (first == std::string::npos || line[first] == '#') continue;
            std::istringstream row(line);
            cpu::Process p;
            std::string extra;
            if (!(row >> p.id >> p.arrival >> p.burst) || row >> extra)
                throw std::invalid_argument("invalid process row " + std::to_string(lineNo) + ": expected ID arrival burst");
            processes.push_back(p);
        }
        const auto result = cpu::simulate(processes, policy, quantum);
        std::cout << "Timeline (start, end):\n";
        for (const auto& s : result.timeline)
            std::cout << s.id << " [" << s.start << ", " << s.end << ")\n";
        std::cout << "\nID             Complete  Turnaround    Waiting   Response\n";
        double waiting = 0, turnaround = 0, response = 0;
        for (const auto& m : result.metrics) {
            std::cout << std::left << std::setw(14) << m.id << std::right
                      << std::setw(10) << m.completion << std::setw(12) << m.turnaround
                      << std::setw(11) << m.waiting << std::setw(11) << m.response << '\n';
            waiting += static_cast<double>(m.waiting);
            turnaround += static_cast<double>(m.turnaround);
            response += static_cast<double>(m.response);
        }
        double count = static_cast<double>(result.metrics.size());
        std::cout << std::fixed << std::setprecision(2)
                  << "\nAverage waiting: " << waiting / count
                  << "\nAverage turnaround: " << turnaround / count
                  << "\nAverage response: " << response / count << '\n';
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
