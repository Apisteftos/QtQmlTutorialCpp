#pragma once

// The colors of every theme. Plain C++23, no Qt.
//
// A theme is data. It has a few named colors, and the user interface asks for
// them by name. Nothing else about the look is stored here.

#include <string>
#include <vector>

namespace themes {

struct Theme {
    std::string name;
    bool dark = false;
    std::string background;   // the window
    std::string surface;      // cards and input fields
    std::string border;
    std::string text;
    std::string mutedText;    // less important text
    std::string primary;      // buttons and the selected item
    std::string primaryText;  // the text on a primary color
    std::string warning;
};

// All themes, in the order of the list on the screen. The list never changes while the program runs.
const std::vector<Theme>& allThemes();

}  // namespace themes
