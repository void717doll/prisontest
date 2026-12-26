#include "prison/lore.hpp"
#include "prison/render.hpp"
#include "ui_lettering.hpp"
#include "prison/bosses.hpp"
#include "prison/companion.hpp"
#include "prison/quarry.hpp"
#include "prison/world.hpp"
#include <SDL_opengl.h>
#include <ft2build.h>
#include <iostream>
#include FT_FREETYPE_H
#include <array>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fstream>
#include <map>
#include <png.h>
#include <regex>
#include <stdexcept>
#include <unordered_map>
namespace prison {
namespace {
struct FileCloser {
    void operator()(FILE* file) const {
        std::fclose(file);
    }
};
std::unique_ptr<FILE, FileCloser> imageFile(const std::filesystem::path& path, bool write) {
#ifdef _WIN32
    FILE* file = _wfopen(path.c_str(), write ? L"wb" : L"rb");
#else
    FILE* file = std::fopen(path.c_str(), write ? "wb" : "rb");
#endif
    return std::unique_ptr<FILE, FileCloser>(file);
}
} // namespace
Image loadImage(const std::filesystem::path& path) {
    png_image png{};
    png.version = PNG_IMAGE_VERSION;
    auto file = imageFile(path, false);
    if (!file || !png_image_begin_read_from_stdio(&png, file.get()))
        throw std::runtime_error("PNG: " + path.string());
    if (png.width > 4096 || png.height > 4096) {
        png_image_free(&png);
        throw std::runtime_error("Image too large");
    }
    png.format = PNG_FORMAT_RGBA;
    Image i;
    i.width = png.width;
    i.height = png.height;
    i.pixels.resize(PNG_IMAGE_SIZE(png));
    if (!png_image_finish_read(&png, nullptr, i.pixels.data(), 0, nullptr)) {
        std::string error = png.message;
        png_image_free(&png);
        throw std::runtime_error(error);
    }
    png_image_free(&png);
    return i;
}
namespace {
GLuint upload(const Image& im) {
    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, im.width, im.height, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                 im.pixels.data());
    return id;
}
void color(Color c) {
    glColor4f(c.r, c.g, c.b, c.a);
}
void quad(Rect r, float u0 = 0, float v0 = 0, float u1 = 1, float v1 = 1) {
    glBegin(GL_QUADS);
    glTexCoord2f(u0, v0);
    glVertex2f(r.x, r.y);
    glTexCoord2f(u1, v0);
    glVertex2f(r.x + r.w, r.y);
    glTexCoord2f(u1, v1);
    glVertex2f(r.x + r.w, r.y + r.h);
    glTexCoord2f(u0, v1);
    glVertex2f(r.x, r.y + r.h);
    glEnd();
}
std::vector<unsigned> codepoints(const std::string& s) {
    std::vector<unsigned> out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size();) {
        unsigned c = (unsigned char)s[i++];
        int n = 0;
        if (c >= 240) {
            c &= 7;
            n = 3;
        } else if (c >= 224) {
            c &= 15;
            n = 2;
        } else if (c >= 192) {
            c &= 31;
            n = 1;
        }
        while (n-- && i < s.size()) {
            unsigned b = (unsigned char)s[i++];
            if ((b & 192) != 128) {
                c = '?';
                break;
            }
            c = (c << 6) | (b & 63);
        }
        out.push_back(c);
    }
    return out;
}
Color tier(int n) {
    return tierColor(n);
}
void tint(Image& i, Color c, float amount, bool preserveShadows = false) {
    for (size_t p = 0; p < i.pixels.size(); p += 4) {
        // The item maps store gray values. Let the bevels take more dye than the recesses.
        const float mix = preserveShadows ? amount * std::min(1.f, i.pixels[p] / 160.f) : amount;
        for (int k = 0; k < 3; ++k) {
            float v = k == 0 ? c.r : k == 1 ? c.g : c.b;
            i.pixels[p + k] = static_cast<unsigned char>(i.pixels[p + k] * (1 - mix) + v * 255 * mix);
        }
    }
}
// Shade toward cool charcoal below the coat's midtone and warm ivory above it.
void dyePet(Image& image, Color color) {
    const float dye[] = {color.r, color.g, color.b};
    constexpr float shadow[] = {34, 31, 53}, ivory[] = {255, 242, 219};
    for (size_t p = 0; p < image.pixels.size(); p += 4) {
        const float gray = image.pixels[p];
        for (int k = 0; k < 3; ++k) {
            float value = gray;
            if (gray > 32 && gray < 224) {
                const float mid = 32 + dye[k] * 188;
                value = gray < 160 ? mid + (shadow[k] - mid) * (160 - gray) / 128
                                   : mid + (ivory[k] - mid) * (gray - 160) / 64;
            } else if (gray >= 224 && gray < 255) {
                value = ivory[k] * gray / 248;
            }
            image.pixels[p + k] = static_cast<unsigned char>(std::min(value, 255.f));
        }
    }
}
void perspective(float fov, float aspect, float nearPlane = .05f, float farPlane = 160) {
    float top = nearPlane * std::tan(fov * 3.14159265f / 360);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-top * aspect, top * aspect, -top, top, nearPlane, farPlane);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}
} // namespace
struct Renderer::Impl {
    struct TrailPoint {
        Vec3 feet;
        float age;
    };
    struct EffectState {
        std::deque<TrailPoint> trail;
        std::string id;
        float time = 0;
        bool visible = false;
    };
    std::unordered_map<std::string, EffectState> effects;
    SDL_Window* window;
    const Data& data;
    SDL_GLContext context = nullptr;
    int w = 1, h = 1;
    float scale = 1;
    FT_Library ft = nullptr;
    FT_Face face = nullptr;
    std::vector<unsigned char> fontBytes;
    using GenBuffers = void(APIENTRY*)(GLsizei, GLuint*);
    using DeleteBuffers = void(APIENTRY*)(GLsizei, const GLuint*);
    using BindBuffer = void(APIENTRY*)(GLenum, GLuint);
    using BufferData = void(APIENTRY*)(GLenum, std::ptrdiff_t, const void*, GLenum);
    GenBuffers genBuffers = nullptr;
    DeleteBuffers deleteBuffers = nullptr;
    BindBuffer bindBuffer = nullptr;
    BufferData bufferData = nullptr;
    struct Glyph {
        float u = 0, v = 0, uw = 0, vh = 0;
        int w = 0, h = 0, left = 0, top = 0, advance = 0;
    };
    struct Font {
        GLuint texture = 0;
        std::uint64_t lastUsed = 0;
        int x = 1, y = 1, row = 0;
        std::unordered_map<unsigned, Glyph> glyphs;
    };
    std::map<int, Font> fonts;
    std::uint64_t fontClock = 0;
    struct UiVertex {
        float x, y, u, v;
        Color color;
    };
    struct UiCommand {
        GLuint texture;
        GLint first;
        GLsizei count;
        bool clipped;
        std::array<GLint, 4> scissor;
    };
    std::vector<UiVertex> uiVertices;
    std::vector<UiCommand> uiCommands;
    GLuint uiBuffer = 0;
    bool uiClipped = false;
    Rect hudOrigin{};
    float hudScale = 1;
    std::array<GLint, 4> uiScissor{};
    struct Texture {
        GLuint id = 0;
        Image image;
    };
    std::map<std::string, Texture> textures;
    struct Mesh {
        GLuint vbo = 0;
        uint64_t revision = ~uint64_t(0);
        GLsizei count = 0;
    };
    std::vector<Mesh> terrain;
    Mesh shell, heldMesh;
    GLuint heldTexture = 0;
    GLuint atlas = 0;
    bool retro = false;
    Json atlasStyle;
    Image atlasSource;
    int stoneTile = -1, oreTile = -1;
    RenderStats stats;
    void flushUi() {
        if (uiVertices.empty())
            return;
        if (!uiBuffer)
            genBuffers(1, &uiBuffer);
        bindBuffer(GL_ARRAY_BUFFER, uiBuffer);
        bufferData(GL_ARRAY_BUFFER, uiVertices.size() * sizeof(UiVertex), uiVertices.data(), GL_STREAM_DRAW);
        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glEnableClientState(GL_COLOR_ARRAY);
        glVertexPointer(2, GL_FLOAT, sizeof(UiVertex), nullptr);
        glTexCoordPointer(2, GL_FLOAT, sizeof(UiVertex), (void*)(2 * sizeof(float)));
        glColorPointer(4, GL_FLOAT, sizeof(UiVertex), (void*)(4 * sizeof(float)));
        GLuint texture = ~GLuint(0);
        for (const auto& command : uiCommands) {
            if (command.texture != texture) {
                texture = command.texture;
                if (texture) {
                    glEnable(GL_TEXTURE_2D);
                    glBindTexture(GL_TEXTURE_2D, texture);
                } else
                    glDisable(GL_TEXTURE_2D);
            }
            if (command.clipped) {
                glEnable(GL_SCISSOR_TEST);
                const auto& box = command.scissor;
                glScissor(box[0], box[1], box[2], box[3]);
            } else
                glDisable(GL_SCISSOR_TEST);
            glDrawArrays(GL_QUADS, command.first, command.count);
        }
        glDisableClientState(GL_VERTEX_ARRAY);
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        glDisableClientState(GL_COLOR_ARRAY);
        bindBuffer(GL_ARRAY_BUFFER, 0);
        glDisable(GL_SCISSOR_TEST);
        stats.uiDraws += uiCommands.size();
        uiCommands.clear();
        uiVertices.clear();
    }
    void uiQuad(GLuint texture, const std::array<UiVertex, 4>& corners) {
        if (uiVertices.size() + 4 > 8192)
            flushUi();
        if (uiCommands.empty() || uiCommands.back().texture != texture ||
            uiCommands.back().clipped != uiClipped || (uiClipped && uiCommands.back().scissor != uiScissor))
            uiCommands.push_back({texture, static_cast<GLint>(uiVertices.size()), 0, uiClipped, uiScissor});
        uiCommands.back().count += 4;
        if (hudScale == 1) {
            uiVertices.insert(uiVertices.end(), corners.begin(), corners.end());
            return;
        }
        for (auto vertex : corners) {
            vertex.x = hudOrigin.x + (vertex.x - hudOrigin.x) * hudScale;
            vertex.y = hudOrigin.y + (vertex.y - hudOrigin.y) * hudScale;
            uiVertices.push_back(vertex);
        }
    }
    void uiQuad(GLuint texture, Rect box, Color c, float u0 = 0, float v0 = 0, float u1 = 1, float v1 = 1) {
        if (box.w <= 0 || box.h <= 0 || c.a <= 0)
            return;
        uiQuad(texture, {{{box.x, box.y, u0, v0, c},
                          {box.x + box.w, box.y, u1, v0, c},
                          {box.x + box.w, box.y + box.h, u1, v1, c},
                          {box.x, box.y + box.h, u0, v1, c}}});
    }
    Impl(SDL_Window* wnd, const Data& d) : window(wnd), data(d) {
        context = SDL_GL_CreateContext(window);
        if (!context)
            throw std::runtime_error(SDL_GetError());
        genBuffers = reinterpret_cast<GenBuffers>(SDL_GL_GetProcAddress("glGenBuffers"));
        deleteBuffers = reinterpret_cast<DeleteBuffers>(SDL_GL_GetProcAddress("glDeleteBuffers"));
        bindBuffer = reinterpret_cast<BindBuffer>(SDL_GL_GetProcAddress("glBindBuffer"));
        bufferData = reinterpret_cast<BufferData>(SDL_GL_GetProcAddress("glBufferData"));
        if (!genBuffers || !deleteBuffers || !bindBuffer || !bufferData) {
            SDL_GL_DeleteContext(context);
            throw std::runtime_error("OpenGL buffer support is required");
        }
        std::clog << "OpenGL: " << glGetString(GL_RENDERER) << " (" << glGetString(GL_VERSION) << ")\n";
        SDL_GL_SetSwapInterval(1);
        std::ifstream font(d.root / "fonts/DejaVuSans.ttf", std::ios::binary);
        fontBytes.assign(std::istreambuf_iterator<char>(font), std::istreambuf_iterator<char>());
        if (fontBytes.empty() || FT_Init_FreeType(&ft) ||
            FT_New_Memory_Face(ft, fontBytes.data(), fontBytes.size(), 0, &face))
            throw std::runtime_error("Cannot load font");
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        makeAtlas(sanitizeQuarryStyle(Json(), 0));
        uiVertices.reserve(8192);
        uiCommands.reserve(256);
    }
    void clearTextures() {
        for (auto& t : textures)
            glDeleteTextures(1, &t.second.id);
        for (auto& f : fonts)
            glDeleteTextures(1, &f.second.texture);
        fonts.clear();
        textures.clear();
        heldTexture = 0;
    }
    ~Impl() {
        clearTextures();
        for (auto& m : terrain)
            deleteBuffers(1, &m.vbo);
        deleteBuffers(1, &shell.vbo);
        deleteBuffers(1, &heldMesh.vbo);
        deleteBuffers(1, &uiBuffer);
        glDeleteTextures(1, &atlas);
        if (face)
            FT_Done_Face(face);
        if (ft)
            FT_Done_FreeType(ft);
        SDL_GL_DeleteContext(context);
    }
    std::filesystem::path artPath(const std::filesystem::path& path) const {
        if (retro) {
            auto original = data.root / "textures/retro" / path;
            if (std::filesystem::is_regular_file(original))
                return original;
        }
        return data.root / path;
    }
    Texture& texture(const std::string& path) {
        auto it = textures.find(path);
        if (it != textures.end())
            return it->second;
        Image i = loadImage(artPath(path));
        GLuint id = upload(i);
        return textures.emplace(path, Texture{id, std::move(i)}).first->second;
    }
    Color petColor(const Json& item) const {
        Color tint = hexColor("#44c767");
        for (const auto& row : data.systems["pets"]["tiers"])
            if (row["id"] == item.get("tier_id", "common"))
                tint = hexColor(row["color"].asString());
        return item["id"] == "pet" ? hexColor(item.get("pet_color", "").asString(), tint) : tint;
    }
    Texture& itemTexture(const Json& item, int prestige, Color glint, bool fur = false) {
        std::string id = item.get("id", "").asString();
        int n = item.get("tier", 1).isNumeric() ? item.get("tier", 1).asInt() : 1;
        Color c = {1, 1, 1, 1};
        float amount = 0;
        bool enchanted = false;
        std::string path = "prisontest_paper.png";
        if (id == "pickaxe") {
            path = "prisontest_pickaxe.png";
            c = tier(prestige + 1);
            amount = 125.f / 255;
            enchanted = item.get("enchanted", false).asBool();
        } else if (id == "crystal" || id == "crystal_dust" || id == "pick_part") {
            path = "prisontest_" + id + ".png";
            c = tier(n);
            amount = 90.f / 255;
            enchanted = id == "crystal";
            if (id == "pick_part" && item.get("identified", false).asBool()) {
                std::string slot = item.get("slot", "").asString();
                if (slot == "head" || slot == "rod" || slot == "binding")
                    path = "prisontest_pick_part_" + slot + ".png";
            }
        } else if (id == "pet" || id == "pet_egg") {
            path = fur           ? "prisontest_pets_fur.png"
                   : id == "pet" ? "prisontest_pets_pet.png"
                                 : "prisontest_pets_egg.png";
            c = petColor(item);
            amount = id == "pet" ? 0.f : 90.f / 255;
        } else if (id == "robot") {
            path = "prisontest_robot.png";
            const auto kind = item.get("boost_type", "money").asString();
            c = kind == "token" ? currencyColor(data, "tokens")
                                : hexColor(kind == "xp" ? "#66ddff" : "#f0c66a");
            amount = 90.f / 255;
        } else if (id == "robot_fuel")
            path = "prisontest_robot_fuel.png";
        else if (id == "pet_food") {
            path = "prisontest_pets_food.png";
            c = hexColor("#cd792d");
            amount = retro ? 0.f : .45f;
        } else if (id == "minebomb")
            path = "minebomb.png";
        else if (id == "liquid_xp")
            return texture("textures/liquidxp.png");
        else if (id == "pouch") {
            path = "prisontest_pouches_bag.png";
            c = tier(item.get("tier", "small").asString() == "small" ? 1 : item["tier"] == "medium" ? 2 : 3);
            amount = 90.f / 255;
        } else if (id == "rename_token") {
            return texture("textures/prisontest_rename_token.png");
        } else if (id == "enchant_book") {
            path = "prisontest_enchant_book.png";
            enchanted = true;
        } else if (id == "multiplier" || id == "automine_time") {
            c = hexColor(id == "multiplier" ? "#4bbcff" : "#ff5a5a");
            amount = 190.f / 255;
        }
        std::string key = "item:" + path + ":" + std::to_string(c.r) + ":" + std::to_string(c.g) + ":" +
                          std::to_string(c.b) + ":" + std::to_string(amount) + ":" +
                          std::to_string(enchanted) + ":" + std::to_string(glint.r) + ":" +
                          std::to_string(glint.g) + ":" + std::to_string(glint.b);
        auto found = textures.find(key);
        if (found != textures.end())
            return found->second;
        const Image& base = texture("textures/" + path).image;
        Image im = base;
        if (retro && id == "pet")
            tint(im, c, 70.f / 255);
        else if (id == "pet")
            dyePet(im, c);
        else if (amount > 0)
            tint(im, c, amount, !retro || id == "pickaxe");
        if (enchanted)
            tint(im, glint, 32.f / 255);
        if (!retro && path == "prisontest_pickaxe.png") {
            // Only the grayscale metal takes the tier color and enchantment glint.
            for (std::size_t p = 0; p < base.pixels.size(); p += 4) {
                const auto* rgb = base.pixels.data() + p;
                if (rgb[0] != rgb[1] || rgb[1] != rgb[2])
                    std::copy_n(rgb, 3, im.pixels.data() + p);
            }
        }
        GLuint tex = upload(im);
        return textures.emplace(key, Texture{tex, std::move(im)}).first->second;
    }
    void petCube(const Json& pet, Color glint, float halfDepth = .3f) {
        const auto face = itemTexture(pet, 0, glint).id;
        const auto fur = itemTexture(pet, 0, glint, true).id;
        for (int side = 0; side < 2; ++side) {
            glBindTexture(GL_TEXTURE_2D, side == 0 ? face : fur);
            const float z = side == 0 ? halfDepth : -halfDepth;
            color(side == 0 ? Color{1, 1, 1, 1} : Color{.78f, .78f, .78f, 1});
            glBegin(GL_QUADS);
            glTexCoord2f(0, 0);
            glVertex3f(-.5f, .5f, z);
            glTexCoord2f(1, 0);
            glVertex3f(.5f, .5f, z);
            glTexCoord2f(1, 1);
            glVertex3f(.5f, -.5f, z);
            glTexCoord2f(0, 1);
            glVertex3f(-.5f, -.5f, z);
            glEnd();
        }
        glBindTexture(GL_TEXTURE_2D, fur);
        glBegin(GL_QUADS);
        for (int side = 0; side < 4; ++side) {
            color(side == 2 ? Color{} : Color{.75f, .76f, .82f, 1});
            for (int i = 0; i < 4; ++i) {
                const float a = (i == 1 || i == 2) ? .5f : -.5f, z = i >= 2 ? halfDepth : -halfDepth;
                if (side < 2)
                    glTexCoord2f(i >= 2 ? 1 : 0, a > 0 ? 0 : 1);
                else
                    glTexCoord2f(a > 0 ? 1 : 0, i >= 2 ? 1 : 0);
                if (side < 2)
                    glVertex3f(side == 0 ? .5f : -.5f, a, z);
                else
                    glVertex3f(a, side == 2 ? .5f : -.5f, z);
            }
        }
        glEnd();
    }
    Font& font(int size) {
        if (!fonts.count(size) && fonts.size() >= 8) {
            flushUi();
            auto oldest =
                std::min_element(fonts.begin(), fonts.end(), [](const auto& left, const auto& right) {
                    return left.second.lastUsed < right.second.lastUsed;
                });
            glDeleteTextures(1, &oldest->second.texture);
            fonts.erase(oldest);
        }
        auto& f = fonts[size];
        f.lastUsed = ++fontClock;
        if (!f.texture) {
            Image blank;
            blank.width = blank.height = 1024;
            blank.pixels.resize(1024 * 1024 * 4);
            f.texture = upload(blank);
        }
        return f;
    }
    Glyph glyph(Font& f, int size, unsigned cp) {
        auto it = f.glyphs.find(cp);
        if (it != f.glyphs.end())
            return it->second;
        lettering::Bitmap bitmap;
        int left = 0, top = 0;
        const auto index = cp < 128 ? lettering::alphabet.find(char(cp)) : std::string_view::npos;
        if (!retro && index != std::string_view::npos) {
            bitmap = lettering::rasterize(index, size);
            top = bitmap.height;
        } else {
            FT_Set_Pixel_Sizes(face, 0, size);
            if (FT_Load_Char(face, cp, FT_LOAD_RENDER))
                return {};
            const auto g = face->glyph;
            left = g->bitmap_left;
            top = g->bitmap_top;
            bitmap.width = g->bitmap.width;
            bitmap.height = g->bitmap.rows;
            bitmap.advance = int(g->advance.x >> 6);
            for (int y = 0; y < bitmap.height; ++y) {
                auto row = g->bitmap.buffer + y * g->bitmap.pitch;
                bitmap.alpha.insert(bitmap.alpha.end(), row, row + bitmap.width);
            }
        }
        const int gw = bitmap.width, gh = bitmap.height;
        if (f.x + gw + 1 >= 1024) {
            f.x = 1;
            f.y += f.row + 1;
            f.row = 0;
        }
        if (f.y + gh + 1 >= 1024)
            return {};
        std::vector<unsigned char> rgba(gw * gh * 4, 255);
        for (int y = 0; y < gh; ++y)
            for (int x = 0; x < gw; ++x)
                rgba[(y * gw + x) * 4 + 3] = bitmap.alpha[y * gw + x];
        glBindTexture(GL_TEXTURE_2D, f.texture);
        if (gw && gh)
            glTexSubImage2D(GL_TEXTURE_2D, 0, f.x, f.y, gw, gh, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
        Glyph result{f.x / 1024.f, f.y / 1024.f,   gw / 1024.f,   gh / 1024.f,           gw,
                     gh,           left, top, bitmap.advance};
        f.x += gw + 1;
        f.row = std::max(f.row, gh);
        f.glyphs[cp] = result;
        return result;
    }
    void makeAtlas(const Json& style) {
        Image stone = loadImage(artPath("textures/prisontest_stone.png")),
              ore = loadImage(artPath("textures/prisontest_ore.png")),
              bedrock = loadImage(artPath("textures/prisontest_void.png"));
        Image a;
        tint(bedrock, {0, 0, 0, 1}, 170.f / 255);
        a.width = TerrainAtlasColumns * TerrainTileSize;
        a.height = TerrainAtlasRows * TerrainTileSize;
        a.pixels.resize(a.width * a.height * 4);
        auto putTile = [&](int tile, const Image& im) {
            if (im.width < 1 || im.height < 1)
                throw std::runtime_error("terrain texture is empty");
            const int edge = std::max(im.width, im.height);
            const int width = std::max(1, im.width * TerrainTileSize / edge);
            const int height = std::max(1, im.height * TerrainTileSize / edge);
            const int left = (TerrainTileSize - width) / 2, top = TerrainTileSize - height;
            for (int y = 0; y < TerrainTileSize; ++y) {
                const int offset = ((tile / TerrainAtlasColumns * TerrainTileSize + y) * a.width +
                                    tile % TerrainAtlasColumns * TerrainTileSize) * 4;
                std::fill_n(a.pixels.begin() + offset, TerrainTileSize * 4, 0);
            }
            // smaller plant sprites keep their proportions and rest at ground level.
            for (int y = 0; y < height; ++y)
                for (int x = 0; x < width; ++x) {
                    const int offset = ((tile / TerrainAtlasColumns * TerrainTileSize + top + y) * a.width +
                                        tile % TerrainAtlasColumns * TerrainTileSize + left + x) * 4;
                    const int source = (y * im.height / height * im.width + x * im.width / width) * 4;
                    std::memcpy(&a.pixels[offset], &im.pixels[source], 4);
                }
        };
        int i = 0;
        std::regex hex("#[0-9a-fA-F]{6}");
        for (const auto& def : data.mine["blocks"]) {
            std::string tile = def.get("tile", "").asString();
            std::vector<Color> colors;
            for (auto it = std::sregex_iterator(tile.begin(), tile.end(), hex); it != std::sregex_iterator();
                 ++it)
                colors.push_back(hexColor(it->str()));
            Color c = colors.empty() ? Color{} : colors[0];
            Image im = stone;
            for (size_t p = 0; p < im.pixels.size(); p += 4) {
                im.pixels[p] *= c.r;
                im.pixels[p + 1] *= c.g;
                im.pixels[p + 2] *= c.b;
            }
            tint(im, hexColor("#0f1218"), 70.f / 255);
            if (def["id"].asString().find("_ore") != std::string::npos) {
                Color oc = colors.size() > 3 ? colors[3] : c;
                for (size_t p = 0; p < im.pixels.size(); p += 4) {
                    float alpha = ore.pixels[p + 3] / 255.f;
                    for (int k = 0; k < 3; ++k) {
                        float v = k == 0 ? oc.r : k == 1 ? oc.g : oc.b;
                        im.pixels[p + k] = static_cast<unsigned char>(
                            im.pixels[p + k] * (1 - alpha) + ore.pixels[p + k] * (.7f + .3f * v) * alpha);
                    }
                }
            }
            putTile(i++, im);
        }
        putTile(TerrainBedrockTile, bedrock);
        {
            Image im = stone;
            tint(im, hexColor("#171b20"), .78f);
            const Color c = hexColor(data.systems["discoveries"].get("pocket_color", "#83d7e8").asString());
            for (std::size_t p = 0; p < im.pixels.size(); p += 4) {
                const float alpha = ore.pixels[p + 3] / 255.f;
                for (int k = 0; k < 3; ++k) {
                    const float component = k == 0 ? c.r : k == 1 ? c.g : c.b;
                    im.pixels[p + k] = static_cast<unsigned char>(im.pixels[p + k] * (1 - alpha) +
                                                                  (component * 220 + 35) * alpha);
                }
            }
            putTile(TerrainPocketTile, im);
        }
        std::map<std::string, Image> scenerySheets;
        auto putScenery = [&](int tile, const std::string& theme) {
            auto found = scenerySheets.find(theme);
            if (found == scenerySheets.end()) {
                auto sheet = loadImage(artPath("textures/environment/" + theme + ".png"));
                if (sheet.width != 224 || sheet.height != 96)
                    throw std::runtime_error("invalid quarry texture sheet: " + theme);
                found = scenerySheets.emplace(theme, std::move(sheet)).first;
            }
            const auto& sheet = found->second;
            const int index = tile - TerrainMasonryTile;
            Image image;
            image.width = image.height = 32;
            image.pixels.resize(32 * 32 * 4);
            for (int y = 0; y < 32; ++y) {
                const int offset = ((index / 7 * 32 + y) * sheet.width + index % 7 * 32) * 4;
                std::memcpy(&image.pixels[y * 32 * 4], &sheet.pixels[offset], 32 * 4);
            }
            if (!retro && tile == TerrainLeavesTile) {
                // The sheet stores the theme color. Mid-gray leaves reproduce it exactly.
                const std::array<int, 3> base{image.pixels[0], image.pixels[1], image.pixels[2]};
                image = loadImage(data.root / "textures/prisontest_leaves.png");
                for (size_t p = 0; p < image.pixels.size(); p += 4) {
                    const int shade = image.pixels[p] - 128;
                    for (int k = 0; k < 3; ++k)
                        image.pixels[p + k] = std::clamp(base[k] + shade, 0, 255);
                }
            }
            seasonTile(image, tile, style["season"].asString());
            putTile(tile, image);
        };
        const auto theme = style["theme"].asString();
        for (int tile = TerrainMasonryTile; tile <= TerrainBannerTile; ++tile)
            putScenery(tile, theme);
        putScenery(TerrainPavingTile, style["path"].asString());
        putScenery(TerrainLampTile, style["lamps"].asString());
        for (int variant = 0; variant < TerrainFlowerVariants; ++variant)
            putScenery(TerrainFlowerTile + variant, style["flowers"].asString());
        putScenery(TerrainBannerTile, style["banner"].asString());
        auto recolor = [&](int source, int target, Color color) {
            for (int y = 0; y < TerrainTileSize; ++y) {
                auto row = [&](int tile) {
                    return a.pixels.data() + 4 * ((tile / TerrainAtlasColumns * TerrainTileSize + y) *
                                                  a.width + tile % TerrainAtlasColumns * TerrainTileSize);
                };
                auto src = row(source);
                auto dst = row(target);
                for (int x = 0; x < TerrainTileSize; ++x, src += 4, dst += 4) {
                    const float light = std::min(1.f, (src[0] + src[1] + src[2]) / 330.f);
                    dst[0] = 255 * light * color.r;
                    dst[1] = 255 * light * color.g;
                    dst[2] = 255 * light * color.b;
                    dst[3] = 255;
                }
            }
        };
        recolor(TerrainMasonryTile, TerrainClayTile, hexColor("#ec6543"));
        recolor(TerrainMasonryTile, TerrainTealTile, hexColor("#35bbac"));
        recolor(TerrainRockTile, TerrainPlasterTile, hexColor("#ffedbc"));
        recolor(TerrainPavingTile, TerrainSandstoneTile, hexColor("#efbf86"));
        recolor(TerrainMetalTile, TerrainCopperTile, hexColor("#ff994b"));
        // stagger the joints so the shingles and brickwork line up across block edges.
        auto surface = [&](int tile, auto pixel) {
            Image image{32, 32, {}};
            for (int y = 0; y < 32; ++y) {
                for (int x = 0; x < 32; ++x) {
                    const int rgb = pixel(x, y);
                    for (int shift : {16, 8, 0})
                        image.pixels.push_back((rgb >> shift) & 255);
                    image.pixels.push_back(255);
                }
            }
            putTile(tile, image);
        };
        surface(TerrainBrickTile, [](int x, int y) {
            const int u = (x + 8 * (y / 8)) % 16;
            if (u == 0 || y % 8 == 0)
                return 0x573736;
            if (y % 8 == 1)
                return 0xd58b68;
            return (x / 8 + y / 4) % 5 ? 0xa85440 : 0x984536;
        });
        surface(TerrainSlateTile, [](int x, int y) {
            const int u = (x + 4 * (y / 8)) % 8;
            if (!u || y % 8 == 7)
                return 0x1a2335;
            if (y % 8 == 6)
                return 0x586a89;
            return ((x + 4 * (y / 8)) / 8 + y / 8) % 3 ? 0x354561 : 0x404f6e;
        });
        surface(TerrainAmberTile, [](int x, int y) {
            if (x % 16 < 2 || y % 16 < 2)
                return 0x482e26;
            return x % 16 + y % 16 < 13 ? 0xffedab : 0xffbc55;
        });
        surface(TerrainBoardTile, [](int x, int y) {
            if (y % 8 == 0 || (x + 16 * (y / 8)) % 32 == 0)
                return 0x633c26;
            if (y % 8 == 1)
                return 0xce945d;
            return (x / 5 + y * 3) % 7 < 2 ? 0x955932 : 0xad7043;
        });
        Image water{16, 16, {}};
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x) {
                const int wave = (x + y * 7 + y * y) % 16;
                const int shine = wave < 4 && y % 3 == 0 ? 54 : wave < 8 ? 12 : 0;
                water.pixels.push_back(18 + shine);
                water.pixels.push_back(133 + shine);
                water.pixels.push_back(183 + shine);
                water.pixels.push_back(255);
            }
        putTile(TerrainWaterTile, water);
        const GLuint nextAtlas = upload(a);
        glDeleteTextures(1, &atlas);
        atlas = nextAtlas;
        atlasStyle = style;
        atlasSource = std::move(a);
        stoneTile = oreTile = -1;
    }
    void bindTerrain(const Mine& mine) {
        glBindTexture(GL_TEXTURE_2D, atlas);
        if (stoneTile == mine.stoneTile() && oreTile == mine.oreTile())
            return;
        // Only two 64x64 tiles change. Reuse all chunk and scenery buffers.
        glPixelStorei(GL_UNPACK_ROW_LENGTH, atlasSource.width);
        auto copyTile = [&](int source, int target) {
            const auto offset = (source / TerrainAtlasColumns * atlasSource.width +
                                 source % TerrainAtlasColumns) * TerrainTileSize * 4;
            glTexSubImage2D(GL_TEXTURE_2D, 0, target % TerrainAtlasColumns * TerrainTileSize,
                            target / TerrainAtlasColumns * TerrainTileSize, TerrainTileSize, TerrainTileSize,
                            GL_RGBA, GL_UNSIGNED_BYTE, atlasSource.pixels.data() + offset);
        };
        stoneTile = mine.stoneTile();
        oreTile = mine.oreTile();
        copyTile(stoneTile, TerrainRankStone);
        copyTile(oreTile, TerrainRankOre);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    }
    void mesh(Mesh& gpu, const ChunkMesh& cpu) {
        if (cpu.vertices.empty())
            return;
        if (!gpu.vbo)
            genBuffers(1, &gpu.vbo);
        if (gpu.revision != cpu.revision) {
            bindBuffer(GL_ARRAY_BUFFER, gpu.vbo);
            bufferData(GL_ARRAY_BUFFER, cpu.vertices.size() * sizeof(Vertex), cpu.vertices.data(),
                       GL_DYNAMIC_DRAW);
            gpu.revision = cpu.revision;
            gpu.count = cpu.vertices.size();
            ++stats.terrainUploads;
        }
        drawMesh(gpu);
        stats.terrainVertices += gpu.count;
        ++stats.terrainDraws;
    }
    void drawMesh(const Mesh& gpu, GLenum mode = GL_TRIANGLES) {
        bindBuffer(GL_ARRAY_BUFFER, gpu.vbo);
        glVertexPointer(3, GL_FLOAT, sizeof(Vertex), nullptr);
        glTexCoordPointer(2, GL_FLOAT, sizeof(Vertex), (void*)(3 * sizeof(float)));
        glColorPointer(3, GL_FLOAT, sizeof(Vertex), (void*)(5 * sizeof(float)));
        glDrawArrays(mode, 0, gpu.count);
    }
    void heldItem(const Texture& texture) {
        if (heldTexture != texture.id) {
            const auto& im = texture.image;
            constexpr float depth = .05f;
            std::vector<Vertex> vertices;
            vertices.reserve(1024);
            auto append = [&](const std::array<Vertex, 4>& corners) {
                vertices.insert(vertices.end(), corners.begin(), corners.end());
            };
            auto opaque = [&](int x, int y) {
                return x >= 0 && y >= 0 && x < im.width && y < im.height &&
                       im.pixels[(y * im.width + x) * 4 + 3] >= 128;
            };
            for (int y = 0; y < im.height; ++y)
                for (int x = 0; x < im.width; ++x) {
                    if (!opaque(x, y))
                        continue;
                    float x0 = x / float(im.width) - .5f, x1 = (x + 1) / float(im.width) - .5f,
                          y1 = .5f - y / float(im.height), y0 = .5f - (y + 1) / float(im.height);
                    float u = (x + .5f) / im.width, v = (y + .5f) / im.height;
                    // Cap each solid texel on the same edges as its walls. A single
                    // alpha-tested quad can sample outside those edges at an angle.
                    for (float z : {depth, -depth}) {
                        const float light = z > 0 ? 1.f : .78f;
                        append({{{x0, y1, z, u, v, light, light, light},
                                 {x1, y1, z, u, v, light, light, light},
                                 {x1, y0, z, u, v, light, light, light},
                                 {x0, y0, z, u, v, light, light, light}}});
                    }
                    for (int side = 0; side < 4; ++side) {
                        if (opaque(x + (side == 0   ? -1
                                        : side == 1 ? 1
                                                    : 0),
                                   y + (side == 2   ? -1
                                        : side == 3 ? 1
                                                    : 0)))
                            continue;
                        const float shade = side == 2 ? 1.f : .8f;
                        std::array<Vertex, 4> corners;
                        for (int i = 0; i < 4; ++i) {
                            float z = i >= 2 ? depth : -depth;
                            if (side < 2)
                                corners[i] = {side == 0 ? x0 : x1,
                                              i == 1 || i == 2 ? y1 : y0,
                                              z,
                                              u,
                                              v,
                                              shade,
                                              shade,
                                              shade};
                            else
                                corners[i] = {i == 1 || i == 2 ? x1 : x0,
                                              side == 2 ? y1 : y0,
                                              z,
                                              u,
                                              v,
                                              shade,
                                              shade,
                                              shade};
                        }
                        append(corners);
                    }
                }
            if (!heldMesh.vbo)
                genBuffers(1, &heldMesh.vbo);
            bindBuffer(GL_ARRAY_BUFFER, heldMesh.vbo);
            bufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
            heldMesh.count = static_cast<GLsizei>(vertices.size());
            heldTexture = texture.id;
            ++stats.heldUploads;
        }
        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glEnableClientState(GL_COLOR_ARRAY);
        drawMesh(heldMesh, GL_QUADS);
        glDisableClientState(GL_VERTEX_ARRAY);
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        glDisableClientState(GL_COLOR_ARRAY);
        bindBuffer(GL_ARRAY_BUFFER, 0);
    }
};
Renderer::Renderer(SDL_Window* w, const Data& d) : p(std::make_unique<Impl>(w, d)) {}
Renderer::~Renderer() = default;
float Renderer::width() const {
    return p->w / p->scale;
}
float Renderer::height() const {
    return p->h / p->scale;
}
float Renderer::scale() const {
    return p->scale;
}
bool Renderer::retro() const {
    return p->retro;
}
void Renderer::setRetro(bool enabled) {
    if (p->retro == enabled)
        return;
    p->flushUi();
    p->retro = enabled;
    p->clearTextures();
    const Json style = p->atlasStyle;
    p->makeAtlas(style);
}
void Renderer::begin(float scale, Color sky) {
    p->flushUi();
    p->uiClipped = false;
    p->stats = {};
    for (auto it = p->effects.begin(); it != p->effects.end();) {
        if (!it->second.visible)
            it = p->effects.erase(it);
        else {
            it->second.visible = false;
            ++it;
        }
    }
    // evict between frames so a pet's face survives its fur texture lookup.
    if (p->textures.size() > 256) {
        p->heldTexture = 0;
        for (auto it = p->textures.begin(); it != p->textures.end();) {
            if (it->first.rfind("item:", 0) == 0) {
                glDeleteTextures(1, &it->second.id);
                it = p->textures.erase(it);
            } else
                ++it;
        }
    }
    SDL_GL_GetDrawableSize(p->window, &p->w, &p->h);
    p->scale = std::clamp(scale, .5f, 2.f);
    glViewport(0, 0, p->w, p->h);
    glDisable(GL_SCISSOR_TEST);
    glClearColor(sky.r, sky.g, sky.b, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}
void Renderer::beginUI() {
    p->flushUi();
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_FOG);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width(), height(), 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}
void Renderer::present() {
    p->flushUi();
    SDL_GL_SwapWindow(p->window);
}
void Renderer::flush() {
    p->flushUi();
}
void Renderer::rect(Rect r, Color c) {
    p->uiQuad(0, r, c);
}
void Renderer::border(Rect r, Color c, float t) {
    rect({r.x, r.y, r.w, t}, c);
    rect({r.x, r.y + r.h - t, r.w, t}, c);
    rect({r.x, r.y, t, r.h}, c);
    rect({r.x + r.w - t, r.y, t, r.h}, c);
}
float Renderer::textWidth(const std::string& s, int size, TextStyle style) {
    if (s.empty())
        return 0;
    float x = 0;
    int px = std::clamp(int(std::round(size * p->scale)), 8, 48);
    const int weight = style.bold ? std::max(1, px / 16) : 0;
    auto& font = p->font(px);
    for (unsigned cp : codepoints(s))
        x += (p->glyph(font, px, cp).advance + weight) / p->scale;
    return x;
}
void Renderer::text(float x, float y, const std::string& s, Color c, int size, TextStyle style) {
    if (s.empty() || c.a <= 0)
        return;
    int px = std::clamp(int(std::round(size * p->scale)), 8, 48);
    const int weight = style.bold ? std::max(1, px / 16) : 0;
    auto& font = p->font(px);
    float start = x;
    for (unsigned cp : codepoints(s)) {
        if (cp == '\n') {
            x = start;
            y += size + 4;
            continue;
        }
        auto g = p->glyph(font, px, cp);
        const Rect box{std::round((x + g.left / p->scale) * p->scale) / p->scale,
                       std::round((y + (px - g.top) / p->scale) * p->scale) / p->scale, g.w / p->scale,
                       g.h / p->scale};
        for (int offset = 0; g.w > 0 && g.h > 0 && offset <= weight; ++offset) {
            const float left = box.x + offset / p->scale;
            const float topShift = style.italic ? g.top * .2f / p->scale : 0;
            const float bottomShift = style.italic ? (g.top - g.h) * .2f / p->scale : 0;
            p->uiQuad(font.texture, {{{left + topShift, box.y, g.u, g.v, c},
                                      {left + box.w + topShift, box.y, g.u + g.uw, g.v, c},
                                      {left + box.w + bottomShift, box.y + box.h, g.u + g.uw, g.v + g.vh, c},
                                      {left + bottomShift, box.y + box.h, g.u, g.v + g.vh, c}}});
        }
        const float advance = (g.advance + weight) / p->scale;
        if (style.underline)
            rect({x, y + px / p->scale, advance, 1 / p->scale}, c);
        if (style.strikethrough)
            rect({x, y + px * .6f / p->scale, advance, 1 / p->scale}, c);
        x += advance;
    }
}
void Renderer::image(Rect box, const std::string& path, Color c) {
    p->uiQuad(p->texture(path).id, box, c);
}
void Renderer::item(Rect box, const Json& v, int prestige, Color glint) {
    if (!v.isObject())
        return;
    auto& tex = p->itemTexture(v, prestige, glint);
    if (v.get("id", "") == "pet") {
        auto face = tex.id;
        auto fur = p->itemTexture(v, prestige, glint, true).id;
        float x = box.x + box.w * .1f, y = box.y + box.h * .1f, w = box.w * .8f, h = box.h * .8f;
        auto plane = [&](GLuint texture, Color c, std::array<std::array<float, 2>, 4> points) {
            std::array<Impl::UiVertex, 4> corners;
            for (int i = 0; i < 4; ++i)
                corners[i] = {points[i][0], points[i][1], i == 1 || i == 2 ? 1.f : 0.f, i >= 2 ? 1.f : 0.f,
                              c};
            p->uiQuad(texture, corners);
        };
        plane(fur, {1, 1, 1, 1},
              {{{x, y + h * .18f}, {x + w * .53f, y}, {x + w, y + h * .25f}, {x + w * .47f, y + h * .43f}}});
        plane(face, {.96f, .96f, .98f, 1},
              {{{x, y + h * .18f}, {x + w * .47f, y + h * .43f}, {x + w * .47f, y + h}, {x, y + h * .75f}}});
        plane(fur, {.75f, .76f, .82f, 1},
              {{{x + w * .47f, y + h * .43f},
                {x + w, y + h * .25f},
                {x + w, y + h * .82f},
                {x + w * .47f, y + h}}});
    } else
        p->uiQuad(tex.id, box, {1, 1, 1, 1});
    int count = v.get("count", 1).asInt();
    if (count > 1) {
        std::string s = std::to_string(count);
        float x = box.x + box.w - textWidth(s, 17) - 1, y = box.y + box.h - 20;
        text(x + 1, y + 1, s, {0, 0, 0, 1}, 17);
        text(x - 1, y - 1, s, {0, 0, 0, 1}, 17);
        text(x, y, s, {1, 1, 1, 1}, 17);
    }
}
void Renderer::setHudScale(Rect origin, float factor) {
    p->hudOrigin = origin;
    p->hudScale = factor;
}
Rect Renderer::hudBounds(Rect r) const {
    const auto& origin = p->hudOrigin;
    const float scale = p->hudScale;
    return {origin.x + (r.x - origin.x) * scale, origin.y + (r.y - origin.y) * scale,
            r.w * scale, r.h * scale};
}
void Renderer::clip(Rect r) {
    r = hudBounds(r);
    p->uiClipped = true;
    p->uiScissor = {int(r.x * p->scale), int(p->h - (r.y + r.h) * p->scale), int(r.w * p->scale),
                    int(r.h * p->scale)};
}
void Renderer::unclip() {
    p->uiClipped = false;
}
void Renderer::world(const Mine& mine, Vec3 eye, float yaw, float pitch, float fov) {
    p->flushUi();
    if (p->atlasStyle != mine.quarryStyle())
        p->makeAtlas(mine.quarryStyle());
    glDisable(GL_BLEND);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, .5f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    perspective(fov, float(p->w) / p->h);
    glRotatef(-pitch * 180 / 3.14159265f, 1, 0, 0);
    glRotatef(-yaw * 180 / 3.14159265f, 0, 1, 0);
    glTranslatef(-eye.x, -eye.y, -eye.z);
    p->bindTerrain(mine);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    if (p->terrain.size() != mine.chunks().size()) {
        for (auto& m : p->terrain)
            p->deleteBuffers(1, &m.vbo);
        p->terrain.clear();
        p->terrain.resize(mine.chunks().size());
    }
    const float tangent = std::tan(fov * 3.14159265f / 360);
    const Vec3 forward{-std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
    const Vec3 right{std::cos(yaw), 0, -std::sin(yaw)};
    const Vec3 up{std::sin(yaw) * std::sin(pitch), std::cos(pitch), std::cos(yaw) * std::sin(pitch)};
    const Vec3 horizontal = forward * (tangent * float(p->w) / p->h), vertical = forward * tangent;
    const std::array<Vec3, 6> normals = {
        horizontal + right, horizontal - right, vertical + up, vertical - up, forward, forward * -1};
    const float offsets[] = {0, 0, 0, 0, -.05f, 160};
    p->mesh(p->shell, mine.shellMesh());
    for (size_t i = 0; i < p->terrain.size(); ++i) {
        const auto& chunk = mine.chunks()[i];
        if (chunk.vertices.empty())
            continue;
        bool visible = true;
        for (size_t plane = 0; plane < normals.size(); ++plane) {
            const auto n = normals[plane];
            const Vec3 corner{n.x >= 0 ? chunk.maximum.x : chunk.minimum.x,
                              n.y >= 0 ? chunk.maximum.y : chunk.minimum.y,
                              n.z >= 0 ? chunk.maximum.z : chunk.minimum.z};
            const auto relative = corner - eye;
            if (n.x * relative.x + n.y * relative.y + n.z * relative.z + offsets[plane] < -.001f) {
                visible = false;
                break;
            }
        }
        if (visible)
            p->mesh(p->terrain[i], chunk);
        else
            ++p->stats.culledChunks;
    }
    p->bindBuffer(GL_ARRAY_BUFFER, 0);
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);
    glDisable(GL_ALPHA_TEST);
}
void Renderer::selection(Cell c, float progress, bool golden) {
    glEnable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    color(golden ? Color{1, .94f, .4f, 1} : Color{0, 0, 0, .65f});
    glLineWidth(1);
    float x = c.x - .5f, y = c.y - .5f, z = c.z - .5f;
    glDepthFunc(GL_LEQUAL);
    glBegin(GL_LINES);
    for (int axis = 0; axis < 3; ++axis)
        for (int a = 0; a < 2; ++a)
            for (int b = 0; b < 2; ++b) {
                float v[3] = {x, y, z};
                v[(axis + 1) % 3] += a;
                v[(axis + 2) % 3] += b;
                glVertex3fv(v);
                v[axis] += 1.f;
                glVertex3fv(v);
            }
    glEnd();
    glDepthFunc(GL_LESS);
    if (golden)
        color({1, .68f, .04f, .73f});
    else {
        if (progress <= 0)
            return;
        glEnable(GL_TEXTURE_2D);
        auto& crack = p->texture("textures/mining_crack.png");
        glBindTexture(GL_TEXTURE_2D, crack.id);
        color({1, 1, 1, std::clamp(progress, 0.f, 1.f)});
    }
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(0, -1);
    glBegin(GL_QUADS);
    for (int axis = 0; axis < 3; ++axis)
        for (int side = 0; side < 2; ++side)
            for (int i = 0; i < 4; ++i) {
                float v[3] = {x, y, z};
                v[axis] += side;
                v[(axis + 1) % 3] += (i == 1 || i == 2);
                v[(axis + 2) % 3] += (i >= 2);
                glTexCoord2f(i == 1 || i == 2 ? 1 : 0, i >= 2 ? 1 : 0);
                glVertex3fv(v);
            }
    glEnd();
    glDisable(GL_POLYGON_OFFSET_FILL);
}
void Renderer::companion(const PetCompanion& companion, const Json& pet, float yaw, float pitch) {
    if (!companion.visible())
        return;
    p->flushUi();
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, .1f);
    glDisable(GL_CULL_FACE);
    glEnable(GL_TEXTURE_2D);
    const auto position = companion.position();
    const auto scale = companion.scale();
    glPushMatrix();
    glTranslatef(position.x, position.y, position.z);
    glRotatef(companion.facing() * 180 / 3.14159265f, 0, 1, 0);
    glRotatef(companion.tilt() * 180 / 3.14159265f, 0, 0, 1);
    glScalef(PetCompanion::Size * scale.x, PetCompanion::Size * scale.y, PetCompanion::Size * scale.z);
    p->petCube(pet, {1, 1, 1, 1}, .5f);
    glPopMatrix();

    // draw the name in world space so terrain also hides it behind walls.
    glEnable(GL_BLEND);
    const std::string name = pet.get("mood", "Joyful").asString() + " " +
                             pet.get("pet_type", "Rabbit").asString();
    glPushMatrix();
    glTranslatef(position.x, position.y, position.z);
    glRotatef(yaw * 180 / 3.14159265f, 0, 1, 0);
    glRotatef(pitch * 180 / 3.14159265f, 1, 0, 0);
    // keep the label above the visible top edge when looking down at the pet.
    const float top = PetCompanion::Size * scale.y * .5f * std::cos(pitch) +
                      PetCompanion::Radius * std::abs(std::sin(pitch));
    glTranslatef(0, top + .20f, 0);
    glScalef(.007f, -.007f, .007f);
    glDepthMask(GL_FALSE);
    const float left = -textWidth(name, 16) * .5f;
    text(left + 1, 1, name, {0, 0, 0, .85f}, 16);
    text(left, 0, name, p->petColor(pet), 16);
    p->flushUi();
    glDepthMask(GL_TRUE);
    glPopMatrix();
    glDisable(GL_ALPHA_TEST);
}

float WalkCycle::advance(Vec3 displacement, float dt) {
    const float distance = std::hypot(displacement.x, displacement.z);
    if (dt <= 0 || distance > 4) {
        phase = amount = 0;
        return 0;
    }
    // use rendered travel so infrequent network samples cannot cancel opposite steps.
    phase = std::fmod(phase + distance * 1.9f, 6.283185f);
    const float target = std::min(1.f, distance / (dt * 5));
    amount += (target - amount) * (1 - std::exp(-14 * dt));
    return amount * std::sin(phase);
}

void Renderer::playerName(const std::string& name, Vec3 feet, float yaw, float pitch, float distance,
                          bool sneaking, const std::string& role, const std::string& blocks) {
    if (name.empty() || distance >= (sneaking ? 32.f : 64.f))
        return;
    p->flushUi();
    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT);
    glPushMatrix();
    glTranslatef(feet.x, feet.y + (sneaking ? 2.05f : 2.3f), feet.z);
    glRotatef(yaw * 180 / 3.14159265f, 0, 1, 0);
    glRotatef(pitch * 180 / 3.14159265f, 1, 0, 0);
    glScalef(.013f, -.013f, .013f);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    // standing names stay faintly visible through walls. crouching hides them behind cover.
    if (sneaking)
        glEnable(GL_DEPTH_TEST);
    else
        glDisable(GL_DEPTH_TEST);
    auto line = roleBadge(role);
    line.push_back({line.empty() ? name : " " + name, {1, 1, 1, 1}});
    float nameWidth = 0;
    for (const auto& span : line)
        nameWidth += textWidth(span.text, 16);
    const float countWidth = blocks.empty() ? 0 : textWidth(blocks, 13);
    const float statWidth = blocks.empty() ? 0 : countWidth + textWidth(" blocks mined", 13);
    const float top = blocks.empty() ? 0 : -25;
    rect({-nameWidth / 2 - 4, top - 2, nameWidth + 8, 22}, {0, 0, 0, .22f});
    if (!blocks.empty())
        rect({-statWidth / 2 - 4, -2, statWidth + 8, 19}, {0, 0, 0, .22f});
    const auto drawTag = [&](float alpha) {
        float x = -nameWidth / 2;
        for (const auto& span : line) {
            auto ink = span.color;
            ink.a = alpha;
            text(x, top, span.text, ink, 16);
            x += textWidth(span.text, 16);
        }
        if (!blocks.empty()) {
            text(1 - statWidth / 2, 1, blocks + " blocks mined", {0, 0, 0, alpha}, 13);
            text(-statWidth / 2, 0, blocks, {1, .68f, .14f, alpha}, 13);
            text(-statWidth / 2 + countWidth, 0, " blocks mined", {1, .87f, .53f, alpha}, 13);
        }
        p->flushUi();
    };
    drawTag(sneaking ? .55f : .13f);
    if (!sneaking) {
        glEnable(GL_DEPTH_TEST);
        drawTag(1);
    }
    glPopMatrix();
    glPopAttrib();
}

void Renderer::boss(const Json& state, Vec3 origin) {
    if (!state.get("active", false).asBool())
        return;
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, p->texture("textures/prisontest_stone.png").id);
    drawTitan(state, origin);
}

void Renderer::playerEffect(const std::string& id, Vec3 feet, float yaw, float pitch, float dt,
                            const std::string& uuid, const std::string& tint) {
    if (id.empty()) {
        p->effects.erase(uuid);
        return;
    }
    auto& state = p->effects[uuid];
    if (state.id != id) {
        state = {};
        state.id = id;
    }
    state.visible = true;
    auto& trail = state.trail;
    state.time += dt;
    const float time = state.time;
    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    const auto spark = [&](Vec3 at, float size, Color ink, bool star = false) {
        glPushMatrix();
        glTranslatef(at.x, at.y, at.z);
        glRotatef(yaw * 57.29578f, 0, 1, 0);
        glRotatef(pitch * 57.29578f, 1, 0, 0);
        color(ink);
        if (star) {
            quad({-size * 1.5f, -size / 2, size * 3, size});
            quad({-size / 2, -size * 2.5f, size, size * 5});
            color({1, 1, 1, ink.a});
        }
        quad({-size / 2, -size / 2, size, size});
        glPopMatrix();
    };
    if (id == "blood" || id == "rainbow") {
        for (auto& point : trail)
            point.age += dt;
        while (!trail.empty() && trail.front().age >= .85f)
            trail.pop_front();
        const Vec3 delta = trail.empty() ? Vec3{} : feet - trail.back().feet;
        const float distance = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
        if (distance > 9)
            trail.clear();
        if (trail.empty() || distance > .008f)
            trail.push_back({feet, 0});
        while (trail.size() > 60)
            trail.pop_front();
        constexpr Color spectrum[] = {{.76f,.32f,1,1}, {.26f,.47f,1,1}, {.19f,.9f,1,1},
                                      {.34f,1,.49f,1}, {1,.9f,.22f,1}, {1,.31f,.32f,1}};
        for (const auto& point : trail) {
            const float fade = 1 - point.age / .85f;
            auto pos = point.feet;
            if (id == "rainbow") {
                for (auto ink : spectrum) {
                    pos.y += .072f;
                    ink.a = fade;
                    spark(pos, .085f, ink);
                }
            } else {
                pos.x += .14f * std::sin(25 * pos.z + 17 * pos.x);
                pos.y += .055f + .32f * fade * fade;
                spark(pos, .11f * fade, {.94f, .04f, .1f, fade});
                spark(pos + Vec3{.09f,.09f,0}, .05f * fade, {.64f,.01f,.06f,fade});
            }
        }
    } else {
        const int count = id == "stars" ? 9 : 24;
        for (int i = 0; i < count; ++i) {
            const float t = std::fmod(time * (id == "fire" ? 1.2f : .48f) + i * .618f, 1.f);
            const float angle = time * 1.6f + i * 2.4f;
            Vec3 pos = feet + Vec3{.55f * std::cos(angle), 0, .55f * std::sin(angle)};
            if (id == "stars") {
                pos.y += 1.38f + .45f * std::sin(angle * 2);
                spark(pos, .023f + .014f * std::sin(t * 6.28f), {1,.78f,.17f,1}, true);
            } else if (id == "fire") {
                pos.y += .06f + t * .78f;
                spark(pos, .105f - t * .08f, {1, .19f + .7f * t, .05f, 1 - t * t});
            } else if (id == "snow") {
                pos.y += 2.2f - 2 * t;
                if (!tint.empty())
                    pos.x += .18f * std::sin(8 * t + i);
                spark(pos, .026f, hexColor(tint, {.64f,.89f,1,.86f}), i % 4 == 0);
            } else if (id == "void") {
                const float phase = time * 2 + (i / 2) * .39f + (i % 2) * 3.14159f;
                spark(feet + Vec3{.56f * std::cos(phase), .17f + (i / 2) * .14f, .56f * std::sin(phase)},
                      .069f, {.72f,.28f,1,.85f});
            }
        }
    }
    glPopAttrib();
}

void Renderer::billboard(Vec3 position, float size, const std::string& path, float yaw, float pitch) {
    glEnable(GL_BLEND);
    glPushMatrix();
    glTranslatef(position.x, position.y, position.z);
    glRotatef(yaw * 180 / 3.14159265f, 0, 1, 0);
    glRotatef(pitch * 180 / 3.14159265f, 1, 0, 0);
    glDisable(GL_CULL_FACE);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, .1f);
    glBindTexture(GL_TEXTURE_2D, p->texture(path).id);
    color({1, 1, 1, 1});
    quad({-size * .5f, -size * .5f, size, size}, 0, 1, 1, 0);
    glPopMatrix();
}
bool Renderer::project(Vec3 point, Vec3 eye, float yaw, float pitch, float fov, float& x, float& y) const {
    Vec3 relative = point - eye;
    Vec3 forward{-std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
    float depth = relative.x * forward.x + relative.y * forward.y + relative.z * forward.z;
    if (depth <= .05f)
        return false;
    float horizontal = relative.x * std::cos(yaw) - relative.z * std::sin(yaw);
    float vertical = relative.x * std::sin(yaw) * std::sin(pitch) + relative.y * std::cos(pitch) +
                     relative.z * std::cos(yaw) * std::sin(pitch);
    float tangent = std::tan(fov * 3.14159265f / 360);
    x = width() * (.5f + horizontal / (depth * tangent * (float(p->w) / p->h)) * .5f);
    y = height() * (.5f - vertical / (depth * tangent) * .5f);
    if (x < -210 || x > width() + 210 || y < -50 || y > height() + 50)
        return false;
    return true;
}

void Renderer::mineHologram(const Mine& mine, Vec3 eye, float yaw, float pitch, float fov, int rank,
                            const Json& shaft) {
    float x, y;
    if (!project({0, float(mine.maximum().y + 4), float(mine.maximum().z - 1)}, eye, yaw, pitch, fov, x, y))
        return;
    const Color tint = rankColor(p->data, rank);
    std::array<std::string, 2> lines = {"Your Mine",
                                        std::to_string(int(std::round(mine.minedRatio() * 100))) + "% mined"};
    if (shaft.isObject() && shaft.get("active", false) == true) {
        lines[0] = "Shaft Floor " + shaft["floor"]["depth"].asString();
        lines[1] = shaft["progress"].asInt() >= shaft["floor"]["goal"].asInt()
                       ? "Cleared · /shaft to descend"
                       : shaft["progress"].asString() + "/" + shaft["floor"]["goal"].asString() + " blocks";
    }
    for (int line = 0; line < 2; ++line) {
        float left = x - textWidth(lines[line], 18) * .5f;
        float top = y - 23 + line * 23;
        text(left + 2, top + 2, lines[line], {0, 0, 0, 1}, 18);
        text(left, top, lines[line], tint, 18);
    }
}
PlayerCamera playerCamera(const Mine& mine, Vec3 eye, float yaw, float pitch, ViewMode view) {
    if (view == ViewMode::First)
        return {eye, yaw, pitch, false};
    const bool front = view == ViewMode::Front;
    const Vec3 forward{-std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
    const Vec3 direction = forward * (front ? 1.f : -1.f);
    float distance = 4;
    // probe the camera corners too, so the near plane stays out of adjacent walls.
    for (float x : {-.12f, .12f})
        for (float y : {-.12f, .12f})
            for (float z : {-.12f, .12f}) {
                auto hit = mine.raycast(eye + Vec3{x, y, z}, direction, distance);
                if (hit.hit)
                    distance = std::max(0.f, hit.distance - .12f);
            }
    if (distance < .75f)
        return {eye, yaw, pitch, false};
    return {eye + direction * distance, yaw + (front ? 3.14159265f : 0.f), front ? -pitch : pitch, true};
}

namespace {
constexpr Color workwear{.94f, .39f, .09f, 1}, glove{.21f, .22f, .26f, 1},
    trim{1, .79f, .29f, 1}, coal{.1f, .11f, .14f, 1}, steel{.64f, .68f, .72f, 1};
constexpr Color slate{.32f, .36f, .42f, 1}, brass{.76f, .42f, .1f, 1}, ivory{1, .92f, .69f, 1};

void minerBox(float x, float y, float z, float w, float h, float d, Color paint, bool openBack = false) {
    constexpr int faces[][4] = {{0, 2, 3, 1}, {4, 5, 7, 6}, {0, 4, 6, 2},
                                {1, 3, 7, 5}, {2, 6, 7, 3}, {0, 1, 5, 4}};
    constexpr float light[] = {.94f, .86f, .72f, .76f, 1.f, .54f};
    glBegin(GL_QUADS);
    for (int face = 0; face < 6; ++face) {
        if (openBack && face == 1)
            continue;
        glColor3f(paint.r * light[face], paint.g * light[face], paint.b * light[face]);
        for (int corner : faces[face])
            glVertex3f(x + (corner & 1 ? w : -w) / 2, y + (corner & 2 ? h : -h) / 2,
                       z + (corner & 4 ? d : -d) / 2);
    }
    glEnd();
}

void minerArm(Color jacket) {
    minerBox(0, 1.5f, 0, 4.1f, 1, 4.1f, slate);
    minerBox(0, .5f, 0, 4.1f, 1, 4.1f, glove);
    minerBox(0, -.75f, 0, 4, 1.5f, 4, jacket);
    minerBox(0, -2, 0, 4, 1, 4, ivory);
    minerBox(0, -3, 0, 4, 1, 4, trim);
    minerBox(0, -4.25f, 0, 4, 1.5f, 4, jacket);
    minerBox(0, -5.5f, 0, 4.2f, 1, 4.2f, slate);
    minerBox(0, -6.5f, 0, 4.2f, 1, 4.2f, coal);
    minerBox(0, -8, 0, 4, 2, 4, glove);
    minerBox(0, -9.5f, 0, 4, 1, 4, coal);
    for (int side : {-1, 1}) {
        minerBox(side * 2, -.8f, 0, .2f, 1.5f, 2, glove);
        minerBox(side * 2.1f, -.8f, 0, .2f, .65f, 1, trim);
        minerBox(side * 2, -8, 0, .15f, 1, 2, slate);
    }
    minerBox(0, -8, -2, 3, 1, .25f, steel);
}
} // namespace

void Renderer::player(const PlayerRenderState& a) {
    const auto jacket = a.skin ? hexColor((*a.skin)["jacket"].asString(), a.jacket) : a.jacket;
    auto parts = [](const Json& boxes) {
        for (const auto& b : boxes)
            minerBox(b[0].asFloat(), b[1].asFloat(), b[2].asFloat(), b[3].asFloat(),
                     b[4].asFloat(), b[5].asFloat(), hexColor(b[6].asString()));
    };
    p->flushUi();
    glPushMatrix();
    glDisable(GL_CULL_FACE);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);
    glTranslatef(a.feet.x, a.feet.y, a.feet.z);
    glRotatef(a.yaw * 57.29578f, 0, 1, 0);
    glScalef(.055f, .055f, .055f);
    const float breath = std::sin(a.idle * 2.2f);
    const float strike = std::sin(a.swing * 3.14159265f);
    const float stride = a.stride * (1 - .45f * a.crouch);
    const float lean = 28 * a.crouch;
    glTranslatef(0, -.95f * stride * stride, 0);
    for (int side : {-1, 1}) {
        glPushMatrix();
        glTranslatef(side * 2, 12 - .4f * a.crouch, 3 * a.crouch);
        glRotatef(14 * a.crouch + side * 36 * stride, 1, 0, 0);
        minerBox(0, -5, 0, 3.96f, 10, 4, glove);
        minerBox(0, -10.5f, -.3f, 4, 3, 4.6f, coal);
        minerBox(0, -8, 0, 4, 1, 4.4f, jacket);
        minerBox(0, -6, -2, 3, 3, .3f, coal);
        minerBox(0, -5.5f, -2.2f, 2, 1, .2f, slate);
        minerBox(side * .5f, -4, 2, 2, 1, .2f, slate);
        minerBox(0, -10.5f, -2.6f, 3, 1, .2f, slate);
        minerBox(0, -11.6f, -.3f, 3.85f, .8f, 4.7f, glove);
        glPopMatrix();
    }
    glTranslatef(0, 12 - .4f * a.crouch + .13f * breath, 3 * a.crouch);
    glRotatef(-lean, 1, 0, 0);
    glTranslatef(0, -12, 0);
    glRotatef(6 * stride, 0, 1, 0);
    if (a.wings) {
        for (int side : {-1, 1}) {
            glPushMatrix();
            glScalef(side, 1, 1);
            glRotatef(-9 - 6 * breath - 12 * std::abs(stride), 0, 1, 0);
            parts((*a.wings)["wing"]);
            glPopMatrix();
        }
    }
    if (a.cape) {
        const auto& cape = *a.cape;
        glPushMatrix();
        glTranslatef(0, 23.8f, 2.7f);
        glRotatef(-a.capeSway, 0, 0, 1);
        glRotatef(-9 - a.capeLift - 7 * std::abs(stride) - 2 * breath, 1, 0, 0);
        Color palette[5];
        for (int i = 0; i < 5; ++i) {
            const auto rgb = cape["palette"][i].asUInt();
            palette[i] = {(rgb >> 16) / 255.f, ((rgb >> 8) & 255) / 255.f, (rgb & 255) / 255.f, 1};
            if (a.lockedCapePreview) {
                const float gray = .3f * palette[i].r + .59f * palette[i].g + .11f * palette[i].b;
                palette[i] = {gray, gray, gray, 1};
            }
        }
        minerBox(0, -8, 0, 10, 16, 1, palette[0], true);
        glBegin(GL_QUADS);
        for (int row = 0; row < 16; ++row) {
            for (int col = 0; col < 10; ++col) {
                const int ink = cape["pixels"][row].asCString()[col] - '0';
                color(palette[ink]);
                const float x = col - 5, y = -row;
                glVertex3f(x, y, .5f);
                glVertex3f(x, y - 1, .5f);
                glVertex3f(x + 1, y - 1, .5f);
                glVertex3f(x + 1, y, .5f);
            }
        }
        glEnd();
        glPopMatrix();
    }
    minerBox(0, 18, 0, 8, 12, 4, jacket);
    if (a.skin) {
        parts((*a.skin)["body"]);
    } else {
        minerBox(0, 23.2f, 0, 4.5f, 2.4f, 4.6f, coal);
        minerBox(0, 18, -2, .65f, 8, .2f, glove);
        minerBox(0, 21.5f, -2.15f, .75f, 1, .2f, steel);
        minerBox(0, 18, 2.1f, 3, 3, .2f, glove);
        minerBox(0, 18, 2.25f, 1, 2, .2f, trim);
        minerBox(0, 18.5f, 2.27f, 2, 1, .2f, trim);
        minerBox(0, 13, 0, 8.2f, 2, 4.2f, coal);
        minerBox(0, 13, -2.2f, 2, 1.5f, .4f, steel);
        for (int side : {-1, 1}) {
            minerBox(side * 2, 19, 0, 1, 2, 4.4f, trim);
            minerBox(side * 2, 22.6f, 0, 1, 3.2f, 4.4f, trim);
            minerBox(side * 2, 17, -2.2f, 2, 2, .4f, glove);
            minerBox(side * 2, 17.5f, -2.45f, 2, 1, .2f, slate);
            minerBox(side * 2, 20.5f, 0, 1, 1, 4.4f, ivory);
            minerBox(side * 2.8f, 13, 0, 1.8f, 2.4f, 4.4f, glove);
            minerBox(side * 2.8f, 13.5f, -2.25f, 1.8f, .7f, .2f, brass);
        }
    }
    glPushMatrix();
    glTranslatef(0, 24, 0);
    glRotatef(lean, 1, 0, 0);
    glRotatef(a.headTurn * 57.29578f - 6 * stride, 0, 1, 0);
    glRotatef(a.pitch * 57.29578f, 1, 0, 0);
    if (a.skin) {
        parts((*a.skin)["head"]);
    } else {
        minerBox(0, 4, 0, 8, 8, 8, {.8f, .52f, .35f, 1});
        minerBox(0, 4, 2.15f, 8.2f, 7, 4.3f, coal);
        minerBox(0, 1, -4, 4, 2, .3f, {.34f, .19f, .13f, 1});
        minerBox(0, 1.25f, -4.2f, 2, .65f, .2f, {.61f, .34f, .22f, 1});
        for (int side : {-1, 1}) {
            minerBox(side * 2, 3.6f, -4, 2, 1, .25f, {1, 1, 1, 1});
            minerBox(side * 1.55f, 3.6f, -4.2f, 1, 1, .25f, coal);
            minerBox(side * 2, 4.8f, -4, 2, .55f, .35f, coal);
            minerBox(side * 3.5f, 4, -4, 1, 3, .15f, {.37f, .22f, .14f, 1});
            minerBox(side * 2.5f, 2.5f, -4, 1, .65f, .2f, {.68f, .39f, .25f, 1});
        }
        minerBox(0, 7, 0, 8.6f, 3, 8.6f, trim);
        minerBox(0, 7, 0, 8.8f, 1, 8.8f, glove);
        minerBox(0, 8.5f, 0, 2, .8f, 8.7f, ivory);
        for (int side : {-1, 1}) {
            minerBox(side * 4.2f, 5, 0, 1, 3, 3, glove);
            minerBox(side * 4.7f, 5, 0, .4f, 2, 2, brass);
            minerBox(side * 3, 7, 0, 1, 1.1f, 8.9f, steel);
        }
        minerBox(0, 6, -.6f, 9, 1, 10, {.95f, .52f, .08f, 1});
        minerBox(0, 7, -4.6f, 3, 3, 1.5f, glove);
        minerBox(0, 7, -5.35f, 2.5f, 2.5f, .3f, brass);
        minerBox(0, 7, -5.5f, 2, 2, .5f, {1, 1, .78f, 1});
    }
    glPopMatrix();
    for (int side : {-1, 1}) {
        const bool holding = (side < 0) == a.left;
        const bool carrying = holding && a.item.isObject();
        const bool pickaxe = carrying && a.item.get("id", "") == "pickaxe";
        glPushMatrix();
        glTranslatef(side * 6, 22, 0);
        glRotatef(side * (4 + breath * 2), 0, 0, 1);
        float arm = -side * stride * 27;
        if (carrying)
            arm = arm * .5f + 18;
        glRotatef(arm + 5 * a.crouch + (holding ? strike * 82 : 0), 1, 0, 0);
        minerArm(jacket);
        if (carrying) {
            glPushMatrix();
            if (pickaxe)
                glTranslatef(0, -8.5f, 0);
            else
                glTranslatef(0, -8, -2);
            glRotatef(90, 0, 1, 0);
            glEnable(GL_TEXTURE_2D);
            glColor3f(1, 1, 1);
            if (a.item.get("id", "") == "pet") {
                glScalef(6, 6, 6);
                p->petCube(a.item, a.glint);
            } else {
                auto& texture = p->itemTexture(a.item, a.tier, a.glint);
                if (pickaxe) {
                    // pivot around the lower handle, keeping the shaft inside the glove.
                    glRotatef(-side * 10, 0, 1, 0);
                    glRotatef(-35, 0, 0, 1);
                    glTranslatef(3.5f, 3.5f, 0);
                }
                glScalef(14, 14, 14);
                glBindTexture(GL_TEXTURE_2D, texture.id);
                p->heldItem(texture);
            }
            glDisable(GL_TEXTURE_2D);
            glPopMatrix();
        }
        glPopMatrix();
    }
    glPopMatrix();
    glColor3f(1, 1, 1);
}

void Renderer::previewPlayer(Rect box, PlayerRenderState actor, float mx, float my, bool rear) {
    p->flushUi();
    glClear(GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width(), height(), 0, -200, 200);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    float x = box.x + box.w / 2;
    glTranslatef(x, box.y + box.h - 4, 0);
    float scale = (box.h - 10) / 1.8f;
    glScalef(scale, -scale, scale);
    actor.feet = {};
    actor.headTurn = std::clamp((mx - x) / 330, -.7f, .7f);
    actor.yaw = rear ? 0.f : 3.14159265f + actor.headTurn * .4f;
    actor.pitch = std::clamp((box.y + 21 - my) / 300, -.45f, .45f);
    actor.stride = actor.swing = 0;
    player(actor);
    playerEffect(actor.effect, {}, 0, 0, 1.f / 60, "preview", actor.effectColor);
    beginUI();
}

void Renderer::held(const Json& value, int prestige, const Json& settings, float swing, float lower, float bob, const Json* skin) {
    p->flushUi();
    glEnable(GL_BLEND);
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, .1f);
    perspective(settings.get("hand_fov", 72).asFloat(), float(p->w) / p->h);
    // mirror the complete held layer, including the model, arm and swing.
    glScalef(settings.get("left_handed", false).asBool() ? -1.f : 1.f, 1, 1);
    const float motion = std::sin(swing * 3.14159f);
    glTranslatef(.025f * bob, -.85f * lower - .025f * std::abs(bob), 0);
    glTranslatef(.58f - motion * .15f, -.43f - motion * .06f, -1.05f + motion * .06f);
    glRotatef(-motion * 51.57f, 1, 0, 0);
    glRotatef(-motion * 22.92f, 0, 0, 1);
    glRotatef(-8, 0, 1, 0);
    float s = (value.isObject() ? settings.get("held_item_scale", 1).asFloat() : 1.f) * .42f;
    glScalef(s, s, s);
    if (!value.isObject()) {
        glDisable(GL_TEXTURE_2D);
        glTranslatef(.22f, -.94f, .6f);
        glRotatef(142, 1, 0, 0);
        glRotatef(-20, 0, 0, 1);
        glScalef(.14f, .14f, .14f);
        minerArm(skin ? hexColor((*skin)["jacket"].asString(), workwear) : workwear);
        return;
    }
    Color glint = hexColor(settings.get("glint", "#b56cff").asString());
    bool pet = value.get("id", "") == "pet";
    glRotatef(pet ? 0 : settings.get("tool_angle", 90).asFloat(), 0, 1, 0);
    glEnable(GL_TEXTURE_2D);
    color({1, 1, 1, 1});
    if (pet)
        p->petCube(value, glint);
    else {
        auto& texture = p->itemTexture(value, prestige, glint);
        glBindTexture(GL_TEXTURE_2D, texture.id);
        p->heldItem(texture);
    }
}
void Renderer::screenshot(const std::filesystem::path& path) {
    p->flushUi();
    std::vector<unsigned char> pixels(p->w * p->h * 4), flipped(pixels.size());
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, p->w, p->h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    for (int y = 0; y < p->h; ++y)
        std::memcpy(&flipped[y * p->w * 4], &pixels[(p->h - y - 1) * p->w * 4], p->w * 4);
    png_image im{};
    im.version = PNG_IMAGE_VERSION;
    im.width = p->w;
    im.height = p->h;
    im.format = PNG_FORMAT_RGBA;
    auto file = imageFile(path, true);
    if (!file || !png_image_write_to_stdio(&im, file.get(), 0, flipped.data(), 0, nullptr))
        throw std::runtime_error("Screenshot failed");
}
const RenderStats& Renderer::stats() const {
    return p->stats;
}
} // namespace prison
