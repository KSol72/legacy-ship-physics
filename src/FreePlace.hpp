#pragma once

#include <vector>

// Finding a free place on the screen. Only numbers, so it can be tested without the game.
namespace place {
    struct Box {
        float left, bottom, right, top;
    };

    // Moves the box up until it covers none of the others, and returns its new lower edge. If that
    // is only possible above the limit, it stays where it is.
    inline float findFreeHeight(Box box, std::vector<Box> const& others, float gap, float limit) {
        float const start = box.bottom;
        float const height = box.top - box.bottom;

        // Starts over after every move, because the new place can be covered by one that was already
        // checked. It ends, because the box only ever goes up.
        for (bool moved = true; moved;) {
            moved = false;
            for (auto const& other : others) {
                bool const beside = other.right <= box.left || other.left >= box.right;
                bool const aboveOrBelow = other.top <= box.bottom || other.bottom >= box.top;
                if (beside || aboveOrBelow) continue;

                box.bottom = other.top + gap;
                box.top = box.bottom + height;
                if (box.top > limit) return start;
                moved = true;
            }
        }
        return box.bottom;
    }
}
