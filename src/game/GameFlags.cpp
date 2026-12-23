//claude: game flags
#include "game/GameFlags.h"
#include <sstream>

namespace {
    std::string trim(const std::string& text) {
        const char* whitespace = " \t\r\n";
        const std::size_t first = text.find_first_not_of(whitespace);
        if (first == std::string::npos) return "";
        const std::size_t last = text.find_last_not_of(whitespace);
        return text.substr(first, last - first + 1);
    }
}

void GameFlags::set(const std::string& flag) {
    m_flags.insert(flag);
}

void GameFlags::clear(const std::string& flag) {
    m_flags.erase(flag);
}

bool GameFlags::isSet(const std::string& flag) const {
    return m_flags.count(flag) > 0;
}

bool GameFlags::check(const std::string& condition) const {
    std::stringstream parts(condition);
    std::string part;

    while (std::getline(parts, part, ',')) {
        part = trim(part);
        if (part.empty()) continue;

        if (part[0] == '!') {
            if (isSet(trim(part.substr(1)))) return false;
        } else {
            if (!isSet(part)) return false;
        }
    }
    return true;
}
//claude: game flags done
