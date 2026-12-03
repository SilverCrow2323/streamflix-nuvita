local C = sf.colors
local tabs = { "HOME", "FILMS", "SERIES", "SAVED", "LIBRARY", "SOURCES", "LIVE TV" }

local function rect(x, y, w, h, color)
    sf.rect(x, y, w, h, color)
end

local function text(x, y, size, color, value)
    sf.text(x, y, size, color, tostring(value or ""))
end

local function tab_label(index)
    return tabs[index + 1] or "STREAMFLIX"
end

function draw(state)
    if state.player_active then
        rect(0, 0, 960, 72, C.surface)
        text(36, 44, 21, C.accent, "STREAMFLIX")
        text(264, 44, 17, C.white, state.status or "CONNECTING")
        rect(0, 472, 960, 72, C.surface)
        text(36, 502, 18, C.white, state.player_title or "NOW PLAYING")
        text(36, 530, 16, C.muted, "CROSS  PAUSE / RESUME       CIRCLE  STOP")
        return
    end

    local active = math.max(0, math.min(6, tonumber(state.tab) or 0))
    local selected = tonumber(state.selected) or 0
    local items = state.items or {}
    local count = #items

    rect(0, 0, 960, 544, C.background)
    rect(0, 0, 960, 82, C.surface)
    rect(0, 80, 960, 2, C.line)

    text(38, 48, 30, C.accent, "STREAMFLIX")
    text(268, 46, 17, C.muted, "NUVITA")
    text(852, 46, 17, C.white, "VITA")

    for i, label in ipairs(tabs) do
        local x = 34 + (i - 1) * 128
        if i - 1 == active then
            rect(x - 9, 91, 112, 42, C.raised)
            rect(x - 9, 91, 4, 42, C.accent)
            text(x, 119, 16, C.white, label)
        else
            text(x, 119, 16, C.muted, label)
        end
    end

    rect(32, 151, 896, 326, C.surface)
    text(58, 190, 25, C.white,
        state.searching and "SEARCH" or tab_label(active))
    if state.searching then
        text(58, 222, 18, C.muted, "Query: " .. (state.query or ""))
    else
        text(58, 222, 16, C.muted, "Choose an item with UP / DOWN, then press CROSS")
    end

    if count == 0 then
        rect(58, 258, 844, 1, C.line)
        text(62, 310, 21, C.muted, "Nothing to show yet")
        text(62, 348, 17, C.muted, state.status or "Use the controls to browse")
    else
        local visible = math.min(count, 7)
        for i = 1, visible do
            local y = 250 + (i - 1) * 31
            if i - 1 == selected then
                rect(54, y - 22, 850, 29, C.raised)
                rect(54, y - 22, 4, 29, C.accent)
                text(72, y, 18, C.white, items[i])
                text(874, y, 16, C.accent, "›")
            else
                text(72, y, 17, C.muted, items[i])
            end
        end
    end

    rect(32, 488, 896, 1, C.line)
    text(38, 518, 16, C.white, "L / R  SECTIONS")
    text(258, 518, 16, C.muted, "CROSS  SELECT")
    text(468, 518, 16, C.muted, "CIRCLE  BACK")
    text(668, 518, 16, C.muted, "TRIANGLE  SEARCH")

    if state.status and state.status ~= "" then
        rect(32, 445, 896, 31, C.raised)
        text(48, 467, 16, C.muted, state.status)
    end

end
