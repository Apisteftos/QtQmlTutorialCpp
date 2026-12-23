#include "core/themes.hpp"

namespace themes {

// These colors were chosen for this tutorial. Themes with the name of a well known
// color scheme only follow its mood: dark violet, a blue-gray, a warm dark, and so on.
const std::vector<Theme>& allThemes()
{
    static const std::vector<Theme> list = {
        {"Light", false, "#f4f6f8", "#ffffff", "#c9d1d9", "#1c2733", "#4a5868", "#1f5fbf", "#ffffff", "#b3261e"},
        {"Dark", true, "#14181d", "#1e242b", "#3a444f", "#e6edf3", "#a7b4c2", "#4c8dff", "#0b1220", "#ff7b72"},
        {"Violet", false, "#f3effb", "#ffffff", "#cfc3e8", "#2a1b4d", "#5a4a7e", "#6a3fc8", "#ffffff", "#b3261e"},
        {"Green", false, "#eef6f0", "#ffffff", "#bcd6c4", "#14301f", "#3f5d4a", "#1f7a3d", "#ffffff", "#a8321f"},
        {"Dracula", true, "#282a36", "#343746", "#50536a", "#f2f2f2", "#b8bcd4", "#bd93f9", "#1e1f29", "#ff8080"},
        {"Nord", true, "#2e3440", "#3b4252", "#566074", "#eceff4", "#c0c8d6", "#88c0d0", "#1f2630", "#ff8f8f"},
        {"Solarized Light", false, "#fdf6e3", "#fffaf0", "#d8ceb0", "#073642", "#4f6a70", "#1d6fa5", "#ffffff", "#b22222"},
        {"Solarized Dark", true, "#002b36", "#073642", "#1f5563", "#eee8d5", "#a9b8b5", "#2aa198", "#00212a", "#ff7b6b"},
        {"Monokai", true, "#272822", "#34352d", "#55574a", "#f8f8f2", "#c1c2b0", "#a6e22e", "#1b1c17", "#ff7aa8"},
        {"Ocean", false, "#e8f3f8", "#ffffff", "#b5d3e0", "#0d2b3a", "#3f6275", "#0b6e99", "#ffffff", "#b3261e"},
        {"Sunset", false, "#fff1e8", "#fffaf6", "#f0c9b0", "#3b1d12", "#7a4b38", "#c4501b", "#ffffff", "#9b1c1c"},
        {"Rose", false, "#fdeef3", "#ffffff", "#efc3d3", "#3d1626", "#7a3d55", "#c2185b", "#ffffff", "#8e1b1b"},
        {"Amber", true, "#1f1a12", "#2b2418", "#5a4a2a", "#fbefd5", "#d1bf99", "#ffb300", "#231a00", "#ff8a65"},
        {"Mint", false, "#eafaf4", "#ffffff", "#b3e3d0", "#0f3326", "#3d6b58", "#11806a", "#ffffff", "#b3261e"},
        {"High contrast", true, "#000000", "#000000", "#ffffff", "#ffffff", "#e0e0e0", "#ffff00", "#000000", "#ff6666"},
    };
    return list;
}

}  // namespace themes
