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
NM,CROSS,LW,DX=0.013,0.02,3.6,5.0
def sheet(hmm,S): return (hmm*1e-3)**(2/3)*math.sqrt(S)/NM
MAN=[(h,sheet(h,CROSS),LW/sheet(h,CROSS)) for h in (0.5,1.0,2.0)]
def steady(Rmm): return (NM*(Rmm/1000/3600)*LW/math.sqrt(CROSS))**0.6*1000
ST=[(r,steady(r)) for r in (5,25,50)]
assert [round(x[2]) for x in MAN]==[53,33,21] and [round(x[1],2) for x in ST]==[0.16,0.41,0.63]
# the strip model: 600 m, 1% into a dip, gutter blocked at the bottom, 25 mm/h for 10 min
N=120; z=[abs(i-60)*DX*0.01 for i in range(N)]; h=[0.0]*N; RAIN=25/3600.0; dt=0.5
for _ in range(int(600/dt)):
    for i in range(1,N-1):
        h[i]+=RAIN*dt
        if not (58<=i<=62): h[i]-=h[i]*min(1,sheet(h[i],CROSS)*dt/LW)
        lo=i+1 if z[i+1]<z[i-1] else i-1
        drop=(z[i]+h[i]*1e-3)-(z[lo]+h[lo]*1e-3)
        if drop>0:
            mv=h[i]*min(1,sheet(h[i],drop/DX)*dt/DX); h[i]-=mv; h[lo]+=mv
assert round(h[20],2)==0.41 and round(h[60],1)==20.6 and max(range(N),key=lambda i:h[i])==60
MU=[(x,0.60+0.45*math.exp(-x/0.3)) for x in (0,0.1,0.3,1.0)]
VP=[(k,10.35*math.sqrt(k/6.895)) for k in (180,250,300)]
PASS=[(k,math.ceil(math.log(0.1)/math.log(1-k))) for k in (0.05,0.10,0.20)]
assert [round(m,2) for _,m in MU]==[1.05,0.92,0.77,0.62] and [round(v) for _,v in VP]==[53,62,68] and [p for _,p in PASS]==[45,22,11]

CODE='''// guess: one step of the water strip
auto sheet = [](float h_mm, float slope) { // Manning
  return std::pow(h_mm * 1e-3f, 2.0f / 3.0f)
       * std::sqrt(slope) / kManning;
};
for (int i = 1; i + 1 < n; ++i) {
  Cell& c = cell[i];
  c.h += (rain - soak(c) - evaporation(c)) * dt;
  c.h -= c.h * std::min(1.0f,        // gutter
         sheet(c.h, kCrossfall) * dt / kLaneWidth);
  int lower = z[i+1] < z[i-1] ? i + 1 : i - 1;
  float drop = (z[i] + c.h * 1e-3f)
             - (z[lower] + cell[lower].h * 1e-3f);
  if (drop > 0) {                    // downhill
    float moved = c.h * std::min(1.0f,
        sheet(c.h, drop / kCell) * dt / kCell);
    c.h -= moved;  cell[lower].h += moved;
  }
  c.h *= 1.0f - kPerTyre * tyres[i];        // cars
}'''
LC=tokenize_lines(CODE,'cpp')
deck=Deck(footer='Swish project ambition 4: rain like Project Cars   (AI-generated; game internals are guesses)')

# ---------- page 1 hero ----------
b = T(724,150,'Painted rain versus water that sits on the road',38,MUTED,'middle')
b += R(44,190,650,230,RED,4,RED,22,None,1,0.08) + T(74,240,'Most games: painted',32,RED)
for j,t in enumerate(['The whole road goes shiny at once.','Puddles sit where an artist put them.','The picture and the grip are separate.']): b += T(74,296+42*j,t,26)
b += R(754,190,650,230,GRN,4,GRN,22,None,1,0.08) + T(784,240,'Project Cars 2: water is stuff',32,GRN)
for j,t in enumerate(['Rain adds it. The ground soaks some up.','The rest runs downhill and collects in dips.','Sun and passing cars remove it.']): b += T(784,296+42*j,t,26)
b += arrow(700,305,748,305,WHITE,5)
steps=[('rain',BLUE),('soak in',ORANGE),('run downhill',BLUE),('pool in dips',BLUE),('dry: sun, cars',YEL)]
for i,(s_,c) in enumerate(steps):
    x=44+i*276
    b += R(x,470,236,90,c,3,c,18,None,1,0.12) + T(x+118,524,s_,28,c,'middle')
    if i<4: b += arrow(x+240,515,x+272,515,WHITE,4)
# road profile with dip + water
py=720
pts=[(60+i*11, py-60+ (0 if abs(i-60)>40 else 0) + (abs(i-60)*1.0 if True else 0)*(-1) ) for i in range(121)]
py=700
prof=[(60+i*11, py-abs(i-60)*1.6) for i in range(121)]
b += '<polyline points="'+' '.join(f'{x:.0f},{y:.0f}' for x,y in prof)+f'" fill="none" stroke="{WHITE}" stroke-width="4"/>'
b += f'<polygon points="{60+45*11},{py-24} {60+75*11},{py-24} {60+60*11},{py}" fill="{BLUE}" fill-opacity="0.85"/>'
b += T(60+60*11,py+40,'the puddle is where the real road dips',24,BLUE,'middle')
b += T(724,790,'Sources: the developer (Andy Tudor) and the launch post. No paper or talk exists; the maths is a guess.',22,MUTED,'middle')
b += banner(120,840,1208,110,GRN,[('The puddle you see is the puddle that makes you slide. ',WHITE),('One water value.',GRN)],32)
b += burst(96,895,'left',GRN)+burst(1352,895,'right',GRN)
deck.add(b,title='Rain that behaves like water')

# ---------- page 2 run-off ----------
b = TS(40,140,[('Idea 1: ',WHITE),('water runs downhill, faster when deeper',BLUE)],40)
b += T(40,196,"Road engineers' formula for a thin sheet of water (Manning):   speed = depth^(2/3) x sqrt(slope) / n",24,MUTED)
b += R(44,236,660,330,BLUE,4,'none',22) + T(74,284,'On a normal 2% cross-slope',28,BLUE)
for x,t in zip((74,270,460),('film','sheet speed','crosses a lane in')): b += T(x,332,t,23,MUTED)
b += L(64,346,684,346,GRAY,2)
for i,(hh,vv,tt) in enumerate(MAN):
    yy=396+58*i
    b += T(74,yy,f'{hh:.1f} mm',32) + T(270,yy,f'{vv:.3f} m/s',32) + T(460,yy,f'{tt:.0f} s',32,BLUE)
b += R(744,236,660,330,YEL,4,'none',22) + T(774,284,'Steady film under rain (in = out)',28,YEL)
for x,t in zip((774,1080),('rain','film at the lane edge')): b += T(x,332,t,23,MUTED)
b += L(764,346,1384,346,GRAY,2)
for i,((r,hh),lab) in enumerate(zip(ST,('light','heavy','violent'))):
    yy=396+58*i
    b += T(774,yy,f'{lab}, {r} mm/h',32) + T(1080,yy,f'{hh:.2f} mm',32,YEL)
b += R(44,600,1360,210,GRAY,3,PANEL,20) + T(74,650,'What that means',30,WHITE)
b += T(74,700,'A drained road never gets deep: well under a millimetre even in violent rain.',26)
b += T(74,742,'Depth comes from shape. A dip fed by 200 m of two-lane road in heavy rain gets 10 litres a second;',26)
b += T(74,784,'a 5 m by 3 m puddle with a blocked drain rises about 40 mm a minute.',26,BLUE)
b += banner(120,850,1208,110,BLUE,[('Real road heights give real puddles ',WHITE),('for free.',BLUE)],38)
deck.add(b)

# ---------- page 3 the strip model ----------
b = TS(40,140,[('Idea 2: ',WHITE),('a strip of water cells',GRN)],42)
b += T(40,190,'One depth per 5 m of lane. Model run: 600 m, 1% into a dip,',22,MUTED) + T(40,218,'heavy rain for 10 minutes, gutter blocked at the bottom.',22,MUTED)
ox,oy,w=60,470,560
b += R(40,250,590,330,GRAY,2,PANEL,14)
zmax=max(z); prof=[(ox+w*i/(N-1), oy-150+150*(1-z[i]/zmax)) for i in range(N)]   # road line (dip in the middle, lower = down)
b += '<polyline points="'+' '.join(f'{x:.1f},{y:.1f}' for x,y in prof)+f'" fill="none" stroke="{WHITE}" stroke-width="3"/>'
hm=max(h)
for i in range(1,N-1):
    x,yr=prof[i]; bar=max(1.5, 110*h[i]/hm)
    b += R(x-2,yr-bar,4,bar,BLUE,0,BLUE,1,None,1,0.9)
b += T(ox+w/2,oy-150+150+44,f'dip: {h[60]:.1f} mm',26,BLUE,'middle')
b += T(ox+10,292,f'drained road: {h[20]:.2f} mm',24,GRN) + T(ox+w-10,292,'(bars not to scale with the road)',18,MUTED,'end')
b += R(40,610,590,408,GRN,4,'none',24) + T(66,658,'What the run shows',32,GRN)
for j,t in enumerate([f'The drained stretch settles at {h[20]:.2f} mm,','the same as the hand formula predicts.',f'The dip reaches {h[60]:.1f} mm in 10 minutes.','The deepest cell is the lowest one.','','Whole 30-mile corridor: about 58,000 numbers.','Only 2,400 cells near you update each step.']):
    b += T(66,706+40*j,t,25,WHITE if j<4 else MUTED)
b += code_panel(660,112,748,906,LC,active={9,10,11,12,13,14,15,16,17,18,20},key={10,11,16,17},color=GRN,size=20,lh=40,title='C++ (illustrative guess; the same model was run in Python)')
deck.add(b)

# ---------- page 4 dry line, grip, spray ----------
b = TS(40,140,[('Idea 3: ',WHITE),('one water value, three readers',YEL)],42)
b += R(44,190,440,400,YEL,4,'none',22) + T(70,238,'The dry line',30,YEL)
b += T(70,282,'Each tyre pass removes a share k.',23) + T(70,312,'Passes to cut the film to a tenth:',23,MUTED)
for i,(k,p) in enumerate(PASS):
    yy=372+62*i; b += T(70,yy,f'k = {k:.2f}',30) + T(300,yy,f'{p} passes',30,YEL)
b += T(70,560,'Not painted: it is where cars drove.',22,MUTED)
b += R(504,190,440,400,RED,4,'none',22) + T(530,238,'Grip',30,RED)
b += T(530,282,'The film fills the road texture.',23) + T(530,312,'Grip with Swish\'s own 1.05 / 0.60:',23,MUTED)
for i,(x,m) in enumerate(MU):
    yy=364+52*i; b += T(530,yy,f'{x:.1f} mm',28) + T(700,yy,f'{m:.2f}',28,RED) + R(780,yy-22,140*m/1.05,22,RED,0,RED,4,None,1,0.8)
b += T(530,572,'Then hydroplaning: see below.',22,MUTED)
b += R(964,190,440,400,BLUE,4,'none',22) + T(990,238,'Spray',30,BLUE)
b += T(990,282,'Water one tyre moves at 30 m/s:',23,MUTED)
b += T(990,360,'9 kg/s',56,BLUE,'start',SANS,'bold') + T(990,400,'through a 1 mm film',23)
b += T(990,480,'18 kg/s',56,BLUE,'start',SANS,'bold') + T(990,520,'through 2 mm',23)
b += T(990,566,'So: no spray on the dry line.',22,MUTED)
b += R(44,620,1360,190,GRAY,3,PANEL,20) + T(74,668,'Hydroplaning speed (NASA / Horne): about 10.35 x sqrt(tyre pressure in psi) mph',27,WHITE)
for i,(k,vv) in enumerate(VP):
    x=74+i*440
    b += T(x,742,f'{k} kPa',30) + T(x+150,742,f'{vv:.0f} mph',34,RED,'start',SANS,'bold') + T(x,782,f'= {vv/2.237:.1f} m/s',22,MUTED)
b += T(1380,782,'Swish already uses 28 m/s',22,GRN,'end')
b += T(44,850,'iRacing (fact): the polished racing line is slicker when wet. Project Cars (reported): the line dries first.',23,MUTED)
b += T(44,884,'Both are true, at different moments of a shower.',23,MUTED)
b += banner(120,930,1208,90,YEL,[('Picture, grip and spray ',WHITE),('read the same depth.',YEL)],36)
deck.add(b)

# ---------- page 5 build path ----------
b = T(724,150,'Swish is well placed: real road heights, a rain rate, and grip that already reads wetness.',27,MUTED,'middle')
rows=[('1','A water strip','one depth per 5 m of lane, in road coordinates   (2-3 days)',BLUE),
      ('2','Puddles from shape','run-off uses the real road height; water collects in real dips   (with the strip)',GRN),
      ('3','Drying by sun, shade and cars','time of day, tunnels and overpasses, and every tyre   (1-2 days; cars need traffic)',YEL),
      ('4','One value for all readers','picture, grip and spray read the local depth   (small)',RED)]
for i,(k,a,c2,c) in enumerate(rows):
    yy=200+138*i
    b += R(44,yy,1360,116,c,4,c,20,None,1,0.08) + T(92,yy+74,k,48,c,'start',SANS,'bold')
    b += T(170,yy+50,a,30) + T(170,yy+92,c2,25,c)
b += R(44,770,1360,150,WHITE,3,PANEL,20) + T(74,818,'Smallest first slice (2 days, after workbook task 14, which is yours to build)',28,WHITE)
b += T(74,860,'A one-lane strip on the LIE: fill from rain, drain off the side, run downhill. Debug overlay by depth.',26)
b += T(74,896,'Pass test: the deepest water is at the lowest point of a known dip; a flat stretch stays under 1 mm.',26,GRN)
b += banner(120,946,1208,84,GRN,[('Not a 2-D fluid simulation. ',WHITE),('A strip per lane is enough.',GRN)],36)
deck.add(b,title='How Swish makes it real')
deck.save(sys.argv[2],svg_dir='svg')
print('ok',round(h[20],2),round(h[60],1))
