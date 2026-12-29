# Faultline

TODO (Day 5): one sentence on what this does and who would use it.

## Example
TODO: a short session, copied from a real run.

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
TODO: text -> tokens -> tree -> BDD -> probability, in your own words.

## How I know it is correct
TODO: number of random formulas checked, and against what.

## Performance
TODO: your benchmark numbers, including a bad variable order.

## Limits
TODO: independent events, estimated inputs, variable order.
