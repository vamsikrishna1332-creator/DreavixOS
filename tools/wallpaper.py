"""Create an ORIGINAL, 1024x768 RGB565 orbit-themed wallpaper (Python stdlib only).
This is source-generated art inspired by purple/cosmic visual themes; no copied assets.
"""
from array import array
import math
from pathlib import Path
import sys

W,H = 1024,768
pixels = array('H',[0])*(W*H)

def clamp(x): return max(0,min(255,int(x)))
def pack(r,g,b):
    r,g,b=clamp(r),clamp(g),clamp(b)
    return ((r>>3)<<11)|((g>>2)<<5)|(b>>3)
def unpack(v): return ((v>>11)*255//31,((v>>5)&63)*255//63,(v&31)*255//31)
def dot(x,y,r,g,b,a=1):
    x,y=int(x),int(y)
    if x<0 or y<0 or x>=W or y>=H: return
    i=y*W+x
    if a>=1: pixels[i]=pack(r,g,b)
    elif a>0:
        pr,pg,pb=unpack(pixels[i]);pixels[i]=pack(pr+(r-pr)*a,pg+(g-pg)*a,pb+(b-pb)*a)
def stroke(x,y,r,g,b,opacity=.55):
    ix=int(x); iy=int(y)
    for dy in (0,1):
        for dx in (0,1):
            a=(1-abs(x-(ix+dx)))*(1-abs(y-(iy+dy)))*opacity
            if a>0: dot(ix+dx,iy+dy,r,g,b,a)

def sphere(cx,cy,r,top=(255,218,217),middle=(158,53,237),bottom=(17,90,209)):
    r2=r*r
    for y in range(max(0,cy-r),min(H,cy+r+1)):
        for x in range(max(0,cx-r),min(W,cx+r+1)):
            dx,dy=x-cx,y-cy
            d2=dx*dx+dy*dy
            if d2>r2: continue
            u=(dx+r)/(2*r);v=(dy+r)/(2*r)
            # warm top-left light, luminous purple center, cold blue bottom-right
            mix=max(0,min(1,(u*.54+v*.46)))
            if mix<.55:
                t=mix/.55
                rr=top[0]*(1-t)+middle[0]*t
                gg=top[1]*(1-t)+middle[1]*t
                bb=top[2]*(1-t)+middle[2]*t
            else:
                t=(mix-.55)/.45
                rr=middle[0]*(1-t)+bottom[0]*t
                gg=middle[1]*(1-t)+bottom[1]*t
                bb=middle[2]*(1-t)+bottom[2]*t
            n=math.sqrt(max(0,1-d2/r2))
            edge=.64+.36*n
            highlight=max(0,1-math.hypot(dx+r*.43,dy+r*.57)/(r*.87))
            rr=rr*edge+55*highlight
            gg=gg*edge+39*highlight
            bb=bb*edge+25*highlight
            alpha=min(1,(r-math.sqrt(d2))*1.7)
            dot(x,y,rr,gg,bb,alpha)

def ellipse_orbit(cx,cy,rx,ry,angle,opacity):
    cosa,sina=math.cos(angle),math.sin(angle)
    for k in range(5000):
        t=math.tau*k/5000
        u=rx*math.cos(t);v=ry*math.sin(t)
        x=cx+u*cosa-v*sina
        y=cy+u*sina+v*cosa
        stroke(x,y,188,125,233,opacity)

def filled_circle(cx,cy,r,color):
    rr=r*r
    for y in range(cy-r,cy+r+1):
        for x in range(cx-r,cx+r+1):
            dx,dy=x-cx,y-cy
            if dx*dx+dy*dy<=rr:dot(x,y,*color)

def music_note(x,y,scale=1):
    sphere(x,y,round(15*scale),top=(249,188,236),middle=(235,93,227),bottom=(88,49,210))
    # tilted musical stem + curled flag; independent custom shape
    for i in range(int(64*scale)):
        yy=y-i
        xx=x+round(9*scale+i*.10)
        for k in range(-2,3):dot(xx+k,yy,247,105,210,.95)
    for j in range(115):
        t=j/114
        xx=x+round(15*scale+27*scale*t)
        yy=y-round(64*scale+11*scale*math.sin(t*math.pi)-21*scale*t)
        for yy2 in (-2,-1,0,1,2):stroke(xx,yy+yy2,255,146,217,.8)

# Purple-blue night-sky gradient with smooth centre bloom
for y in range(H):
    for x in range(W):
        u=x/(W-1);v=y/(H-1)
        bloom=math.exp(-(((u-.31)/.48)**2+((v-.41)/.67)**2)*1.5)
        r=27+117*(1-u)**1.1+30*bloom-17*v
        g=0+5*bloom
        b=90+99*(1-u)**.75+32*bloom+12*v
        pixels[y*W+x]=pack(r,g,b)

# Slanted orbital hairlines behind foreground bodies
for j in range(6):
    ellipse_orbit(581,427,285+j*29,105+j*18,-0.43,opacity=.34+j*.026)

# Planet glow (slightly translucent concentric halos)
for rr in range(151,112,-1):
    alpha=.003+(151-rr)*.00035
    for n in range(800):
        t=math.tau*n/800
        stroke(468+rr*math.cos(t),306+rr*math.sin(t),206,77,245,alpha)

sphere(471,304,117)
# Crescent-like craters. Add dark inset shadows and smaller highlights.
for x,y,r in [(496,272,18),(425,320,10),(452,356,15),(523,366,13)]:
    filled_circle(x,y,r+2,(68,32,167))
    sphere(x,y,r,top=(91,26,218),middle=(67,16,199),bottom=(29,53,159))

# Saturn-inspired warm ring with soft edge and luminous central ribbon
for x in range(334,611):
    u=(x-471)/140
    yy=353-(x-471)*.35+29*(u*u)
    thickness=7+6*max(0,1-u*u)
    for dy in range(-16,17):
        d=abs(dy)
        if d>thickness+3:continue
        alpha=max(0,min(1,(thickness+3-d)/3))
        t=(x-334)/(611-334)
        r=255
        g=113+112*t
        b=186+37*t
        if dy<0:g+=16
        dot(x,int(yy+dy),r,g,b,alpha)

# Distant satellite, orbit markers and luminous musical notes
sphere(803,240,32,top=(255,184,202),middle=(193,54,216),bottom=(30,118,222))
sphere(281,608,11,top=(255,168,231),middle=(187,61,239),bottom=(49,120,214))
music_note(375,566,.68)
music_note(631,594,1.0)

# Staging output in little-endian RGB565 (x86 byte order)
out=Path(sys.argv[1] if len(sys.argv)>1 else 'build/wallpaper.rgb565')
if sys.byteorder!='little':pixels.byteswap()
out.parent.mkdir(parents=True,exist_ok=True)
out.write_bytes(pixels.tobytes())
assert out.stat().st_size==W*H*2
print(f'Generated original Dreavix wallpaper: {out} ({out.stat().st_size:,} bytes)')
