import math, cairosvg
# strip model data
NM,CROSS,LW,DX=0.013,0.02,3.6,5.0
def sheet(hmm,S): return (hmm*1e-3)**(2/3)*math.sqrt(S)/NM
N=120; z=[abs(i-60)*DX*0.01 for i in range(N)]; h=[0.0]*N; RAIN=25/3600.0; dt=0.5
snaps={}
for step in range(int(600/dt)+1):
    if step*dt in (60,300,600): snaps[int(step*dt)]=list(h)
    for i in range(1,N-1):
        h[i]+=RAIN*dt
        if not (58<=i<=62): h[i]-=h[i]*min(1,sheet(h[i],CROSS)*dt/LW)
        lo=i+1 if z[i+1]<z[i-1] else i-1
        drop=(z[i]+h[i]*1e-3)-(z[lo]+h[lo]*1e-3)
        if drop>0:
            mv=h[i]*min(1,sheet(h[i],drop/DX)*dt/DX); h[i]-=mv; h[lo]+=mv
with open('diagrams/strip.dat','w') as f:
    f.write('x h60 h300 h600\n')
    for i in range(1,N-1): f.write(f'{i*DX} {snaps[60][i]:.4f} {snaps[300][i]:.4f} {snaps[600][i]:.4f}\n')
print('strip', round(snaps[600][20],2), round(snaps[600][60],1))
# pure pursuit path for the intercept figure
px=0.0; cx,cy=600.0,-300.0; t=0.0; pts=[]
while t<14:
    px+=45*0.02; d=math.hypot(px-cx,-cy); cx+=(px-cx)/d*40*0.02; cy+=(0-cy)/d*40*0.02; t+=0.02
    if abs(t/0.5-round(t/0.5))<0.021: pts.append((cx,cy))
open('diagrams/pursuit.dat','w').write('x y\n600 -300\n'+'\n'.join(f'{x:.1f} {y:.1f}' for x,y in pts)+'\n')
# SVG 1: spawn bubble
cx,cy,sc=300,330,2.6
hf=math.radians(38)
def arc(r,c,dash=''):
    rr=r*sc; ax,ay=cx-rr*math.sin(hf),cy-rr*math.cos(hf); bx,by=cx+rr*math.sin(hf),cy-rr*math.cos(hf)
    return f'<path d="M{ax:.0f},{ay:.0f} A{rr:.0f},{rr:.0f} 0 0 1 {bx:.0f},{by:.0f}" fill="none" stroke="{c}" stroke-width="3" {dash}/>'
R_=100*sc; x1,y1=cx-R_*math.sin(hf),cy-R_*math.cos(hf); x2,y2=cx+R_*math.sin(hf),cy-R_*math.cos(hf)
svg=f'''<svg xmlns="http://www.w3.org/2000/svg" width="600" height="440" viewBox="0 0 600 440" font-family="Helvetica" font-size="15">
<rect width="600" height="440" fill="white"/>
<path d="M{cx},{cy} L{x1:.0f},{y1:.0f} A{R_:.0f},{R_:.0f} 0 0 1 {x2:.0f},{y2:.0f} Z" fill="#dbeafe" stroke="#1d4ed8" stroke-width="1.5"/>
{arc(70,'#15803d')}{arc(90,'#b91c1c','stroke-dasharray="8 6"')}
<circle cx="{cx}" cy="{cy}" r="{15*sc:.0f}" fill="none" stroke="#15803d" stroke-width="3"/>
<circle cx="{cx}" cy="{cy}" r="{25*sc:.0f}" fill="none" stroke="#b91c1c" stroke-width="3" stroke-dasharray="8 6"/>
<rect x="{cx-7}" y="{cy-13}" width="14" height="26" rx="3" fill="#111"/>
<text x="{cx}" y="{cy-70*sc+22:.0f}" text-anchor="middle" fill="#15803d">spawn at 70 m (in view)</text>
<text x="{cx}" y="{cy-90*sc-10:.0f}" text-anchor="middle" fill="#b91c1c">despawn at 90 m (in view)</text>
<text x="{cx+80}" y="{cy+8}" fill="#15803d">spawn at 15 m (hidden)</text>
<text x="{cx+80}" y="{cy+30}" fill="#b91c1c">despawn at 25 m (hidden)</text>
<text x="40" y="60" fill="#1d4ed8">view cone</text>
<text x="{cx}" y="{cy+100}" text-anchor="middle" fill="#444">player; behind: almost nothing exists</text>
</svg>'''
open('diagrams/bubble.svg','w').write(svg); cairosvg.svg2pdf(bytestring=svg.encode(), write_to='diagrams/bubble.pdf')
# SVG 2: three tiers along a road
import random; random.seed(4)
s='<svg xmlns="http://www.w3.org/2000/svg" width="900" height="210" viewBox="0 0 900 210" font-family="Helvetica" font-size="14"><rect width="900" height="210" fill="white"/><rect x="20" y="70" width="860" height="110" fill="#f1f5f9" stroke="#64748b"/>'
for k in (1,2): s+=f'<line x1="20" y1="{70+110*k/3:.0f}" x2="880" y2="{70+110*k/3:.0f}" stroke="#94a3b8" stroke-dasharray="10 8"/>'
s+='<rect x="34" y="112" width="40" height="20" rx="4" fill="#111"/><text x="54" y="200" text-anchor="middle">you</text>'
for x,y in ((120,78),(180,150)): s+=f'<rect x="{x}" y="{y}" width="36" height="18" rx="4" fill="#1d4ed8"/>'
for x,y in ((270,114),(350,78),(440,150),(520,114)): s+=f'<rect x="{x}" y="{y}" width="36" height="18" rx="4" fill="#ca8a04"/>'
for x in range(610,870,22):
    y=78+36*random.randrange(3)+6; s+=f'<circle cx="{x}" cy="{y}" r="3" fill="#15803d"/><circle cx="{x+9}" cy="{y}" r="3" fill="#15803d"/>'
for x0,x1,c,t in ((100,230,'#1d4ed8','physical: 0-60 m'),(250,570,'#ca8a04','kinematic: 60-400 m'),(600,880,'#15803d','impostor: 400 m to horizon')):
    s+=f'<line x1="{x0}" y1="52" x2="{x1}" y2="52" stroke="{c}" stroke-width="4"/><text x="{(x0+x1)/2}" y="40" text-anchor="middle" fill="{c}">{t}</text>'
s+='</svg>'
open('diagrams/tiers.svg','w').write(s); cairosvg.svg2pdf(bytestring=s.encode(), write_to='diagrams/tiers.pdf')
print('svgs ok')
