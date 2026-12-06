import sys, os, math
K = os.environ['KIT']
sys.path.insert(0, K + '/scripts')
from svgkit import *

HERE = os.path.dirname(os.path.abspath(__file__))
YOU, FIX, GATE, TAKE, Q = BLUE, RED, YEL, GRN, PURPLE


def wrap(text, size, maxw, font=FONT):
    out, cur = [], ''
    for w in text.split():
        t = (cur + ' ' + w).strip()
        if measure(t, size, font) > maxw and cur:
            out.append(cur); cur = w
        else:
            cur = t
    if cur: out.append(cur)
    return out


def para(x, y, text, size=27, maxw=600, color=WHITE, lh=None, font=FONT):
    lh = lh or int(size * 1.4)
    s = ''
    for i, ln in enumerate(wrap(text, size, maxw, font)):
        s += T(x, y + i * lh, ln, size, color, font=font)
    return s, y + len(wrap(text, size, maxw, font)) * lh


def star(cx, cy, r, color, filled=True):
    pts = []
    for i in range(10):
        a = -math.pi / 2 + i * math.pi / 5
        rr = r if i % 2 == 0 else r * 0.45
        pts.append(f'{cx + rr * math.cos(a):.1f},{cy + rr * math.sin(a):.1f}')
    f = color if filled else 'none'
    return f'<polygon points="{" ".join(pts)}" fill="{f}" stroke="{color}" stroke-width="3" stroke-linejoin="round"/>'


def stars(x, cy, n, total=5, r=16, gap=36, color=YEL):
    return ''.join(star(x + i * gap, cy, r, color, i < n) for i in range(total))


def tchip(x, y, label, color, size=26, h=56, fill_op=0.16):
    w = measure(label, size, FONT) + 32
    return R(x, y, w, h, color, 3, color, 12, fill_opacity=fill_op) + T(x + 16, y + h / 2 + size * .34, label, size, WHITE), w


def chain(x0, y0, items, color, maxx=1420, size=26, h=56, row_gap=84):
    s, x, y = '', x0, y0
    for i, it in enumerate(items):
        w = measure(it, size, FONT) + 32
        if x + w > maxx:
            x, y = x0, y + row_gap
        c, w = tchip(x, y, it, color, size, h)
        s += c
        if i < len(items) - 1:
            nxt = measure(items[i + 1], size, FONT) + 32
            if x + w + 46 + nxt <= maxx:
                s += arrow(x + w + 6, y + h / 2, x + w + 40, y + h / 2, MUTED, 3, 12)
                x += w + 46
            else:
                x, y = x0, y + row_gap
    return s, y + h


def card(x, y, w, h, color, title, lines, size=25, tsize=32):
    s = R(x, y, w, h, color, 4, color, 18, fill_opacity=0.07) + T(x + 24, y + 48, title, tsize, color)
    yy = y + 92
    for ln in lines:
        for k, piece in enumerate(wrap(ln, size, w - 70)):
            if k == 0:
                s += f'<circle cx="{x + 32}" cy="{yy - size * .32}" r="4" fill="{color}"/>'
            s += T(x + 48, yy, piece, size)
            yy += int(size * 1.35)
        yy += 8
    return s


deck = Deck(footer='The Swish Job  ·  heist planning board')

# 1 hero -------------------------------------------------------------------------------------------
b = T(724, 150, 'A real-time Vulkan driving game. A target look. A two-person crew.', 30, MUTED, 'middle')
b += R(40, 200, 560, 300, GRAY, 4, 'none', 20) + T(70, 250, 'THE MARK', 36, GRAY) + T(70, 290, 'Swish today', 26, MUTED)
for i, t in enumerate(['flat grey sky', 'the whole road shines evenly', 'rain lit by nothing', 'an empty highway']):
    b += cross(84, 340 + i * 42 - 9, 12, RED) + T(110, 340 + i * 42, t, 27)
b += arrow(615, 350, 820, 350, YEL, 6, 22) + T(718, 325, 'the job', 28, YEL, 'middle')
b += R(840, 200, 568, 300, TAKE, 5, TAKE, 20, fill_opacity=0.07) + T(870, 250, 'THE VAULT', 36, TAKE) + T(870, 290, 'the grokbot concept look', 26, MUTED)
for i, t in enumerate(['rain you can see in the lights', 'a dark road with real reflections', 'lit windows at night', 'traffic and a police chase']):
    b += check(884, 340 + i * 42 - 9, 12, TAKE) + T(910, 340 + i * 42, t, 27)
b += R(40, 540, 680, 330, YOU, 4, YOU, 20, fill_opacity=0.08) + T(70, 592, 'YOU  -  the safecracker', 36, YOU)
p, _ = para(70, 640, 'You pick the locks by hand: GPU and CPU work, vehicle physics, the math of rain, the math of traffic and police brains.', 27, 620)
b += p + T(70, 760, 'Hacker  ·  Driver  ·  Weatherman  ·  Brain', 28, YOU) + T(70, 840, 'your list: workbook/', 24, MUTED, font=MONO)
b += R(740, 540, 668, 330, FIX, 4, FIX, 20, fill_opacity=0.08) + T(770, 592, 'CLAUDE  -  the fixer', 36, FIX)
p, _ = para(770, 640, 'Claude gets the gear and builds the van: screenshots, textures, models, spawning, cameras, menus, docs. Strict: no step without a check.', 27, 610)
b += p + T(770, 760, 'Fixer  ·  Mechanic  ·  Lookout  ·  Wheelman', 28, FIX) + T(770, 840, "Claude's list: tasks/claude-todo.md", 24, MUTED, font=MONO)
b += banner(40, 910, 1368, 100, YEL, [('Split by the ', WHITE), ('kind of thinking', YEL), (', not by the part of the code', WHITE)], 38)
deck.add(b, 'THE SWISH JOB', 72)

# 2 approach ----------------------------------------------------------------------------------------
b = T(724, 150, 'Every heist in this plan can be played two ways. You pick, per task.', 30, MUTED, 'middle')
b += R(40, 200, 670, 600, YOU, 5, YOU, 22, fill_opacity=0.08) + T(375, 270, 'SILENT', 60, YOU, 'middle') + T(375, 315, 'the default', 28, MUTED, 'middle')
b += card(70, 350, 610, 420, YOU, 'How it plays', [
    'Open the workbook page. Try it without AI first.',
    'Stuck 20 minutes? Ask Claude: you get the next hint level and one interview question.',
    'Claude reviews and debugs what YOU wrote.',
    'Slower. You can explain every line in an interview.'], 26)
b += R(738, 200, 670, 600, ORANGE, 5, ORANGE, 22, fill_opacity=0.08) + T(1073, 270, 'LOUD', 60, ORANGE, 'middle') + T(1073, 315, 'when the clock runs out', 28, MUTED, 'middle')
b += card(768, 350, 610, 420, ORANGE, 'How it plays', [
    'Ask a second time, or say "just show me".',
    'Claude gives the full answer at once.',
    'Use it when blocked or short of time.',
    'Faster. Smaller take: you learn less from it.'], 26)
b += banner(40, 840, 1368, 150, FIX, [('The fixer never picks your locks unasked: ', WHITE), ('no workbook code', FIX), (' from Claude or its helpers', WHITE)], 34)
deck.add(b, 'CHOOSE YOUR APPROACH', 66)

# 3 crew ------------------------------------------------------------------------------------------------
roles = [(YOU, 'The Hacker', 'GPU and CPU: barriers, frames, memory, speed'),
         (YOU, 'The Driver', 'rigid-body physics: tyres, slip, suspension'),
         (YOU, 'The Weatherman', 'rain math: streaks, puddles, glass, spray'),
         (YOU, 'The Brain', 'AI math: following, lane changes, pursuit'),
         (FIX, 'The Fixer', 'plans, gates, lists, keeps the crew honest'),
         (FIX, 'The Mechanic', 'cars, textures, models, world props'),
         (FIX, 'The Lookout', 'screenshot harness, tests, CI, logs'),
         (FIX, 'The Wheelman', 'spawning, cameras, replay, title screen')]
for i, (c, name, job) in enumerate(roles):
    col, row = i // 4, i % 4
    x, y = 40 + col * 700, 130 + row * 118
    b_ = R(x, y, 668, 100, c, 3, c, 16, fill_opacity=0.08) + T(x + 24, y + 42, name, 32, c) + T(x + 24, y + 80, job, 25, WHITE)
    b = (b if i else '') + b_
b += T(374, 118, 'YOU', 26, YOU, 'middle') + T(1074, 118, 'CLAUDE', 26, FIX, 'middle')
b += T(724, 650, 'A mixed job: the police chase', 40, YEL, 'middle')
b += R(560, 690, 328, 150, YEL, 4, YEL, 18, fill_opacity=0.10) + T(724, 750, 'Police Durango', 34, YEL, 'middle') + T(724, 792, 'one car, two crews', 25, MUTED, 'middle')
b += card(40, 680, 480, 300, FIX, 'Claude builds the socket', ['puts the Durango on the road', 'flashing lenses, siren key', 'cones and the roadblock', 'spawns it near you'], 25)
b += card(928, 680, 480, 300, YOU, 'You build the plug', ['steering toward you', 'predicting where you will be', 'when to box you in', 'where the roadblock goes'], 25)
b += arrow(522, 765, 556, 765, FIX, 5) + arrow(926, 765, 892, 765, YOU, 5)
deck.add(b, 'THE CREW', 66)

# 4 building -------------------------------------------------------------------------------------------
floors = [('7  AgX', 'final colour for the screen', None, None),
          ('6  Bloom', 'makes bright things glow', 'glow too wide: lamps become balls', FIX),
          ('5  Rain + glass', 'drops, wipers, spray', 'rain lit by nothing; drops ignore wind', YOU),
          ('4  God-rays', 'shafts from the one sun', 'cannot make lamp or headlight cones', YOU),
          ('3  SSR', 'reflections from the screen', 'two reflections stacked: road too bright', YOU),
          ('2  Lighting', 'sun, sky, 32 nearest lamps', 'falloff is right already', None),
          ('1  G-buffer', 'what is where, per pixel', 'dark colours lose detail: black cockpit', FIX)]
b = T(40, 128, 'Each frame climbs the building. Each floor adds one thing.', 28, MUTED)
for i, (nm, what, lock, who) in enumerate(floors):
    y = 150 + i * 118
    b += R(40, y, 600, 100, WHITE if lock else GRAY, 3, PANEL, 10) + T(64, y + 44, nm, 32, WHITE) + T(64, y + 82, what, 24, MUTED)
    if lock:
        b += L(640, y + 50, 690, y + 50, who, 3, '8 8') + T(706, y + 44, 'LOCK', 26, who) + T(706, y + 82, lock, 26, WHITE)
        b += T(1408, y + 44, 'you' if who == YOU else 'Claude', 26, who, 'end')
    else:
        b += T(706, y + 62, 'no lock', 24, GRAY)
b += arrow(20, 970, 20, 160, MUTED, 3, 14)
b += T(724, 1010, 'No tunnel under this vault: MoltenVK on macOS has no ray tracing.', 28, YEL, 'middle')
deck.add(b, 'THE BUILDING', 66)

# 5-7 code locks -----------------------------------------------------------------------------------------
def code_page(title, sub, path, lang, fl, label, active, key, color, notes, extra=''):
    lines = tokenize_lines(open(os.path.join(HERE, path)).read(), lang)
    lh = 34
    h = 90 + len(lines) * lh
    b = T(40, 130, sub, 28, MUTED)
    b += code_panel(24, 150, 1400, h, lines, active, key, color, 18, lh, label, fl)
    y = 150 + h + 30
    b += R(24, y, 1400, 1040 - y, color, 4, 'none', 18) + T(50, y + 44, 'What it means', 30, color)
    yy = y + 88
    for n in notes:
        p, yy = para(50, yy, n, 26, 1340)
        b += p
        yy += 4
    return b + extra


deck.add(code_page('CASING THE JOINT', 'Setup mission 0 (Claude): fixed cameras, so every change is judged on the same photo.',
                   'ex_appinit.cpp', 'cpp', 501, 'src/core/App/AppInit.cpp', {501, 505, 511}, {501, 511}, FIX,
                   ['Lines 501 and 511 already exist: the game reads the camera and the time of day from the shell.',
                    'Missing: SWISH_RAIN, SWISH_WEATHER and SWISH_SHOT_AT (take the photo after N seconds, then quit).',
                    'Done when one command re-shoots all concept spots into a dated folder.']),
         'CASING THE JOINT', 60)

deck.add(code_page('LOCK: THE GLARE', 'Lock on floor 6 (Claude tunes it): lamp heads glow like two balls at night.',
                   'ex_bloom.glsl', 'glsl', 39, 'shaders/bloom_extract.frag', {42, 45, 49, 50}, {45, 50}, FIX,
                   ['Line 45: only light brighter than the threshold glows. Raise it at night so a lamp head is a point.',
                    'Line 50: bloom_max caps how much one pixel may feed the glow. A 20,000-nit head was ~1000x display white.',
                    'Plus small glowing lamp-head meshes, and a tunnel flag so strip lights stay lines.']),
         'LOCK: THE GLARE', 60)

deck.add(code_page('LOCK: THE DOUBLE REFLECTION', 'Lock on floor 3 (yours, workbook 43): the wet road shines brighter than what it reflects.',
                   'ex_ssr.glsl', 'glsl', 141, 'shaders/ssr.frag', {142, 147, 149}, {147, 149}, YOU,
                   ['Release runs line 149: the screen reflection is ADDED on top of the sky reflection, so you see both.',
                    'Debug runs line 147: it removes the sky part where SSR found a hit:  L = L_sky (1 - m) + L_ssr.',
                    'Your move: promote it to release and update the golden test on purpose, with a changelog entry.']),
         'LOCK: THE DOUBLE REFLECTION', 54)

# heist data -----------------------------------------------------------------------------------------------
H = [
 dict(n=1, name='The Weekend Smash', skill='rain math + GPU plumbing', color=YOU, risk=2, days='4-6 days',
      chain=['01 baseline', '05 night sky', '06 light list', '07 lit streaks'],
      fix=['Screenshot harness ready', 'Night and rain shots, rain 0 and 1', 'Bloom tuned: lamps are points'],
      gate=['Baseline ms table saved first', 'Rain 0 frame unchanged', 'Streaks brighter only in light'],
      take=['A near-black rainy night', 'Rain sparkling in headlights', 'Concepts 01 and 02 in reach'],
      cut=80, finale='Unlocks heists 2 and 7. The fastest visible win.',
      q='How do you hand a light list to a forward pass without one upload per draw?'),
 dict(n=2, name='The Rain Vault', skill='the math of rain', color=YOU, risk=4, days='20-30 days',
      chain=['04 constants', '13 roof map', '14 puddles', '16 splashes', '17 lit spray', '19 windshield', '23 glass + paint', '24 weather'],
      fix=['Cloud masks and rain skies', 'Puddle and patch textures if 14 asks', 'Roof volumes listed per tunnel'],
      gate=['Every step shot at rain 0 and 1', 'Puddles fixed in true-frame xz', 'Grip follows the water (test)'],
      take=['Water sits in the wheel ruts', 'Spray plume, wiper film', 'Showers that build and pass'],
      cut=85, finale='Needs heist 1. Feeds the chase finale its spray.',
      q='Why must the puddle field be sampled in true-frame coordinates on a treadmill world?'),
 dict(n=3, name='The Iron Vault', skill='low-level GPU sync', color=YOU, risk=5, days='15-25 days',
      chain=['02 validation', '08 frame loop', '09 shared images', '15 spray race', '18 depth', '45 pacing', '25 targets', '26 barriers', '27 dynamic'],
      fix=['Validation run script on Arch', 'Audit VK findings per task', 'Other passes kept stable'],
      gate=['Sync validation silent at rain 1', 'Resize or throw: no hang', 'Goldens unchanged'],
      take=['Zero validation errors', 'No flicker under load', 'A frame you can explain'],
      cut=90, finale='Makes every other heist safer. Do 02 and 08 early.',
      q='What does a missing barrier look like on a tile-based GPU versus a desktop GPU?'),
 dict(n=4, name='The Getaway Driver', skill='rigid-body dynamics', color=YOU, risk=4, days='12-18 days',
      chain=['30 chassis fixes', '31 slip ratio', '32 road bumps', '33 slip angle', '34 hand-off'],
      fix=['Sliders: ride frequency, damping', 'Drive log to SQLite every run', 'Skid decals wait on your slip'],
      gate=['No NaN on a 10 minute drive', 'Lateral g smooth at 5 m/s', 'Banked road: force stays normal'],
      take=['A car that leans and grips', 'Smoke and skids from real slip', 'Ready for collisions'],
      cut=85, finale='Feeds the chase finale and traffic hand-off.',
      q='Why must the normal force follow the road plane, and what breaks if it points straight up?'),
 dict(n=5, name='The Ghost Traffic', skill='AI math + data layout', color=YOU, risk=3, days='12-20 days',
      chain=['22 entity manager', '35 IDM', '36 MOBIL', '38 NPC layout', '37 pursuit', '29 traffic spray'],
      fix=['NPC pool, spawn and despawn', 'Car models, multi-car draws', 'Durango NPC, lenses, cones'],
      gate=['30 minute headless run, no crash', 'No cut-in below the safe gap', 'No teleport at origin rebase'],
      take=['Rush hour on the LIE (03)', 'Police on your tail (08, 09)', 'A roadblock (11)'],
      cut=60, finale='The chase finale needs it. Claude carries 40% here.',
      q='IDM is collision-free on paper. What breaks it with a fixed 60 Hz step?'),
 dict(n=6, name='The Speed Run', skill='performance', color=YOU, risk=3, days='10-15 days',
      chain=['01 baseline', '40 GPU cuts', '41 CPU cost', '42 shadows + culling', '44 upsampling'],
      fix=['SSAA vs TAA shots for your pick', 'Perf shots at fixed spots', 'Visual parity checks'],
      gate=['Every cut timed before and after', 'Picture identical where unseen', 'Release at 60 Hz with rain 1'],
      take=['Headroom for traffic and rain', 'A per-pass budget table', 'A faster Mac build'],
      cut=85, finale='Run it before the finale so the chase holds 60 Hz.',
      q='A separable blur costs N + N samples instead of N x N. Why is the result the same?'),
 dict(n=7, name='The Big Score', skill='everything, together', color=YEL, risk=5, days='25+ days',
      chain=['heist 4 core', 'heist 5 core', '17 lit spray', '39 replay buffer', 'Claude: cameras', 'Claude: title'],
      fix=['Pursuit, heli and replay cameras', 'Chase shot list, concepts 08-12', 'Cuts the trailer (huashu-motion)'],
      gate=['All upstream gates passed', 'Replay matches live within a frame', '60 Hz in the chase, in rain'],
      take=['The chase, replay, title screen', 'Every grokbot shot reachable', 'A demo reel'],
      cut=70, finale='The finale. Nothing here starts before its crew is ready.',
      q='How big is a 5 minute pose buffer for 40 cars, and how do you blend rotations?'),
]

# 8 planning board ---------------------------------------------------------------------------------------------
b = T(40, 128, 'Seven heists. Numbers are workbook tasks. Stars are risk.', 28, MUTED)
for i, h in enumerate(H):
    y = 160 + i * 122
    b += R(24, y, 1400, 106, h['color'], 3, h['color'], 14, fill_opacity=0.06)
    b += T(48, y + 44, f"{h['n']}  {h['name']}", 32, h['color']) + T(48, y + 84, f"{h['skill']}  ·  {h['days']}", 23, MUTED)
    x = 470
    nums = [c.split()[0] if c[:2].isdigit() else ('H' + c.split()[1] if c.startswith('heist') else 'C') for c in h['chain']]
    for k, nm in enumerate(nums):
        c = FIX if nm == 'C' else WHITE
        b += R(x, y + 28, 60, 50, c, 3, PANEL, 10) + T(x + 30, y + 63, nm, 24, c, 'middle', font=SANS)
        if k < len(nums) - 1:
            b += L(x + 62, y + 53, x + 84, y + 53, MUTED, 3)
        x += 86
    b += stars(1250, y + 53, h['risk'], r=15, gap=34)
deck.add(b, 'THE PLANNING BOARD', 66)

# 9-15 heists ---------------------------------------------------------------------------------------------------
for h in H:
    c = h['color']
    b = TS(40, 132, [('Skill: ', MUTED), (h['skill'], c), ('    ·    ' + h['days'], MUTED)], 30)
    b += T(1120, 132, 'Risk', 28, MUTED) + stars(1196, 122, h['risk'], r=16, gap=40)
    b += T(40, 190, 'SETUP MISSIONS', 26, MUTED)
    ch, bottom = chain(40, 210, h['chain'], c)
    b += ch
    top = max(bottom + 36, 330)
    ch_h = 250
    b += card(24, top, 452, ch_h, FIX, 'Fixer preps first', h['fix'], 27)
    b += card(498, top, 452, ch_h, GATE, 'Go / no-go gate', h['gate'], 27)
    b += card(972, top, 452, ch_h, TAKE, 'The take', h['take'], 27)
    y2 = top + ch_h + 24
    b += R(24, y2, 690, 150, WHITE, 3, 'none', 16) + T(48, y2 + 44, 'Crew cut', 30, WHITE)
    bw = 640
    b += R(48, y2 + 64, bw * h['cut'] / 100, 34, YOU, 2, YOU, 8, fill_opacity=0.85)
    b += R(48 + bw * h['cut'] / 100, y2 + 64, bw * (100 - h['cut']) / 100, 34, FIX, 2, FIX, 8, fill_opacity=0.85)
    b += T(48, y2 + 134, f"you {h['cut']}%", 28, YOU) + T(688, y2 + 134, f"Claude {100 - h['cut']}%", 28, FIX, 'end')
    b += R(734, y2, 690, 150, YEL, 3, 'none', 16) + T(758, y2 + 44, 'Finale', 30, YEL)
    p, _ = para(758, y2 + 88, h['finale'], 26, 640)
    b += p
    y3 = y2 + 174
    b += R(24, y3, 1400, 1040 - y3, Q, 4, Q, 16, fill_opacity=0.08) + T(48, y3 + 42, 'Interview payoff', 26, Q)
    p, _ = para(48, y3 + 90, h['q'], 32, 1340)
    b += p
    b += T(48, 1020, 'You can only answer it after running the setup missions yourself.', 24, MUTED)
    deck.add(b, f"HEIST {h['n']}:  {h['name'].upper()}", 58)

# 16 rulebook ---------------------------------------------------------------------------------------------------
rules = [('One system at a time.', 'Change one thing, re-shoot the same spots, keep or revert.'),
         ('Photograph both extremes.', 'Rain 0 and rain 1.0, day and night, before and after.'),
         ('Goldens are evidence.', 'Never regenerate one to make a change pass; only on purpose, with a changelog.'),
         ('Validation stays silent.', 'A new Vulkan error stops the job until it is fixed.'),
         ('Every job goes on a list the day it is found.', 'Workbook for your skills, claude-todo.md for the rest.'),
         ('Nothing leaves without the boss.', 'Commit and push only when you ask.')]
b = ''
for i, (r, d) in enumerate(rules):
    y = 150 + i * 112
    b += circled(70, y + 22, i + 1, FIX, 30, 34) + T(124, y + 34, r, 32, WHITE) + T(124, y + 74, d, 25, MUTED)
b += R(24, 830, 1400, 210, RED, 5, RED, 18, fill_opacity=0.10) + T(50, 880, 'ABORT THE JOB IF', 34, RED)
for i, t in enumerate(['frame time grows more than 1 ms with no visible gain', 'rain 0 changed when only rain 1 should',
                       'a step skipped its check', 'the picture got worse in any concept shot']):
    x = 50 + (i % 2) * 690
    yy = 932 + (i // 2) * 50
    b += cross(x + 12, yy - 9, 11, RED) + T(x + 36, yy, t, 26)
deck.add(b, "THE FIXER'S RULEBOOK", 64)

deck.save(os.path.join(HERE, 'out', 'swish-heist.pdf'), svg_dir=os.path.join(HERE, 'out', 'svg'))
print('pages', len(deck.pages))
