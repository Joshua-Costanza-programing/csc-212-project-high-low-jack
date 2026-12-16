# csc-212-project-high-low-jack

A C++ High-Low-Jack card game project built with immutable persistent state (`PersistentState`), undo support, and structural sharing.

## How to Play
High-Low-Jack is a trick-taking card game where four points are up for grabs each hand: **High**, **Low**, **Jack**, and **Game**.

1. **Bidding & Calling Trump:** Players are dealt cards and bid up to 4 points based on the strength of their hand. The winning bidder names the trump suit (for example, *"save your spades"*).
2. **Discarding & Drawing:** Players keep cards matching the trump suit and discard non-trump cards (or keep select off-suit cards if chasing **Game**). Players with no trump cards can discard down to a set number of cards, and hands are filled to six cards.
3. **Trick Play:** The bidder leads the first trick with a card in the trump suit. Subsequent players must follow the led suit if able; if void in the led suit, any card may be played (including trump to cut/overtake). Higher rank in the led suit—or any trump over a non-trump—wins the trick, and the trick winner leads the next trick.

## Scoring & How to Win
Even without winning the bid, you can score points through smart card play and off-suit value:
- **High:** Awarded for the highest-ranked trump card played.
- **Low:** Awarded for the lowest-ranked trump card played (with **2** as the lowest rank and **Ace** as the highest).
- **Jack:** Awarded for the **Jack** of the trump suit.
- **Game:** Awarded to the player with the highest total card-point value from won tricks (`10` = 10 pts, `Ace` = 4, `King` = 3, `Queen` = 2, `Jack` = 1). Holding an off-suit `10` and face cards lets a non-bidder still score **Game** even if the bidder takes **High** and **Low** to make a 2-point bid.
- **Winning the Game:** Many tables play to **10 points** to win. Rather than playing "cutthroat" and dropping players deep into negative scores ("in the hole"), falling short of your bid means you miss out on scoring your bid (and forfeit those bid points) while the other player can still claim earned points like **Low** or **Game**.

## Game State Examples
- **2-Point Bid in Diamonds:** Players set a bid of 2 points in diamonds and discard non-keepers. The leader plays `King of Diamonds` and the opponent plays `7 of Diamonds`, so the leader takes the trick. Next, the leader plays `7 of Clubs` and the opponent cuts with `2 of Diamonds` winning the trick and locking in **Low** with the `2` of trump. The opponent leads `Queen of Diamonds`, the player plays a lower `5 of Diamonds` (so the opponent takes the trick), and then the opponent leads `Jack of Diamonds` which the player overtakes with `Ace of Diamonds`—picking up **High** and **Jack** to make their 2-point bid while the opponent still scores **Low**.
- **Single Trump & Chasing Game:** Suppose a bid is taken with spades as trump, and the other player only holds one spade (`5 of Spades`) plus one non-trump card before drawing up. When spades are led starting with `Ace of Spades`—that player has to follow suit with their `5 of Spades` and loses the trick. Once out of spades, they must play whatever cards remain while the opponent can run remaining trumps or lead off-suit cards like `5 of Diamonds`. If you hold a higher card in that led suit (such as a `10` or face card) and win the trick, those points count toward **Game** even if you didn't win the trump battle.

## Build & Run

Using the `Makefile`:
- **Build:** `make`
- **Speed benchmark (10,000 full 6-card hands + 12 undos each):** `make bench` (or `./main --bench`)
- **Interactive match (first to 10 points vs. CPU):** `make run` (or `./main`)
- **Clean compiled binary:** `make clean`

Direct compile command:
```bash
g++ -std=c++17 -O2 -Wall -Wextra -Werror main.cpp PersistentState.cpp gameState.cpp GameEngine.cpp -o main
