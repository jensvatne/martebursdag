//claude: inventory
#include "game/Inventory.h"

void Inventory::add(const std::string& item, int count) {
    if (count <= 0) return;
    m_items[item] += count;
}

bool Inventory::remove(const std::string& item, int count) {
    const auto found = m_items.find(item);
    if (count <= 0 || found == m_items.end() || found->second < count) return false;
    found->second -= count;
    if (found->second == 0) m_items.erase(found);
    return true;
}

int Inventory::count(const std::string& item) const {
    const auto found = m_items.find(item);
    return found == m_items.end() ? 0 : found->second;
}

const std::map<std::string, int>& Inventory::items() const {
    return m_items;
}
//claude: inventory done
