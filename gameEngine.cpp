#include "GameEngine.h"

namespace {
int rank_value(CardRank r) {
    return static_cast<int>(r);
}

bool has_suit(const std::vector<Card>& hand, CardSuit suit) {
    for (const auto& c : hand) {
        if (c.suit == suit) {
            return true;
        }
    }
    return false;
}

int card_game_points(CardRank r) {
    switch (r) {
        case CardRank::Ten:   return 10;
        case CardRank::Ace:   return 4;
        case CardRank::King:  return 3;
        case CardRank::Queen: return 2;
        case CardRank::Jack:  return 1;
        default:              return 0;
    }
}
} // namespace

bool GameEngine::is_valid_play(
    Card card,
    const std::vector<Card>& hand,
    const std::vector<Card>& current_trick,
    CardSuit trump
) {
    // Card must actually be in the player's hand
    bool in_hand = false;
    for (const auto& c : hand) {
        if (c == card) {
            in_hand = true;
            break;
        }
    }
    if (!in_hand) {
        return false;
    }

    // Leading a trick: any card in hand is valid
    if (current_trick.empty()) {
        return true;
    }

    CardSuit led_suit = current_trick.front().suit;

    // Following suit: must play led suit if holding it
    if (has_suit(hand, led_suit)) {
        return card.suit == led_suit;
    }

    // Void in led suit: any card (including trump) is legal
    (void)trump;
    return true;
}

int GameEngine::evaluate_trick_winner(
    const std::vector<Card>& trick,
    int leader,
    CardSuit trump
) {
    if (trick.empty()) {
        return leader;
    }

    CardSuit led_suit = trick.front().suit;
    int best_idx = 0;

    for (int i = 1; i < static_cast<int>(trick.size()); ++i) {
        const Card& best = trick[best_idx];
        const Card& curr = trick[i];

        bool best_is_trump = (best.suit == trump);
        bool curr_is_trump = (curr.suit == trump);

        if (curr_is_trump && !best_is_trump) {
            best_idx = i;
        } else if (curr_is_trump && best_is_trump) {
            if (rank_value(curr.rank) > rank_value(best.rank)) {
                best_idx = i;
            }
        } else if (!best_is_trump && curr.suit == led_suit && best.suit == led_suit) {
            if (rank_value(curr.rank) > rank_value(best.rank)) {
                best_idx = i;
            }
        }
    }

    return (leader + best_idx) % 2;
}

HandPoints GameEngine::score_hand(
    const std::array<std::vector<Card>, 2>& won_cards,
    CardSuit trump
) {
    HandPoints result{};

    int highest_trump_val = -1;
    int lowest_trump_val = 999;
    std::array<int, 2> game_totals{{0, 0}};

    for (int p = 0; p < 2; ++p) {
        for (const auto& c : won_cards[p]) {
            game_totals[p] += card_game_points(c.rank);

            if (c.suit == trump) {
                int val = rank_value(c.rank);
                if (val > highest_trump_val) {
                    highest_trump_val = val;
                    result.high_winner = p;
                }
                if (val < lowest_trump_val) {
                    lowest_trump_val = val;
                    result.low_winner = p;
                }
                if (c.rank == CardRank::Jack) {
                    result.jack_winner = p;
                }
            }
        }
    }

    if (result.high_winner != -1) {
        result.points[result.high_winner] += 1;
    }
    if (result.low_winner != -1) {
        result.points[result.low_winner] += 1;
    }
    if (result.jack_winner != -1) {
        result.points[result.jack_winner] += 1;
    }

    if (game_totals[0] > game_totals[1]) {
        result.game_winner = 0;
        result.points[0] += 1;
    } else if (game_totals[1] > game_totals[0]) {
        result.game_winner = 1;
        result.points[1] += 1;
    }

    return result;
}

std::array<int, 2> GameEngine::apply_bid_and_points(
    const std::array<int, 2>& current_scores,
    const std::array<int, 2>& bids,
    const HandPoints& hand_points,
    int bidder
) {
    std::array<int, 2> next = current_scores;
    int other = (bidder == 0) ? 1 : 0;

    if (hand_points.points[bidder] >= bids[bidder]) {
        next[0] += hand_points.points[0];
        next[1] += hand_points.points[1];
    } else {
        // Bidder got set: opponent scores the points earned this hand
        next[other] += (hand_points.points[0] + hand_points.points[1]);
    }

    return next;
}