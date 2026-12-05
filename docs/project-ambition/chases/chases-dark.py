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

# ---- computed facts (1280x720, car at 80 m/s) ----
Wp,Hp,v=1280,720,80.0
def f(fov): return (Wp/2)/math.tan(math.radians(fov/2))
f70,f85=f(70),f(85)
edge_gain=f70/f85-1
def ground(h): return (Hp/2)**2*v/(f70*h)
g_hi,g_lo=ground(1.6),ground(0.6)
def flow(z,x=4.0): return f70*x*v/z**2
BL=[(z,flow(z),flow(z)*0.5/30,flow(z)*0.5/60) for z in (10,20,30)]
d_cut=v*0.3*2.0
assert round(f70)==914 and round(f85)==698 and round(edge_gain*100)==31 and round(g_lo/g_hi,2)==2.67
assert round(BL[0][2],1)==48.7 and round(BL[0][3],1)==24.4 and round(d_cut)==48

CODE='''// guess: cut away only if the hand-back is safe
bool can_cut_away(const Player& p,
                  float real_s, float scale) {
  float travel = p.speed * scale * real_s;   // 48 m
  return road_clear_ahead(p, travel + p.speed)
      && !any_car_closing(p)
      && seconds_since_last_cut() > 45.0f;
}

void begin_cut_away(Event e) {
  time.scale_to(0.3f, 0.15f);     // ease in
  autopilot.hold_lane(player);    // keep the line
  camera.cut_to(best_view_of(e.where));
}   // after T s: ease back, cut back, release'''
LC=tokenize_lines(CODE,'cpp')
deck=Deck(footer='Swish project ambition 3: chases like Hot Pursuit   (AI-generated; game internals are guesses)')

# ---------- page 1 hero ----------
b = T(724,150,'Four things do the work, and none of them is detail',38,MUTED,'middle')
cols=[(BLUE,'Low and wide',['Camera 0.6 m up, wide lens.','The road rushes past','the bottom of the frame.']),
      (YEL,'30 fps + blur',['A film shutter streaks the','roadside and keeps the','car sharp.']),
      (GRN,'Lit by the world',['Cars are shaded by the sky','and scene around them,','and it changes.']),
      (RED,'The cutaway',['One or two seconds of slow','motion on a takedown,','then the car is yours again.'])]
for i,(c,h,ls) in enumerate(cols):
    x=44+i*345
    b += R(x,190,325,260,c,4,c,22,None,1,0.10) + circled(x+44,238,i+1,c) + T(x+84,250,h,30,c)
    for j,l in enumerate(ls): b += T(x+24,312+40*j,l,24)
# scene strip: road, three cars, low camera cone
y=520
b += R(44,y,1360,200,GRAY,3,PANEL,14)
for k in (1,2,3): b += L(44,y+50*k,1404,y+50*k,GRAY,2,'18 14')
def car(x,yy,c,w=90,h=34): return R(x,yy,w,h,c,3,c,10,None,1,0.4)
b += car(820,y+60,WHITE) + T(865,y+52,'you',20,WHITE,'middle')
b += car(600,y+110,BLUE)+car(640,y+12,BLUE)+car(1040,y+110,YEL)+car(1180,y+12,YEL)
for x in (600,640):
    b += R(x+34,y+(110 if x==600 else 12)+10,10,14,RED,0,RED,2) + R(x+46,y+(110 if x==600 else 12)+10,10,14,BLUE,0,BLUE,2)
for xs in range(80,560,46): b += L(xs,y+178,xs+26,y+178,MUTED,3)          # streaks = blur
b += T(600,y+184,'streaked roadside',20,MUTED)
b += T(724,766,'Source for 2, 3 and 4: a 2010 frame-by-frame tech analysis. The camera numbers are computed, the rest is a guess.',22,MUTED,'middle')
b += banner(120,840,1208,110,GRN,[('Swish has most of the parts. ',WHITE),('It lacks the low camera, blur and the cutaway.',GRN)],34)
b += burst(96,895,'left',GRN)+burst(1352,895,'right',GRN)
deck.add(b,title='Why the Hot Pursuit trailer looks so good',tsize=54)

# ---------- page 2 low and wide ----------
b = TS(40,140,[('Trick 1: ',WHITE),('low and wide',BLUE)],42)
b += T(40,196,'Speed on screen = how fast things slide across the frame. Two cheap dials change it.',25,MUTED)
# side view: two cameras, road, rays to a road point
gx,gy=90,540
b += R(60,250,640,360,GRAY,2,PANEL,14) + L(80,gy,680,gy,WHITE,3) + T(680,gy-12,'road',20,MUTED,'end')
for h,c,lab in ((1.6,RED,'1.6 m'),(0.6,GRN,'0.6 m')):
    cy=gy-h*150
    b += R(gx-14,cy-10,28,20,c,3,c,5) + T(gx+26,cy-16,'camera '+lab,22,c)
    zb=f70*h/(Hp/2)                          # depth of the road point at the screen bottom
    b += L(gx,cy,gx+zb*150,gy,c,3,'10 8')
    b += f'<circle cx="{gx+zb*150:.0f}" cy="{gy}" r="7" fill="{c}"/>'
b += T(80,596,'side view: the road point seen at the bottom of the frame',20,MUTED)
b += T(390,300,'lower camera: the bottom of',21,GRN) + T(390,328,'the frame shows road that is',21,GRN) + T(390,356,'closer, so it moves faster',21,GRN)
b += R(760,250,644,170,GRN,4,GRN,22,None,1,0.08) + T(790,300,'Lower the camera: 1.6 m to 0.6 m',28,GRN)
b += T(790,356,f'{g_lo/g_hi:.2f}x',60,GRN,'start',SANS,'bold') + T(1010,340,'road rush at the bottom',24) + T(1010,374,f'({g_hi:,.0f} to {g_lo:,.0f} px/s)',22,MUTED)
b += R(760,440,644,170,BLUE,4,BLUE,22,None,1,0.08) + T(790,490,'Widen the lens: 70 to 85 degrees',28,BLUE)
b += T(790,546,f'+{edge_gain*100:.0f}%',60,BLUE,'start',SANS,'bold') + T(1010,530,'speed at the frame edge',24) + T(1010,564,f'(focal length {f70:.0f} to {f85:.0f} px)',22,MUTED)
b += R(40,650,1364,250,GRAY,3,PANEL,18) + T(70,700,'The two rules (f = focal length in pixels, h = camera height, x = how far aside)',26,MUTED)
b += T(70,760,'edge speed   =  (W/2)^2 x v / (f x x)',30,WHITE,'start',MONO) + T(800,760,'wider lens: smaller f, faster',24,BLUE)
b += T(70,820,'bottom speed =  (H/2)^2 x v / (f x h)',30,WHITE,'start',MONO) + T(800,820,'lower camera: smaller h, faster',24,GRN)
b += T(70,872,'Computed for a 1280 x 720 frame at 80 m/s (179 mph). It costs nothing to render.',23,MUTED)
b += banner(120,930,1208,90,BLUE,[('A camera setting, ',WHITE),('not a graphics feature.',BLUE)],36)
deck.add(b)

# ---------- page 3 blur ----------
b = TS(40,140,[('Trick 2: ',WHITE),('30 fps with a film shutter',YEL)],42)
b += T(40,196,'Blur length = shutter x screen speed x frame time. A post 4 m to the side, shutter half open:',25,MUTED)
for x,t in zip((60,330,640,960),('the post is','screen speed','blur at 30 fps','blur at 60 fps')): b += T(x,262,t,25,MUTED)
b += L(40,278,1400,278,GRAY,2)
for i,(z,fl,b30,b60) in enumerate(BL):
    yy=336+78*i
    b += T(60,yy,f'{z} m ahead',32) + T(330,yy,f'{fl:,.0f} px/s',32)
    b += T(640,yy,f'{b30:.1f} px',32,YEL) + T(960,yy,f'{b60:.1f} px',32,MUTED)
    b += R(640,yy+14,b30*5,12,YEL,0,YEL,4,None,1,0.9) + R(960,yy+14,b60*5,12,MUTED,0,MUTED,4,None,1,0.9)
# illustration: sharp car, streaked posts
y=610
b += R(44,y,1360,190,GRAY,3,PANEL,14)
b += R(620,y+74,200,56,WHITE,3,WHITE,12,None,1,0.5) + T(850,y+110,'sharp: it moves with the camera',22,WHITE)
for x,l in ((90,240),(380,150),(940,120),(1120,240)):
    b += R(x,y+150,l,10,YEL,0,YEL,5,None,1,0.7)
for x in (560,860): b += R(x,y+150,26,10,YEL,0,YEL,5,None,1,0.7)
b += T(724,y+40,'near roadside streaks; far road hardly moves',22,YEL,'middle')
b += T(44,850,'Fact: Hot Pursuit is locked at 30 fps, and its blur "helps in making the game feel a tad smoother than it is".',23,MUTED)
b += T(44,884,'A 60 fps game gets half the streak from the same shutter, so it must open the shutter wider.',23,MUTED)
b += banner(120,930,1208,90,YEL,[('Sharp subject, streaked surroundings: ',WHITE),('that is the speed look.',YEL)],34)
deck.add(b)

# ---------- page 4 cutaway ----------
b = TS(40,140,[('Trick 3: ',WHITE),('the cutaway',RED)],42)
b += T(40,196,'On a takedown: slow time, cut to the wreck,',24,MUTED) + T(40,226,'let an autopilot hold your car, then cut back.',24,MUTED)
# timeline
tx,ty,tw=70,360,520
b += T(tx,ty-60,'real time (what you watch)',22,MUTED)
segs=[(0,0.25,WHITE,'you drive'),(0.25,0.75,RED,'cutaway 2.0 s'),(0.75,1.0,WHITE,'you drive')]
for a,bb,c,lab in segs:
    b += R(tx+tw*a,ty-22,tw*(bb-a)-4,44,c,3,c,6,None,1,0.15) + T(tx+tw*(a+bb)/2,ty+8,lab,20,WHITE,'middle')
b += T(tx,ty+90,'game time during the cutaway: 0.3x speed = 0.6 s',22,MUTED)
b += L(tx+tw*0.25,ty+110,tx+tw*0.25+tw*0.5*0.3,ty+110,RED,8)
b += R(40,500,590,518,RED,4,'none',24) + T(66,548,'The danger is the hand-back',30,RED)
b += T(66,600,'Your car keeps moving while you watch:',24)
b += T(66,660,'distance = speed x time scale x seconds',25,WHITE,'start',MONO)
b += T(66,730,f'{d_cut:.0f} m',64,RED,'start',SANS,'bold') + T(250,712,'at 80 m/s, 0.3x, 2.0 s',24) + T(250,746,'(30 m for 1.5 s at 0.25x)',22,MUTED)
for j,t in enumerate(['So: cut away only if the road ahead is clear','for that distance plus one second of driving,','no car is closing, and not more than once','every 45 seconds. Otherwise skip it.']): b += T(66,810+38*j,t,24)
b += T(66,990,'Fact: these scenes are not player-controlled.',22,MUTED)
b += code_panel(660,112,748,620,LC,active={4,5,6,7,11,12,13},key={4,5},color=RED,size=20,lh=38,title='C++ (illustrative guess)')
b += R(660,756,748,262,GRAY,3,PANEL,18) + T(686,804,'Why Hot Pursuit dropped player slow motion',27,MUTED)
for j,t in enumerate(['In multiplayer, time cannot run at two speeds','for two players (reported from a hands-on).','Swish has one player, so it can use it freely.','Offer a "reduce motion" setting that turns','blur, shake and cutaways off.']): b += T(686,852+38*j,t,24,GRN if j==2 else WHITE)
deck.add(b)

# ---------- page 5 build path ----------
b = T(724,150,'The cinematic guide already lists the shots. This adds numbers and one new system.',28,MUTED,'middle')
rows=[('1','Pursuit camera preset','height 0.6 m, lens 70 to 85 degrees with speed, spring follow   (0.5-1 day)',BLUE),
      ('2','Film motion blur','exists in the TAA pass, debug only: promote it, shutter 0.5   (0.5 day)',YEL),
      ('3','Cloud shadow on cars','a scrolling shadow value that scales the image-based light   (1-2 days)',GRN),
      ('4','Takedown cutaway','time scale with easing, lane-hold autopilot, the safety check   (2-3 days, needs traffic)',RED)]
for i,(k,a,c2,c) in enumerate(rows):
    yy=200+138*i
    b += R(44,yy,1360,116,c,4,c,20,None,1,0.08) + T(92,yy+74,k,48,c,'start',SANS,'bold')
    b += T(170,yy+50,a,30) + T(170,yy+92,c2,25,c)
b += R(44,770,1360,150,WHITE,3,PANEL,20) + T(74,818,'Smallest first slice (1 day, needs nothing else)',30,WHITE)
b += T(74,860,'A debug toggle for the pursuit look: camera 0.6 m and 85 degrees, blur on, letterbox bars.',26)
b += T(74,896,'Pass test: same midnight rain screenshot off and on; streaked road edges, sharp car; off = unchanged.',26,GRN)
b += banner(120,946,1208,84,GRN,[('Police light bars: emissive strips + a wet road. ',WHITE),('No light slots.',GRN)],34)
deck.add(b,title='How Swish makes it real')
deck.save(sys.argv[2],svg_dir='svg')
print('ok',round(f70),round(f85),round(edge_gain*100),round(g_lo/g_hi,2),[round(x[2],1) for x in BL],round(d_cut))
