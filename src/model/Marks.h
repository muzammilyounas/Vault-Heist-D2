#pragma once

// Visual role of a vertex or an edge in an algorithm snapshot (Section 6.3). int constants: the course forbids enums.
// The renderer maps each one to a colour AND a second cue (outline, line style, label) so colour is never the only signal.
struct Mark {
    static constexpr int None = 0,        // unvisited / unused: neutral grey
                         Current = 1,     // current vertex or edge: gold
                         Frontier = 2,    // frontier / candidate: blue
                         Visited = 3,     // visited / processed: muted teal
                         Accepted = 4,    // accepted final path / MST edge: green
                         Rejected = 5,    // rejected / invalid choice: red
                         Selected = 6,    // chosen by the player: purple
                         GroupA = 7,      // two-colouring, group A
                         GroupB = 8,      // two-colouring, group B
                         Count = 9;
};
