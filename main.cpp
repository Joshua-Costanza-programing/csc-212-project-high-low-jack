#include "card.h"
#include "PersistentState.h"
#include "GameEngine.h"

#include <array>
#include <iostream>
#include <vector>

namespace {
void print_hand(const std::string& label, PersistentHand hand) {
    std::cout << label << ": ";
    auto cards = PersistentStateEngine::hand_to_vector(hand);
    if (cards.empty()) {
        std::cout << "(empty)\n";
        return;
    }
    for (size_t i = 0; i < cards.size(); ++i) {
        std::cout << cards[i].to_string();
        if (i + 1 < cards.size()) {
            std::cout << " ";
        }
    }
    std::cout << "\n";
}
} // namespace

int main() {
    std::vector<Card> p0_cards = {
        {CardSuit::Diamonds, CardRank::Ace},
        {CardSuit::Diamonds, CardRank::King},
        {CardSuit::Clubs, CardRank::Seven}
    };

    std::vector<Card> p1_cards = {
        {CardSuit::Diamonds, CardRank::Two},
        {CardSuit::Diamonds, CardRank::Jack},
        {CardSuit::Hearts, CardRank::Ten}
    };

    GameStatePtr s0 = PersistentStateEngine::make_initial_state(p0_cards, p1_cards, 0);
    std::cout << "Version " << s0->version_id << " (initial)\n";
    print_hand("P0 hand", s0->hands[0]);
    print_hand("P1 hand", s0->hands[1]);

    // Player 0 bids 2
    GameStatePtr s1 = PersistentStateEngine::place_bid(s0, 0, 2);
    std::cout << "\nVersion " << s1->version_id << " (P0 bids " << s1->bids[0] << ")\n";

    // Trick 1: P0 leads King of Diamonds, P1 plays Two of Diamonds (Low trump)
    GameStatePtr s2 = PersistentStateEngine::play_card(s1, 0, {CardSuit::Diamonds, CardRank::King});
    GameStatePtr s3 = PersistentStateEngine::play_card(s2, 1, {CardSuit::Diamonds, CardRank::Two});
    std::cout << "After Trick 1 -> Version " << s3->version_id
              << ", next leader: P" << s3->trick_leader << "\n";

    // Test undo back one card play
    GameStatePtr undone = PersistentStateEngine::undo(s3);
    std::cout << "After undo -> Version " << undone->version_id
              << ", turn: P" << undone->current_turn << "\n";
    print_hand("P1 hand after undo", undone->hands[1]);

    // Score a sample set of won cards with Diamonds as trump
    std::array<std::vector<Card>, 2> won_cards{{
        {{CardSuit::Diamonds, CardRank::King}, {CardSuit::Clubs, CardRank::Seven}},
        {{CardSuit::Diamonds, CardRank::Two}, {CardSuit::Diamonds, CardRank::Jack}, {CardSuit::Hearts, CardRank::Ten}}
    }};

    HandPoints hp = GameEngine::score_hand(won_cards, CardSuit::Diamonds);
    auto final_scores = GameEngine::apply_bid_and_points(s3->scores, s3->bids, hp, 0);

    std::cout << "\nHand points -> P0: " << hp.points[0] << ", P1: " << hp.points[1] << "\n";
    std::cout << "Final scores -> P0: " << final_scores[0] << ", P1: " << final_scores[1] << "\n";

    return 0;
}