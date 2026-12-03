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

    if not sf.logo(140, 50, 680, 453) then
        text(188, 246, 48, C.white, "STREAMFLiX")
        text(588, 318, 24, C.muted, "NU")
        text(636, 358, 56, C.white, "VITA")
    end
    rect(140, 510, 680 * t, 4, C.accent)
    rect(140, 518, 680, 2, C.line)
    text(140, 493, 15, C.muted, "INITIALIZING STREAMFLIX NUVITA")
    text(770, 493, 15, pulse > 0.5 and C.white or C.muted,
        tostring(math.floor(t * 100)) .. "%")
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

local function draw_footer(searching, active, channel_mode)
    line(204, 500, 724)
    text(214, 527, 14, C.white, "L / R  SECTIONS")
    if active == 6 and channel_mode then
        text(390, 527, 14, C.muted, "SQUARE  SORT")
        text(530, 527, 14, C.muted, "TRIANGLE  GROUP")
        text(690, 527, 14, C.muted, "CIRCLE  BACK")
    else
        text(390, 527, 14, C.muted, "CROSS  OPEN")
        text(530, 527, 14, C.muted, "CIRCLE  BACK")
        text(690, 527, 14, C.muted, searching and "START  CLOSE" or "START  SEARCH")
    end
end

local function draw_player(state)
    -- Video is rendered by the native playback backend; Lua owns the overlay.
    rect(0, 0, 960, 64, C.surface)
    rect(0, 0, 5, 64, C.accent)
    text(28, 41, 24, C.white, "STREAMFLIX")
    text(290, 40, 18, C.muted, state.status or "CONNECTING")
    rect(0, 472, 960, 72, C.surface)
    line(0, 472, 960)
    if state.subtitle_text and state.subtitle_text ~= "" then
        text(150, 450, 19, C.white, state.subtitle_text:sub(1, 72))
    end
    text(28, 505, 19, C.white, state.player_title or "NOW PLAYING")
    text(28, 530, 15, C.muted, "CROSS PAUSE  LEFT/RIGHT SEEK  UP/DOWN VOLUME  SQUARE AUDIO  CIRCLE STOP")
end

local function capability_labels(mask)
    local labels = {
        { 1, "HOME" }, { 2, "SEARCH" }, { 4, "DETAILS" },
        { 8, "MOVIES" }, { 16, "SERIES" }, { 32, "EPISODES" },
        { 64, "LIVE TV" }, { 128, "STREAMS" }, { 256, "SUBTITLES" }
    }
    local out = {}
    mask = tonumber(mask) or 0
    for _, entry in ipairs(labels) do
        if (mask & entry[1]) ~= 0 then out[#out + 1] = entry[2] end
    end
    if #out == 0 then return "NO VERIFIED OPERATIONS" end
    return table.concat(out, "  /  ")
end

local function provider_kind(kind)
    local names = { "METADATA", "CATALOGUE", "LIVE TV", "ON-DEMAND" }
    return names[(tonumber(kind) or 0) + 1] or "UNKNOWN"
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

local function draw_search_keyboard(state)
    local keys = {
        "A","B","C","D","E","F","G","H","I","J",
        "K","L","M","N","O","P","Q","R","S","T",
        "U","V","W","X","Y","Z","0","1","2","3",
        "4","5","6","7","8","9","-","_","SPACE","."
    }
    text(224, 232, 15, C.accent, "SELECT A KEY AND PRESS CROSS")
    for i = 1, 40 do
        local row = math.floor((i - 1) / 10)
        local col = (i - 1) % 10
        local x = 222 + col * 44
        local y = 248 + row * 53
        if i - 1 == (tonumber(state.keyboard_index) or 0) then
            rect(x, y, 39, 43, C.accent)
            text(x + 9, y + 28, keys[i] == "SPACE" and 11 or 17, C.white, keys[i])
        else
            rect(x, y, 39, 43, C.raised)
            text(x + (keys[i] == "SPACE" and 2 or 9), y + 28,
                keys[i] == "SPACE" and 11 or 17, C.muted, keys[i])
        end
    end
    text(224, 470, 13, C.muted, "TRIANGLE SEARCH  CIRCLE DELETE  SQUARE CLEAR")
end

local function draw_catalog(state, items, selected, title)
    text(214, 109, 14, C.muted, "BROWSE  /  " .. title)
    rect(204, 126, 472, 350, C.surface)
    text(224, 158, 20, C.white, state.searching and "SEARCH RESULTS" or title)
    if state.searching then
        text(224, 186, 15, C.accent, "QUERY: " .. (state.query or ""))
    end
    line(222, 202, 436)

    if state.searching then
        draw_search_keyboard(state)
    elseif #items == 0 then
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
    local media = state.media
    local channel = state.channel
    poster(state.detail_mode and 3 or (selected < 3 and selected or 0), 706, 142, 112, 154)
    text(832, 160, 14, C.accent, channel and "LIVE CHANNEL" or (state.detail_mode and "DETAILS" or "SELECTED"))
    text(832, 190, 15, C.white, channel and channel.name or (media and media.title or (items[selected + 1] or "Choose an item")))
    line(706, 312, 208)
    if channel then
        text(706, 340, 15, C.white, "GROUP  /  " .. ((channel.group ~= "") and channel.group or "Unsorted"))
        text(706, 366, 14, C.muted, "TVG ID  " .. ((channel.tvg_id ~= "") and channel.tvg_id or "Not supplied"))
        text(706, 392, 14, C.muted, "LANGUAGE  " .. ((channel.language ~= "") and channel.language or "--") .. "   COUNTRY  " .. ((channel.country ~= "") and channel.country or "--"))
        text(706, 423, 13, channel.epg_url ~= "" and C.accent or C.muted, channel.epg_url ~= "" and "EPG SOURCE AVAILABLE" or "NO EPG SOURCE IN PLAYLIST")
        text(706, 444, 12, C.muted, "NOW  " .. ((channel.current_programme ~= "") and channel.current_programme or "Schedule unavailable"):sub(1, 31))
        text(706, 462, 12, C.muted, "NEXT " .. ((channel.next_programme ~= "") and channel.next_programme or "--"):sub(1, 31))
    elseif media then
        local kind = media.type == 2 and "TV SERIES" or "MOVIE"
        text(706, 340, 15, C.white, kind .. "  /  " .. tostring(media.year or ""))
        text(706, 366, 14, C.muted, "RATING  " .. string.format("%.1f", (media.rating or 0) / 10) .. "/10")
        text(706, 392, 14, C.muted, "RUNTIME  " .. tostring(media.duration or 0) .. " MIN")
        local overview = media.overview or ""
        text(706, 423, 13, C.muted, overview:sub(1, 30))
        text(706, 444, 13, C.muted, overview:sub(31, 60))
    else
        text(706, 340, 15, C.white, "TITLE INFORMATION")
        text(706, 370, 14, C.muted, "Metadata appears when")
        text(706, 397, 14, C.muted, "the selected source provides it")
        text(706, 454, 13, C.muted, "Artwork: cached / pending")
    end
end

local function draw_flag(code, x, y)
    if code == "it" then
        rect(x, y, 12, 22, C.flag_green)
        rect(x + 12, y, 12, 22, C.flag_white)
        rect(x + 24, y, 12, 22, C.flag_red)
    elseif code == "fr" then
        rect(x, y, 12, 22, C.flag_blue)
        rect(x + 12, y, 12, 22, C.flag_white)
        rect(x + 24, y, 12, 22, C.flag_red)
    elseif code == "es" then
        rect(x, y, 36, 6, C.flag_red)
        rect(x, y + 6, 36, 10, C.flag_yellow)
        rect(x, y + 16, 36, 6, C.flag_red)
    elseif code == "de" then
        rect(x, y, 36, 7, C.flag_black)
        rect(x, y + 7, 36, 8, C.flag_red)
        rect(x, y + 15, 36, 7, C.flag_yellow)
    elseif code == "pl" then
        rect(x, y, 36, 11, C.flag_white)
        rect(x, y + 11, 36, 11, C.flag_red)
    elseif code == "en" then
        rect(x, y, 36, 22, C.flag_blue)
        rect(x + 14, y, 8, 22, C.flag_white)
        rect(x, y + 7, 36, 8, C.flag_white)
        rect(x + 16, y, 4, 22, C.flag_red)
        rect(x, y + 9, 36, 4, C.flag_red)
    end
end

local function draw_language_setup(state)
    local languages = {
        { "it", "Italian", "ITALIAN" },
        { "en", "English", "ENGLISH" },
        { "es", "Spanish", "ESPANOL" },
        { "fr", "French", "FRANCAIS" },
        { "de", "German", "DEUTSCH" },
        { "pl", "Polish", "POLSKI" }
    }
    rect(0, 0, 960, 544, C.background)
    rect(0, 0, 960, 5, C.accent)
    rect(104, 54, 752, 438, C.surface)
    rect(104, 54, 5, 438, C.accent)
    text(146, 104, 30, C.white, "WELCOME TO STREAMFLIX NUVITA")
    text(146, 139, 23, C.accent, "Choose your content languages")
    text(146, 169, 16, C.muted, "Select one or more languages. Only matching providers and live TV sources will be shown.")
    for i, language in ipairs(languages) do
        local y = 195 + (i - 1) * 44
        if i - 1 == (tonumber(state.language_selected) or 0) then
            rect(132, y - 25, 696, 37, C.raised)
            rect(132, y - 25, 4, 37, C.accent)
        end
        draw_flag(language[1], 154, y - 17)
        text(210, y, 19, C.white, language[2])
        local enabled = ((tonumber(state.language_mask) or 1) & (1 << (i - 1))) ~= 0
        rect(772, y - 18, 24, 24, enabled and C.accent or C.line)
        if enabled then
            rect(778, y - 12, 12, 12, C.white)
        end
    end
    line(142, 466, 674)
    text(146, 484, 15, C.white, "UP/DOWN MOVE   CROSS TOGGLE   TRIANGLE CONTINUE")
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

    if state.language_setup then
        draw_language_setup(state)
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
    elseif active == 5 and state.provider then
        rect(204, 126, 724, 350, C.surface)
        text(230, 170, 24, C.white, state.provider.name)
        text(230, 205, 16, C.muted, "LANGUAGE  " .. (state.provider.language or "und"))
        text(230, 232, 15, C.muted, "TYPE  " .. provider_kind(state.provider.kind))
        local statuses = { "PLANNED", "EXPERIMENTAL", "AVAILABLE", "UNSUPPORTED" }
        local status = statuses[(state.provider.status or 0) + 1] or "UNKNOWN"
        text(230, 272, 18, C.accent, "STATUS  " .. status)
        text(230, 314, 14, C.muted, "DECLARED OPERATIONS")
        local caps = capability_labels(state.provider.capabilities)
        text(230, 342, 14, C.white, caps:sub(1, 76))
        text(230, 364, 14, C.white, caps:sub(77, 152))
        line(230, 392, 650)
        if status == "AVAILABLE" then
            text(230, 422, 14, C.accent, "Enabled in the native registry; endpoint and playback still require runtime verification.")
        elseif status == "EXPERIMENTAL" then
            text(230, 422, 14, C.warning, "Experimental adapter: behaviour may be incomplete.")
        else
            text(230, 422, 14, C.muted, "Inventory entry only. No working native adapter is claimed.")
        end
    else
        draw_catalog(state, items, selected, tab[1])
    end

    if state.status and state.status ~= "" then
        rect(204, 476, 724, 18, C.raised)
        text(214, 490, 14, C.muted, state.status)
    end
    draw_footer(state.searching, active, state.channel ~= nil)
end
