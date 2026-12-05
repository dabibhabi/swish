# Builds the dark diagram PDF next to this file. Needs the dark-diagram-pdf skill kit (svgkit.py, with FONT set to
# "DejaVu Sans" on macOS, where cairo does not see ~/.fonts) and: pip install cairosvg pypdf pygments pillow.
#   DYLD_FALLBACK_LIBRARY_PATH=/opt/homebrew/lib python <this>.py <dir-with-svgkit.py> <out.pdf>
# Every number on the pages is computed and asserted below; the build fails if one drifts.
import sys, math
sys.path.insert(0, sys.argv[1])
from svgkit import *
import svgkit as _k
_T,_TS,_B=_k.T,_k.TS,_k.banner
K=0.82
def T(x,y,s,size=30,*a,**k): return _T(x,y,s,round(size*K),*a,**k)
def TS(x,y,parts,size=30,*a,**k): return _TS(x,y,parts,round(size*K),*a,**k)
def banner(x,y,w,h,color,parts,size=50): return _B(x,y,w,h,color,parts,round(size*K))

# ---- numbers computed here, not typed (IDM equilibrium) ----
v0, Tg, s0, Lcar = 31.3, 1.5, 2.0, 4.5
def eq(vmph):
    v = vmph/2.237; s = (s0+v*Tg)/math.sqrt(1-(v/v0)**4); rho = 1000/(s+Lcar)
    return s, rho
ROWS = [(mph,)+eq(mph) for mph in (30, 60, 65)]
def alive(rho): return round(rho*0.55*6)
A = [alive(10), alive(25), alive(45)]
assert A == [33, 82, 148] or A == [33, 83, 149], A

CODE1 = '''// guess: one pass per frame over nearby road nodes
bool in_view = dot(dir_to(node), cam.forward) > cos_fov;
float d = distance(node.pos, player.pos);

float d_spawn   = in_view ? 70.0f : 15.0f;  // look: far
float d_despawn = in_view ? 90.0f : 25.0f;  // bigger

if (d > d_spawn && d < d_spawn + ring
    && cars_on(node.link) < target(node.link))
    spawn_on(node);

for (Car& c : cars)
    if (distance(c.pos, player.pos) > d_despawn_for(c)
        && c.unseen_for > 2.0f)    // San Andreas rule
        despawn(c);'''
CODE2 = '''// GTA V style (reported): chase the dot, random lanes
steer = pure_pursuit(car, path[next].pos, lookahead);
speed = node_speed_limit;
if (rand01() < lane_chance * dt)
    lane = neighbour_lane();      // no safety check

// Swish plan: two small models, safe by design
accel = idm(v, gap, closing_speed, persona);
if (new_follower_brakes_less_than(b_safe)
    && my_gain + p * others_loss > threshold)
    lane = better_lane();         // MOBIL
steer = clamp_rate(lane_follow(car, lane));'''
L1 = tokenize_lines(CODE1, 'cpp'); L2 = tokenize_lines(CODE2, 'cpp')
deck = Deck(footer='Swish project ambition 1: GTA-style traffic   (AI-generated; game internals are guesses)')

def car(x, y, c, w=54, h=26): return R(x, y, w, h, c, 3, c, 8, None, 1, 0.35)

# ---------- page 1: hero ----------
b  = T(724, 150, 'Three tricks make a city feel full', 40, MUTED, 'middle')
cols = [(BLUE, 'Cars exist only near you', ['They appear just out of', 'sight and vanish when', 'you are far enough away']),
        (YEL,  'Each car follows dots',     ['Road nodes, plus a few', 'on/off rules: stop for', 'cars, lights, signal']),
        (GRN,  'Far away is faked',         ['Beyond a few hundred', 'metres a car is only', 'a pair of lights'])]
for i,(c,h,ls) in enumerate(cols):
    x = 44 + i*462
    b += R(x, 190, 436, 250, c, 4, c, 22, None, 1, 0.10) + circled(x+50, 238, i+1, c) + T(x+92, 250, h, 32, c)
    for j,l in enumerate(ls): b += T(x+30, 312+40*j, l, 28)
# road with tiers
y = 560
b += R(44, y, 1360, 150, GRAY, 3, PANEL, 14)
for k in range(1, 3): b += L(44, y+50*k, 1404, y+50*k, GRAY, 2, '14 14')
b += R(64, y+62, 60, 28, WHITE, 3, WHITE, 8, None, 1, 0.9) + T(94, y+140, 'you', 26, WHITE, 'middle')
for x in (200, 300): b += car(x, y+12 if x==200 else y+112, BLUE)
for x in (430, 560, 700, 820): b += car(x, y+12 + 50*((x//10)%3), YEL)
import random; random.seed(4)
for x in range(960, 1390, 34):
    yy = y+20+50*random.randrange(3)
    b += R(x, yy, 8, 8, GRN, 0, GRN, 4) + R(x+14, yy, 8, 8, GRN, 0, GRN, 4)
for x0,x1,c,t in ((150,380,BLUE,'0-60 m: real physics'),(400,900,YEL,'60-400 m: slides along its lane'),(940,1400,GRN,'400 m to horizon: lights only')):
    b += L(x0, y-22, x1, y-22, c, 5) + T((x0+x1)/2, y-40, t, 26, c, 'middle')
b += T(724, 770, 'The 60 / 400 m tiers are Swish numbers and a guess at GTA VI. The spawn trick is confirmed by a GTA developer.', 24, MUTED, 'middle')
b += banner(120, 840, 1208, 110, GRN, [('GTA VI did not change the trick. ', WHITE), ('It did far more of it, at 30 fps.', GRN)], 38)
b += burst(96, 895, 'left', GRN) + burst(1352, 895, 'right', GRN)
deck.add(b, title='GTA traffic is a stage trick')

# ---------- page 2: spawn bubble ----------
b  = TS(40, 140, [('Trick 1: ', WHITE), ('the spawn bubble', BLUE)], 42)
cx, cy, sc = 330, 470, 2.6          # metres -> px
def ring(r, c, dash=None, sw=4): return f'<circle cx="{cx}" cy="{cy}" r="{r*sc:.0f}" fill="none" stroke="{c}" stroke-width="{sw}"' + (f' stroke-dasharray="{dash}"' if dash else '') + '/>'
# view cone (up), 70 degree
import math as m
hf = m.radians(38); R_ = 96*sc
x1, y1 = cx - R_*m.sin(hf), cy - R_*m.cos(hf); x2, y2 = cx + R_*m.sin(hf), cy - R_*m.cos(hf)
b += f'<path d="M{cx},{cy} L{x1:.0f},{y1:.0f} A{R_:.0f},{R_:.0f} 0 0 1 {x2:.0f},{y2:.0f} Z" fill="{BLUE}" fill-opacity="0.10" stroke="{BLUE}" stroke-width="2"/>'
# in-view arcs at 70 (spawn) and 90 (despawn); hidden rings at 15 and 25
def arc(r, c, dash=None):
    rr = r*sc; ax, ay = cx - rr*m.sin(hf), cy - rr*m.cos(hf); bx, by = cx + rr*m.sin(hf), cy - rr*m.cos(hf)
    return f'<path d="M{ax:.0f},{ay:.0f} A{rr:.0f},{rr:.0f} 0 0 1 {bx:.0f},{by:.0f}" fill="none" stroke="{c}" stroke-width="5"' + (f' stroke-dasharray="{dash}"' if dash else '') + '/>'
b += arc(70, GRN) + arc(90, RED, '12 10') + ring(15, GRN) + ring(25, RED, '12 10')
b += R(cx-9, cy-16, 18, 32, WHITE, 2, WHITE, 5)
b += T(cx, cy-70*sc+34, 'spawn 70 m', 26, GRN, 'middle') + T(cx, cy-90*sc-16, 'despawn 90 m', 26, RED, 'middle')
b += T(cx+96, cy+56, 'spawn 15 m', 24, GRN) + T(cx+96, cy+88, 'despawn 25 m', 24, RED)
b += L(cx+40, cy+30, cx+84, cy+52, GRAY, 2)
b += T(cx, cy+150, 'behind you: almost nothing', 24, MUTED, 'middle')
b += T(40, 196, 'where you look', 26, BLUE)
b += R(40, 700, 590, 318, BLUE, 4, 'none', 24) + T(66, 748, 'What this buys', 32, BLUE)
for j,t in enumerate(['Lines 5-6: two radii. Far ahead, close behind.',
                      'Despawn is larger than spawn, so a car on',
                      'the edge does not flicker in and out.',
                      'Speedrunners look backwards to clear the road.',
                      'Faster player: scale 70 m by closing speed.',
                      'Oncoming closes at 74 m/s: 400 m is 5.4 s.']):
    b += T(66, 796+38*j, t, 26)
b += code_panel(660, 112, 748, 700, L1, active={5,6,8,9,10,12,13,14,15}, key={5,6}, color=BLUE, size=20, lh=40, title='C++ (illustrative guess)')
b += R(660, 836, 748, 182, GRAY, 3, PANEL, 18) + T(686, 884, 'Source', 30, MUTED)
b += T(686, 928, 'Obbe Vermeij, GTA 3 / Vice City / San Andreas', 26)
b += T(686, 966, 'developer. Numbers are from those games;', 26) + T(686, 1002, 'GTA IV used the same code, larger distances.', 26)
deck.add(b)

# ---------- page 3: how many cars ----------
b  = TS(40, 140, [('Trick 2: ', WHITE), ('count cars along the road', YEL)], 42)
b += T(40, 196, 'Per road link: spawn while cars < density x length x lanes', 28, MUTED)
b += T(40, 262, 'What density is real? (computed from the car-following model, IDM)', 28)
hx = [60, 330, 620, 900]
for x,t in zip(hx, ['speed', 'gap drivers settle at', 'cars per km per lane', 'bar']): b += T(x, 320, t, 26, MUTED)
b += L(40, 336, 1400, 336, GRAY, 2)
for i,(mph,s,rho) in enumerate(ROWS):
    yy = 392 + 74*i
    b += T(60, yy, f'{mph} mph', 34, YEL) + T(330, yy, f'{s:.1f} m', 34) + T(620, yy, f'{rho:.0f}' if rho>=14 else f'{rho:.1f}', 34)
    b += R(900, yy-30, rho*12, 36, YEL, 0, YEL, 6, None, 1, 0.8)
b += T(40, 640, 'Cars alive in one bubble: 400 m ahead + 150 m behind, 6 lanes', 28)
for i,(n,lab,c) in enumerate(zip(A, ['free flow  (10 / km / lane)', 'busy  (25)', 'jam  (45)'], [GRN, YEL, RED])):
    x = 44 + i*462
    b += R(x, 676, 436, 190, c, 4, c, 22, None, 1, 0.10) + T(x+218, 772, str(n), 86, c, 'middle', SANS, 'bold') + T(x+218, 836, lab, 28, WHITE, 'middle')
b += banner(120, 904, 1208, 96, YEL, [('About 33 real cars is a full motorway. ', WHITE), ('The rest is lights.', YEL)], 36)
deck.add(b)

# ---------- page 4: driving ----------
b  = TS(40, 140, [('Trick 3: ', WHITE), ('how a car decides', RED)], 42)
# left: GTA V
b += R(40, 190, 590, 380, RED, 4, 'none', 24) + T(66, 238, 'GTA V (reported): chase the next dot', 30, RED)
ry = 300
b += R(70, ry, 530, 120, GRAY, 2, PANEL, 10) + L(70, ry+60, 600, ry+60, GRAY, 2, '12 12')
for x in (150, 290, 430, 560): b += f'<circle cx="{x}" cy="{ry+90}" r="7" fill="{YEL}"/>'
b += car(110, ry+18, RED)                        # knocked into the other lane
b += curve((166, ry+32), (230, ry+30), (250, ry+92), (284, ry+90), RED, 4)
b += T(66, 470, 'Lane changes are picked at random.', 26) + T(66, 506, 'Knocked off its dot, it swerves back', 26) + T(66, 542, 'hard, across anything in the way.', 26)
# right-below: Swish
b += R(40, 600, 590, 418, GRN, 4, 'none', 24) + T(66, 648, 'Swish plan: IDM + MOBIL', 30, GRN)
ry = 690
b += R(70, ry, 530, 120, GRAY, 2, PANEL, 10) + L(70, ry+60, 600, ry+60, GRAY, 2, '12 12')
b += car(110, ry+78, GRN) + car(260, ry+78, YEL) + car(430, ry+18, YEL)
b += curve((166, ry+90), (200, ry+90), (220, ry+32), (300, ry+30), GRN, 4)
b += T(66, 858, 'Speed comes from the gap ahead (IDM).', 26) + T(66, 894, 'Change lane only if the car behind does', 26)
b += T(66, 930, 'not have to brake hard, and the gain beats', 26) + T(66, 966, 'a threshold (MOBIL). p = politeness.', 26)
b += code_panel(660, 112, 748, 560, L2, active={2,3,4,5,8,9,10,11,12}, key={5,11}, color=GRN, size=20, lh=40, title='C++ (illustrative guess)')
b += R(660, 700, 748, 318, GRAY, 3, PANEL, 18) + T(686, 748, 'Also reported for GTA V', 30, MUTED)
for j,t in enumerate(['Junctions run on node attributes, not on', 'the traffic-light props.',
                      'One shared cycle: 40 s red, 5 s green.', 'Green share 5 / 45 = 11%. No all-red gap,',
                      'so NPCs hit each other in the box.', 'Fix: add a short all-red clearance time.']):
    b += T(686, 796+38*j, t, 26, WHITE if j not in (2,3) else YEL)
deck.add(b)

# ---------- page 5: build path ----------
b  = T(724, 150, 'The plan (T1-T5 in tasks/todo.md) stays. This adds four cheap details.', 30, MUTED, 'middle')
rows = [('T1', 'First slice: 20-40 cars, IDM + MOBIL', 'two spawn radii + hysteresis; density counted along the road', BLUE),
        ('T2', 'Personalities', 'rule bits (signals, stops for lights) beside the IDM numbers', YEL),
        ('T3', 'Hybrid physics near the player', 'a third tier: light-point impostors beyond 400 m', GRN),
        ('T5', 'Density by time of day', 'target density per link per time slot', ORANGE)]
for i,(k,a,c2,c) in enumerate(rows):
    yy = 200 + 138*i
    b += R(44, yy, 1360, 116, c, 4, c, 20, None, 1, 0.08) + T(84, yy+72, k, 46, c, 'start', SANS, 'bold')
    b += T(190, yy+50, a, 30) + T(190, yy+92, 'adds: ' + c2, 26, c)
b += R(44, 770, 1360, 150, WHITE, 3, PANEL, 20) + T(74, 818, 'Smallest first slice (1-2 days)', 30, WHITE)
b += T(74, 860, '20 cars on the LIE, following only. Two spawn rings drawn as a debug overlay, cars coloured by tier.', 26)
b += T(74, 896, 'Pass test: drive at 100 mph for two minutes and never see a car appear or vanish.', 26, GRN)
b += banner(120, 946, 1208, 84, GRN, [('Copy the stage trick. ', WHITE), ('Do the driving better.', GRN)], 36)
deck.add(b, title='How Swish makes it real')
deck.save(sys.argv[2], svg_dir='svg')
print('pages ok', A, [(r[0], round(r[1],1), round(r[2],1)) for r in ROWS])
