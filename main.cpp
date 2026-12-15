#include "card.h"
#include "PersistentState.h"
#include "gameState.h"
#include "GameEngine.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {

constexpr int WINNING_SCORE = 10;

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
// Prints each card on its own line with a clear index -> card mapping
void print_cards(const std::string& label, const std::vector<Card>& cards) {
    std::cout << label << "\n";
    if (cards.empty()) {
        std::cout << "  (none)\n";
        return;
    }
    for (size_t i = 0; i < cards.size(); ++i) {
        std::cout << "  " << i << " -> " << cards[i].to_string() << "\n";
    }
}

// Builds and shuffles a standard 52-card deck
std::vector<Card> build_shuffled_deck(std::mt19937& rng) {
    const std::array<CardSuit, 4> suits = {
        CardSuit::Clubs, CardSuit::Diamonds, CardSuit::Hearts, CardSuit::Spades
    };
    const std::array<CardRank, 13> ranks = {
        CardRank::Two, CardRank::Three, CardRank::Four, CardRank::Five,
        CardRank::Six, CardRank::Seven, CardRank::Eight, CardRank::Nine,
        CardRank::Ten, CardRank::Jack, CardRank::Queen, CardRank::King,
        CardRank::Ace
    };

    std::vector<Card> deck;
    deck.reserve(52);
    for (CardSuit s : suits) {
        for (CardRank r : ranks) {
            deck.push_back(Card{s, r});
        }
    }
    std::shuffle(deck.begin(), deck.end(), rng);
    return deck;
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

// Estimates a simple CPU bid (0 = pass, 1..3) based on highest suit concentration & face cards
int choose_cpu_bid(const std::vector<Card>& hand, int min_to_overcall) {
    std::array<int, 4> suit_counts{{0, 0, 0, 0}};
    int high_cards = 0;
    for (const auto& c : hand) {
        suit_counts[static_cast<int>(c.suit)]++;
        if (c.rank == CardRank::Ace || c.rank == CardRank::King || c.rank == CardRank::Jack) {
            ++high_cards;
        }
    }
    int best_suit = *std::max_element(suit_counts.begin(), suit_counts.end());

    int max_willing = 0;
    if (best_suit >= 4 && high_cards >= 2) {
        max_willing = 3;
    } else if (best_suit >= 3 && high_cards >= 1) {
        max_willing = 2;
    } else if (best_suit >= 2 || high_cards >= 1) {
        max_willing = 1;
    }

    return (max_willing >= min_to_overcall) ? min_to_overcall : 0;
}

// Picks a legal card for the CPU (leads highest legal card; follows with lowest legal card)
Card choose_cpu_card(
    const std::vector<Card>& hand,
    const std::vector<Card>& current_trick,
    CardSuit active_trump
) {
    std::vector<Card> legal;
    for (const auto& c : hand) {
        if (GameEngine::is_valid_play(c, hand, current_trick, active_trump)) {
            legal.push_back(c);
        }
    }
    if (legal.empty()) {
        return hand.front();
    }
    if (current_trick.empty()) {
        return *std::max_element(legal.begin(), legal.end(), [](const Card& a, const Card& b) {
            return static_cast<int>(a.rank) < static_cast<int>(b.rank);
        });
    }
    return *std::min_element(legal.begin(), legal.end(), [](const Card& a, const Card& b) {
        return static_cast<int>(a.rank) < static_cast<int>(b.rank);
    });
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

// Prompts P0 for a bid (0 = pass, min_bid..4 = bid), or returns -1 on exit
int prompt_human_bid(int min_bid, bool is_dealer_forced) {
    std::string line;
    while (true) {
        if (is_dealer_forced) {
            std::cout << "Your bid (dealer forced, " << min_bid << "..4, or 'exit'): ";
        } else {
            std::cout << "Your bid (0 to pass, " << min_bid << "..4, or 'exit'): ";
        }

        if (!std::getline(std::cin, line)) {
            return -1;
        }
        if (line == "exit" || line == "quit") {
            return -1;
        }

        std::istringstream iss(line);
        int val = 0;
        if (iss >> val) {
            if (!is_dealer_forced && val == 0) {
                return 0;
            }
            if (val >= min_bid && val <= 4) {
                return val;
            }
        }
        std::cout << "Invalid bid. Try again.\n";
    }
}

// Plays a full P0 vs CPU (P1) match to WINNING_SCORE (10 points)
int run_match() {
    std::random_device rd;
    std::mt19937 rng(rd());

    std::array<int, 2> match_scores{{0, 0}};
    int hand_num = 1;
    int dealer = 1; // P0 bids first on Hand 1, then dealer alternates each hand

    std::cout << "=== High-Low-Jack (You vs CPU | First to " << WINNING_SCORE << " Points) ===\n";
    std::cout << "Commands during play: card index, 'undo' (step back), or 'exit'.\n";

    while (match_scores[0] < WINNING_SCORE && match_scores[1] < WINNING_SCORE) {
        std::vector<Card> deck = build_shuffled_deck(rng);
        std::vector<Card> p0_cards(deck.begin(), deck.begin() + 6);
        std::vector<Card> p1_cards(deck.begin() + 6, deck.begin() + 12);

        int first_bidder = (dealer == 0) ? 1 : 0;
        GameStatePtr init = PersistentStateEngine::make_initial_state(p0_cards, p1_cards, first_bidder);
        auto mutable_init = std::make_shared<GameStateNode>(*init);
        mutable_init->scores = match_scores;
        GameStatePtr state = mutable_init;

        std::cout << "\n========================================\n";
        std::cout << "HAND " << hand_num << " | Match Score -> You (P0): " << match_scores[0]
                  << " | CPU (P1): " << match_scores[1] << "\n";
        std::cout << "========================================\n";

        print_cards("Your dealt hand (P0):", p0_cards);

        // Two-player bidding: non-dealer bids first, dealer overcalls or takes forced 1 if passed
        int bid_first = 0;
        if (first_bidder == 0) {
            bid_first = prompt_human_bid(1, false);
            if (bid_first < 0) {
                std::cout << "Exiting match.\n";
                return 0;
            }
        } else {
            bid_first = choose_cpu_bid(p1_cards, 1);
            std::cout << "CPU (P1) " << (bid_first == 0 ? "passes." : "bids " + std::to_string(bid_first) + ".") << "\n";
        }

        int min_dealer_bid = (bid_first > 0) ? (bid_first + 1) : 1;
        bool dealer_forced = (bid_first == 0);
        int bid_dealer = 0;

        if (min_dealer_bid <= 4) {
            if (dealer == 0) {
                bid_dealer = prompt_human_bid(min_dealer_bid, dealer_forced);
                if (bid_dealer < 0) {
                    std::cout << "Exiting match.\n";
                    return 0;
                }
            } else {
                bid_dealer = dealer_forced ? std::max(1, choose_cpu_bid(p1_cards, 1))
                                           : choose_cpu_bid(p1_cards, min_dealer_bid);
                std::cout << "CPU (P1) " << (bid_dealer == 0 ? "passes." : "bids " + std::to_string(bid_dealer) + ".") << "\n";
            }
        }

        int bidder = (bid_dealer > bid_first) ? dealer : first_bidder;
        int bid_amount = (bid_dealer > bid_first) ? bid_dealer : bid_first;

        state = PersistentStateEngine::place_bid(state, bidder, bid_amount);
        std::cout << "Contract: " << (bidder == 0 ? "You (Player)" : "CPU (computer)")
                  << " take the bid for " << bid_amount
                  << " (leads Trick 1, first card sets trump).\n";

        // Trick loop for the current 6-card hand
        std::string line;
        while (true) {
            auto h0 = PersistentStateEngine::hand_to_vector(state->hands[0]);
            auto h1 = PersistentStateEngine::hand_to_vector(state->hands[1]);
            if (h0.empty() && h1.empty()) {
                break;
            }

            int turn = state->current_turn;
            CardSuit active_trump = state->trump.value_or(CardSuit::Diamonds);

            // CPU turn
            if (turn == 1) {
                Card cpu_card = choose_cpu_card(h1, state->current_trick, active_trump);
                state = PersistentStateEngine::play_card(state, 1, cpu_card);
                std::cout << "[Version " << state->version_id << "] CPU (P1) plays "
                          << cpu_card.to_string() << ".\n";
                continue;
            }

            // Human turn (P0)
            std::cout << "\n--- Hand " << hand_num
                      << " | Version " << state->version_id
                      << " | Trick " << state->trick_number
                      << " | Bid: " << (bidder == 0 ? "You" : "CPU") << " (" << bid_amount << ")"
                      << " | Trump: " << (state->trump ? suit_name(*state->trump) : "Not set yet")
                      << " ---\n";

            if (state->history != nullptr) {
                const auto& last = state->history->record;
                int follower = (last.leader == 0) ? 1 : 0;
                std::cout << "Last trick (Trick " << (state->trick_number - 1) << "): P"
                          << last.leader << " led " << last.cards_played[0].to_string();
                if (last.cards_played.size() > 1) {
                    std::cout << ", P" << follower << " played " << last.cards_played[1].to_string();
                }
                std::cout << " -> " << (last.winner == 0 ? "You (P0)" : "CPU (P1)") << " won\n";
            }

            if (state->current_trick.empty()) {
                std::cout << "Current trick: (none) — You lead (sets led suit)\n";
            } else {
                Card led_card = state->current_trick.front();
                std::cout << "Current trick: [Led: " << led_card.to_string()
                          << " | Led suit: " << suit_name(led_card.suit) << "]";
                for (size_t i = 1; i < state->current_trick.size(); ++i) {
                    std::cout << ", " << state->current_trick[i].to_string();
                }
                std::cout << "\n";
            }

            print_cards("Your hand (P0):", h0);
            std::cout << "Your move (index, 'undo', or 'exit'): ";

            if (!std::getline(std::cin, line)) {
                std::cout << "\nInput ended early.\n";
                return 0;
            }

            if (line == "exit" || line == "quit") {
                std::cout << "Exiting match.\n";
                return 0;
            }

            if (line == "undo") {
                GameStatePtr prev = PersistentStateEngine::undo(state);
                // Rewind past the CPU's response so undo lands back on your turn
                if (prev != state && prev->current_turn == 1 && prev->parent != nullptr) {
                    prev = PersistentStateEngine::undo(prev);
                }
                if (prev == state || prev->version_id < 1) {
                    std::cout << "Already at the start of this hand.\n";
                } else {
                    state = prev;
                    std::cout << "Undid to Version " << state->version_id << ".\n";
                }
                continue;
            }

            std::istringstream iss(line);
            size_t idx = 0;
            if (!(iss >> idx) || idx >= h0.size()) {
                std::cout << "Invalid input. Enter 0.." << (h0.size() > 0 ? h0.size() - 1 : 0)
                          << ", 'undo', or 'exit'.\n";
                continue;
            }

            Card chosen = h0[idx];
            if (!GameEngine::is_valid_play(chosen, h0, state->current_trick, active_trump)) {
                std::cout << "Illegal play (" << chosen.to_string() << "): must follow led suit if able.\n";
                continue;
            }

            try {
                state = PersistentStateEngine::play_card(state, 0, chosen);
            } catch (const std::exception& e) {
                std::cout << "Move rejected: " << e.what() << "\n";
            }
        }

        // Score the hand and check whether the bidder made or missed their contract
        CardSuit final_trump = state->trump.value_or(CardSuit::Diamonds);
        auto won_cards = collect_won_cards(state->history);
        HandPoints hp = GameEngine::score_hand(won_cards, final_trump);
        bool made_bid = (hp.points[bidder] >= bid_amount);

        match_scores = GameEngine::apply_bid_and_points(match_scores, state->bids, hp, bidder);

        std::cout << "\n--- Hand " << hand_num << " Summary (Trump: " << suit_name(final_trump) << ") ---\n";
        std::cout << "Points won -> You (P0): " << hp.points[0] << ", CPU (P1): " << hp.points[1] << "\n";
        if (made_bid) {
            std::cout << "Contract MADE! " << (bidder == 0 ? "You" : "CPU") << " needed " << bid_amount
                      << " and took " << hp.points[bidder] << ".\n";
        } else {
            std::cout << "SET! " << (bidder == 0 ? "You" : "CPU") << " needed " << bid_amount
                      << " but only took " << hp.points[bidder] << " (scores 0 this hand).\n";
        }
        std::cout << "Updated Match Score -> You (P0): " << match_scores[0]
                  << " | CPU (P1): " << match_scores[1] << "\n";

        // Bidder counts out first if both players cross WINNING_SCORE on the same hand
        int other = (bidder == 0) ? 1 : 0;
        if (match_scores[bidder] >= WINNING_SCORE || match_scores[other] >= WINNING_SCORE) {
            int match_winner = (match_scores[bidder] >= WINNING_SCORE) ? bidder : other;
            std::cout << "\n========================================\n";
            std::cout << (match_winner == 0 ? "YOU WIN THE MATCH! " : "CPU WINS THE MATCH! ");
            std::cout << "(Final: You " << match_scores[0] << " - CPU " << match_scores[1] << ")\n";
            std::cout << "========================================\n";
            return 0;
        }

        dealer = (dealer == 0) ? 1 : 0;
        ++hand_num;
    }

    return 0;
}

} // namespace

// Modes:
//   ./main          -> Interactive match vs CPU (first to 10 points)
//   ./main --bench  -> 10,000-hand PersistentStateEngine vs NaiveStateEngine benchmark
int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) == "--bench") {
        return run_benchmark();
    }
    return run_match();
}