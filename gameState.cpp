#include "gameState.h"
#include "GameEngine.h"
#include <algorithm>
#include <stdexcept>

namespace {

// Returns the opposing player index (0 <-> 1)
int other_player(int p) {
    return (p == 0) ? 1 : 0;
}

} // namespace

// Builds Version 0 using deep-copied std::vector hands
NaiveGameState NaiveStateEngine::make_initial_state(
    const std::vector<Card>& p0_cards,
    const std::vector<Card>& p1_cards,
    int starter
) {
    NaiveGameState state{};
    state.version_id = 0;
    state.hands[0] = p0_cards;
    state.hands[1] = p1_cards;
    state.bids = {{0, 0}};
    state.scores = {{0, 0}};
    state.trump = std::nullopt;
    state.current_turn = (starter == 1) ? 1 : 0;
    state.trick_leader = state.current_turn;
    state.trick_number = 1;
    return state;
}

// Copies the entire state struct and records the bid; bidder leads Trick 1
NaiveGameState NaiveStateEngine::place_bid(const NaiveGameState& prev, int player, int bid_amount) {
    if (player != 0 && player != 1) {
        throw std::out_of_range("player must be 0 or 1");
    }

    // Full copy of hands, active trick, and trick history
    NaiveGameState next = prev;
    next.version_id = prev.version_id + 1;
    next.bids[player] = bid_amount;
    next.current_turn = player;
    next.trick_leader = player;
    return next;
}

// Validates and applies a card play by copying the full state and erasing from the vector hand
NaiveGameState NaiveStateEngine::play_card(const NaiveGameState& prev, int player, Card card) {
    if (player != 0 && player != 1) {
        throw std::out_of_range("player must be 0 or 1");
    }
    if (prev.current_turn != player) {
        throw std::logic_error("not this player's turn");
    }

    CardSuit active_trump = prev.trump.value_or(card.suit);
    if (!GameEngine::is_valid_play(card, prev.hands[player], prev.current_trick, active_trump)) {
        throw std::logic_error("invalid card play");
    }

    // Full copy of all state containers on every move
    NaiveGameState next = prev;
    next.version_id = prev.version_id + 1;
    next.trump = active_trump;

    auto& hand = next.hands[player];
    auto it = std::find(hand.begin(), hand.end(), card);
    if (it == hand.end()) {
        throw std::logic_error("card not found in hand");
    }
    hand.erase(it);

    next.current_trick.push_back(card);

    // Resolve the trick once both cards are in
    if (next.current_trick.size() == 2) {
        int winner = GameEngine::evaluate_trick_winner(
            next.current_trick,
            prev.trick_leader,
            active_trump
        );

        NaiveTrickRecord rec;
        rec.leader = prev.trick_leader;
        rec.winner = winner;
        rec.cards_played = next.current_trick;

        next.history.push_back(rec);
        next.current_trick.clear();
        next.trick_leader = winner;
        next.current_turn = winner;
        next.trick_number = prev.trick_number + 1;
    } else {
        next.current_turn = other_player(player);
    }

    return next;
}