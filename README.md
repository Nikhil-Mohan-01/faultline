# Faultline

Faultline computes the exact probability of a security breach (or any other failure) from an
attack tree, and ranks which single fix would lower it the most. It is for anyone who has to
decide what to fix first.

## Example
Describe what can go wrong as events with probabilities, and combine them with logic:

    event phish = 0.30
    event mfa = 0.90
    event vpn_bug = 0.05
    event flat_network = 0.40
    gate breach = (phish & !mfa) | (vpn_bug & flat_network)

Then ask questions. Lines starting with `>` are typed, the rest is output:

    > prob breach
    0.049400
    > prob phish given breach
    0.716599
    > rank breach
    phish impossible 0.020000
    mfa certain 0.020000
    vpn_bug impossible 0.030000
    flat_network impossible 0.030000
    > simulate breach 100000
    0.0494 [0.0480, 0.0507]

So a breach has a 4.94% chance, and stopping phishing or guaranteeing MFA would each cut it to 2%.

## Commands

| Command | What it does |
|---|---|
| `event NAME = P` | Declare an independent event with probability P |
| `gate NAME = F` | Name a formula |
| `set NAME = P` | Change the probability of an event |
| `show F` | Print the formula with full brackets |
| `equiv F , G` | Are the two formulas logically equivalent? |
| `size F` | Number of BDD nodes |
| `prob F` | Exact probability |
| `prob F given G` | Conditional probability |
| `rank F` | Best improvement available from each event, lowest risk first |
| `simulate F N` | Estimate from N random trials, with a 95% confidence interval |
| `quit` | Stop (so does end of file) |

Formulas use `!`, `&`, `|` and `->`, from tightest to loosest, plus brackets and the constants
`0` and `1`. Lines starting with `#` are comments.

## Build and run
Needs GCC with C++20 modules. On a Mac: `brew install gcc`.

    make                  # build
    make run              # build and start ./faultline
    make test             # run every test
    make test DAY=day1    # run one day's tests
    make fuzz && ./fuzz   # random tester
    make bench && ./bench # benchmark
    make lexer            # just check that one part compiles
    make clean

## How it works

    text -> tokens -> tree -> BDD -> probability

1. The **Lexer** splits a line into tokens.
2. The **Parser** turns tokens into an expression tree, with one function per precedence level.
3. The tree builds a **binary decision diagram** (BDD): a graph that asks about one event at a
   time and ends at 0 or 1. Identical nodes are shared and pointless questions are dropped, so
   equivalent formulas always end up as the same node.
4. The **Analyzer** walks the graph using the law of total probability:
   `P(node) = p * P(high) + (1 - p) * P(low)`.

Multiplying probabilities up the tree would be simpler, but it is wrong when an event appears
twice. In `(a & b) | (a & c)` with every probability 0.5, it gives 0.4375. The right answer is
0.375, because both sides depend on `a`.

Probabilities are stored separately from the graph, so `set` never changes the graph.

## How I know it is correct
- `./fuzz` makes random formulas with up to 10 events and compares each BDD probability with a
  sum over the whole truth table, to within 1e-9. It also checks that two formulas share a node
  exactly when their truth tables match. The default run checks 20,000 formulas.
- Breaking the node-building code on purpose in three different ways made the fuzzer fail each
  time.
- `simulate` evaluates the expression tree and never uses the BDD. In 1,000 simulations of
  `breach` with 10,000 trials each, 956 of the 95% confidence intervals contained the exact answer.
- 22 example sessions in `tests/` are compared with their exact expected output.

## Performance
Measured with `./bench` on an Intel i5-10400F, for `(a1 & b1) | (a2 & b2) | ...`. BDD times cover
building the graph from nothing and reading off the probability.

| Events | BDD | Brute force | Speedup |
|---|---|---|---|
| 8 | 0.005 ms | 0.06 ms | 12x |
| 12 | 0.009 ms | 1.5 ms | 158x |
| 16 | 0.016 ms | 32 ms | 2,034x |
| 20 | 0.027 ms | 671 ms | 24,697x |

The order in which events are declared matters a lot. Declaring each pair together
(`a1 b1 a2 b2 ...`) keeps the graph small. Splitting the pairs up (`a1 a2 ... b1 b2 ...`) makes it
grow exponentially:

| Events | Nodes, pairs together | Nodes, pairs split | Time, together | Time, split |
|---|---|---|---|---|
| 8 | 8 | 30 | 0.005 ms | 0.02 ms |
| 12 | 12 | 126 | 0.010 ms | 0.14 ms |
| 16 | 16 | 510 | 0.016 ms | 0.52 ms |
| 20 | 20 | 2,046 | 0.027 ms | 2.1 ms |

## Limits
- Events are assumed to be independent. If two share a cause, model that cause as its own event.
- The inputs are estimates, so the answer is only as good as they are, however many decimals it has.
- Events are ordered as declared, and a bad order can make the graph exponentially large. Finding
  the best order is a hard problem, and Faultline does not try.
- A gate is expanded every time its name is used, so long chains of gates that each use the
  previous one twice are slow.
- The confidence interval is unreliable when very few trials succeed (or fail). With no successes
  it is `[0, 0]`.
- Formulas nested thousands of levels deep can overflow the stack.
