#include "ui_internal.hpp"
#include <cstring>

namespace prison {
void UI::Impl::dragHud() {
    const float dx = mouseX - downX, dy = mouseY - downY;
    auto& saved = ctx.settings["hud"][movingHud];
    Rect box = hudStart;
    if (hudEdgeX || hudEdgeY) {
        // project the pointer onto the dragged edge or diagonal, keeping the opposite side fixed.
        const float w = box.w * hudEdgeX, h = box.h * hudEdgeY;
        const float ratio = 1 + (dx * w + dy * h) / (w * w + h * h);
        float roomX = draw.width(), roomY = draw.height();
        if (hudEdgeX) roomX = hudEdgeX < 0 ? box.x + box.w : draw.width() - box.x;
        if (hudEdgeY) roomY = hudEdgeY < 0 ? box.y + box.h : draw.height() - box.y;
        const float limit = std::min({2.5f, hudStartScale * roomX / box.w, hudStartScale * roomY / box.h});
        const float scale = std::clamp(hudStartScale * ratio, std::min(.5f, limit), limit);
        saved["scale"] = scale;
        const float change = 1 - scale / hudStartScale;
        box.x = std::max(0.f, box.x + box.w * change * (1 - hudEdgeX) * .5f);
        box.y = std::max(0.f, box.y + box.h * change * (1 - hudEdgeY) * .5f);
    } else {
        box.x = std::clamp(box.x + dx, 0.f, std::max(0.f, draw.width() - box.w));
        box.y = std::clamp(box.y + dy, 0.f, std::max(0.f, draw.height() - box.h));
    }
    saved["x"] = box.x / draw.width();
    saved["y"] = box.y / draw.height();
}

void UI::Impl::eraseLast(std::string& text) {
    if (text.empty())
        return;
    std::size_t index = text.size() - 1;
    while (index > 0 && (static_cast<unsigned char>(text[index]) & 0xc0) == 0x80)
        --index;
    text.resize(index);
}

void UI::Impl::updateSlider() {
    if (sliderKey.empty())
        return;
    double fraction = std::clamp(double(mouseX - sliderBox.x) / sliderBox.w, 0.0, 1.0);
    double value = sliderMin + fraction * (sliderMax - sliderMin);
    ctx.settings[sliderKey] = std::round(value * 100) / 100;
}

void UI::Impl::rightClick(const Slot& value) {
    if (value.container == "preview")
        return;
    if (value.container == "inventory") {
        if (page == "pet_food" || page == "bin" || page == "combinecrystals") {
            const bool bin = page == "bin";
            const bool combine = page == "combinecrystals";
            auto& selection = bin ? binSelection : combine ? crystalSelection : petFoodSelection;
            if (value.index > 0 && value.item.isObject() &&
                (bin ? value.item["id"] != "pickaxe"
                     : combine ? value.item["id"] == "crystal" || value.item["id"] == "crystal_dust"
                               : value.item["id"] == "pet")) {
                if (selection.count(value.index))
                    selection.erase(value.index);
                else
                    selection[value.index] = value.item;
            }
        } else if (page == "combinemulti" && value.index > 0 && value.item.isObject()) {
            confirmAction = "combinemulti";
            confirmArgs = Json();
            confirmArgs["index"] = value.index;
            confirmArgs["item"] = value.item;
            setPage("confirm");
        } else
            apply(game.useItem(value.index));
    } else if (value.container != "hotbar")
        apply(game.transfer(value.container, value.index, "inventory"));
}

void UI::Impl::transferTo(const Slot& target) {
    if (selectedIndex < 0)
        return;
    if (target.container == selectedContainer && target.index == selectedIndex)
        return;
    Result result;
    if (selectedContainer == "inventory" && (target.container == "pet_food" || target.container == "pet") &&
        game.state["inventory_slots"][selectedIndex].get("id", "") == "pet_food") {
        Json args;
        args["index"] = selectedIndex;
        result = game.itemAction("feed", args);
    } else
        result = game.transfer(selectedContainer, selectedIndex, target.container, target.index);
    selectedContainer.clear();
    selectedIndex = -1;
    apply(result);
}

void UI::Impl::event(const SDL_Event& event) {
    if (event.type == SDL_WINDOWEVENT && (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST ||
                                          event.window.event == SDL_WINDOWEVENT_MINIMIZED)) {
        leftDown = false;
        if (!sliderKey.empty() || !movingHud.empty())
            settingsChanged();
        sliderKey.clear();
        movingHud.clear();
        if (ctx.playing && page.empty())
            setPage("pause");
        return;
    }
    if (event.type == SDL_MOUSEMOTION) {
        mouseX = event.motion.x / draw.scale();
        mouseY = event.motion.y / draw.scale();
        if (leftDown && !sliderKey.empty())
            updateSlider();
        if (leftDown && !movingHud.empty())
            dragHud();
        return;
    }
    if (event.type == SDL_MOUSEWHEEL && !page.empty()) {
        if (page == "help" && helpListBox.contains(mouseX, mouseY)) {
            helpListScroll = std::clamp(helpListScroll - event.wheel.y * 38.f, 0.f, helpListMaximum);
            return;
        }
        bool onItem = false;
        for (const auto& value : slots)
            if (value.box.contains(mouseX, mouseY) && value.item.isObject()) {
                onItem = true;
                const auto target = value.container + ":" + std::to_string(value.index);
                if (tooltipTarget != target) {
                    tooltipTarget = target;
                    tooltipScroll = 0;
                }
            }
        if (onItem)
            tooltipScroll -= event.wheel.y * 36.f;
        else
            scroll = std::clamp(scroll - event.wheel.y * 38.f, 0.f, scrollMaximum);
        return;
    }
    if (event.type == SDL_MOUSEBUTTONDOWN && !page.empty()) {
        mouseX = event.button.x / draw.scale();
        mouseY = event.button.y / draw.scale();
        if (page == "chat" && event.button.button == SDL_BUTTON_RIGHT)
            return;
        if (event.button.button == SDL_BUTTON_RIGHT) {
            for (auto it = slots.rbegin(); it != slots.rend(); ++it)
                if (it->box.contains(mouseX, mouseY)) {
                    Slot value = *it;
                    rightClick(value);
                    return;
                }
        }
        if (event.button.button != SDL_BUTTON_LEFT)
            return;
        if (leftDown)
            return;
        leftDown = true;
        downX = mouseX;
        downY = mouseY;
        for (auto it = buttons.rbegin(); it != buttons.rend(); ++it)
            if (it->box.contains(mouseX, mouseY)) {
                auto callback = it->press;
                ctx.playSound(ActionSound::Button);
                callback();
                return;
            }
        if (page == "chat")
            return;
        if (page == "hud") {
            for (auto it = hudBoxes.rbegin(); it != hudBoxes.rend(); ++it) {
                const Rect box = it->bounds;
                if (!Rect{box.x - 5, box.y - 5, box.w + 10, box.h + 10}.contains(mouseX, mouseY))
                    continue;
                movingHud = it->name;
                hudStart = box;
                hudStartScale = it->scale;
                hudEdgeX = mouseX <= box.x + 5 ? -1 : mouseX >= box.x + box.w - 5 ? 1 : 0;
                hudEdgeY = mouseY <= box.y + 5 ? -1 : mouseY >= box.y + box.h - 5 ? 1 : 0;
                return;
            }
            return;
        }
        for (auto it = slots.rbegin(); it != slots.rend(); ++it)
            if (it->box.contains(mouseX, mouseY)) {
                Slot value = *it;
                if (value.container == "preview")
                    return;
                if (selectedIndex >= 0 &&
                    (selectedContainer != value.container || selectedIndex != value.index)) {
                    transferTo(value);
                    return;
                }
                if (page == "bin" || page == "pet_food" || page == "combinemulti" ||
                    page == "combinecrystals") {
                    rightClick(value);
                    return;
                }
                if (value.item.isObject()) {
                    selectedContainer = value.container;
                    selectedIndex = value.index;
                }
                return;
            }
        field.clear();
        SDL_StopTextInput();
    }
    if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT) {
        mouseX = event.button.x / draw.scale();
        mouseY = event.button.y / draw.scale();
        if (leftDown && selectedIndex >= 0 && std::abs(mouseX - downX) + std::abs(mouseY - downY) > 5)
            for (const auto& value : slots)
                if (value.box.contains(mouseX, mouseY)) {
                    transferTo(value);
                    break;
                }
        leftDown = false;
        if (!sliderKey.empty() || !movingHud.empty())
            settingsChanged();
        sliderKey.clear();
        movingHud.clear();
    }
    if (event.type == SDL_TEXTINPUT && !field.empty()) {
        if (field == "chat" && chatOpeningKey && SDL_GetTicks() - chatOpened < 100 &&
            event.text.text[0] == chatOpeningKey && !event.text.text[1]) {
            chatOpeningKey = 0;
            return;
        }
        chatOpeningKey = 0;
        if (inputs[field].size() < 1024)
            inputs[field] += event.text.text;
        if (field == "help_search")
            searchHelp();
        return;
    }
    if (event.type != SDL_KEYDOWN || event.key.repeat)
        return;
    SDL_Keycode key = event.key.keysym.sym;
    if (!listening.empty()) {
        if (key != SDLK_ESCAPE) {
            ctx.settings[listening] = int(key);
            settingsChanged();
        }
        listening.clear();
        return;
    }
    if (key == SDLK_ESCAPE) {
        back();
        return;
    }
    if (!field.empty()) {
        if ((key == SDLK_RETURN || key == SDLK_KP_ENTER) && field == "help_search") {
            searchHelp();
            return;
        }
        if ((key == SDLK_RETURN || key == SDLK_KP_ENTER) && field == "import_path") {
            if (!inputs[field].empty())
                action("import", inputs[field]);
            return;
        }
        if (key == SDLK_BACKSPACE)
            eraseLast(inputs[field]);
        if ((event.key.keysym.mod & KMOD_CTRL) && key == SDLK_v) {
            char* text = SDL_GetClipboardText();
            if (text) {
                if (inputs[field].size() + std::strlen(text) <= 1024)
                    inputs[field] += text;
                SDL_free(text);
            }
        }
        if ((event.key.keysym.mod & KMOD_CTRL) && key == SDLK_a)
            inputs[field].clear();
        if (field == "help_search")
            searchHelp();
        if (page == "chat") {
            if (key == SDLK_UP && !history.empty()) {
                historyIndex = std::max(0, historyIndex - 1);
                inputs[field] = history[historyIndex];
            }
            if (key == SDLK_DOWN) {
                historyIndex = std::min(int(history.size()), historyIndex + 1);
                inputs[field] = historyIndex == int(history.size()) ? "" : history[historyIndex];
            }
            if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
                const std::string text = inputs[field];
                if (!text.empty()) {
                    history.push_back(text);
                    if (history.size() > 100)
                        history.erase(history.begin());
                    if (ctx.online && text == "/cosmetics") {
                        setPage("cosmetics");
                        return;
                    }
                    const auto verb = text.substr(0, text.find(' '));
                    bool serverCommand = false;
                    for (const auto name : {"/mine", "/spawn", "/leaderboard", "/lb", "/fly", "/seen", "/mute", "/ban", "/banip",
                                            "/unmute", "/unban", "/unbanip", "/warn",
                                            "/enchantcolor"}) {
                        if (SDL_strcasecmp(verb.c_str(), name) == 0) {
                            serverCommand = true;
                            break;
                        }
                    }
                    if (ctx.online && (text[0] != '/' || serverCommand))
                        action("say", text.substr(0, 256));
                    else if (text[0] == '/')
                        command(text);
                    else
                        ctx.say(LoreLine{{"You: ", hexColor("#b4d9ff")}, {text, foreground}});
                }
                setPage("");
            }
        }
        return;
    }
    if ((key == SDLK_RSHIFT || key == SDLK_F8) && ctx.playing) {
        setPage(page == "hud" ? "" : "hud");
        return;
    }
    if (ctx.playing && (key == ctx.settings["inventory_key"].asInt() || key == SDLK_TAB ||
                        key == ctx.settings["pickaxe_key"].asInt())) {
        setPage(page.empty() ? (key == ctx.settings["inventory_key"].asInt() ? "inventory" : "pick") : "");
        return;
    }
    if (ctx.playing && page.empty() && (key == SDLK_t || key == SDLK_SLASH)) {
        setPage("chat");
        chatOpeningKey = key == SDLK_SLASH ? '/' : 't';
        chatOpened = SDL_GetTicks();
        if (key == SDLK_SLASH)
            inputs["chat"] = "/";
    }
}

} // namespace prison
