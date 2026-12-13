#pragma once

#include "card.h"
#include <array>
#include <optional>
#include <vector>

struct NaiveTrickRecord {
    int leader = 0;
    int winner = 0;
    std::vector<Card> cards_played;
};

struct NaiveGameState {
    int version_id = 0;
    std::array<std::vector<Card>, 2> hands{};
    std::array<int, 2> bids{{0, 0}};
    std::array<int, 2> scores{{0, 0}};
    std::optional<CardSuit> trump = std::nullopt;
    int current_turn = 0;
    int trick_leader = 0;
    int trick_number = 1;
    std::vector<Card> current_trick{};
    std::vector<NaiveTrickRecord> history{};
};

class NaiveStateEngine {
public:
    static NaiveGameState make_initial_state(
        const std::vector<Card>& p0_cards,
        const std::vector<Card>& p1_cards,
        int starter = 0
    );

    static NaiveGameState place_bid(const NaiveGameState& prev, int player, int bid_amount);
    static NaiveGameState play_card(const NaiveGameState& prev, int player, Card card);
};