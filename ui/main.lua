local C = sf.colors

local tabs = {
    { "HOME", "Discover" },
    { "FILMS", "Movies" },
    { "SERIES", "TV shows" },
    { "SAVED", "Your collection" },
    { "LIBRARY", "Local videos" },
    { "SOURCES", "Providers" },
    { "LIVE TV", "Live channels" }
}

local boot_frames = 0
local BOOT_DURATION = 96

local function rect(x, y, w, h, color)
    if w > 0 and h > 0 then sf.rect(x, y, w, h, color) end
end

local function text(x, y, size, color, value)
    sf.text(x, y, size, color, tostring(value or ""))
end

local function line(x, y, w, color)
    rect(x, y, w, 1, color or C.line)
end

local function poster(slot, x, y, w, h)
    rect(x, y, w, h, C.raised)
    if not sf.poster(slot, x, y, w, h) then
        rect(x + 5, y + 5, w - 10, h - 10, C.surface)
        text(x + 10, y + h * 0.48, 15, C.muted, "NUVITA")
    end
end

local function draw_boot()
    boot_frames = boot_frames + 1
    local t = math.min(1, boot_frames / BOOT_DURATION)
    local pulse = 0.5 + 0.5 * math.sin(boot_frames * 0.13)
    local sweep = 110 + (boot_frames * 9) % 760

    rect(0, 0, 960, 544, C.background)
    rect(0, 0, 960, 4, C.accent)
    rect(84, 105, 792, 334, C.surface)
    rect(84, 105, 5, 334, C.accent)
    rect(871, 105, 5, 334, C.accent)

    -- Restrained HUD rings and scan lines, keeping the wordmark dominant.
    for i = 0, 5 do
        rect(120 + i * 144, 132, 48, 2, C.line)
        rect(120 + i * 144, 410, 48, 2, C.line)
    end
    rect(sweep, 150, 2, 240, C.accent)

    text(188, 246, 48, C.muted, "STREAMFLiX")
    text(184, 242, 48, C.white, "STREAMFLiX")
    text(664, 245, 50, C.accent, "X")
    text(588, 318, 24, C.muted, "NU")
    text(636, 358, 56, C.white, "VITA")
    rect(190, 382, 580 * t, 4, C.accent)
    rect(190, 392, 580, 2, C.line)
    text(190, 426, 15, C.muted, "INITIALIZING STREAMFLIX NUVITA")
    text(770, 426, 15, pulse > 0.5 and C.white or C.muted,
        tostring(math.floor(t * 100)) .. "%")
    text(190, 470, 14, C.muted, "PLAY  •  DISCOVER  •  REPEAT")
    return true
end

local function draw_sidebar(active)
    rect(0, 0, 184, 544, C.surface)
    rect(0, 0, 184, 4, C.accent)
    text(22, 43, 26, C.white, "STREAM")
    text(22, 70, 26, C.accent, "FLiX")
    text(23, 94, 13, C.muted, "NUVITA EDITION")
    line(18, 112, 148)

    for i, tab in ipairs(tabs) do
        local y = 137 + (i - 1) * 47
        if i - 1 == active then
            rect(10, y - 27, 164, 38, C.raised)
            rect(10, y - 27, 4, 38, C.accent)
            text(26, y, 17, C.white, tab[1])
        else
            text(26, y, 16, C.muted, tab[1])
        end
    end

    line(18, 482, 148)
    text(22, 510, 14, C.muted, "PS VITA  /  960 x 544")
end

local function draw_header(title, status)
    rect(184, 0, 776, 78, C.background)
    text(214, 30, 14, C.muted, "STREAMFLIX  /  NUVITA")
    text(214, 62, 26, C.white, title)
    rect(778, 20, 150, 34, C.surface)
    rect(778, 20, 3, 34, C.accent)
    text(793, 42, 14, C.muted, status ~= "" and status or "READY")
    line(204, 78, 724)
end

local function draw_footer(searching)
    line(204, 500, 724)
    text(214, 527, 14, C.white, "L / R  SECTIONS")
    text(390, 527, 14, C.muted, "CROSS  OPEN")
    text(530, 527, 14, C.muted, "CIRCLE  BACK")
    text(690, 527, 14, C.muted, searching and "START  CLOSE" or "START  SEARCH")
end

local function draw_player(state)
    rect(0, 0, 960, 544, C.background)
    rect(0, 0, 960, 64, C.surface)
    rect(0, 0, 5, 64, C.accent)
    text(28, 41, 24, C.white, "STREAMFLIX")
    text(290, 40, 18, C.muted, state.status or "CONNECTING")
    rect(0, 472, 960, 72, C.surface)
    line(0, 472, 960)
    text(28, 505, 19, C.white, state.player_title or "NOW PLAYING")
    text(28, 530, 15, C.muted, "CROSS  PAUSE / RESUME     CIRCLE  STOP")
end

local function draw_home(state, items, selected)
    rect(204, 94, 724, 230, C.surface)
    rect(204, 94, 4, 230, C.accent)
    poster(0, 222, 108, 142, 202)

    text(390, 128, 15, C.accent, "FEATURED")
    local featured = items[selected + 1] or items[1] or "Discover something to watch"
    text(390, 174, 27, C.white, featured)
    text(390, 211, 16, C.muted, "Explore films, series and provider catalogues")
    text(390, 240, 15, C.muted, "Artwork and metadata appear when available")
    rect(390, 270, 144, 34, C.accent)
    text(408, 293, 15, C.white, "EXPLORE")

    text(214, 359, 19, C.white, "CONTINUE EXPLORING")
    for i = 1, 3 do
        local x = 214 + (i - 1) * 238
        rect(x, 376, 222, 98, C.surface)
        poster(i, x + 9, 386, 60, 78)
        local label = items[i] or (i == 1 and "Movies" or i == 2 and "Series" or "Providers")
        text(x + 80, 414, 16, C.white, label)
        text(x + 80, 442, 13, C.muted, "OPEN SECTION")
    end
end

local function draw_catalog(state, items, selected, title)
    text(214, 109, 14, C.muted, "BROWSE  /  " .. title)
    rect(204, 126, 472, 350, C.surface)
    text(224, 158, 20, C.white, state.searching and "SEARCH RESULTS" or title)
    if state.searching then
        text(224, 186, 15, C.accent, "QUERY: " .. (state.query or ""))
    end
    line(222, 202, 436)

    if #items == 0 then
        text(238, 260, 18, C.muted, "No entries to display")
        text(238, 291, 15, C.muted, state.status or "Select another section")
    else
        for i = 1, math.min(#items, 7) do
            local y = 226 + (i - 1) * 34
            if i - 1 == selected then
                rect(218, y - 22, 444, 30, C.raised)
                rect(218, y - 22, 4, 30, C.accent)
                text(234, y, 17, C.white, items[i])
                text(640, y, 17, C.accent, ">")
            else
                text(234, y, 16, C.muted, items[i])
            end
        end
    end

    rect(692, 126, 236, 350, C.surface)
    poster(3, 706, 142, 112, 154)
    text(832, 160, 14, C.accent, "SELECTED")
    text(832, 190, 15, C.white, items[selected + 1] or "Choose an item")
    line(706, 312, 208)
    text(706, 340, 15, C.white, "TITLE INFORMATION")
    text(706, 370, 14, C.muted, "Open a result for details")
    text(706, 397, 14, C.muted, "Synopsis and metadata")
    text(706, 424, 14, C.muted, "are shown when provided")
    text(706, 454, 13, C.muted, "Artwork: cached / pending")
end

function draw(state)
    if state.player_active then
        draw_player(state)
        return
    end

    if boot_frames < BOOT_DURATION then
        draw_boot()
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
        rect(204, 476, 724, 18, C.raised)
        text(214, 490, 14, C.muted, state.status)
    end
    draw_footer(state.searching)
end
