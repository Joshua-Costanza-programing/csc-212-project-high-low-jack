#include "card.h"
#include "PersistentState.h"
#include "gameState.h"
#include "GameEngine.h"

#include <array>
#include <chrono>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

// Converts a suit enum into readable text for the terminal UI
std::string suit_name(CardSuit s) {
    switch (s) {
        case CardSuit::Clubs:    return "Clubs";
        case CardSuit::Diamonds: return "Diamonds";
        case CardSuit::Hearts:   return "Hearts";
        case CardSuit::Spades:   return "Spades";
    }
    return "Unknown";
}

// Prints a labeled list of cards with [index] tags so players can pick by number
void print_cards(const std::string& label, const std::vector<Card>& cards) {
    std::cout << label;
    if (cards.empty()) {
        std::cout << " (none)\n";
        return;
    }
    for (size_t i = 0; i < cards.size(); ++i) {
        std::cout << " [" << i << "] " << cards[i].to_string();
    }
    std::cout << "\n";
}

// Walks the linked trick history and groups won cards by trick winner (0 or 1)
std::array<std::vector<Card>, 2> collect_won_cards(PersistentTrickHistory history) {
    std::array<std::vector<Card>, 2> won{};
    auto curr = history;
    while (curr != nullptr) {
        int winner = curr->record.winner;
        if (winner == 0 || winner == 1) {
            for (const auto& c : curr->record.cards_played) {
                won[winner].push_back(c);
            }
        }
        curr = curr->next;
    }
    return won;
}

// Benchmarks PersistentStateEngine (structural sharing + O(1) undo) against
// NaiveStateEngine (deep copies + stack pop) over 10,000 full 6-card hands
int run_benchmark() {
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

    // Measure persistent state play + undo
    auto p_start = std::chrono::high_resolution_clock::now();
    int p_sink = 0;

    for (int iter = 0; iter < ITERATIONS; ++iter) {
        GameStatePtr state = PersistentStateEngine::make_initial_state(p0_cards, p1_cards, 0);
        state = PersistentStateEngine::place_bid(state, 0, 2);

        for (size_t i = 0; i < p0_cards.size(); ++i) {
            state = PersistentStateEngine::play_card(state, 0, p0_cards[i]);
            state = PersistentStateEngine::play_card(state, 1, p1_cards[i]);
        }

        // Step back through all 12 card plays via parent pointers
        for (int u = 0; u < 12; ++u) {
            state = PersistentStateEngine::undo(state);
        }
        p_sink += state->version_id; // Keeps optimizer from dropping the loop
    }

    auto p_end = std::chrono::high_resolution_clock::now();
    auto p_ms = std::chrono::duration_cast<std::chrono::milliseconds>(p_end - p_start).count();

    // Measure naive deep-copy state play + vector stack undo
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

// Runs an interactive 6-card hand in the terminal with bidding, 'undo', and 'exit'
int run_interactive() {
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

    GameStatePtr state = PersistentStateEngine::make_initial_state(p0_cards, p1_cards, 0);

    std::cout << "=== High-Low-Jack (Persistent State Demo) ===\n";
    std::cout << "Enter a bid (0 = pass, 1..4), a card index to play, 'undo', or 'exit'.\n\n";

    // Two-player bid step: P0 bids first, then P1 can overcall or pass (0)
    std::string line;
    int bid0 = 0;
    int bid1 = 0;

    while (true) {
        std::cout << "P0 bid (0 to pass, or 'exit'): ";
        if (!std::getline(std::cin, line)) {
            return 0;
        }
        if (line == "exit" || line == "quit") {
            std::cout << "Exiting.\n";
            return 0;
        }
        std::istringstream iss(line);
        if ((iss >> bid0) && bid0 >= 0 && bid0 <= 4) {
            break;
        }
        std::cout << "Enter a number from 0 to 4, or 'exit'.\n";
    }

    while (true) {
        std::cout << "P1 bid (must be > " << bid0 << " to overcall, 0 to pass, or 'exit'): ";
        if (!std::getline(std::cin, line)) {
            return 0;
        }
        if (line == "exit" || line == "quit") {
            std::cout << "Exiting.\n";
            return 0;
        }
        std::istringstream iss(line);
        if ((iss >> bid1) && bid1 >= 0 && bid1 <= 4 && (bid1 == 0 || bid1 > bid0)) {
            break;
        }
        std::cout << "Enter 0 to pass, " << (bid0 + 1) << "..4 to overcall, or 'exit'.\n";
    }

    // Default to a 1-point bid for P0 if both players pass
    int bidder = (bid1 > bid0) ? 1 : 0;
    int bid_amount = (bid1 > bid0) ? bid1 : ((bid0 > 0) ? bid0 : 1);

    state = PersistentStateEngine::place_bid(state, bidder, bid_amount);
    std::cout << "High bid: P" << bidder << " bids " << bid_amount
              << " (Version " << state->version_id << ", P" << bidder << " leads Trick 1).\n";

    // Main trick loop: continues until both players have played all cards
    while (true) {
        auto h0 = PersistentStateEngine::hand_to_vector(state->hands[0]);
        auto h1 = PersistentStateEngine::hand_to_vector(state->hands[1]);
        if (h0.empty() && h1.empty()) {
            break;
        }

        int turn = state->current_turn;
        const auto& active_hand = (turn == 0) ? h0 : h1;
        CardSuit active_trump = state->trump.value_or(CardSuit::Diamonds);

        std::cout << "\n--- Version " << state->version_id
                  << " | Trick " << state->trick_number
                  << " | Bid: P" << bidder << " (" << bid_amount << ")"
                  << " | Trump: " << (state->trump ? suit_name(*state->trump) : "Not set yet (first card sets it)")
                  << " ---\n";

        if (state->history != nullptr) {
            const auto& last = state->history->record;
            int follower = (last.leader == 0) ? 1 : 0;
            std::cout << "Last trick (Trick " << (state->trick_number - 1) << "): P"
                      << last.leader << " led " << last.cards_played[0].to_string();
            if (last.cards_played.size() > 1) {
                std::cout << ", P" << follower << " played " << last.cards_played[1].to_string();
            }
            std::cout << " -> P" << last.winner << " won\n";
        }

        if (state->current_trick.empty()) {
            std::cout << "Current trick: (none) — P" << turn << " is leading (sets led suit)\n";
        } else {
            Card led_card = state->current_trick.front();
            std::cout << "Current trick: [Led: " << led_card.to_string()
                      << " | Led suit: " << suit_name(led_card.suit) << "]";
            for (size_t i = 1; i < state->current_trick.size(); ++i) {
                std::cout << ", " << state->current_trick[i].to_string();
            }
            std::cout << "\n";
        }

        print_cards("P" + std::to_string(turn) + " hand:", active_hand);
        std::cout << "P" << turn << " move (index, 'undo', or 'exit'): ";

        if (!std::getline(std::cin, line)) {
            std::cout << "\nInput ended early.\n";
            return 0;
        }

        if (line == "exit" || line == "quit") {
            std::cout << "Exiting hand.\n";
            return 0;
        }

        // Revert to the immediately preceding state node
        if (line == "undo") {
            GameStatePtr prev = PersistentStateEngine::undo(state);
            if (prev == state) {
                std::cout << "Already at initial state (Version 0).\n";
            } else {
                state = prev;
                std::cout << "Undid to Version " << state->version_id << ".\n";
            }
            continue;
        }

        // Parse card index and validate follow-suit rules before advancing state
        std::istringstream iss(line);
        size_t idx = 0;
        if (!(iss >> idx) || idx >= active_hand.size()) {
            std::cout << "Invalid input. Enter 0.." << (active_hand.size() > 0 ? active_hand.size() - 1 : 0)
                      << ", 'undo', or 'exit'.\n";
            continue;
        }

        Card chosen = active_hand[idx];
        if (!GameEngine::is_valid_play(chosen, active_hand, state->current_trick, active_trump)) {
            std::cout << "Illegal play (" << chosen.to_string() << "): must follow led suit if able.\n";
            continue;
        }

        try {
            state = PersistentStateEngine::play_card(state, turn, chosen);
        } catch (const std::exception& e) {
            std::cout << "Move rejected: " << e.what() << "\n";
        }
    }

    // Score won cards for High, Low, Jack, and Game, then apply bid rules
    CardSuit final_trump = state->trump.value_or(CardSuit::Diamonds);
    auto won_cards = collect_won_cards(state->history);
    HandPoints hp = GameEngine::score_hand(won_cards, final_trump);
    auto final_scores = GameEngine::apply_bid_and_points(state->scores, state->bids, hp, bidder);

    std::cout << "\n=== Hand Complete ===\n";
    std::cout << "Hand points -> P0: " << hp.points[0] << ", P1: " << hp.points[1] << "\n";
    std::cout << "Final scores -> P0: " << final_scores[0] << ", P1: " << final_scores[1] << "\n";

    return 0;
}

} // namespace

// Use '--bench' for the 10,000-hand timing test; otherwise launch interactive play
int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) == "--bench") {
        return run_benchmark();
    }
    return run_interactive();
}