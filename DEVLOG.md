# Dev Log

## 2026-12-31

### Idea: stronger AI heuristic

Try the heuristic from Kartik Kukreja's post:
https://kartikkukreja.wordpress.com/2013/03/30/heuristic-function-for-reversiothello/

**Why:** the current `MinimaxPlayer` only sums square weights under its own
discs. In a quick tournament it beat a random player 92% of the time and a
greedy "flip the most discs" player 91% of the time, but searching to depth 4
did no better than depth 2 (46% head to head), which points at the evaluation
function, not the search, as the bottleneck.

**What the post proposes:** a mix of components, each scaled to -100..100 as
`100 * (mine - theirs) / (mine + theirs)` (0 when both are 0):

- **Coin parity:** disc count difference
- **Mobility:** number of legal moves for each side
- **Corners captured:** corner count difference
- **Stability:** stable discs count +1, unstable -1, semi-stable 0 (the post
  doesn't say how to classify a disc)

Notes:

- The post doesn't give the weights for combining the components, or a
  square-weight table. Both are in the author's C++ code:
  https://github.com/kartikkukreja/blog-codes/blob/master/src/Heuristic%20Function%20for%20Reversi%20(Othello).cpp
- The components and weights come from the paper "An Analysis of Heuristics in
  Othello" (University of Washington). The author didn't tune them himself.
- In comments the author says his code uses "frontier" discs (next to an empty
  square) as a cheap stand-in for stability, and that his version "is not the
  only way (certainly not the best way)".
- No strength results are given, so measure it: rerun the tournament against
  the current heuristic before switching.

Related ideas from the same review: score win/loss at the end of the game
instead of square weights, and search to the end of the game in the last 10 to
12 moves.
