#pragma once

#include <string>

#include <cstdint>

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

struct Card {
    CardSuit suit;
    CardRank rank;

    bool operator==(const Card& other) const {
        return suit == other.suit && rank == other.rank;
    }


std::string to_string() const {
        std::string r;
        switch (rank) {
            case Rank::Jack: r = "J"; 
            break;

            case Rank::Queen: r = "Q"; 
            break;
            
            case Rank::King: r = "K";
             break;

            case Rank::Ace: r = "A"; 
            break;
            default: r = std::to_string(static_cast<int>(rank)); break;
        }
        return r;
    
    switch (suit) {
            case Suit::Clubs: s = "C"; 
            break;

            case Suit::Diamonds: s = "D"; 
            break;

            case Suit::Hearts: s = "H"; 
            break;

            case Suit::Spades: s = "S";
             break;
        }
        return r + s;
    }
};
