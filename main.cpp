#include "card.h"
#include "PersistentState.h"
#include "gameState.h"
#include "GameEngine.h"

#include <chrono>
#include <iostream>
#include <vector>

int main() {
    std::vector<Card> p0_cards = {
        {CardSuit::Diamonds, CardRank::Ace},
        {CardSuit::Diamonds, CardRank::King},
        {CardSuit::Diamonds, CardRank::Queen},
        {CardSuit::Clubs,    CardRank::Ten},
        {CardSuit::Hearts,   CardRank::Nine},
        {CardSuit::Spades,   CardRank::Eight}
    };

    std::vector<Card> p1_cards = {
        {CardSuit::Diamonds, CardRank::Two},
        {CardSuit::Diamonds, CardRank::Jack},
        {CardSuit::Diamonds, CardRank::Three},
        {CardSuit::Clubs,    CardRank::Seven},
        {CardSuit::Hearts,   CardRank::Six},
        {CardSuit::Spades,   CardRank::Five}
    };

    constexpr int ITERATIONS = 10000;

    // --- Benchmark 1: PersistentStateEngine (structural sharing + O(1) parent undo) ---
    auto p_start = std::chrono::high_resolution_clock::now();
    int p_sink = 0;

    for (int iter = 0; iter < ITERATIONS; ++iter) {
        GameStatePtr state = PersistentStateEngine::make_initial_state(p0_cards, p1_cards, 0);
        state = PersistentStateEngine::place_bid(state, 0, 2);

        for (size_t i = 0; i < p0_cards.size(); ++i) {
            state = PersistentStateEngine::play_card(state, 0, p0_cards[i]);
            state = PersistentStateEngine::play_card(state, 1, p1_cards[i]);
        }

        for (int u = 0; u < 12; ++u) {
            state = PersistentStateEngine::undo(state);
        }
        p_sink += state->version_id;
    }

    auto p_end = std::chrono::high_resolution_clock::now();
    auto p_ms = std::chrono::duration_cast<std::chrono::milliseconds>(p_end - p_start).count();

    // --- Benchmark 2: NaiveStateEngine (full deep copies + history stack for undo) ---
    auto n_start = std::chrono::high_resolution_clock::now();
    int n_sink = 0;

    for (int iter = 0; iter < ITERATIONS; ++iter) {
        std::vector<NaiveGameState> undo_stack;
        undo_stack.reserve(14);

        undo_stack.push_back(NaiveStateEngine::make_initial_state(p0_cards, p1_cards, 0));
        undo_stack.push_back(NaiveStateEngine::place_bid(undo_stack.back(), 0, 2));

        for (size_t i = 0; i < p0_cards.size(); ++i) {
            undo_stack.push_back(NaiveStateEngine::play_card(undo_stack.back(), 0, p0_cards[i]));
            undo_stack.push_back(NaiveStateEngine::play_card(undo_stack.back(), 1, p1_cards[i]));
        }

        for (int u = 0; u < 12; ++u) {
            undo_stack.pop_back();
        }
        n_sink += undo_stack.back().version_id;
    }

    auto n_end = std::chrono::high_resolution_clock::now();
    auto n_ms = std::chrono::duration_cast<std::chrono::milliseconds>(n_end - n_start).count();

    std::cout << "Benchmark (" << ITERATIONS << " full 6-card hands + 12 undos each)\n";
    std::cout << "PersistentStateEngine: " << p_ms << " ms (check=" << p_sink << ")\n";
    std::cout << "NaiveStateEngine:      " << n_ms << " ms (check=" << n_sink << ")\n";

    return 0;
}