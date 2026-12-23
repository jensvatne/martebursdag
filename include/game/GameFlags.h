//claude: game flags
#pragma once
#include <string>
#include <unordered_set>

// The story's memory: named yes/no values. Every flag is "no" until it is set.
class GameFlags {
    public:
        void set(const std::string& flag);
        void clear(const std::string& flag);
        bool isSet(const std::string& flag) const;

        // A condition is "flag" (must be set), "!flag" (must not be set), or several of these
        // separated by commas, which must all hold. An empty condition is always true.
        bool check(const std::string& condition) const;
        const std::unordered_set<std::string>& all() const { return m_flags; } //claude: save game (every flag that is set)

    private:
        std::unordered_set<std::string> m_flags;
};
//claude: game flags done
