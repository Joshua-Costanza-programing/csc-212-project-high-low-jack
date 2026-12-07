#pragma once

#include "card.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

struct HandNode {
    Card card;
    std::shared_ptr<const HandNode> next;

    HandNode(Card c, std::shared_ptr<const HandNode> n = nullptr)
        : card(c), next(std::move(n)) {}
};

using PersistentHand = std::shared_ptr<const HandNode>;

struct TrickRecord {
    int leader = 0;
    int winner = 0;
    std::vector<Card> cards_played;
};

struct TrickHistoryNode {
    TrickRecord record;
    std::shared_ptr<const TrickHistoryNode> next;

    TrickHistoryNode(TrickRecord rec, std::shared_ptr<const TrickHistoryNode> n = nullptr)
        : record(std::move(rec)), next(std::move(n)) {}
};

using PersistentTrickHistory = std::shared_ptr<const TrickHistoryNode>;

struct GameStateNode {
    int version_id = 0;
    std::shared_ptr<const GameStateNode> parent = nullptr;

    std::array<PersistentHand, 2> hands{}; // 2-player scoped version (0 = Human, 1 = AI)
    std::array<int, 2> bids{{0, 0}};
    std::array<int, 2> scores{{0, 0}};

    std::optional<Suit> trump = std::nullopt;
    int current_turn = 0;      // 0 or 1
    int trick_leader = 0;      // 0 or 1
    int trick_number = 1;      // 1..6
    std::vector<Card> current_trick{};
    PersistentTrickHistory history = nullptr;
};

using GameStatePtr = std::shared_ptr<const GameStateNode>;

class PersistentStateEngine {
public:
    // Persistent hand operations (never mutate existing hands)
    static PersistentHand prepend_card(PersistentHand hand, Card card);
    static std::optional<PersistentHand> remove_card(PersistentHand hand, Card target);
    static std::vector<Card> hand_to_vector(PersistentHand hand);
    static int hand_size(PersistentHand hand);

    // Create initial state and derive new immutable states
    static GameStatePtr make_initial_state(
        const std::vector<Card>& p0_cards,
        const std::vector<Card>& p1_cards,
        int starter = 0
    );

    static GameStatePtr place_bid(const GameStatePtr& prev, int player, int bid_amount);
    static GameStatePtr play_card(const GameStatePtr& prev, int player, Card card);
    static GameStatePtr undo(const GameStatePtr& current);
};