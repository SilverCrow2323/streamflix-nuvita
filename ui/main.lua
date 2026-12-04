-- ═══════════════════════════════════════════════════════════════════
--  STREAMFLIX NUVITA — ui/main.lua
--  Navigation mirrors the seven native sections exposed by src/ui/home.c.
--  Lua presentation layer. C engine calls draw(state) every frame.
--  API: sf.rect(x,y,w,h,col)  sf.text(x,y,sz,col,str)
--       sf.poster(slot,x,y,w,h)->bool  sf.logo(x,y,w,h)->bool
--       sf.colors.*  (background surface raised accent white muted
--                     line warning flag_*)
-- ═══════════════════════════════════════════════════════════════════

local C = sf.colors

-- ─── Primitives ──────────────────────────────────────────────────────────────

local function rect(x, y, w, h, color)
    if w > 0 and h > 0 then sf.rect(x, y, w, h, color) end
end

local function text(x, y, size, color, value)
    sf.text(x, y, size, color, tostring(value or ""))
end

local function line(x, y, w, color)
    rect(x, y, w, 1, color or C.line)
end

-- Poster slot with tasteful placeholder
local function poster(slot, x, y, w, h)
    rect(x, y, w, h, C.raised)
    if not sf.poster(slot, x, y, w, h) then
        rect(x + 2, y + 2, w - 4, h - 4, C.surface)
        -- Film-strip indicator
        local sh = math.floor(h / 10)
        for i = 0, 2 do
            rect(x + 4, y + 4 + i * (sh + 2), w - 8, sh, C.line)
        end
        text(x + 6, y + h - 22, 13, C.muted, "ARTWORK")
    end
end

-- Truncate string to max chars
local function trunc(s, n)
    s = tostring(s or "")
    if #s > n then return s:sub(1, n - 1) .. "…" end
    return s
end

-- ─── Layout constants ────────────────────────────────────────────────────────

local SW, SH = 960, 544
local SB_W   = 184   -- sidebar width
local SAFE_X = SB_W + 20
local SAFE_W = SW - SB_W - 20

-- ─── Focus / animation state ─────────────────────────────────────────────────

local frame        = 0
local boot_frames  = 0
local BOOT_FRAMES  = 90

-- ─── Sidebar tabs ────────────────────────────────────────────────────────────

local tabs = {
    { id = "HOME",    label = "HOME",    sub = "Discover"       },
    { id = "FILMS",   label = "FILMS",   sub = "Movies"         },
    { id = "SERIES",  label = "SERIES",  sub = "TV Shows"       },
    { id = "SAVED",   label = "SAVED",   sub = "Your list"      },
    { id = "LIBRARY", label = "LIBRARY", sub = "Local videos"   },
    { id = "SOURCES", label = "SOURCES", sub = "Providers"      },
    { id = "LIVE TV", label = "LIVE TV", sub = "Channels"       },
}

-- ─── Boot splash ─────────────────────────────────────────────────────────────

local function draw_boot()
    boot_frames = boot_frames + 1
    local t     = math.min(1.0, boot_frames / BOOT_FRAMES)
    local pulse = 0.5 + 0.5 * math.sin(boot_frames * 0.14)

    rect(0, 0, SW, SH, C.background)

    -- Accent top bar
    rect(0, 0, SW, 4, C.accent)

    -- Center panel
    local pw, ph = 720, 360
    local px, py = math.floor((SW - pw) / 2), math.floor((SH - ph) / 2)
    rect(px, py, pw, ph, C.surface)
    rect(px, py, 5, ph, C.accent)
    rect(px + pw - 5, py, 5, ph, C.accent)

    -- Animated scan line
    local sweep = px + 20 + math.floor((boot_frames * 7) % (pw - 40))
    rect(sweep, py + 20, 2, ph - 40, C.raised)

    -- Logo / wordmark
    if not sf.logo(px + 60, py + 40, pw - 120, ph - 120) then
        text(px + 80, py + 100, 56, C.white,  "STREAMFLiX")
        text(px + 80, py + 165, 28, C.accent, "NU")
        text(px + 120,py + 165, 36, C.white,  "VITA")
    end

    -- Progress bar
    local bar_x = px + 40
    local bar_w = pw - 80
    rect(bar_x, py + ph - 36, bar_w, 4, C.line)
    rect(bar_x, py + ph - 36, math.floor(bar_w * t), 4, C.accent)

    text(bar_x,            py + ph - 20, 14, C.muted,  "INITIALIZING")
    local pct = tostring(math.floor(t * 100)) .. "%"
    text(bar_x + bar_w - #pct * 8,
         py + ph - 20, 14,
         pulse > 0.5 and C.white or C.muted, pct)

    return boot_frames < BOOT_FRAMES
end

-- ─── Language setup ──────────────────────────────────────────────────────────

local lang_defs = {
    { code = "it", name = "Italiano" },
    { code = "en", name = "English"  },
    { code = "es", name = "Español"  },
    { code = "fr", name = "Français" },
    { code = "de", name = "Deutsch"  },
    { code = "pl", name = "Polski"   },
}

local function draw_flag(code, x, y)
    local w, h = 36, 22
    if code == "it" then
        rect(x,      y, 12, h, C.flag_green)
        rect(x + 12, y, 12, h, C.flag_white)
        rect(x + 24, y, 12, h, C.flag_red)
    elseif code == "fr" then
        rect(x,      y, 12, h, C.flag_blue)
        rect(x + 12, y, 12, h, C.flag_white)
        rect(x + 24, y, 12, h, C.flag_red)
    elseif code == "es" then
        rect(x, y,      w,  6, C.flag_red)
        rect(x, y + 6,  w, 10, C.flag_yellow)
        rect(x, y + 16, w,  6, C.flag_red)
    elseif code == "de" then
        rect(x, y,      w,  7, C.flag_black)
        rect(x, y + 7,  w,  8, C.flag_red)
        rect(x, y + 15, w,  7, C.flag_yellow)
    elseif code == "pl" then
        rect(x, y,      w, 11, C.flag_white)
        rect(x, y + 11, w, 11, C.flag_red)
    elseif code == "en" then
        rect(x, y, w, h, C.flag_blue)
        rect(x + 14, y,     8, h, C.flag_white)
        rect(x, y + 7,      w, 8, C.flag_white)
        rect(x + 16, y,     4, h, C.flag_red)
        rect(x, y + 9,      w, 4, C.flag_red)
    end
end

local function draw_language_setup(state)
    rect(0, 0, SW, SH, C.background)
    rect(0, 0, SW, 4, C.accent)

    local pw, ph = 700, 420
    local px = math.floor((SW - pw) / 2)
    local py = math.floor((SH - ph) / 2)
    rect(px, py, pw, ph, C.surface)
    rect(px, py, 5, ph, C.accent)

    text(px + 30, py + 44,  28, C.white,  "BENVENUTO IN STREAMFLIX NUVITA")
    text(px + 30, py + 80,  20, C.accent, "Scegli la lingua dei contenuti")
    text(px + 30, py + 108, 16, C.muted,
         "Seleziona una o più lingue. Solo i provider compatibili saranno mostrati.")

    local sel     = tonumber(state.language_selected) or 0
    local mask    = tonumber(state.language_mask) or 1
    local row_h   = 44

    for i, lang in ipairs(lang_defs) do
        local ry   = py + 140 + (i - 1) * row_h
        local active = (i - 1 == sel)
        local enabled = (mask & (1 << (i - 1))) ~= 0

        if active then
            rect(px + 20, ry - 26, pw - 40, row_h - 2, C.raised)
            rect(px + 20, ry - 26, 4,       row_h - 2, C.accent)
        end

        draw_flag(lang.code, px + 36, ry - 18)
        text(px + 86, ry, 19, active and C.white or C.muted, lang.name)

        -- Checkbox
        local cx = px + pw - 54
        rect(cx, ry - 18, 24, 24, enabled and C.accent or C.line)
        if enabled then
            rect(cx + 6, ry - 12, 12, 12, C.white)
        end
    end

    line(px + 30, py + ph - 60, pw - 60)
    text(px + 30, py + ph - 36, 15, C.white,
         "SU/GIÙ MUOVI   CROCE ATTIVA   TRIANGOLO CONTINUA")
end

-- ─── Sidebar ─────────────────────────────────────────────────────────────────

local function draw_sidebar(active)
    rect(0, 0, SB_W, SH, C.surface)
    rect(0, 0, SB_W, 4, C.accent)

    -- Logo
    text(20, 46, 24, C.white,  "STREAM")
    text(20, 71, 24, C.accent, "FLiX")
    text(21, 93, 13, C.muted,  "NUVITA EDITION")
    line(16, 110, SB_W - 32)

    for i, tab in ipairs(tabs) do
        local ty = 134 + (i - 1) * 46
        if i - 1 == active then
            rect(8,  ty - 26, SB_W - 16, 38, C.raised)
            rect(8,  ty - 26, 4,          38, C.accent)
            text(24, ty,      17,         C.white, tab.label)
            text(24, ty + 16, 13,         C.accent, tab.sub)
        else
            text(24, ty, 16, C.muted, tab.label)
        end
    end

    line(16, 490, SB_W - 32)
    text(20, 516, 13, C.muted, "PS VITA  960×544")
    -- L/R hint
    rect(20, 526, 60, 14, C.raised)
    text(23, 538, 11, C.accent, "L/R  SEZIONI")
end

-- ─── Top header ──────────────────────────────────────────────────────────────

local function draw_header(title, sub, status)
    rect(SB_W, 0, SW - SB_W, 78, C.background)
    text(SAFE_X, 24, 13, C.muted,  "STREAMFLIX  /  NUVITA  /  " .. (sub or ""))
    text(SAFE_X, 56, 26, C.white,  title)

    -- Status pill
    local pill_w = 160
    local pill_x = SW - pill_w - 20
    rect(pill_x, 20, pill_w, 36, C.surface)
    rect(pill_x, 20, 3,      36, C.accent)
    text(pill_x + 12, 42, 14, status == "READY" and C.accent or C.muted,
         status or "READY")

    line(SAFE_X - 10, 78, SAFE_W + 10)
end

-- ─── Footer ──────────────────────────────────────────────────────────────────

local function draw_footer(hints)
    line(SAFE_X - 10, 497, SAFE_W + 10)
    local x = SAFE_X
    for _, h in ipairs(hints or {}) do
        -- Button badge
        rect(x, 507, 18, 18, C.raised)
        rect(x, 507, 2,  18, C.accent)
        text(x + 4, 521, 13, C.accent, h[1])
        x = x + 24
        text(x, 521, 13, C.muted, h[2])
        x = x + #h[2] * 7 + 18
    end
end

-- ─── Loading / Error overlay ─────────────────────────────────────────────────

local function draw_toast(msg, is_error)
    local tw = math.min(SAFE_W - 40, math.max(200, #msg * 8 + 40))
    local tx = SAFE_X + math.floor((SAFE_W - tw) / 2)
    local ty = SH - 100
    local col = is_error and C.warning or C.accent
    rect(tx, ty, tw, 44, C.raised)
    rect(tx, ty, 3,  44, col)
    text(tx + 14, ty + 28, 16, col, trunc(msg, math.floor((tw - 20) / 8)))
end

local spinner_chars = { "|", "/", "-", "\\" }

local function draw_loading(msg)
    local spin = spinner_chars[math.floor(frame / 8) % 4 + 1]
    local full = spin .. "  " .. (msg or "Caricamento…")
    draw_toast(full, false)
end

-- ─── Home screen ─────────────────────────────────────────────────────────────

local function draw_home(state)
    local items    = state.items or {}
    local selected = tonumber(state.selected) or 0

    -- Hero panel
    local hero_x = SB_W + 10
    local hero_y = 88
    local hero_w = SW - SB_W - 20
    local hero_h = 220

    rect(hero_x, hero_y, hero_w, hero_h, C.surface)
    rect(hero_x, hero_y, 4, hero_h, C.accent)

    -- Hero poster (slot 0)
    poster(0, hero_x + 10, hero_y + 10, 130, hero_h - 20)

    -- Hero text
    local tx = hero_x + 158
    text(tx, hero_y + 30, 14, C.accent, "IN EVIDENZA")
    local featured = tostring(items[selected + 1] or "Scopri qualcosa da guardare")
    text(tx, hero_y + 72,  28, C.white,  trunc(featured, 30))
    text(tx, hero_y + 108, 15, C.muted,  "Film, serie e cataloghi dei provider")
    text(tx, hero_y + 134, 14, C.muted,  "Artwork e metadati disponibili quando forniti")

    -- CTA button
    rect(tx, hero_y + 158, 150, 36, C.accent)
    text(tx + 20, hero_y + 181, 16, C.white, "ESPLORA  →")

    -- Continue row
    text(SAFE_X, hero_y + hero_h + 28, 18, C.white, "CONTINUA A ESPLORARE")
    line(SAFE_X, hero_y + hero_h + 44, SAFE_W)

    local card_w = 198
    local card_h = 90
    local card_y = hero_y + hero_h + 54

    for i = 1, 3 do
        local cx = SAFE_X + (i - 1) * (card_w + 16)
        rect(cx, card_y, card_w, card_h, C.surface)
        rect(cx, card_y, 3, card_h, i == 1 and C.accent or C.line)
        poster(i, cx + 8, card_y + 8, 56, card_h - 16)
        local labels = { "Film", "Serie", "Provider" }
        text(cx + 74, card_y + 32, 16, C.white,  labels[i])
        text(cx + 74, card_y + 56, 13, C.muted,  "APRI SEZIONE")
    end
end

-- ─── Generic catalogue ───────────────────────────────────────────────────────

local kb_keys = {
    "A","B","C","D","E","F","G","H","I","J",
    "K","L","M","N","O","P","Q","R","S","T",
    "U","V","W","X","Y","Z","0","1","2","3",
    "4","5","6","7","8","9","-","_","SPC",".",
}

local function draw_keyboard(state)
    local ki = tonumber(state.keyboard_index) or 0
    text(SAFE_X, 230, 14, C.accent, "SELEZIONA UN TASTO E PREMI CROCE")
    for i, k in ipairs(kb_keys) do
        local row = math.floor((i - 1) / 10)
        local col = (i - 1) % 10
        local kx  = SAFE_X + col * 46
        local ky  = 250 + row * 54
        local sel = (i - 1 == ki)
        rect(kx, ky, 41, 44, sel and C.accent or C.raised)
        local sz  = k == "SPC" and 11 or 17
        local off = k == "SPC" and 3 or 10
        text(kx + off, ky + 30, sz, sel and C.white or C.muted, k)
    end
    text(SAFE_X, 476, 13, C.muted,
         "TRIANGOLO CERCA   CERCHIO CANCELLA   QUADRATO PULISCI")
end

local function draw_catalog(state, title, section_muted)
    local items    = state.items or {}
    local selected = tonumber(state.selected) or 0
    local media    = state.media
    local channel  = state.channel

    -- Breadcrumb
    text(SAFE_X, 100, 13, C.muted, "SFOGLIA  /  " .. (section_muted or title))

    -- List panel
    local lx, ly = SB_W + 10, 118
    local lw, lh = 448, 360
    rect(lx, ly, lw, lh, C.surface)

    text(lx + 18, ly + 32, 20, C.white,
         state.searching and "RISULTATI RICERCA" or title)

    if state.searching then
        text(lx + 18, ly + 56, 14, C.accent,
             "QUERY: " .. trunc(state.query or "", 38))
    elseif media and media.year then
        text(lx + 18, ly + 56, 13, C.muted,
             "PAG. " .. tostring(state.page or 1))
    end

    line(lx + 16, ly + 72, lw - 32)

    if state.searching then
        draw_keyboard(state)
    elseif #items == 0 then
        text(lx + 18, ly + 110, 17, C.muted, "Nessun risultato da mostrare")
        text(lx + 18, ly + 140, 14, C.muted, state.status or "Seleziona un'altra sezione")
    else
        local visible = math.min(#items, 8)
        for i = 1, visible do
            local iy = ly + 94 + (i - 1) * 32
            if i - 1 == selected then
                rect(lx + 10, iy - 20, lw - 20, 29, C.raised)
                rect(lx + 10, iy - 20, 3,       29, C.accent)
                text(lx + 24, iy, 17, C.white, trunc(items[i], 42))
                text(lx + lw - 28, iy, 17, C.accent, "›")
            else
                text(lx + 24, iy, 16, C.muted, trunc(items[i], 42))
            end
        end
        -- Scroll indicator
        if #items > 8 then
            local track_h = 240
            local thumb_h = math.max(20, math.floor(track_h * 8 / #items))
            local thumb_y = ly + 94 + math.floor(
                (track_h - thumb_h) * math.max(0, selected - 3) / math.max(1, #items - 8))
            rect(lx + lw - 8, ly + 94, 4, track_h, C.line)
            rect(lx + lw - 8, thumb_y, 4, thumb_h, C.accent)
        end
    end

    -- Detail panel
    local dx, dy = lx + lw + 14, ly
    local dw, dh = SW - dx - 10, lh
    rect(dx, dy, dw, dh, C.surface)

    -- Poster slot 1 in detail
    poster(1, dx + 10, dy + 10, dw - 20, math.floor(dh * 0.52))

    local info_y = dy + math.floor(dh * 0.52) + 18
    line(dx + 10, info_y - 8, dw - 20)

    if channel then
        text(dx + 10, info_y,      14, C.accent, "CANALE LIVE")
        text(dx + 10, info_y + 22, 15, C.white,  trunc(channel.name or "", 22))
        text(dx + 10, info_y + 44, 13, C.muted,
             "GRUPPO: " .. trunc(channel.group or "—", 20))
        text(dx + 10, info_y + 62, 13, C.muted,
             "LINGUA: " .. (channel.language ~= "" and channel.language or "—"))
        if channel.current_programme and channel.current_programme ~= "" then
            text(dx + 10, info_y + 82, 12, C.muted,
                 "ORA: " .. trunc(channel.current_programme, 22))
        end
    elseif media then
        local kind = media.type == 2 and "SERIE TV" or "FILM"
        text(dx + 10, info_y,      14, C.accent, kind)
        text(dx + 10, info_y + 22, 15, C.white,  trunc(media.title or "", 22))
        text(dx + 10, info_y + 44, 13, C.muted,
             tostring(media.year or "") .. "  ·  " ..
             string.format("%.1f", (media.rating or 0) / 10) .. "/10")
        local ov = tostring(media.overview or "")
        text(dx + 10, info_y + 66, 13, C.muted, trunc(ov, 22))
        text(dx + 10, info_y + 86, 13, C.muted, trunc(ov:sub(23), 22))
    else
        text(dx + 10, info_y,      15, C.white,  "TITOLO")
        text(dx + 10, info_y + 26, 14, C.muted,  "I metadati appaiono")
        text(dx + 10, info_y + 46, 14, C.muted,  "quando disponibili")
    end
end

-- ─── Provider detail ─────────────────────────────────────────────────────────

local function capability_labels(mask)
    local bits = {
        { 1,   "HOME"      }, { 2,   "RICERCA"  }, { 4,   "DETTAGLI" },
        { 8,   "FILM"      }, { 16,  "SERIE"    }, { 32,  "EPISODI"  },
        { 64,  "LIVE TV"   }, { 128, "STREAM"   }, { 256, "SOTTOTITOLI" },
    }
    local out = {}
    mask = tonumber(mask) or 0
    for _, e in ipairs(bits) do
        if (mask & e[1]) ~= 0 then out[#out + 1] = e[2] end
    end
    return #out == 0 and "NESSUNA OPERAZIONE VERIFICATA" or table.concat(out, "  /  ")
end

local function provider_kind(k)
    return ({ "METADATI", "CATALOGO", "LIVE TV", "ON-DEMAND" })[(tonumber(k) or 0) + 1]
           or "SCONOSCIUTO"
end

local function draw_provider_detail(state)
    local p = state.provider
    if not p then return end

    local px, py = SB_W + 10, 92
    local pw, ph = SW - SB_W - 20, 374

    rect(px, py, pw, ph, C.surface)
    rect(px, py, 4,  ph, C.accent)

    text(px + 24, py + 40,  26, C.white,  trunc(p.name or "Provider", 36))
    text(px + 24, py + 74,  15, C.muted,
         "LINGUA: " .. (p.language or "und") ..
         "   TIPO: " .. provider_kind(p.kind))

    local statuses = { "PIANIFICATO", "SPERIMENTALE", "DISPONIBILE", "NON SUPPORTATO" }
    local status   = statuses[(tonumber(p.status) or 0) + 1] or "SCONOSCIUTO"
    local scol     = (status == "DISPONIBILE" and C.accent) or
                     (status == "SPERIMENTALE" and C.warning) or C.muted

    text(px + 24, py + 108, 20, scol, "STATO: " .. status)

    line(px + 24, py + 138, pw - 48)

    text(px + 24, py + 158, 14, C.muted, "OPERAZIONI DICHIARATE")
    local caps = capability_labels(p.capabilities)
    text(px + 24, py + 180, 14, C.white, trunc(caps, 68))

    line(px + 24, py + 210, pw - 48)

    if status == "DISPONIBILE" then
        text(px + 24, py + 232, 14, C.accent,
             "Adattatore nativo abilitato. Verifica runtime dell'endpoint necessaria.")
    elseif status == "SPERIMENTALE" then
        text(px + 24, py + 232, 14, C.warning,
             "Adattatore sperimentale: il comportamento potrebbe essere incompleto.")
    else
        text(px + 24, py + 232, 14, C.muted,
             "Solo voce inventario. Nessun adattatore nativo attivo.")
    end
end

-- ─── Player overlay ──────────────────────────────────────────────────────────

local function draw_player(state)
    -- Top HUD
    rect(0, 0, SW, 60, C.surface)
    rect(0, 0, 4,  60, C.accent)
    text(20, 38, 22, C.white, "STREAMFLiX")
    local st = state.status or "CONNESSIONE IN CORSO"
    text(170, 38, 16, C.muted, trunc(st, 44))

    -- Bottom transport bar
    rect(0, 476, SW, 68, C.surface)
    line(0, 476, SW)

    -- Subtitle line
    if state.subtitle_text and state.subtitle_text ~= "" then
        local sub = trunc(state.subtitle_text, 80)
        text(math.floor((SW - #sub * 8) / 2), 450, 18, C.white, sub)
    end

    -- Title + controls hint
    text(20, 508, 18, C.white, trunc(state.player_title or "IN RIPRODUZIONE", 40))
    text(20, 530, 13, C.muted,
         "CROCE PAUSA   SX/DX SEEK   SU/GIÙ VOLUME   QUADRATO AUDIO   CERCHIO STOP")

    -- Playback position bar if available
    local pos = tonumber(state.player_pos)   or 0
    local dur = tonumber(state.player_dur)   or 0
    if dur > 0 then
        local bar_x = 20
        local bar_w = SW - 40
        rect(bar_x, 470, bar_w, 4, C.line)
        rect(bar_x, 470, math.floor(bar_w * pos / dur), 4, C.accent)
    end
end

-- ─── Main draw entry point ────────────────────────────────────────────────────

function draw(state)
    frame = frame + 1

    -- Player mode: render only transport overlay
    if state.player_active then
        draw_player(state)
        return
    end

    -- Boot splash
    if boot_frames < BOOT_FRAMES then
        if draw_boot() then return end
    end

    -- Language first-run
    if state.language_setup then
        draw_language_setup(state)
        return
    end

    -- Background
    rect(0, 0, SW, SH, C.background)

    local active   = math.max(0, math.min(#tabs - 1, tonumber(state.tab) or 0))
    local tab      = tabs[active + 1] or tabs[1]

    draw_sidebar(active)
    draw_header(tab.sub, tab.label,
                state.searching and "RICERCA" or (state.status or "PRONTO"))

    -- Screen routing
    if active == 0 and not state.searching then
        draw_home(state)
        draw_footer({
            { "✕", "Apri"   },
            { "△", "Cerca"  },
            { "L/R", "Sezioni" },
        })

    elseif active == 5 and state.provider then
        draw_provider_detail(state)
        draw_footer({
            { "○", "Indietro" },
        })

    else
        local section_labels = {
            "HOME", "FILM", "SERIE", "SALVATI",
            "LIBRERIA", "FONTI", "LIVE TV",
        }
        draw_catalog(state, tab.label, section_labels[active + 1])
        if active == 5 then
            draw_footer({
                { "✕", "Dettagli" }, { "○", "Indietro" },
            })
        elseif active == 6 then
            draw_footer({
                { "✕", "Guarda"  }, { "○", "Indietro" },
                { "□", "Ordina"  }, { "△", "Gruppo"   },
            })
        else
            draw_footer({
                { "✕", "Apri"    }, { "○", "Indietro" },
                { "△", "Cerca"   }, { "□", "Genere"   },
                { "L/R", "Pagine" },
            })
        end
    end

    -- Global status bar
    if state.status and state.status ~= "" and not state.searching then
        rect(SB_W, 480, SW - SB_W, 16, C.raised)
        text(SAFE_X, 492, 13, C.muted, trunc(state.status, 72))
    end

    -- Loading overlay
    if state.loading then
        draw_loading(state.loading_msg)
    end

    -- Error toast
    if state.error_msg then
        draw_toast(state.error_msg, true)
    end
end