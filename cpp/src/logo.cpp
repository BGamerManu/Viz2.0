// Port of Logo.lua
//The logo in the BBC boxes can be replaced by an SVG picked in VizHelper (it arrives as a PNG, VizHelper draws the SVG)
//and the BREAKING graphics can have an accent colour of their own. Both come with Set-Branding.
#include <algorithm>
#include <cstdio>

#include "viz.hpp"

//null = the BBC logo
std::shared_ptr<CustomLogoT> CustomLogo;

//unset = the red of the branding as it always was
std::optional<std::array<double, 3>> BreakingColor;

//Colour table of the BREAKING graphics with the given alpha; default is the colour used when nothing is set
Col BreakingCol(double a, const std::array<double, 3>& fallback) {
    const std::array<double, 3> c = BreakingColor ? *BreakingColor : fallback;
    return rgba(c[0], c[1], c[2], a);
}

Col BreakingCol(double a) { return BreakingCol(a, {184.0 / 255, 0, 0}); }

//mode: "original" (colours of the SVG), "colour" (one colour, col) or "auto" (black or white, whichever reads on the box)
void SetBrandLogo(const Value& png, const Value& mode, const Value& col) {
    if (png.isNil() || (png.isString() && png.str().empty())) {
        CustomLogo.reset();
        return;
    }

    // anything else in mode/col made the Lua fail when drawing: unknown mode draws as "colour", bad colour as white
    const std::string newMode = !mode.truthy() ? "auto" : mode.str("colour");
    std::array<double, 3> newCol{1, 1, 1};
    if (col.at(1).isNumber() && col.at(2).isNumber() && col.at(3).isNumber())
        newCol = {col.at(1).num(), col.at(2).num(), col.at(3).num()};

    if (CustomLogo && png.isString() && CustomLogo->png == png.str()) {
        CustomLogo->mode = newMode;
        CustomLogo->col = newCol;
        return;
    }

    bb::ImageData data;
    if (!png.isString() || !data.load(png.str())) {
        std::printf("Custom logo not loaded\n");
        CustomLogo.reset();
        return;
    }

    bb::ImageData mask = data;
    for (size_t i = 0; i + 3 < mask.px.size(); i += 4) mask.px[i] = mask.px[i + 1] = mask.px[i + 2] = 255;
    ImagePtr color = gfx::newImage(data, true), maskImage = gfx::newImage(mask, true);
    if (!color || !maskImage) {
        CustomLogo.reset();
        return;
    }

    CustomLogo = std::make_shared<CustomLogoT>(CustomLogoT{png.str(), color, maskImage, newMode, newCol});

    //The titles are BBC graphics: they do not go with another logo
    if (TitleLogo.Showing) HideTitleLogo();
}

//Draws the custom logo inside the x, y, w, h slot of the BBC logo; boxCol is the colour behind it (for "auto")
void DrawCustomLogo(double x, double y, double w, double h, const Col& boxCol) {
    if (!CustomLogo) return;
    const CustomLogoT& logo = *CustomLogo;
    ImagePtr image = logo.mask;
    std::array<double, 3> tint = logo.col;
    if (logo.mode == "original") {
        image = logo.color;
        tint = {1, 1, 1};
    } else if (logo.mode == "auto" && boxCol) {
        const double luma = 0.2126 * (*boxCol)[0] + 0.7152 * (*boxCol)[1] + 0.0722 * (*boxCol)[2];
        if (luma > 0.6)
            tint = {0.1, 0.1, 0.1};
        else
            tint = {1, 1, 1};
    }

    const double iw = image->width(), ih = image->height();
    if (iw <= 0 || ih <= 0) return;
    const double scale = std::min(w / iw, h / ih);
    gfx::setColor(tint[0], tint[1], tint[2], 1);
    gfx::draw(image, x + (w - iw * scale) / 2, y + (h - ih * scale) / 2, 0, scale, scale);
}
