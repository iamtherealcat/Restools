#pragma once
#include "pages.hpp"
#include "preview.hpp"

namespace reztools {
class Menu {
public:
    void Draw(const Canvas& stage, bool played);            // units of the stage: pixels at 100 % display scale
    void Command(const std::vector<std::string>& words);    // "cmd" lines of a script
    float Scale() const;                                    // units of the stage per unit of the window
    State state;
    Preview preview;
    Box window{292.45f, 104.35f, 1142.7f, 689.3f};          // on the stage: the place it has in the reference

private:
    struct View {                                           // what stands beside the sidebar
        int page = EspPage;
        bool skins = false;
        Mode mode = Mode::Player;
        bool operator==(const View&) const = default;
    };
    enum Change { Cut, Under, Cross };                      // the old view: goes at once; fades below the new one; both change into each other
    std::vector<Page> pages;
    int built = -1;                                         // `state.resets` the pages were made with
    View now, before;
    Change change = Cut;
    float since = 9;                                        // seconds since the view changed
    std::string search;
    bool searching = false;                                 // the field takes the keys
    std::optional<float> scroll[3];                         // left, right, weapon: what a script sets for one frame
    float weaponH = 0;
    bool placed = false;
    int restarts = 0;
    float opened = 9;                                       // seconds since the window opened, below 0: it closes and waits

    void Follow(float dt);
    void Place(const Canvas& stage);
    LayerStyle Opening() const;
    void Ground(const Canvas& c);
    void Sidebar(const Canvas& c);
    void SearchField(const Canvas& c);
    void Content(const Canvas& c, const View& v);
    void Beside(const Canvas& c, const View& v);            // the column next to the preview
};
} // namespace reztools
