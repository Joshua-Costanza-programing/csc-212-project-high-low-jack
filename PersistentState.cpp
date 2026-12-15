#include "PersistentState.h"
#include "GameEngine.h"
#include <stdexcept>

namespace {

// Returns the opposing player index (0 <-> 1)
int other_player(int p) {
    return (p == 0) ? 1 : 0;
}

// Checks whether a persistent linked-list hand contains a target card
bool hand_contains(PersistentHand hand, Card target) {
    auto curr = hand;
    while (curr) {
        if (curr->card == target) {
            return true;
        }
        curr = curr->next;
    }
    return false;
}

// Prepends a completed trick record onto the front of the persistent history list
PersistentTrickHistory prepend_trick(PersistentTrickHistory hist, TrickRecord rec) {
    return std::make_shared<const TrickHistoryNode>(std::move(rec), hist);
}

} // namespace

// Adds a card to the front of a hand without mutating the existing hand nodes
PersistentHand PersistentStateEngine::prepend_card(PersistentHand hand, Card card) {
    return std::make_shared<const HandNode>(card, hand);
}

// Returns a new hand with `target` removed, sharing unchanged tail nodes
std::optional<PersistentHand> PersistentStateEngine::remove_card(PersistentHand hand, Card target) {
    if (!hand) {
        return std::nullopt;
    }
    if (hand->card == target) {
        return hand->next; // Drop this node and share the rest of the list
    }
    auto new_next = remove_card(hand->next, target);
    if (!new_next) {
        return std::nullopt;
    }
    return std::make_shared<const HandNode>(hand->card, *new_next);
}

// Flattens a linked-list hand into a std::vector for display or rule checks
std::vector<Card> PersistentStateEngine::hand_to_vector(PersistentHand hand) {
    std::vector<Card> result;
    auto curr = hand;
    while (curr) {
        result.push_back(curr->card);
        curr = curr->next;
    }
    return result;
}

// Counts the cards in a persistent hand list
int PersistentStateEngine::hand_size(PersistentHand hand) {
    int count = 0;
    auto curr = hand;
    while (curr) {
        ++count;
        curr = curr->next;
    }
    return count;
}

// Builds Version 0 from dealt hands and sets the starting leader/turn
GameStatePtr PersistentStateEngine::make_initial_state(
    const std::vector<Card>& p0_cards,
    const std::vector<Card>& p1_cards,
    int starter
) {
    auto state = std::make_shared<GameStateNode>();
    state->version_id = 0;
    state->parent = nullptr;

    // Iterate in reverse so prepending preserves original dealt card order
    PersistentHand h0 = nullptr;
    for (auto it = p0_cards.rbegin(); it != p0_cards.rend(); ++it) {
        h0 = prepend_card(h0, *it);
    }

    PersistentHand h1 = nullptr;
    for (auto it = p1_cards.rbegin(); it != p1_cards.rend(); ++it) {
        h1 = prepend_card(h1, *it);
    }

    state->hands[0] = h0;
    state->hands[1] = h1;
    state->bids = {{0, 0}};
    state->scores = {{0, 0}};
    state->trump = std::nullopt;
    state->current_turn = (starter == 1) ? 1 : 0;
    state->trick_leader = state->current_turn;
    state->trick_number = 1;
    state->current_trick.clear();
    state->history = nullptr;

    return state;
}

// Derives a new state node with the bid recorded; bidder leads Trick 1
GameStatePtr PersistentStateEngine::place_bid(const GameStatePtr& prev, int player, int bid_amount) {
    if (!prev) {
        throw std::invalid_argument("place_bid called with null state");
    }
    if (player != 0 && player != 1) {
        throw std::out_of_range("player must be 0 or 1");
    }

    auto next = std::make_shared<GameStateNode>(*prev);
    next->version_id = prev->version_id + 1;
    next->parent = prev;
    next->bids[player] = bid_amount;
    next->current_turn = player;
    next->trick_leader = player;

    return next;
}

// Validates and applies a single card play, returning a new immutable state node
GameStatePtr PersistentStateEngine::play_card(const GameStatePtr& prev, int player, Card card) {
    if (!prev) {
        throw std::invalid_argument("play_card called with null state");
    }
    if (player != 0 && player != 1) {
        throw std::out_of_range("player must be 0 or 1");
    }
    if (prev->current_turn != player) {
        throw std::logic_error("not this player's turn");
    }

    // First card played sets trump if trump hasn't been established yet
    CardSuit active_trump = prev->trump.value_or(card.suit);

    std::vector<Card> player_vec = hand_to_vector(prev->hands[player]);
    if (!GameEngine::is_valid_play(card, player_vec, prev->current_trick, active_trump)) {
        throw std::logic_error("invalid card play for current trick/hand");
    }

    auto updated_hand = remove_card(prev->hands[player], card);
    if (!updated_hand || !hand_contains(prev->hands[player], card)) {
        throw std::logic_error("card not found in player's hand");
    }

    auto next = std::make_shared<GameStateNode>(*prev);
    next->version_id = prev->version_id + 1;
    next->parent = prev;
    next->trump = active_trump;
    next->hands[player] = *updated_hand;
    next->current_trick.push_back(card);

    // Once both players have played to the trick, resolve winner and push history node
    if (next->current_trick.size() == 2) {
        int winner = GameEngine::evaluate_trick_winner(
            next->current_trick,
            prev->trick_leader,
            active_trump
        );

        TrickRecord rec;
        rec.leader = prev->trick_leader;
        rec.winner = winner;
        rec.cards_played = next->current_trick;

        next->history = prepend_trick(prev->history, rec);
        next->current_trick.clear();
        next->trick_leader = winner;
        next->current_turn = winner;
        next->trick_number = prev->trick_number + 1;
    } else {
        next->current_turn = other_player(player);
    }

    return next;
}

// Steps back one version in O(1) time by returning the parent node
GameStatePtr PersistentStateEngine::undo(const GameStatePtr& current) {
    if (!current || !current->parent) {
        return current;
    }
    return current->parent;
}