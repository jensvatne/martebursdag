//claude: party
#include "game/Party.h"

bool Party::add(const Pokemon& pokemon) {
    if (isFull()) return false;
    m_pokemon.push_back(pokemon);
    return true;
}

std::size_t Party::size() const {
    return m_pokemon.size();
}

bool Party::isEmpty() const {
    return m_pokemon.empty();
}

bool Party::isFull() const {
    return m_pokemon.size() >= max_size;
}

Pokemon& Party::get(std::size_t index) {
    return m_pokemon.at(index);
}

const Pokemon& Party::get(std::size_t index) const {
    return m_pokemon.at(index);
}

//claude: pc
Pokemon Party::remove(std::size_t index) {
    Pokemon removed = m_pokemon.at(index);
    m_pokemon.erase(m_pokemon.begin() + static_cast<std::ptrdiff_t>(index));
    return removed;
}

int Party::ableCount() const {
    int count = 0;
    for (const Pokemon& pokemon : m_pokemon) {
        if (!pokemon.hasFainted()) count++;
    }
    return count;
}
//claude: pc done

//claude: trainers
void Party::healAll() {
    for (Pokemon& pokemon : m_pokemon) pokemon.fullRestore();
}
//claude: trainers done

int Party::firstAbleIndex() const {
    for (std::size_t i = 0; i < m_pokemon.size(); i++) {
        if (!m_pokemon[i].hasFainted()) return static_cast<int>(i);
    }
    return -1;
}
//claude: party done
