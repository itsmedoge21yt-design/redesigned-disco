#pragma once
#include <Geode/Geode.hpp>
#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace runs {
    struct Run {
        int start;
        int end;
        int length() const { return end - start; }
    };

    inline std::string resetMode() {
        return geode::Mod::get()->getSettingValue<std::string>("reset-mode");
    }

    // Runs of this game session, by level.
    inline std::map<std::string, std::vector<Run>>& memory() {
        static std::map<std::string, std::vector<Run>> data;
        return data;
    }

    // With "Never", runs are also written to disk as [start, end] pairs.
    inline std::vector<Run>& get(std::string const& level) {
        auto [it, isNew] = memory().try_emplace(level);
        if (isNew && resetMode() == "Never") {
            auto saved = geode::Mod::get()->getSavedValue<std::vector<std::vector<int>>>(level);
            for (auto const& pair : saved) {
                if (pair.size() == 2) it->second.push_back({ pair[0], pair[1] });
            }
        }
        return it->second;
    }

    inline void save(std::string const& level) {
        if (resetMode() != "Never") return;
        std::vector<std::vector<int>> out;
        for (auto const& run : get(level)) out.push_back({ run.start, run.end });
        geode::Mod::get()->setSavedValue(level, out);
    }

    inline void add(std::string const& level, Run run) {
        if (run.length() <= 0) return;
        auto& list = get(level);
        for (auto const& other : list) {
            if (other.start == run.start && other.end == run.end) return;
        }
        list.push_back(run);
        std::ranges::stable_sort(list, [](Run const& a, Run const& b) {
            return a.length() > b.length();
        });

        // Keep the 10 longest runs of every start position.
        std::map<int, int> perStart;
        std::erase_if(list, [&](Run const& r) { return ++perStart[r.start] > 10; });
        save(level);
    }
}
