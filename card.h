#pragma once

#include <cstdint>
#include <string>

enum class CardSuit : uint8_t {
    Hearts = 0,
    Diamonds = 1,
    Clubs = 2,
    Spades = 3
};

enum class CardRank : uint8_t {
    Two = 2,
    Three = 3,
    Four = 4,
    Five = 5,
    Six = 6,
    Seven = 7,
    Eight = 8,
    Nine = 9,
    Ten = 10,
    Jack = 11,
    Queen = 12,
    King = 13,
    Ace = 14
};

using Suit = CardSuit;
using Rank = CardRank;

struct Card {
    CardSuit suit;
    CardRank rank;

    bool operator==(const Card& other) const {
        return suit == other.suit && rank == other.rank;
    }

    std::string to_string() const {
        std::string r;
        switch (rank) {
            case CardRank::Jack:  r = "J"; break;
            case CardRank::Queen: r = "Q"; break;
            case CardRank::King:  r = "K"; break;
            case CardRank::Ace:   r = "A"; break;
            default:              r = std::to_string(static_cast<int>(rank)); break;
        }

        std::string s;
        switch (suit) {
            case CardSuit::Clubs:    s = "C"; break;
            case CardSuit::Diamonds: s = "D"; break;
            case CardSuit::Hearts:   s = "H"; break;
            case CardSuit::Spades:   s = "S"; break;
        }

        return r + s;
    }
};