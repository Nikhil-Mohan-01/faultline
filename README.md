# Faultline

A command line tool that works out the exact probability of a security breach from an attack
tree, then tells you which single fix would lower it the most. Written in C++20 with no
libraries beyond the standard one.

![A Faultline session](docs/session.png)

In that session, someone gets in either by phishing a user who doesn't have MFA, or by using a VPN
bug on a flat network. That comes to a 4.94% chance of a breach. `rank` shows that stopping
phishing or guaranteeing MFA would each bring it down to 2%, while fixing the VPN bug only gets it
to 3%.

It isn't really specific to security. Anything you can write as independent events joined with
and/or/not will work.

## Running it

You need `make` and a recent GCC, since the code uses C++20 modules. I build it with GCC 16.2.

- **Windows:** [WinLibs](https://winlibs.com) for GCC, plus `make` and
  [Git for Windows](https://git-scm.com) in its default folder (the Makefile uses its shell)
- **Mac:** `brew install gcc` (Apple's `g++` is actually clang and won't work)

```
git clone https://github.com/Nikhil-Mohan-01/faultline.git
cd faultline
make
./faultline
```

To try the example above, paste this in:

```
event phish = 0.30
event mfa = 0.90
event vpn_bug = 0.05
event flat_network = 0.40
gate breach = (phish & !mfa) | (vpn_bug & flat_network)
prob breach
rank breach
```

You can also put commands in a file and run `./faultline < file`.

## Commands

| Command | What it does |
|---|---|
| `event NAME = P` | Add an event with probability P |
| `gate NAME = F` | Give a formula a name |
| `set NAME = P` | Change an event's probability |
| `prob F` | Exact probability of F |
| `prob F given G` | Probability of F if G happened |
| `rank F` | The best you can do by fixing each event, lowest risk first |
| `simulate F N` | Estimate from N random trials, with a 95% confidence interval |
| `equiv F , G` | Are two formulas logically the same? |
| `show F` | Print F with all its brackets |
| `size F` | Number of nodes in F's graph |
| `dot F` | Print F's graph in Graphviz format |
| `quit` | Exit |

Formulas use `!`, `&`, `|` and `->` (tightest to loosest), brackets, and `0` and `1`. A line
starting with `#` is a comment.

## How it works

The obvious approach is to multiply probabilities up the tree, but that breaks as soon as an event
shows up twice. Take `(a & b) | (a & c)` with everything at 0.5. Multiplying gives 0.4375, but the
right answer is 0.375, because both sides depend on `a`.

Faultline turns the formula into a binary decision diagram (BDD) instead. That's a graph where each
node asks "did this event happen?" and every path ends at true or false. Each event is asked about
at most once per path, so this is exact:

```
P(node) = p * P(high) + (1 - p) * P(low)
```

This is the graph for `breach`. Solid arrows mean the event happened, dashed arrows mean it didn't:

![Graph for breach](docs/graph.svg)

`dot breach` prints that graph as text. To get a picture, paste the output into any Graphviz viewer,
or put your commands in a file ending with `dot breach` (and no other questions) and run
`./faultline < file | dot -Tsvg > graph.svg` with [Graphviz](https://graphviz.org) installed.

The order the graph asks about events in can make a huge difference to its size, so Faultline tries
two: the order you declared them in, and the order they first show up in the formula. It keeps
whichever graph is smaller. Both get the same work limit, which only goes up if neither finishes, so
a terrible order gets dropped early.

Identical nodes are shared, which keeps the graph small. It also means two equivalent formulas
always end up as the same node, so `equiv` only has to compare two numbers.

The code in `src/` follows the same path as the input: `lexer`, `parser`, `expr` (the tree), `ordering`
and `bdd`, then `analyzer`.

## Testing

`make test` runs 29 sessions and compares the output to what it should be.

![Test results](docs/tests.png)

`make fuzz && ./fuzz` makes up 20,000 random formulas and checks each probability against
a full truth table. It also checks that formulas share a node only when they're equivalent, and
repeats everything with a random event order.

![Fuzzer output](docs/fuzz.png)

To check the fuzzer itself, I broke the node-building code in three different ways, and it caught
all three.

`simulate` is a separate check, because it never touches the BDD. Out of 1,000 runs on `breach`
with 10,000 trials each, 956 of the 95% intervals contained the exact answer.

## Speed

This is `make bench && ./bench` on an i5-10400F, using `(a1 & b1) | (a2 & b2) | ...`:

![Benchmark output](docs/bench.png)

Brute force doubles in work with every event added, so by 20 events the BDD is over 20,000 times
faster.

The second table shows what choosing the order does. Declaring all the `a`s and then all the `b`s is
a terrible order for this formula, and sticking to that order takes 2,046 nodes for 20 events.
Faultline gets it down to 20. For small formulas, trying two orders costs more time than it saves,
but that's a few thousandths of a millisecond.

## Limits

- Events have to be independent. If two share a cause, make that cause its own event.
- The answer is only as good as the probabilities you put in.
- It only tries two event orders. If both are bad, the graph can still get exponentially large.
  Finding the best order is NP-hard.
- Gates are expanded every time they're used, so long chains where each gate uses the last one
  twice get slow.
- The `simulate` interval isn't reliable when almost no trials succeed. With zero successes it
  just says `[0, 0]`.
- Formulas nested thousands of levels deep can overflow the stack.
