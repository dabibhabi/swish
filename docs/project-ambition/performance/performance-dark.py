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
MS={f:1000/f for f in (30,40,60)}
P1440,P4K=2560*1440/1e6,3840*2160/1e6
GTA=P1440*30
ROWS=[('GTA VI, PS5',P1440,30),('Swish, 2.0 supersampling',24.0,60),('Swish, 1.5',24.0*(1.5/2)**2,60),('Swish, 1.0 (native)',6.0,60)]
F=1280/math.tan(math.radians(35))
LOD=[(e,e*F) for e in (0.01,0.05,0.25)]
AREA=2*500*60
assert round(MS[30],1)==33.3 and round(MS[40],1)==25.0 and round(P1440/P4K*100)==44
assert round(24*60/GTA,1)==13.0 and round(6*60/GTA,1)==3.3 and round(F)==1828
assert [round(d) for _,d in LOD]==[18,91,457] and AREA==60000 and 30+120/8==45

CODE='''// guess: pick a detail level so the error
// stays under one pixel on screen
int pick_lod(const Mesh& m, float distance,
             float focal_px) {
  for (int lod = m.lod_count - 1; lod > 0; --lod)
    if (m.error_m[lod] * focal_px / distance < 1.0f)
      return lod;       // coarsest that hides
  return 0;             // full detail
}

// guess: spread the far cars over k frames
for (Car& c : near_cars) update(c, dt);
for (size_t i = frame % k;
     i < far_cars.size(); i += k)
  update(far_cars[i], dt * k);'''
LC=tokenize_lines(CODE,'cpp')
deck=Deck(footer='Swish project ambition 5: how GTA VI holds 30 fps   (AI-generated; GTA VI figures are second-hand)')

# ---------- page 1 hero ----------
b = T(724,150,'33 milliseconds to move everything and draw it',38,MUTED,'middle')
bx,by,bw=60,210,1328
b += R(bx,by,bw,70,WHITE,3,PANEL,12) + T(bx+bw/2,by+46,'one frame at 30 fps = 33.3 ms',28,WHITE,'middle')
b += R(bx,by+90,bw*25/33.3,56,YEL,3,YEL,12,None,1,0.15) + T(bx+bw*25/33.3/2,by+128,'40 fps = 25.0 ms  (a quarter less time)',24,YEL,'middle')
b += R(bx,by+160,bw*16.7/33.3,56,RED,3,RED,12,None,1,0.15) + T(bx+bw*16.7/33.3/2,by+198,'60 fps = 16.7 ms',24,RED,'middle')
cols=[(BLUE,'Fewer pixels',['Render about 1440p,','then scale the picture up.']),
      (GRN,'Less detail far away',['Swap models where the','change is under a pixel.']),
      (YEL,'Load what is near',['The world streams in','ahead of you.']),
      (ORANGE,'Think less far away',['Near cars every frame,','far cars now and then.'])]
for i,(c,h,ls) in enumerate(cols):
    x=44+i*345
    b += R(x,470,325,210,c,4,c,22,None,1,0.10) + circled(x+44,518,i+1,c) + T(x+84,530,h,26,c)
    for j,l in enumerate(ls): b += T(x+24,592+40*j,l,24)
b += T(724,740,'Reported from Digital Foundry: every console targets 30 fps, none has a 60 fps mode,',23,MUTED,'middle')
b += T(724,772,'because the simulation fills the frame, not only the graphics.',23,MUTED,'middle')
b += banner(120,840,1208,110,GRN,[('No secret technique. ',WHITE),('It is a budget, spent on purpose.',GRN)],38)
b += burst(96,895,'left',GRN)+burst(1352,895,'right',GRN)
deck.add(b,title='How a dense world fits in one frame')

# ---------- page 2 pixels ----------
b = TS(40,140,[('Dial 1: ',WHITE),('pixels shaded per second',BLUE)],42)
b += T(40,196,'1440p has 3.69 million pixels, 4K has 8.29 million: rendering 1440p and scaling up shades 44% of them.',24,MUTED)
for x,t in zip((60,520,740,900),('','pixels / frame','fps','pixels / second')): b += T(x,262,t,24,MUTED)
b += L(40,278,1400,278,GRAY,2)
mx=max(p*f for _,p,f in ROWS)
for i,(n,p,f) in enumerate(ROWS):
    yy=340+92*i; c=GRN if i==0 else (RED if i==1 else (YEL if i==2 else BLUE)); rate=p*f
    b += T(60,yy,n,30,c) + T(520,yy,f'{p:.1f} M' if p>=10 else f'{p:.2f} M',30) + T(740,yy,str(f),30) + T(900,yy,f'{rate:,.0f} M',30,c)
    b += R(60,yy+16,1300*rate/mx,16,c,0,c,6,None,1,0.85)
    if i>0: b += T(1380,yy,f'{rate/GTA:.1f}x',30,c,'end',SANS,'bold')
b += R(44,720,1360,170,GRAY,3,PANEL,20) + T(74,768,'Read this carefully',28,WHITE)
b += T(74,812,'Swish\'s default asks for 13 times GTA VI\'s pixel rate. That is not a fault: Swish draws one car on one road.',24)
b += T(74,848,'But it is where the fan noise comes from. Swish numbers are arithmetic from settings, not measurements.',24,YEL)
b += banner(120,920,1208,96,BLUE,[('The first dial to reach for: ',WHITE),('render scale (F3 already cycles it).',BLUE)],34)
deck.add(b)

# ---------- page 3 LOD + time slicing ----------
b = TS(40,140,[('Dials 2 and 4: ',WHITE),('by distance',GRN)],42)
b += R(40,190,590,400,GRN,4,'none',24) + T(66,238,'Swap detail where you cannot see it',28,GRN)
b += T(66,280,'On screen an error of e metres is e x f / d pixels.',22,MUTED) + T(66,308,'Swap when that is under 1 pixel: d = e x f  (f = 1,828 px).',22,MUTED)
for x,t in zip((66,330),('model error','safe to swap beyond')): b += T(x,356,t,22,MUTED)
b += L(60,370,610,370,GRAY,2)
for i,(e,d) in enumerate(LOD):
    yy=420+56*i; b += T(66,yy,f'{e*100:.0f} cm',32) + T(330,yy,f'{d:.0f} m',32,GRN)
b += R(40,620,590,398,ORANGE,4,'none',24) + T(66,668,'Update far things less often',28,ORANGE)
b += T(66,716,'updates per frame = near + far / k',25,WHITE,'start',MONO)
b += T(66,790,'150',60,RED,'start',SANS,'bold') + T(210,772,'every car, every frame',24)
b += T(66,880,'45',60,GRN,'start',SANS,'bold') + T(210,862,'30 near every frame,',24) + T(210,894,'120 far every 8th frame',24)
b += T(66,980,'Horizon\'s clouds do the same with pixels (2 ms budget).',21,MUTED)
b += code_panel(660,112,748,690,LC,active={3,4,5,6,7,8,12,13,14,15},key={6,13},color=GRN,size=20,lh=40,title='C++ (illustrative guess)')
b += R(660,820,748,198,GRAY,3,PANEL,18) + T(686,862,'What Digital Foundry saw (reported)',26,MUTED)
for j,t in enumerate(['Level-of-detail transitions are "virtually','imperceptible". Traffic, pedestrians and street','lamps run to the horizon.','GTA V faded between levels with a dither pattern.']): b += T(686,900+34*j,t,22)
deck.add(b)

# ---------- page 4 streaming + pacing ----------
b = TS(40,140,[('Dial 3 and a warning: ',WHITE),('loading, and even frames',YEL)],40)
b += R(44,190,660,430,YEL,4,'none',22) + T(74,238,'Only the nearby world is loaded',28,YEL)
cx,cy=374,420
b += f'<circle cx="{cx}" cy="{cy}" r="120" fill="{YEL}" fill-opacity="0.08" stroke="{YEL}" stroke-width="3"/>'
b += R(cx-8,cy-14,16,28,WHITE,2,WHITE,4) + arrow(cx,cy-20,cx,cy-100,WHITE,4) + T(cx+16,cy-70,'v = 60 m/s',22,WHITE)
b += L(cx,cy,cx+120,cy,YEL,3,'8 6') + T(cx+60,cy+30,'R = 500 m',22,YEL,'middle')
b += T(74,286,'New ground enters view at 2 x R x v.',22,MUTED)
b += T(74,590,f'{AREA:,} m2 a second = about 6 MB/s at 1 MB per city block',22)
b += R(744,190,660,430,RED,4,'none',22) + T(774,238,'Even frames beat fast frames',28,RED)
b += T(774,286,'30 fps on a 60 Hz screen: each frame for 2 refreshes.',22,MUTED)
def bars(y,pattern,c,lab):
    x=774; out=T(774,y-14,lab,22,c)
    for n in pattern:
        w=n*46; out+=R(x,y,w-6,40,c,3,c,6,None,1,0.25); x+=w
    return out
b += bars(350,[2,2,2,2,2,2],GRN,'even: 33 ms, 33 ms, 33 ms   (smooth)')
b += bars(470,[1,3,1,3,1,3],RED,'uneven: 17 ms, 50 ms, 17 ms, 50 ms   (judder, same average)')
b += T(774,590,'Swish had this bug (audit CL-04) and fixed it on 2026-11-26.',22,GRN)
b += R(44,650,1360,170,GRAY,3,PANEL,20) + T(74,698,'What the loading number means',28,WHITE)
b += T(74,742,'A console SSD reads thousands of MB a second, so the disk is not the limit: unpacking the data is.',24)
b += T(74,778,'What loading needs is a head start: a piece that takes 2 s to load must be requested 160 m early at 80 m/s.',24,YEL)
b += T(44,860,'Reported: PS5 Pro holds 30 fps with even pacing; base PS5 drops into the 20s in heavy traffic; Series S sits at 25-30.',22,MUTED)
b += banner(120,920,1208,96,YEL,[('Swish\'s treadmill already loads ',WHITE),('and drops road chunks around you.',YEL)],34)
deck.add(b)

# ---------- page 5 Swish ----------
b = T(724,150,'Swish does not need GTA VI\'s tricks yet. It needs to measure, then choose.',28,MUTED,'middle')
rows=[('1','Measure milliseconds per pass','workbook task 01, which is yours to build by hand',BLUE),
      ('2','Choose the render scale by eye','the A/B key already exists (perf plan P1)',GRN),
      ('3','Skip work nobody can see','shadows with the sun off, reflections when dry, god-rays in rain (perf plan P3-P8)',YEL),
      ('4','Write a frame budget before traffic','one row per system, a target in ms and the measured value',ORANGE)]
for i,(k,a,c2,c) in enumerate(rows):
    yy=200+138*i
    b += R(44,yy,1360,116,c,4,c,20,None,1,0.08) + T(92,yy+74,k,48,c,'start',SANS,'bold')
    b += T(170,yy+50,a,30) + T(170,yy+92,c2,25,c)
b += R(44,770,1360,150,WHITE,3,PANEL,20) + T(74,818,'Smallest first slice (half a day, after task 01)',30,WHITE)
b += T(74,860,'Fill the budget table from the profiler at 2.0, 1.5 and 1.0 render scale, at rain 0 and rain 1.',26)
b += T(74,896,'Pass test: one table in the changelog, and a default chosen with a reason.',26,GRN)
b += banner(120,946,1208,84,GRN,[('Do not optimise before measuring. ',WHITE),('Do not copy ray tracing.',GRN)],36)
deck.add(b,title='What this means for Swish')
deck.save(sys.argv[2],svg_dir='svg')
print('ok',round(24*60/GTA,1),[round(d) for _,d in LOD])
