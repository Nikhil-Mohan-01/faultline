// parser-impl.cc   (Day 1)
// Turns tokens into an expression tree.
//
//  - One function per precedence level, loosest first.
//  - Tightest to loosest: ! then & then | then ->
//  - & and | group to the left, -> groups to the right.
//  - Stops after one complete formula. The Shell checks what comes next.

module parser;

// TODO: your definitions

