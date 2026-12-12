-- [CutthroatCarnivore] CC Cyclone 1.1.0 (12/11/2026) - the first official Cutthroat Carnivore mod.
-- Every arrow you hit fires one quick cyclone: all four arrow columns fly onto a spinning ring, every
-- arrow turns to follow the ring, and everything unwinds straight back home in about a third of a second.
--
-- 1.1.0: rebuilt from Anthony's own screen recording of the iPhone Cylinder "Vortex" page swipe
-- (RPReplay_Final1796990795.mp4, read frame by frame). What the recording shows, and what this copies:
--   * one swipe takes about 0.35 s
--   * FAST IN: the icons snap onto the ring in the first ~0.10 s
--   * a short beat ON the ring while it keeps turning (about 60 degrees in all)
--   * SLOW OUT: the icons unwind back to their spots over the last ~0.19 s, slowing down as they land
--   * the ring is big and hollow (about 60% of the page width) and sits off straight, so the spots
--     never land on top of each other
--   * every icon turns to follow the ring (the ones at the top of the ring are upside down)
-- 1.0.0 had a smaller ring set dead straight (two lanes landed on top of each other at the peak),
-- an even in / out, and arrows that barely turned.
-- One thing is NOT copied: on the phone the ring turns 60 degrees and icons cross paths. Here it turns 30,
-- inside the range where the four lanes stay in their left-to-right order, so you can still read the chart.
-- The ring math is Beta382's Vortex from Cylinder-Reborn (MIT License).
-- Visual only: per-column move / rotate mods at the Song level, driven by CCCylinder.lua in gameplay.
-- Player Options > Cylinder FX > "Random + CC Cyclone" or "CC Cyclone". Cylinder FX Size sets the depth.
-- In fast streams the swirl gets shallower on its own and the arrows barely turn, so lanes stay readable.
-- Free to use, edit and remix - just let me know what you did so I can play it too.

CCCyclone = {}
local C = CCCyclone
C.VERSION = "1.1.0"
C.ID = "CCCyclone"
C.DUR = 0.35        -- seconds for one cyclone (the recording: 0.35 to 0.37)
C.IN = 0.28         -- part of it spent flying onto the ring
C.HOLD = 0.45       -- on the ring until here, then the unwind
C.RADIUS = 77       -- ring radius in pixels (60% of the 4-lane width, like the recording)
C.SPIN = 30         -- degrees the ring turns during one cyclone (the phone: 60, but lanes would cross)
C.START = 35        -- degrees off straight the ring starts
C.TURN = 1.0        -- how much the arrows turn to follow the ring (1 = fully, like the icons; 0 = not at all)
C.PEAK = { subtle = 0.4, normal = 0.7, wild = 1.0 }   -- how far onto the ring (Cylinder FX Size)

local sin, cos, pi, min, max = math.sin, math.cos, math.pi, math.min, math.max
local RAD = pi / 180
local HOME = { -96, -32, 32, 96 }          -- column centers: left, down, up, right
-- each column's spot on the ring in degrees (0 = right, 90 = top) and how far an arrow there turns to
-- follow the ring. [1] = ring turning one way, [-1] = the mirror image (down and up trade top and bottom).
local SPOT = { [1] = { 180, 270, 90, 0 }, [-1] = { 180, 90, 270, 0 } }
local FACE = { [1] = { -90, 0, 180, 90 }, [-1] = { -90, -180, 0, 90 } }
local SIGN = { -1, -1, 1, 1 }              -- left / down spin one way, up / right the other

local function ease(u) return 0.5 - 0.5 * cos(pi * u) end

function C.new(level)
	local s = { peak = C.PEAK[level] or C.PEAK.normal, rate = 0, g = 0, spin = 0, out = {} }
	for i = 1, 4 do s.out[i] = { x = 0, y = 0, z = 0, rx = 0, ry = 0, rz = 0, size = 1, alpha = 1 } end
	local o = s.out
	o.x, o.y, o.z, o.rx, o.ry, o.rz, o.zoom, o.alpha = 0, 0, 0, 0, 0, 0, 1, 1
	return setmetatable(s, { __index = C })
end

-- an arrow was hit: col 1..4, t = seconds
function C:hit(col, t)
	if self.last then
		local dt = t - self.last
		if dt < 0.02 then return end                     -- a jump is one cyclone, not two
		local r = (dt > 1.2) and 0 or min(1 / dt, 20)
		self.rate = self.rate * 0.7 + r * 0.3
	end
	self.last = t
	local dens = max(0.3, min(1, 1.3 - self.rate / 9))  -- fast streams: shallower swirl, lanes stay readable
	-- picks up from wherever the last cyclone still is, so nothing jumps
	-- the ring only changes direction once it has fully unwound (no column ever jumps across the ring)
	if self.g < 0.02 or not self.sign then self.sign = SIGN[col] or 1 end
	self.pulse = { t0 = t, sign = self.sign, peak = self.peak * dens, g_from = self.g, a_from = self.spin }
end

-- where every column is right now; returns the table CCCylinder.lua's apply() takes
function C:frame(t)
	local pl, g, spin = self.pulse, 0, 0
	if pl then
		local u = (t - pl.t0) / C.DUR
		if u >= 1 or u < 0 then
			self.pulse = nil
		else
			if u < C.IN then g = ease(u / C.IN)                       -- fast in
			elseif u < C.HOLD then g = 1                               -- on the ring
			else g = 0.5 + 0.5 * cos(pi * ((u - C.HOLD) / (1 - C.HOLD)) ^ 0.75) end   -- slow out
			g = g * pl.peak
			local carry = 0.5 + 0.5 * cos(pi * min(1, u / 0.3))
			if pl.g_from > 0 then g = max(g, pl.g_from * carry) end
			-- the ring starts START degrees off one way and turns SPIN degrees through straight to the other
			local target = pl.sign * (C.SPIN * ease(u) - C.START)
			if pl.g_from > 0 then spin = pl.a_from * carry + target * (1 - carry) else spin = target end
		end
	end
	self.g, self.spin = g, spin
	local sg = self.sign or 1
	local g2 = g * g * C.TURN      -- arrows only turn much when the swirl is deep (barely at all in streams)
	for i = 1, 4 do
		local a, c = (SPOT[sg][i] + spin) * RAD, self.out[i]
		c.x = g * (C.RADIUS * cos(a) - HOME[i])
		c.y = g * (-C.RADIUS * sin(a))
		c.rz = -g2 * (FACE[sg][i] + spin)
	end
	return self.out
end
