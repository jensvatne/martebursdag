//claude: inventory
#pragma once
#include <map>
#include <string>

// The items Marte carries: item name -> how many. Stand-in for the bag, which can later be built on top
// (pockets, descriptions, using items) without changing how items are counted.
class Inventory {
    public:
        void add(const std::string& item, int count = 1);
        bool remove(const std::string& item, int count = 1);   // false (and nothing removed) if there are fewer
        int count(const std::string& item) const;               // 0 if there is none
        const std::map<std::string, int>& items() const;        // everything with a count above 0, sorted by name
        //claude: money
        int getMoney() const;
        void addMoney(int amount);
        bool spendMoney(int amount);                            // false (and nothing spent) if there is too little
        //claude: money done

    private:
        std::map<std::string, int> m_items;
        int m_money = 500; //claude: money
};

// item names used by the code
inline const std::string pokeball_item = "Pokéball";
//claude: money
inline const std::string potion_item = "Potion";

// what an item costs in a Mart (0 = not sold)
int itemPrice(const std::string& item);
//claude: money done
//claude: inventory done
