-- Inferno Flat: a living flat-design flame as the mouse cursor, drawn live every
-- frame. At rest its flames flow, its tongues flicker and sway, embers rise and
-- the heat breathes; motion stretches it and swings the tongues round behind it;
-- hovering a link turns it into a hand whose fire burns twice as fast; clicks
-- squash it and throw flame rings and sparks; holding heats it towards white and
-- draws sparks in; releasing springs it back with a flare.
-- Source, install and uninstall: https://github.com/YusifKhalilov/inferno-flat-cursor
-- Only one cursor plugin at a time: swap the require in hyprland.lua to go back.

local INFERNO = os.getenv("HOME") .. "/.local/share/inferno/inferno.so"

local file = io.open(INFERNO, "r")
if file then
  file:close()
  hl.plugin.load(INFERNO)
end

-- options exist only once the plugin is in (Hyprland reloads the config after loading it)
if hl.plugin.inferno then
  hl.config({
    plugin = {
      inferno = {
        enabled = true,
        size = 0,             -- cursor size, 0 = follow XCURSOR_SIZE / HYPRCURSOR_SIZE
        glyph_scale = 1.25,   -- glyph size relative to the cursor size
        fx = 1.0,             -- strength of the live effects (0 .. 2, 0 = none)
        flicker = 1.0,        -- flame flicker, sway and breathing at rest (0 .. 2)
        motion = 1.0,         -- how strongly motion stretches the flame and swings its tongues (0 = never)
        fps = 0,              -- highest frame rate of the effects (0 = the monitor's); at rest it runs at 60
        click_effects = true, -- squash, flame rings and sparks; hold heat; release flare
        particles = true,     -- live sparks (bursts, shedding, gathering)
        event_effects = true, -- windows opening / closing, workspace switches, urgency, submaps
        ambient = true,       -- embers rising off the flame tips at rest
        tongues = true,       -- flame tongues streaming off the glyphs
      },
    },
  })
end

-- The same flame, pre-rendered as an animated Xcursor theme, for XWayland apps and
-- clients that draw their own cursor. Loaded after the theme so it has the last word.
hl.env("XCURSOR_THEME", "InfernoFlat")
