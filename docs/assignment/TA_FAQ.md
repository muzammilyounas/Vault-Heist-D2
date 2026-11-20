# TA clarifications (FAQ): Vault Heist project

> **Source:** pasted by the team from the TA's message ("answers to some of the most frequently
> asked questions"). These override any ambiguity in `ASSIGNMENT_SPEC.md`. Original wording kept.

1. **Use of std::string:** You are allowed to use `std::string` for text handling.
2. **Use of SFML utility types:** SFML types such as `sf::Vector2f`, `sf::Text`, `sf::Color` and
   `sf::Event` are permitted for GUI-related operations, rendering and event handling. However, you
   must have a proper understanding of their functionality and be able to explain their usage during
   the project evaluation.
3. **Height of a leaf node:** The height of a leaf node must be considered **1, not 0**. This is
   explicitly mentioned in the project PDF and must be followed consistently throughout the implementation.
4. **Use of standard libraries:** Standard C++ libraries such as `<cmath>` and `<cstdlib>` are
   allowed, and you may use their functions wherever required.
5. **Global variables and enums:** **Neither global variables nor enums are allowed.** The
   implementation must be designed without using either of them.
6. **Use of STL:** The Standard Template Library is **strictly prohibited**, including containers such
   as `std::vector`, `std::list`, `std::map`, `std::stack`, `std::queue`, etc. You must implement the
   required data structures and operations yourself. However, `std::string` is explicitly permitted
   as an exception, and SFML types such as `sf::Vector2f` are also allowed.

## Not addressed by the TA (open questions, ask before relying on them)
The code also uses `<fstream>`, `<iostream>`, `<stdexcept>` (exceptions), `<ctime>`, `<cstdio>`,
`<climits>`, `std::to_string` / `std::stoi` (part of `<string>`). The FAQ says "standard C++ libraries
**such as** `<cmath>` and `<cstdlib>`", which suggests non-container C libraries are fine, but it was
not stated explicitly. Be ready to justify them in the viva, or ask the TA.
