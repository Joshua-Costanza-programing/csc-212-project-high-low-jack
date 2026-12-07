#pragma once
#include <iostream>
#include <string>
#include <stdint.h>
enum Class Suite: uint8_t {
    club = 0;
    spades = 1;
    dimonds = 2;
    hearts = 3;
};

enum Class Rank: uint8_t {
    two = 2;
    three = 3;
    four = 4;
    five = 5;
    six = 6;
    seven = 7;
    eight = 8;
    nine = 9; 
    ten = 10;
    jack = 11;
    queen = 12;
    king = 13;
    ace = 14;
};

struct Card {
    Suite suite;
    Rank rank;
}