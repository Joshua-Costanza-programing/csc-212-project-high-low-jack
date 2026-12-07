#include "PersistentState.h"

#include <stdexcept>

persistentHand PersistentStateEngine::prepend_card(PersistentHand hand, Card card) {
    return std::make_shared<const HandNode>(card, hand);
}
std::optional<PersistentHand> PersistentStateEngine::remove_card(PersistentHand hand, Card target) {
    if (!hand) {
        return std::nullopt;
    }
    if (hand->card == target) {
        return hand->next;
    }
    auto new_next = remove_card(hand->next, target);
    if (!new_next) {
        return std::nullopt;
    }
    return std::make_shared<const HandNode>(hand->card, *new_next);
}
