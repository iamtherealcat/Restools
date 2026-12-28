#pragma once
#include "../settings/state.hpp"
#include "space.hpp"
#include "canvas.hpp"

namespace rez { struct Gpu; struct FontSet; }

// What is drawn over the figure: the box around it, and on the sides of the box the bars, the name, the weapon and the
// grenades. Each of them can be dragged to another side; a click on a bar shows its styles.
namespace reztools {
class Overlay {
public:
    static bool Start(Gpu& gpu);
    static void Fonts(FontSet& f, int first);
    void Input(const Canvas& p, Esp& esp);                      // p: the pane
    void Draw(const Canvas& p, const Esp& esp, const View& view, const Matrix& place);      // place: how the figure stands
    bool Held() const { return held >= 0; }
    // "Compare": a line that is dragged over the pane, left of it nothing of the overlay is drawn
    void Compare(const Canvas& p, bool on);
    void Divider(const Canvas& p) const;
    float Split() const { return split; }

private:
    enum Part { Health, Armor, Weapon, Name, Grenades, parts };
    enum Side { Left, Top, Right, Bottom };
    struct Item {
        Box goal, shown;                    // the place it is on its way to, where it is drawn
        bool on = false, placed = false;
    };
    Item items[parts];
    Vec3 corners[8];                        // of the box around the figure as they are seen
    Box box;                                // the rectangle around them
    Box zones[4];                           // where a part can be dropped
    int held = -1;                          // the part under the pointer
    float gone = 0;                         // how far it was dragged
    float split = 0;                        // where the line of the comparison stands

    void Arrange(const Canvas& p, const Esp& esp);
    void Lines(const Canvas& p, const Esp& esp, bool fill) const;
    void Gauge(const Canvas& p, const Esp& esp, int part) const;
    void Words(const Canvas& p, const Esp& esp, int part) const;
    void Zones(const Canvas& p, int target) const;
};
} // namespace reztools
