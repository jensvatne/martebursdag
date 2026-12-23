//claude: inventory
#include "game/Inventory.h"
#include "game/Items.h" //claude: medicine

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
//claude: money
int Inventory::getMoney() const {
    return m_money;
}

void Inventory::addMoney(int amount) {
    if (amount > 0) m_money += amount;
}

bool Inventory::spendMoney(int amount) {
    if (amount < 0 || amount > m_money) return false;
    m_money -= amount;
    return true;
}

int itemPrice(const std::string& item) {
    //claude: medicine (prices live in the item table in game/Items.cpp)
    const ItemData* data = findItem(item);
    return data ? data->price : 0;
    //claude: medicine done
}
//claude: money done
//claude: inventory done
