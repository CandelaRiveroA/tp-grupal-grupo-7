#include "sdl/render/TextRenderer.h"

#include "core/Constants.h"
#include "sdl/context/SdlContext.h"

namespace sdl {

TextRenderer::TextRenderer(SdlContext& context, const world::FontCatalog& font):
        context_(context), font_(font) {}

void TextRenderer::draw(const std::string& text, const world::PixelBox& box,
                        const world::Color& color) {
    draw(text, box, color, font_.size);
}

void TextRenderer::draw(const std::string& text, const world::PixelBox& box,
                        const world::Color& color, const int size) {
    draw(text, box, color, size, false);
}

void TextRenderer::draw(const std::string& text, const world::PixelBox& box,
                        const world::Color& color, const int size, const bool bold,
                        const std::string& face) {
    const int x = box.x + (box.width - textWidth(text, size, bold, face)) / 2;
    drawLeft(text, world::PixelBox{x, box.y, box.width, box.height}, color, size, bold, face);
}

void TextRenderer::drawLeft(const std::string& text, const world::PixelBox& box,
                            const world::Color& color, const int size, const bool bold,
                            const std::string& face) {
    if (text.empty()) {
        return;
    }
    SDL2pp::Font& font = fontFor(face, size, bold);
    const SDL2pp::Color ink = context_.toSdlColor(color);
    SDL2pp::Surface surface = font.RenderUTF8_Blended(text, ink);
    const SDL2pp::Point measured = font.GetSizeUTF8(text);
    const int y = box.y + (box.height - measured.y) / 2;
    context_.drawSurface(surface, SDL2pp::Rect(box.x, y, measured.x, measured.y));
}

int TextRenderer::textWidth(const std::string& text, const int size, const bool bold,
                            const std::string& face) {
    return fontFor(face, size, bold).GetSizeUTF8(text).x;
}

SDL2pp::Texture TextRenderer::renderWrapped(const std::string& text, const int size,
                                            const world::Color& color, const int maxWidth,
                                            const std::string& face) {
    const SDL2pp::Color ink = context_.toSdlColor(color);
    SDL_Surface* raw = TTF_RenderUTF8_Blended_Wrapped(fontFor(face, size, false).Get(),
                                                      text.c_str(), ink, maxWidth);
    // Un texto sin glifos da superficie nula: un espacio la mantiene
    // renderizable (la caja de tipeo vacía necesita su alto).
    if (raw == nullptr) {
        raw = TTF_RenderUTF8_Blended_Wrapped(fontFor(face, size, false).Get(), " ", ink, maxWidth);
    }
    if (raw == nullptr) {
        throw SDL2pp::Exception("TTF_RenderUTF8_Blended_Wrapped");
    }
    SDL2pp::Surface surface(raw);
    return context_.createTexture(surface);
}

void TextRenderer::drawLeftWrapped(const std::string& text, const world::PixelBox& box,
                                   const world::Color& color, const int size, const int lineGap,
                                   const std::string& face) {
    if (text.empty() || box.width <= 0 || box.height <= 0) {
        return;
    }
    SDL2pp::Font& font = fontFor(face, size, false);
    const SDL2pp::Color ink = context_.toSdlColor(color);
    const int lineHeight = font.GetHeight();
    const int step = lineHeight + lineGap;
    const int bottom = box.y + box.height;
    int y = box.y;
    for (const std::vector<std::string>& lines: wrapParagraphs(text, font, box.width)) {
        for (std::size_t i = 0; i + 1 < lines.size(); ++i) {
            drawLine(lines[i], box.x, y, font, ink);
            y += step;
        }
        const std::string& last = lines.back();
        if (!last.empty() && y + lineHeight > bottom) {
            return;
        }
        drawLine(last, box.x, y, font, ink);
        y += step;
        if (y + lineHeight > bottom) {
            return;
        }
    }
}

int TextRenderer::wrappedHeight(const std::string& text, const int size, const int width,
                                const int lineGap, const std::string& face) {
    if (text.empty() || width <= 0) {
        return 0;
    }
    SDL2pp::Font& font = fontFor(face, size, false);
    int count = 0;
    int drawn = 0;
    for (const std::vector<std::string>& lines: wrapParagraphs(text, font, width)) {
        for (const std::string& line: lines) {
            ++count;
            if (!line.empty()) {
                drawn = count;
            }
        }
    }
    if (drawn == 0) {
        return 0;
    }
    return drawn * font.GetHeight() + (drawn - 1) * lineGap;
}

std::vector<std::vector<std::string>> TextRenderer::wrapParagraphs(const std::string& text,
                                                                   SDL2pp::Font& font,
                                                                   const int width) {
    std::vector<std::vector<std::string>> paragraphs;
    std::size_t start = 0;
    std::size_t end = 0;
    do {
        end = text.find('\n', start);
        paragraphs.push_back(wrapParagraph(text.substr(start, end - start), font, width));
        start = end + 1;
    } while (end != std::string::npos);
    return paragraphs;
}

std::vector<std::string> TextRenderer::wrapParagraph(const std::string& paragraph,
                                                     SDL2pp::Font& font, const int width) {
    std::vector<std::string> lines;
    std::size_t indent = 0;
    while (indent < paragraph.size() && paragraph[indent] == ' ') {
        ++indent;
    }
    std::string line = paragraph.substr(0, indent);
    std::size_t pos = indent;
    while (pos < paragraph.size()) {
        while (pos < paragraph.size() && paragraph[pos] == ' ') {
            ++pos;
        }
        if (pos >= paragraph.size()) {
            break;
        }
        std::size_t wordEnd = pos;
        while (wordEnd < paragraph.size() && paragraph[wordEnd] != ' ') {
            ++wordEnd;
        }
        const std::string word = paragraph.substr(pos, wordEnd - pos);
        const bool blank = line.find_first_not_of(' ') == std::string::npos;
        const std::string candidate = blank ? line + word : line + " " + word;
        if (blank || font.GetSizeUTF8(candidate).x <= width) {
            line = candidate;
        } else {
            lines.push_back(line);
            line = word;
        }
        pos = wordEnd;
    }
    lines.push_back(line);
    return lines;
}

void TextRenderer::drawLine(const std::string& line, const int x, const int y, SDL2pp::Font& font,
                            const SDL2pp::Color& ink) {
    if (line.empty()) {
        return;
    }
    SDL2pp::Surface surface = font.RenderUTF8_Blended(line, ink);
    const SDL2pp::Point measured = font.GetSizeUTF8(line);
    context_.drawSurface(surface, SDL2pp::Rect(x, y, measured.x, measured.y));
}

SDL2pp::Font& TextRenderer::fontFor(const std::string& face, const int size, const bool bold) {
    const std::tuple<std::string, int, bool> key{face, size, bold};
    const auto found = fonts_.find(key);
    if (found != fonts_.end()) {
        return fonts_.at(key);
    }
    // Una fuente abierta por (cara, tamaño, negrita), cacheada
    // (SDL2pp::Font no es copiable: se mueve al mapa y se consulta de ahí).
    SDL2pp::Font font(core::assetPath(font_.fileFor(face)), size);
    if (bold) {
        font.SetStyle(TTF_STYLE_BOLD);
    }
    return fonts_.emplace(key, std::move(font)).first->second;
}

}  // namespace sdl
