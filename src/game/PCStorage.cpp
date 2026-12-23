//claude: pc
#include "game/PCStorage.h"
#include <utility>

std::string PCStorage::boxName(int box) const {
    return "BOKS " + std::to_string(box + 1);
}

const std::optional<Pokemon>& PCStorage::slot(int box, int index) const {
    return m_boxes.at(static_cast<std::size_t>(box)).at(static_cast<std::size_t>(index));
}

std::optional<Pokemon> PCStorage::take(int box, int index) {
    std::optional<Pokemon>& slot = m_boxes.at(static_cast<std::size_t>(box)).at(static_cast<std::size_t>(index));
    std::optional<Pokemon> taken = std::move(slot);
    slot.reset();
    return taken;
}

int PCStorage::count(int box) const {
    int n = 0;
    for (const auto& slot : m_boxes.at(static_cast<std::size_t>(box))) {
        if (slot) n++;
    }
    return n;
}

int PCStorage::deposit(const Pokemon& pokemon, int start_box) {
    for (int i = 0; i < box_count; i++) {
        const int box = (start_box + i) % box_count;
        for (auto& slot : m_boxes[static_cast<std::size_t>(box)]) {
            if (!slot) {
                slot = pokemon;
                return box;
            }
        }
    }
    return -1;
}

bool PCStorage::put(int box, int index, const Pokemon& pokemon) {
    if (box < 0 || box >= box_count || index < 0 || index >= box_size) return false;
    std::optional<Pokemon>& slot = m_boxes[static_cast<std::size_t>(box)][static_cast<std::size_t>(index)];
    if (slot) return false;
    slot = pokemon;
    return true;
}

void PCStorage::setCurrentBox(int box) {
    m_current_box = ((box % box_count) + box_count) % box_count;
}
//claude: pc done
