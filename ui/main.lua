local C = sf.colors

local tabs = {
    { "HOME", "Discover" },
    { "FILMS", "Movies" },
    { "SERIES", "TV shows" },
    { "SAVED", "Your collection" },
    { "LIBRARY", "Local videos" },
    { "SOURCES", "Choose a provider" },
    { "LIVE TV", "Live channels" }
}

local function rect(x, y, w, h, color)
    sf.rect(x, y, w, h, color)
end

local function text(x, y, size, color, value)
    sf.text(x, y, size, color, tostring(value or ""))
end

local function line(x, y, w)
    rect(x, y, w, 1, C.line)
end

local function poster(slot, x, y, w, h)
    rect(x, y, w, h, C.raised)
    if not sf.poster(slot, x, y, w, h) then
        rect(x + 8, y + 8, w - 16, h - 16, C.surface)
        text(x + 18, y + h * 0.48, 16, C.muted, "STREAMFLIX")
    end
end

local function draw_sidebar(active)
    rect(0, 0, 190, 544, C.surface)
    rect(0, 0, 190, 3, C.accent)
    text(24, 43, 25, C.accent, "STREAM")
    text(24, 69, 25, C.white, "FLIX")
    text(25, 91, 13, C.muted, "NUVITA EDITION")
    line(20, 111, 150)

    for i, tab in ipairs(tabs) do
        local y = 132 + (i - 1) * 48
        if i - 1 == active then
            rect(12, y - 27, 166, 39, C.raised)
            rect(12, y - 27, 4, 39, C.accent)
            text(29, y, 17, C.white, tab[1])
        else
            text(29, y, 16, C.muted, tab[1])
        end
    end

    line(20, 482, 150)
    text(24, 510, 14, C.muted, "PS VITA  |  960x544")
end

local function draw_header(title, status)
    rect(190, 0, 770, 76, C.background)
    text(222, 34, 14, C.muted, "STREAMFLIX  /  NUVITA")
    text(222, 61, 25, C.white, title)
    rect(770, 22, 158, 32, C.surface)
    rect(770, 22, 3, 32, C.accent)
    text(786, 43, 14, C.muted, status ~= "" and status or "READY")
    line(210, 76, 718)
end

local function draw_footer(searching)
    line(210, 500, 718)
    text(220, 527, 14, C.white, "L / R  SECTIONS")
    text(390, 527, 14, C.muted, "CROSS  OPEN")
    text(535, 527, 14, C.muted, "CIRCLE  BACK")
    text(700, 527, 14, C.muted, searching and "START  CLOSE" or "TRIANGLE  SEARCH")
end

local function draw_player(state)
    rect(0, 0, 960, 64, C.surface)
    rect(0, 0, 5, 64, C.accent)
    text(30, 39, 23, C.accent, "STREAMFLIX")
    text(275, 39, 18, C.white, state.status or "CONNECTING")
    rect(0, 472, 960, 72, C.surface)
    line(0, 472, 960)
    text(30, 505, 19, C.white, state.player_title or "NOW PLAYING")
    text(30, 530, 15, C.muted, "CROSS  PAUSE / RESUME     CIRCLE  STOP")
end

local function draw_home(state, items, selected)
    rect(212, 94, 716, 230, C.surface)
    rect(212, 94, 5, 230, C.accent)
    poster(0, 232, 108, 142, 202)
    text(400, 128, 14, C.accent, "FEATURED")
    local featured = items[selected + 1] or items[1] or "Discover something to watch"
    text(400, 174, 27, C.white, featured)
    text(400, 211, 16, C.muted, "Browse films, series and provider catalogues")
    text(400, 241, 15, C.muted, "Choose a section from the left navigation")
    rect(400, 267, 142, 34, C.accent)
    text(418, 290, 15, C.white, "EXPLORE")
    text(222, 359, 18, C.white, "CONTINUE EXPLORING")
    for i = 1, 3 do
        local x = 222 + (i - 1) * 232
        rect(x, 376, 214, 96, C.surface)
        poster(i - 1, x + 10, 386, 58, 76)
        local label = items[i] or (i == 1 and "Movies" or i == 2 and "Series" or "Providers")
        text(x + 80, 414, 16, C.white, label)
        text(x + 80, 442, 13, C.muted, "OPEN SECTION")
    end
end

local function draw_catalog(state, items, selected, title)
    text(220, 111, 14, C.muted, "BROWSE  /  " .. title)
    rect(212, 126, 470, 350, C.surface)
    text(232, 158, 20, C.white, state.searching and "SEARCH RESULTS" or title)
    if state.searching then
        text(232, 186, 15, C.accent, "QUERY: " .. (state.query or ""))
    end
    line(230, 202, 434)
    if #items == 0 then
        text(240, 260, 18, C.muted, "No entries to display")
        text(240, 291, 15, C.muted, state.status or "Select another section")
    else
        for i = 1, math.min(#items, 7) do
            local y = 226 + (i - 1) * 34
            if i - 1 == selected then
                rect(226, y - 22, 440, 30, C.raised)
                rect(226, y - 22, 4, 30, C.accent)
                text(242, y, 17, C.white, items[i])
                text(642, y, 17, C.accent, "›")
            else
                text(242, y, 16, C.muted, items[i])
            end
        end
    end

    rect(698, 126, 230, 350, C.surface)
    poster(0, 714, 142, 104, 148)
    text(832, 165, 13, C.accent, "SELECTED")
    text(832, 194, 15, C.white, items[selected + 1] or "Choose an item")
    line(714, 308, 198)
    text(714, 338, 14, C.muted, "DETAILS")
    text(714, 366, 14, C.muted, "Press CROSS to open")
    text(714, 393, 14, C.muted, "TRIANGLE to search")
    text(714, 438, 13, C.muted, "Artwork appears when cached")
end

function draw(state)
    if state.player_active then
        draw_player(state)
        return
    end

    local active = math.max(0, math.min(6, tonumber(state.tab) or 0))
    local selected = tonumber(state.selected) or 0
    local items = state.items or {}
    local tab = tabs[active + 1] or tabs[1]

    rect(0, 0, 960, 544, C.background)
    draw_sidebar(active)
    draw_header(tab[2], state.searching and "SEARCH" or "READY")

    if active == 0 and not state.searching then
        draw_home(state, items, selected)
    else
        draw_catalog(state, items, selected, tab[1])
    end

    if state.status and state.status ~= "" then
        rect(212, 476, 716, 18, C.raised)
        text(222, 490, 13, C.muted, state.status)
    end
    draw_footer(state.searching)
end
