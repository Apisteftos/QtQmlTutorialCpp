// Color and theme test
//
// Checks the contrast math with known values, and checks that every theme
// can be read well. The second part is the reason why themes are data.

#include "common/core/test_support.hpp"
#include "core/color.hpp"
#include "core/themes.hpp"

#include <algorithm>
#include <cmath>
#include <set>
#include <string>

namespace {

bool near(double a, double b, double tolerance = 0.01)
{
    return std::abs(a - b) < tolerance;
}

}  // namespace

int main()
{
    // Reading colors.
    {
        const auto color = themes::parseHex("#1f5fbf");
        TUTORIAL_CHECK(color.has_value());
        TUTORIAL_CHECK(color->red == 0x1f && color->green == 0x5f && color->blue == 0xbf);
        TUTORIAL_CHECK(themes::parseHex("#FFFFFF").has_value());
        TUTORIAL_CHECK(!themes::parseHex("1f5fbf").has_value());
        TUTORIAL_CHECK(!themes::parseHex("#1f5fb").has_value());
        TUTORIAL_CHECK(!themes::parseHex("#1f5fbg").has_value());
        TUTORIAL_CHECK(!themes::parseHex("").has_value());
    }

    // Known values of the contrast ratio.
    {
        TUTORIAL_CHECK(near(themes::contrastRatio("#000000", "#ffffff"), 21.0));
        TUTORIAL_CHECK(near(themes::contrastRatio("#ffffff", "#000000"), 21.0));  // the order does not matter
        TUTORIAL_CHECK(near(themes::contrastRatio("#777777", "#777777"), 1.0));
        TUTORIAL_CHECK(near(themes::contrastRatio("#767676", "#ffffff"), 4.54));  // the well known gray on white
        TUTORIAL_CHECK(themes::contrastRatio("#nonsense", "#ffffff") == 0.0);
    }

    // The list of themes.
    const auto& all = themes::allThemes();
    TUTORIAL_CHECK(all.size() == 15);

    std::set<std::string> names;
    for (const themes::Theme& theme : all) {
        names.insert(theme.name);
    }
    TUTORIAL_CHECK(names.size() == all.size());  // every name is different
    for (const char* wanted : {"Light", "Dark", "Violet", "Green", "Dracula"}) {
        TUTORIAL_CHECK(names.contains(wanted));
    }

    for (const themes::Theme& theme : all) {
        // Every color is a valid color.
        for (const std::string& hex : {theme.background, theme.surface, theme.border, theme.text, theme.mutedText,
                                       theme.primary, theme.primaryText, theme.warning}) {
            if (!themes::parseHex(hex)) {
                std::println(stderr, "{}: '{}' is not a color", theme.name, hex);
            }
            TUTORIAL_CHECK(themes::parseHex(hex).has_value());
        }

        // Every pair that is used for text has enough contrast.
        const auto enough = [&](const char* what, const std::string& front, const std::string& back) {
            const double ratio = themes::contrastRatio(front, back);
            if (ratio < 4.5) {
                std::println(stderr, "{}: {} has a contrast of only {:.2f}", theme.name, what, ratio);
            }
            TUTORIAL_CHECK(ratio >= 4.5);
        };
        enough("text on background", theme.text, theme.background);
        enough("text on surface", theme.text, theme.surface);
        enough("muted text on background", theme.mutedText, theme.background);
        enough("muted text on surface", theme.mutedText, theme.surface);
        enough("text on primary", theme.primaryText, theme.primary);
        enough("warning on surface", theme.warning, theme.surface);
        enough("warning on background", theme.warning, theme.background);

        // A dark theme has a dark background, a light theme a light one.
        const double brightness = themes::luminance(*themes::parseHex(theme.background));
        TUTORIAL_CHECK(theme.dark == (brightness < 0.2));
    }

    return tutorial::testResult();
}
