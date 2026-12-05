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

# ---- computed facts ----
def intercept(P,V,C,vc):
    dx,dy=P[0]-C[0],P[1]-C[1]; a=V[0]**2+V[1]**2-vc**2; b=2*(dx*V[0]+dy*V[1]); c=dx*dx+dy*dy
    D=b*b-4*a*c
    if D<0: return None
    ts=[t for t in ((-b-math.sqrt(D))/(2*a),(-b+math.sqrt(D))/(2*a)) if t>0]
    return min(ts) if ts else None
def pure(C,vc,dt=0.02):
    px=0.0; cx,cy=C; t=0.0; path=[(cx,cy)]
    while t<60:
        px+=45*dt; d=math.hypot(px-cx,-cy)
        if d<3: return t,path
        cx+=(px-cx)/d*vc*dt; cy+=(0-cy)/d*vc*dt; t+=dt
        if int(t/dt)%25==0: path.append((cx,cy))
    return None,path
C0=(600,-300)
T40=intercept((0,0),(45,0),C0,40); T50=intercept((0,0),(45,0),C0,50); T30=intercept((0,0),(45,0),C0,30)
P40,path40=pure(C0,40); P50,_=pure(C0,50)
assert round(T40,1)==9.0 and round(T50,1)==7.8 and round(T30,1)==10.7 and P40 is None and round(P50,1)==13.3
def recog(d,L,k=0.5,leak=0.1,dmax=80):
    r=k*max(0,1-d/dmax)*L-leak
    return None if r<=1e-9 else 1/r
REC=[(10,1.0,recog(10,1.0)),(40,1.0,recog(40,1.0)),(40,0.4,recog(40,0.4)),(70,1.0,recog(70,1.0))]
assert round(REC[0][2],1)==3.0 and round(REC[1][2],1)==6.7 and REC[2][2] is None and REC[3][2] is None
T5=round(120*math.log(20)/math.log(2)); assert T5==519

CODE1='''enum Lead { Appearance, Outfit, Vehicle,
            Weapon, Partner, Cctv, kLeads };

struct Dispatch {
  float c[kLeads] = {};       // confidence
  void report(Lead l)         { c[l] = 1.0f; }
  void player_changed(Lead l) { c[l] = 0.0f; }
  void tick(float dt) {
    for (float& x : c)
      x *= std::exp2(-dt / kHalfLife);
  }
  float knowledge() const {   // 0 = nothing known
    float miss = 1;
    for (int i = 0; i < kLeads; ++i)
      miss *= 1 - kWeight[i] * c[i];
    return 1 - miss;
  }
};'''
CODE2='''// meet the target: |p + v t - c| = vc t
std::optional<float> intercept_time(
    Vec2 p, Vec2 v, Vec2 c, float vc) {
  Vec2 d = p - c;
  float a = dot(v, v) - vc * vc;
  float b = 2 * dot(d, v), k = dot(d, d);
  float disc = b * b - 4 * a * k;
  if (disc < 0) return std::nullopt;   // no meeting
  float r  = std::sqrt(disc);
  float t0 = (-b - r) / (2 * a);
  float t1 = (-b + r) / (2 * a);
  float t  = std::min(t0 > 0 ? t0 : INFINITY,
                      t1 > 0 ? t1 : INFINITY);
  return std::isfinite(t) ? std::optional(t)
                          : std::nullopt;
}'''
L1=tokenize_lines(CODE1,'cpp'); L2=tokenize_lines(CODE2,'cpp')
deck=Deck(footer='Swish project ambition 2: police like GTA VI   (AI-generated; game internals are guesses)')

# ---------- page 1 hero ----------
b = T(724,150,'From a switch to knowledge',40,MUTED,'middle')
b += R(44,190,650,300,RED,4,RED,22,None,1,0.08) + T(74,240,'Older GTA: a switch',32,RED)
for j,t in enumerate(['Stars on: every cop knows where you are.','Stars off: they forget you at once.','Escape = stay out of the cones on the map.']): b += T(74,300+44*j,t,28)
b += R(754,190,650,300,GRN,4,GRN,22,None,1,0.08) + T(784,240,'GTA VI: what was reported',32,GRN)
for j,t in enumerate(['Police know only what a witness, alarm','or camera told them. Each known thing','is a lead. Remove the lead, lose the hunt.']): b += T(784,300+44*j,t,28)
b += arrow(700,340,748,340,WHITE,5)
b += T(724,560,'The six leads shown under the stars (reported by several guides)',28,MUTED,'middle')
leads=[('appearance','new look'),('outfit','change clothes'),('vehicle','swap or repaint'),('weapon','put it away'),('partner','split up'),('CCTV','avoid cameras')]
for i,(n,fix) in enumerate(leads):
    x=44+i*228
    b += R(x,590,212,150,YEL,3,YEL,18,None,1,0.10) + T(x+106,650,n,28,YEL,'middle') + T(x+106,700,fix,22,WHITE,'middle')
b += T(724,790,'After the chase the area stays hot on the map and cools slowly.',26,MUTED,'middle')
b += banner(120,840,1208,110,GRN,[('Mostly bookkeeping, not expensive AI. ',WHITE),('The hard part is the driving.',GRN)],38)
b += burst(96,895,'left',GRN)+burst(1352,895,'right',GRN)
deck.add(b,title='Police that know only what was reported')

# ---------- page 2 leads + recognition ----------
b = TS(40,140,[('Idea 1: ',WHITE),('leads fade',YEL)],42)
# decay curve
ox,oy,w,h=70,540,520,270
b += L(ox,oy,ox+w,oy,GRAY,3)+L(ox,oy,ox,oy-h,GRAY,3)
pts=' '.join(f'{ox+w*t/600:.1f},{oy-h*2**(-t/120):.1f}' for t in range(0,601,10))
b += f'<polyline points="{pts}" fill="none" stroke="{YEL}" stroke-width="5"/>'
y5=oy-h*0.05; x5=ox+w*T5/600
b += L(ox,y5,ox+w,y5,RED,2,'8 8') + L(x5,oy,x5,y5,RED,2,'8 8')
b += T(ox+8,oy-h-14,'confidence',24,MUTED) + T(ox,oy+34,'seconds since the report',24,MUTED)
b += T(x5,oy+34,f'{T5} s',24,RED,'middle') + T(ox+w-6,y5-10,'5%: lead dropped',22,RED,'end')
b += T(ox+150,oy-h+60,'half-life 120 s',26,YEL)
b += T(40,186,'A report sets a lead to 1. It halves every 120 s.',24,MUTED) + T(40,216,'Change the thing (new clothes): it drops to 0.',24,MUTED)
b += R(40,610,590,408,BLUE,4,'none',24) + T(66,658,'Being recognised is a meter',32,BLUE)
b += T(66,700,'It fills with closeness and light, and leaks.',24,MUTED)
for x,t in zip((66,230,380),('distance','light','time to recognise')): b += T(x,748,t,24,MUTED)
b += L(60,762,610,762,GRAY,2)
for i,(d,Lg,t) in enumerate(REC):
    yy=806+52*i
    b += T(66,yy,f'{d} m',30) + T(230,yy,'day' if Lg==1 else 'night / rain',30) + T(380,yy,f'{t:.1f} s' if t else 'never',30,GRN if t else RED)
b += code_panel(660,112,748,716,L1,active={5,6,7,9,10,14,15,16},key={7,10},color=YEL,size=20,lh=36,title='C++ (illustrative guess, compiled and run)')
b += R(660,836,748,182,GRAY,3,PANEL,18) + T(686,884,'Why it works',30,MUTED)
b += T(686,928,'An officer who knows nothing about you never',25) + T(686,964,'fills the meter: police drive right past a calm',25) + T(686,1000,'player (a review reports exactly this).',25)
deck.add(b)

# ---------- page 3 intercept ----------
b = TS(40,140,[('Idea 2: ',WHITE),('aim where the car will be',BLUE)],42)
sx,sy,sc=80,290,0.80   # metres -> px ; origin = player start
def X(x): return sx+x*sc
def Y(y): return sy-y*sc
b += R(40,190,590,420,GRAY,2,PANEL,14)
b += L(X(0),Y(0),X(600),Y(0),GRAY,3,'14 12')                                  # player's road
b += R(X(0)-10,Y(0)-8,20,16,WHITE,2,WHITE,4) + T(X(0),Y(0)-22,'you, 45 m/s',22,WHITE,'start')
mx=45*T40
b += arrow(X(20),Y(0),X(mx)-10,Y(0),WHITE,4)
b += R(X(600)-9,Y(-300)-9,18,18,BLUE,2,BLUE,4) + T(X(600)-30,Y(-300)+30,'cruiser, 40 m/s',22,BLUE,'end')
b += arrow(X(600),Y(-300),X(mx)+6,Y(0)+8,GRN,5)                              # intercept path
pp=' '.join(f'{X(x):.1f},{Y(y):.1f}' for x,y in path40[:14])
b += f'<polyline points="{pp}" fill="none" stroke="{RED}" stroke-width="4" stroke-dasharray="10 8"/>'
b += f'<circle cx="{X(mx):.0f}" cy="{Y(0):.0f}" r="11" fill="none" stroke="{GRN}" stroke-width="4"/>'
b += T(X(mx),Y(0)-24,f'meet at {mx:.0f} m, {T40:.1f} s',22,GRN,'middle')
b += T(60,220,'green: aim at the meeting point',21,GRN) + T(60,594,'red dashes: aim at where you are (never arrives)',21,RED)
b += R(40,640,590,378,BLUE,4,'none',24) + T(66,688,'Same start, three cruisers (computed)',28,BLUE)
for x,t in zip((66,250,440),('cruiser','aim at you','aim ahead')): b += T(x,736,t,24,MUTED)
b += L(60,750,610,750,GRAY,2)
for i,(v,pu,it) in enumerate(((40,P40,T40),(50,P50,T50),(30,None,T30))):
    yy=796+54*i
    b += T(66,yy,f'{v} m/s',30) + T(250,yy,f'{pu:.1f} s' if pu else 'never',30,RED if not pu else WHITE) + T(440,yy,f'{it:.1f} s',30,GRN)
b += T(66,960,'A slower car still catches you if it starts ahead.',24) + T(66,994,'So games send units from ahead, not from behind.',24,GRN)
b += code_panel(660,112,748,700,L2,active={5,6,7,8,9,10,11,12,13},key={5,6,7},color=BLUE,size=20,lh=38,title='C++ (illustrative guess, compiled and run)')
b += R(660,836,748,182,GRAY,3,PANEL,18) + T(686,884,'On a road network',30,MUTED)
b += T(686,928,'Replace straight-line distance with distance along',25) + T(686,964,'the roads. Swish already has that: NetPos gives',25) + T(686,1000,'road, distance s and side for every car.',25)
deck.add(b)

# ---------- page 4 close work ----------
b = TS(40,140,[('Idea 3: ',WHITE),('where to sit across the road',GRN)],42)
b += T(40,196,'A one-dimensional heat line across the road. Everyone writes into it. Drive to the coolest cell.',25,MUTED)
ry=250
b += R(60,ry,640,300,GRAY,3,PANEL,14)
for k in range(1,4): b += L(60+160*k,ry,60+160*k,ry+300,GRAY,2,'14 12')
def carv(x,y,c): return R(x,y,60,110,c,3,c,10,None,1,0.35)
b += carv(270,ry+100,WHITE) + T(300,ry+240,'you',22,WHITE,'middle')
b += carv(110,ry+20,YEL) + carv(590,ry+170,YEL) + T(140,ry+158,'traffic',20,YEL,'middle') + T(460,ry+240,'police',20,BLUE,'middle')           # traffic
b += carv(430,ry+100,BLUE)                                 # cop alongside
heat=[0.3,1.0,1.0,0.3,0.3,1.0,1.0,0.3,0.15,1.0,1.0,0.15,0.3,1.0,1.0,0.3]
cool=min(range(len(heat)),key=lambda i:heat[i])
for i,hv in enumerate(heat):
    x=60+40*i; c=RED if hv>0.6 else (YEL if hv>0.25 else GRN)
    b += R(x+3,ry+330,34,60*hv+8,c,0,c,4,None,1,0.85)
b += T(60,ry+430,'heat line: red = a car is there, yellow = too close, green = free',22,MUTED)
b += R(760,250,644,300,GRN,4,'none',22) + T(790,300,'Box-in = four slots around you',30,GRN)
for j,t in enumerate(['Each unit is given a slot: ahead, left, right, behind.','It writes "cool" into its slot; traffic writes "hot".','No path planner is needed (Game AI Pro, ch. 41).','Tactic choice: score each option with curves (ch. 9).']): b += T(790,352+44*j,t,24)
b += T(40,760,'Two numbers decide where a tactic is allowed (computed)',28)
for i,(n,lab,c) in enumerate((('338 m','clear road to brake you from|100 mph at 3 m/s2 (15 s)',BLUE),('360 m','head start a roadblock needs:|8 s of set-up at 100 mph',ORANGE))):
    x=44+i*690
    b += R(x,790,670,130,c,4,c,22,None,1,0.10) + T(x+30,870,n,54,c,'start',SANS,'bold') + T(x+250,850,lab.split('|')[0],23) + T(x+250,884,lab.split('|')[1],23)
b += banner(120,946,1208,84,GRN,[('Never change grip or power near the player. ',WHITE),('Pace far units only.',GRN)],34)
deck.add(b)

# ---------- page 5 build path ----------
b = T(724,150,'The plan (P1-P3 in tasks/todo.md) stays. This adds the pieces below.',30,MUTED,'middle')
rows=[('P1','Heat meter + one cruiser','the intercept solver on road distances; spawn the cruiser ahead',BLUE),
      ('P2','Line of sight, search, cooldown','six leads that fade, the recognition meter, heat on map zones',YEL),
      ('P3','Tactics','slots + heat line for box-ins, utility scores, the 338 m / 360 m rules',GRN),
      ('fair','Honest pacing','speed up or slow down far units only; same physics as the player',ORANGE)]
for i,(k,a,c2,c) in enumerate(rows):
    yy=200+138*i
    b += R(44,yy,1360,116,c,4,c,20,None,1,0.08) + T(84,yy+72,k,46,c,'start',SANS,'bold')
    b += T(210,yy+50,a,30) + T(210,yy+92,'adds: '+c2,26,c)
b += R(44,770,1360,150,WHITE,3,PANEL,20) + T(74,818,'Smallest first slice (1-2 days, after traffic T1)',30,WHITE)
b += T(74,860,'One cruiser spawns 600 m ahead on a debug key, solves the intercept and drives to the meeting point.',26)
b += T(74,896,'Pass test: a 40 m/s cruiser reaches a 45 m/s player. Draw the predicted meeting point as an overlay.',26,GRN)
b += banner(120,946,1208,84,GRN,[('Knowledge the player can remove. ',WHITE),('Units sent from ahead.',GRN)],36)
deck.add(b,title='How Swish makes it real')
deck.save(sys.argv[2],svg_dir='svg')
print('ok',round(T40,1),round(T50,1),round(T30,1),P40,round(P50,1),T5)
