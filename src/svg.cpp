// | Gráficos SVG puros (sem dependências externas).
#include "svg.h"

#include <algorithm>
#include <cmath>
#include <sstream>

#include "json.h"

namespace ara323 {

namespace {

const std::string kBg = "#1b1829";
const std::string kGrid = "#2b2542";
const std::string kAxis = "#6b5f80";
const std::string kText = "#c9a9e9";
const std::string kGreen = "#00c853";
const std::string kPurple = "#7c4dff";
const std::string kCyan = "#00e5ff";

// Formata uma coordenada com uma casa decimal.
std::string f1(double x) {
    double r = std::round(x * 10.0) / 10.0;
    if (r == std::round(r)) {
        return std::to_string(static_cast<long long>(std::llround(r)));
    }
    std::ostringstream oss;
    oss << r;
    return oss.str();
}

std::string svgWrap(int w, int h, const std::string& inner) {
    return "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" +
           std::to_string(w) + "\" height=\"" + std::to_string(h) +
           "\" viewBox=\"0 0 " + std::to_string(w) + " " +
           std::to_string(h) +
           "\" role=\"img\" aria-label=\"Grafico\">" +
           "<rect width=\"100%\" height=\"100%\" fill=\"" + kBg + "\"/>" +
           inner + "</svg>";
}

double scaleTo(double vmin, double vmax, double pmin, double pmax,
               double v) {
    if (vmax == vmin) return (pmin + pmax) / 2.0;
    return pmin + (v - vmin) / (vmax - vmin) * (pmax - pmin);
}

std::string gridLines(int w, int h, double ml, double mr, double mt,
                      double mb) {
    std::string g;
    for (int i = 0; i <= 4; ++i) {
        double x = ml + (w - ml - mr) * i / 4.0;
        g += "<line x1=\"" + f1(x) + "\" y1=\"" + f1(mt) + "\" x2=\"" +
             f1(x) + "\" y2=\"" + f1(h - mb) + "\" stroke=\"" + kGrid +
             "\" stroke-width=\"1\"/>";
        double y = mt + (h - mt - mb) * i / 4.0;
        g += "<line x1=\"" + f1(ml) + "\" y1=\"" + f1(y) + "\" x2=\"" +
             f1(w - mr) + "\" y2=\"" + f1(y) + "\" stroke=\"" + kGrid +
             "\" stroke-width=\"1\"/>";
    }
    return g;
}

std::string axes(int w, int h, double ml, double mr, double mt,
                 double mb) {
    return "<line x1=\"" + f1(ml) + "\" y1=\"" + f1(h - mb) +
           "\" x2=\"" + f1(w - mr) + "\" y2=\"" + f1(h - mb) +
           "\" stroke=\"" + kAxis + "\" stroke-width=\"1.5\"/>" +
           "<line x1=\"" + f1(ml) + "\" y1=\"" + f1(mt) + "\" x2=\"" +
           f1(ml) + "\" y2=\"" + f1(h - mb) + "\" stroke=\"" + kAxis +
           "\" stroke-width=\"1.5\"/>";
}

std::string textAt(double x, double y, const std::string& s,
                   const std::string& anchor = "middle") {
    return "<text x=\"" + f1(x) + "\" y=\"" + f1(y) + "\" fill=\"" +
           kText +
           "\" font-family=\"Arial\" font-size=\"13\" text-anchor=\"" +
           anchor + "\">" + s + "</text>";
}

std::string polyline(const std::vector<std::pair<double, double>>& pts,
                     const std::string& color, double width) {
    std::string p = "<polyline fill=\"none\" stroke=\"" + color +
                    "\" stroke-width=\"" + f1(width) + "\" points=\"";
    for (size_t i = 0; i < pts.size(); ++i) {
        if (i > 0) p += " ";
        p += f1(pts[i].first) + "," + f1(pts[i].second);
    }
    return p + "\"/>";
}

}  // namespace

std::string plotWaveform(const Signal& x, double fs) {
    const int w = 640, h = 360;
    const double ml = 56, mr = 20, mt = 20, mb = 36;
    if (x.empty()) return svgWrap(w, h, "");
    double tmin = 0.0;
    double tmax = static_cast<double>(x.size() - 1) / fs;
    double vmin = *std::min_element(x.begin(), x.end());
    double vmax = *std::max_element(x.begin(), x.end());
    double pad = (vmax == vmin) ? 1.0 : (vmax - vmin) * 0.1;
    vmin -= pad;
    vmax += pad;
    auto px = [&](double t) {
        return scaleTo(tmin, tmax, ml, w - mr, t);
    };
    auto py = [&](double v) {
        return scaleTo(vmin, vmax, h - mb, mt, v);
    };
    std::vector<std::pair<double, double>> pts;
    for (size_t i = 0; i < x.size(); ++i) {
        pts.push_back({px(static_cast<double>(i) / fs), py(x[i])});
    }
    std::string inner = gridLines(w, h, ml, mr, mt, mb) +
                        axes(w, h, ml, mr, mt, mb) +
                        polyline(pts, kGreen, 2.5) +
                        textAt(w / 2.0, h - 8, "tempo t (s)") +
                        textAt(ml - 8, mt, fmtNum(vmax), "end") +
                        textAt(ml - 8, h - mb, fmtNum(vmin), "end") +
                        textAt(px(tmin), h - mb + 18, fmtNum(tmin)) +
                        textAt(px(tmax), h - mb + 18, fmtNum(tmax));
    return svgWrap(w, h, inner);
}

std::string plotSpectrum(const std::vector<double>& freqs,
                         const std::vector<double>& mags) {
    const int w = 640, h = 360;
    const double ml = 56, mr = 20, mt = 20, mb = 36;
    if (freqs.empty() || mags.empty()) return svgWrap(w, h, "");
    double fmax = *std::max_element(freqs.begin(), freqs.end());
    double mmax = *std::max_element(mags.begin(), mags.end());
    if (mmax <= 0.0) mmax = 1.0;
    auto px = [&](double f) {
        return scaleTo(0.0, fmax, ml, w - mr, f);
    };
    auto py = [&](double m) {
        return scaleTo(0.0, mmax * 1.1, h - mb, mt, m);
    };
    std::string stems;
    std::vector<std::pair<double, double>> tops;
    for (size_t i = 0; i < freqs.size(); ++i) {
        double x = px(freqs[i]);
        stems += "<line x1=\"" + f1(x) + "\" y1=\"" + f1(h - mb) +
                 "\" x2=\"" + f1(x) + "\" y2=\"" + f1(py(mags[i])) +
                 "\" stroke=\"" + kPurple + "\" stroke-width=\"3\"/>";
        tops.push_back({x, py(mags[i])});
    }
    std::string inner = gridLines(w, h, ml, mr, mt, mb) +
                        axes(w, h, ml, mr, mt, mb) + stems +
                        polyline(tops, kCyan, 1.5) +
                        textAt(w / 2.0, h - 8, "frequência (Hz)") +
                        textAt(ml - 8, mt, fmtNum(mmax), "end") +
                        textAt(px(0.0), h - mb + 18, "0") +
                        textAt(px(fmax), h - mb + 18, fmtNum(fmax));
    return svgWrap(w, h, inner);
}

std::string plotSeries(Wave w, const std::vector<int>& harmonics) {
    const int wid = 640, h = 440;
    const double ml = 56, mr = 20, mt = 20, mb = 36;
    const double kPi = std::acos(-1.0);
    const std::vector<std::string> colors = {kGreen, kPurple, kCyan,
                                             "#ff8a65", "#ffd54f"};
    // Onda exata (cinza) + somas parciais coloridas.
    std::vector<std::pair<double, double>> exact;
    for (int i = 0; i <= 200; ++i) {
        double t = -kPi + 2.0 * kPi * i / 200.0;
        exact.push_back(
            {scaleTo(-kPi, kPi, ml, wid - mr, t),
             scaleTo(-1.3, 1.3, h - mb, mt, waveValue(w, t))});
    }
    std::string inner = gridLines(wid, h, ml, mr, mt, mb) +
                        axes(wid, h, ml, mr, mt, mb) +
                        polyline(exact, kAxis, 1.5);
    for (size_t hidx = 0; hidx < harmonics.size(); ++hidx) {
        std::vector<std::pair<double, double>> pts;
        for (int i = 0; i <= 200; ++i) {
            double t = -kPi + 2.0 * kPi * i / 200.0;
            pts.push_back(
                {scaleTo(-kPi, kPi, ml, wid - mr, t),
                 scaleTo(-1.3, 1.3, h - mb, mt,
                         partialSum(w, harmonics[hidx], t))});
        }
        inner += polyline(pts, colors[hidx % colors.size()], 2.5);
        inner += "<text x=\"" + f1(wid - mr) + "\" y=\"" +
                 f1(mt + 16 + 18 * static_cast<double>(hidx)) +
                 "\" fill=\"" + colors[hidx % colors.size()] +
                 "\" font-family=\"Arial\" font-size=\"13\" "
                 "text-anchor=\"end\">N = " +
                 std::to_string(harmonics[hidx]) + "</text>";
    }
    inner += textAt(wid / 2.0, h - 8, "t (rad)") +
             textAt(ml - 8, mt, "1.3", "end") +
             textAt(ml - 8, h - mb, "-1.3", "end");
    return svgWrap(wid, h, inner);
}

}  // namespace ara323
