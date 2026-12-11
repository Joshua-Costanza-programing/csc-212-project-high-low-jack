#pragma once

#include "card.h"
#include "PersistentState.h"
#include <array>
#include <vector>

struct HandPoints {
    std::array<int, 2> points{{0, 0}}; // Points earned this hand by player 0 and player 1
    int high_winner = -1;
    int low_winner = -1;
    int jack_winner = -1;
    int game_winner = -1;
};

class GameEngine {
public:
    // Checks whether `card` is legal given `hand`, `current_trick` (first card sets led suit), and `trump`
    static bool is_valid_play(
        Card card,
        const std::vector<Card>& hand,
        const std::vector<Card>& current_trick,
        CardSuit trump
    );

    // Returns the index (0 or 1) of the player who wins a 2-card trick
    // `leader` is the player (0 or 1) who played `trick[0]`
    static int evaluate_trick_winner(
        const std::vector<Card>& trick,
        int leader,
        CardSuit trump
    );

    // Scores High, Low, Jack, and Game from the cards won by each player across the hand
    static HandPoints score_hand(
        const std::array<std::vector<Card>, 2>& won_cards,
        CardSuit trump
    );

    // Applies High-Low-Jack bid/set rules onto a state's `scores` array
    // If bid is met: bidder gets points earned; if set (missed bid): opponent gets points earned
    static std::array<int, 2> apply_bid_and_points(
        const std::array<int, 2>& current_scores,
        const std::array<int, 2>& bids,
        const HandPoints& hand_points,
        int bidder
    );
};