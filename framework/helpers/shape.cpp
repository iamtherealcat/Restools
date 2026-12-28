#include "../headers/shape.hpp"
#include <cstdlib>

namespace rez {
namespace {
struct Reader {
    const char* s;
    void Skip() { while (*s == ' ' || *s == ',' || *s == '\n' || *s == '\t' || *s == '\r') s++; }
    bool Number() {
        Skip();
        return (*s >= '0' && *s <= '9') || *s == '-' || *s == '+' || *s == '.';
    }
    float Next() {
        Skip();
        // strtof would read "1-2" right but not "1.5.5" (two numbers in SVG): take the digits by hand
        const char* e = s;
        if (*e == '-' || *e == '+') e++;
        bool dot = false;
        while ((*e >= '0' && *e <= '9') || (*e == '.' && !dot)) dot |= *e++ == '.';
        if (*e == 'e' || *e == 'E') {
            e++;
            if (*e == '-' || *e == '+') e++;
            while (*e >= '0' && *e <= '9') e++;
        }
        const float v = float(std::atof(std::string(s, e).c_str()));
        s = e == s ? s + (*s != 0) : e;
        return v;
    }
    float Flag() { // the flags of an arc may stand without a space
        Skip();
        const float v = *s == '1';
        if (*s) s++;
        return v;
    }
};
void Cubic(std::vector<ImVec2>& out, ImVec2 a, ImVec2 b, ImVec2 c, ImVec2 d, float tolerance) {
    const float len = std::hypot(b.x - a.x, b.y - a.y) + std::hypot(c.x - b.x, c.y - b.y) + std::hypot(d.x - c.x, d.y - c.y);
    const int n = std::clamp(int(std::ceil(std::sqrt(len / std::max(tolerance, 1e-4f)) * .75f)), 2, 64);
    for (int i = 1; i <= n; i++) {
        const float t = float(i) / float(n), u = 1 - t, k0 = u * u * u, k1 = 3 * u * u * t, k2 = 3 * u * t * t, k3 = t * t * t;
        out.push_back({a.x * k0 + b.x * k1 + c.x * k2 + d.x * k3, a.y * k0 + b.y * k1 + c.y * k2 + d.y * k3});
    }
}
void Arc(std::vector<ImVec2>& out, ImVec2 a, float rx, float ry, float turn, bool large, bool sweep, ImVec2 b, float tolerance) {
    rx = std::abs(rx), ry = std::abs(ry);
    if (rx < 1e-6f || ry < 1e-6f) return out.push_back(b);
    const float phi = turn * pi / 180, cs = std::cos(phi), sn = std::sin(phi);
    const float dx = (a.x - b.x) / 2, dy = (a.y - b.y) / 2, x = cs * dx + sn * dy, y = cs * dy - sn * dx;
    const float grow = x * x / (rx * rx) + y * y / (ry * ry);
    if (grow > 1) rx *= std::sqrt(grow), ry *= std::sqrt(grow);
    const float den = rx * rx * y * y + ry * ry * x * x;
    const float k = (large == sweep ? -1.f : 1.f) * std::sqrt(std::max(0.f, (rx * rx * ry * ry - den) / std::max(den, 1e-9f)));
    const float cx = k * rx * y / ry, cy = -k * ry * x / rx;
    const float mx = cs * cx - sn * cy + (a.x + b.x) / 2, my = sn * cx + cs * cy + (a.y + b.y) / 2;
    const float t0 = std::atan2((y - cy) / ry, (x - cx) / rx);
    float t1 = std::atan2((-y - cy) / ry, (-x - cx) / rx) - t0;
    if (sweep && t1 < 0) t1 += 2 * pi;
    if (!sweep && t1 > 0) t1 -= 2 * pi;
    const int n = std::clamp(int(std::ceil(std::abs(t1) * std::sqrt(std::max(rx, ry) / std::max(tolerance, 1e-4f)) * .5f)), 2, 96);
    for (int i = 1; i <= n; i++) {
        const float t = t0 + t1 * float(i) / float(n), px = rx * std::cos(t), py = ry * std::sin(t);
        out.push_back(i == n ? b : ImVec2{mx + cs * px - sn * py, my + sn * px + cs * py});
    }
}
} // namespace

std::vector<Polyline> Flatten(const char* d, float tolerance) {
    std::vector<Polyline> out;
    Reader r{d};
    ImVec2 at{}, start{}, handle{};
    char cmd = 0, last = 0;
    auto line = [&]() -> std::vector<ImVec2>& {
        if (out.empty() || out.back().closed) out.push_back({{at}, false});
        return out.back().p;
    };
    while (true) {
        r.Skip();
        if (!*r.s) break;
        if (!r.Number()) cmd = *r.s++;
        else if (cmd == 'M') cmd = 'L';
        else if (cmd == 'm') cmd = 'l';
        const bool rel = cmd >= 'a';
        const ImVec2 o = rel ? at : ImVec2{};
        auto point = [&] {
            const float x = r.Next();
            return ImVec2{o.x + x, o.y + r.Next()};
        };
        const char c = rel ? char(cmd - 32) : cmd;
        switch (c) {
        case 'M': at = start = point(); out.push_back({{at}, false}); break;
        case 'L': { auto& p = line(); p.push_back(at = point()); break; }
        case 'H': { auto& p = line(); at.x = o.x + r.Next(); p.push_back(at); break; }
        case 'V': { auto& p = line(); at.y = o.y + r.Next(); p.push_back(at); break; }
        case 'C': case 'S': {
            auto& p = line();
            const ImVec2 b = c == 'C' ? point() : last == 'C' || last == 'S' ? ImVec2{2 * at.x - handle.x, 2 * at.y - handle.y} : at;
            const ImVec2 q = point(), e = point();
            Cubic(p, at, b, q, e, tolerance);
            handle = q, at = e;
            break; }
        case 'Q': case 'T': {
            auto& p = line();
            const ImVec2 q = c == 'Q' ? point() : last == 'Q' || last == 'T' ? ImVec2{2 * at.x - handle.x, 2 * at.y - handle.y} : at;
            const ImVec2 e = point();
            Cubic(p, at, lerp(at, q, 2 / 3.f), lerp(e, q, 2 / 3.f), e, tolerance);
            handle = q, at = e;
            break; }
        case 'A': {
            auto& p = line();
            const float rx = r.Next(), ry = r.Next(), turn = r.Next();
            const bool large = r.Flag() > 0, sweep = r.Flag() > 0;
            const ImVec2 e = point();
            Arc(p, at, rx, ry, turn, large, sweep, e, tolerance);
            at = e;
            break; }
        case 'Z': if (!out.empty()) out.back().closed = true; at = start; break;
        default: return out;            // not a path
        }
        last = c;
    }
    return out;
}

void Cover(const Shape& shape, float scale, float strokeScale, float ox, float oy, int w, int h, std::vector<float>& out) {
    out.assign(size_t(w) * h, 0);
    std::vector<float> part(out.size());
    for (const Part& q : shape.parts) {
        if (!q.d) break;
        auto lines = Flatten(q.d, .05f / std::max(scale, .01f));
        for (auto& l : lines) for (auto& p : l.p) p = {ox + p.x * scale, oy + p.y * scale};
        std::fill(part.begin(), part.end(), 0.f);
        if (q.stroke > 0) {
            const float r = std::max(q.stroke * scale * strokeScale / 2, .05f);
            std::vector<float> dist(part.size(), 1e9f);
            for (const auto& l : lines) {
                const size_t n = l.p.size();
                for (size_t i = 0; i < n && (i + 1 < n || l.closed || n == 1); i++) {
                    const ImVec2 a = l.p[i], b = l.p[(i + 1) % n];
                    const int x0 = std::max(0, int(std::floor(std::min(a.x, b.x) - r - 1))), x1 = std::min(w, int(std::ceil(std::max(a.x, b.x) + r + 1)));
                    const int y0 = std::max(0, int(std::floor(std::min(a.y, b.y) - r - 1))), y1 = std::min(h, int(std::ceil(std::max(a.y, b.y) + r + 1)));
                    const float dx = b.x - a.x, dy = b.y - a.y, len = dx * dx + dy * dy;
                    for (int y = y0; y < y1; y++)
                        for (int x = x0; x < x1; x++) {
                            const float px = float(x) + .5f - a.x, py = float(y) + .5f - a.y;
                            const float t = len > 0 ? unit((px * dx + py * dy) / len) : 0;
                            float& d = dist[size_t(y) * w + x];
                            d = std::min(d, std::hypot(px - t * dx, py - t * dy));
                        }
                }
            }
            for (size_t i = 0; i < part.size(); i++) part[i] = unit(r - dist[i] + .5f);
        } else {
            constexpr int rows = 16;    // scan lines per pixel; along a line the area is exact
            struct Cross { float x; int dir; };
            std::vector<Cross> cross;
            for (int y = 0; y < h * rows; y++) {
                const float sy = (float(y) + .5f) / rows;
                cross.clear();
                for (const auto& l : lines)
                    for (size_t i = 0, n = l.p.size(); i < n; i++) {
                        const ImVec2 a = l.p[i], b = l.p[(i + 1) % n];
                        if ((a.y <= sy) == (b.y <= sy)) continue;
                        cross.push_back({a.x + (b.x - a.x) * (sy - a.y) / (b.y - a.y), a.y < b.y ? 1 : -1});
                    }
                std::sort(cross.begin(), cross.end(), [](const Cross& a, const Cross& b) { return a.x < b.x; });
                int wind = 0;
                for (size_t i = 0; i + 1 < cross.size(); i++) {
                    wind += cross[i].dir;
                    if (q.evenOdd ? !(i % 2 == 0) : wind == 0) continue;
                    const float l = std::clamp(cross[i].x, 0.f, float(w)), e = std::clamp(cross[i + 1].x, 0.f, float(w));
                    for (int x = int(l); x < w && float(x) < e; x++)
                        part[size_t(y / rows) * w + x] += (std::min(e, float(x + 1)) - std::max(l, float(x))) / rows;
                }
            }
        }
        for (size_t i = 0; i < out.size(); i++) out[i] += (q.cut ? -out[i] : 1 - out[i]) * unit(part[i]) * q.alpha;
    }
}
} // namespace rez
