#!/usr/bin/env python3
"""Stylized key-cap illustration from exact C++ host RGB frames, no hardware.
Usage: python tools/render_previews.py --source . (Pillow + C++17 compiler).
"""
import argparse
from pathlib import Path
import math
import subprocess
import tempfile
from PIL import Image, ImageDraw, ImageFont, ImageFilter

ROOT=Path(__file__).resolve().parent.parent
FONT_DIR=Path("/usr/share/fonts/truetype/dejavu")
def get_font(size,bold=False,mono=False):
    name="DejaVuSansMono.ttf" if mono else "DejaVuSans-Bold.ttf" if bold else "DejaVuSans.ttf"
    candidates=[FONT_DIR/name,Path("/System/Library/Fonts/Supplemental/Arial Bold.ttf" if bold else "/System/Library/Fonts/Supplemental/Arial.ttf")]
    for p in candidates:
        try:return ImageFont.truetype(str(p),size)
        except OSError:pass
    return ImageFont.load_default(size=size)
def text(draw,xy,s,size,fill="#EFF5FF",bold=False,mono=False,anchor=None):
    draw.text(xy,s,font=get_font(size,bold,mono),fill=fill,anchor=anchor)
def shade(rgb,amount):return tuple(round(v*amount) for v in rgb)
def lift(rgb,base=12,factor=.14):return tuple(min(255,base+round(v*factor)) for v in rgb)

LABELS=[
    "Esc","F1","F2","F3","F4","F5","F6","F7","F8","F9","F10","F11","F12","Del",
    "`","1","2","3","4","5","6","7","8","9","0","-","=","Back",
    "Tab","Q","W","E","R","T","Y","U","I","O","P","[","]","\\",
    "Caps","A","S","D","F","G","H","J","K","L",";", "'", "Enter",
    "Shift","Z","X","C","V","B","N","M",",",".","/","Shift",
    "Ctrl","Win","Alt","Space","Alt","Fn","Ctrl","↑","←","↓","→",
    "Home","End","PgUp","PgDn","Num","/","*","-","7","8","9","4","5","6","+","1","2","3","0",".","Enter"
]
# Geometry derives from the engine's key centers; variable key widths are
# stylized (not a mechanical drawing). RGB values come from the C++ frame.
WIDTH={27:1.75,28:1.38,41:1.45,42:1.63,54:1.93,55:2.1,66:1.55,67:1.13,68:1.13,69:1.13,70:5.82,71:1.13,72:1.0,73:1.0,96:1.40}
HEIGHT={92:1.85,98:1.85}
def background(size):
    w,h=size
    im=Image.new("RGB",size)
    pix=im.load()
    # Diffuse cinematic navy gradient; a colored rim is intentionally ambient styling.
    for y in range(h):
        for x in range(w):
            a=math.exp(-((x-w*.12)/(w*.75))**2-((y-h*.10)/(h*.90))**2)
            b=math.exp(-((x-w*.92)/(w*.40))**2-((y-h*.70)/(h*.75))**2)
            pix[x,y]=(round(8+12*a+2*b),round(11+6*a+11*b),round(20+20*a+16*b))
    return im

def keyboard(canvas,geo,colors,box):
    x0,y0,w,h=box
    draw=ImageDraw.Draw(canvas)
    s=min(w/20.5,h/7.4)
    left=x0+(w-20.5*s)/2
    top=y0+(h-7.4*s)/2
    panel=(round(left+.10*s),round(top+.10*s),round(left+20.0*s),round(top+7.13*s))
    draw.rounded_rectangle((panel[0]-3,panel[1]+5,panel[2]+3,panel[3]+9),radius=round(s*.32),fill="#06080E")
    draw.rounded_rectangle(panel,radius=round(s*.32),fill="#101620",outline="#364351",width=max(1,int(s*.035)))
    # Glow from actual LED values. Soft diffusion is a visualization convention.
    glow=Image.new("RGBA",canvas.size)
    gd=ImageDraw.Draw(glow)
    key_rects=[]
    for i,x,y,_ in geo:
        kw=WIDTH.get(i,.86)*s;kh=HEIGHT.get(i,.82)*s
        cx=left+x*s;cy=top+y*s
        r=(round(cx-kw/2),round(cy-kh/2),round(cx+kw/2),round(cy+kh/2))
        key_rects.append(r)
        color=colors[i]
        gd.rounded_rectangle(r,radius=max(2,int(s*.12)),fill=(*color,125))
    glow=glow.filter(ImageFilter.GaussianBlur(radius=max(2,s*.10)))
    canvas.paste(glow,(0,0),glow)
    draw=ImageDraw.Draw(canvas)
    for i,r in enumerate(key_rects):
        color=colors[i]
        outline=color if max(color)>10 else (39,47,59)
        radius=max(2,int(s*.13))
        draw.rounded_rectangle(r,radius=radius,fill=lift(color,14,.18),outline=outline,width=max(1,int(s*.035)))
        # A small luminous band at the bottom leaves room for legends.
        x1,y1,x2,y2=r
        band=(x1+radius,y2-max(3,int(s*.12)),x2-radius,y2-2)
        if band[2]>band[0]:draw.rounded_rectangle(band,radius=max(1,int(s*.05)),fill=color)
        if i<len(LABELS) and LABELS[i]:
            text(draw,((x1+x2)//2,(y1+y2)//2-2),LABELS[i],max(7,round(s*.22)),fill="#DEE5F1",mono=True,anchor="mm")
    # Independent status/ambient zones are deliberately not depicted as output.

def make_card(geo,colors,title,sub,base):
    im=base.copy();d=ImageDraw.Draw(im)
    d.rounded_rectangle((14,14,im.width-14,im.height-14),radius=18,outline="#334055",width=1)
    text(d,(30,28),title,25,bold=True)
    text(d,(30,62),sub,13,fill="#A6B7CC")
    keyboard(im,geo,colors,(24,78,im.width-48,im.height-108))
    d=ImageDraw.Draw(im)
    text(d,(30,im.height-29),"C++ engine simulation · illustrative keycaps",11,fill="#8696AF")
    return im
def make_hero(geo,colors):
    w,h=1440,730
    im=background((w,h));d=ImageDraw.Draw(im)
    d.rounded_rectangle((23,23,w-23,h-23),radius=30,outline="#344059",width=2)
    d.rounded_rectangle((60,58,341,96),radius=18,fill="#252341",outline="#5C409A",width=1)
    text(d,(200,77),"INDEPENDENT COMMUNITY BETA",14,fill="#E4D7FF",bold=True,anchor="mm")
    text(d,(60,124),"K99 V3 RGB Studio",66,bold=True)
    text(d,(64,202),"MAKE THE KEYBOARD YOUR OWN.",26,bold=True,fill="#B8CBFF")
    text(d,(64,241),"Per-key RGB  ·  Custom reactive effects  ·  Layered composition",22,fill="#D2E0F6")
    text(d,(1375,85),"v2.3.1",26,fill="#DCD0FF",bold=True,anchor="rm")
    keyboard(im,geo,colors,(58,274,1324,365))
    d=ImageDraw.Draw(im)
    d.line((60,646,1380,646),fill="#38445A",width=1)
    for x,num,label in [(65,"50","host modes"),(400,"30","color families"),(740,"504","layer combinations")]:
        text(d,(x,662),num,32,bold=True,fill="#EBEAFF")
        text(d,(x+100,670),label,18,fill="#A9BCD4")
    text(d,(1372,681),"C++ ENGINE SIMULATION",14,bold=True,fill="#889AB6",anchor="rm")
    return im
def read_lines(exe,scene):
    out=subprocess.check_output([str(exe),scene],text=True)
    return [line.split() for line in out.splitlines() if line.strip()]
def read_frames(exe,scene,count):
    frames=[]
    for line in read_lines(exe,scene):
        row=list(map(int,line));assert len(row)==3*count
        frames.append([tuple(row[i:i+3]) for i in range(0,len(row),3)])
    assert len(set(tuple(f) for f in frames))>1
    return frames

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--source",type=Path,default=ROOT)
    parser.add_argument("--compiler",default="c++")
    parser.add_argument("--output",type=Path,default=ROOT/"assets")
    args=parser.parse_args()
    args.output.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory() as td:
        exe=Path(td)/"render_previews"
        subprocess.run([args.compiler,"-std=c++17","-O2","-I"+str(args.source/"Controllers/MCHOSEK99V3Controller"),
                        str(Path(__file__).with_suffix(".cpp")),"-o",str(exe)],check=True)
        geo=[(int(i),float(x),float(y),int(usage)) for i,x,y,usage in read_lines(exe,"geometry")]
        assert len(geo)==len(LABELS)==99
        hero=read_frames(exe,"hero",len(geo))
        make_hero(geo,hero[6]).save(args.output/"hero.png",optimize=True)
        base=background((840,390))
        scenes=[
            ("starfield","Starfield","Supernova palette · autonomous"),
            ("ripple","Ripple Burst","Ultraviolet palette · Omni direction"),
            ("composer","Layered Effect Composer","Matrix Rain + Neon Echo · independent palette layers")
        ]
        for scene,title,sub in scenes:
            frames=read_frames(exe,scene,len(geo))
            # Uniform deterministic 10 fps; each frame calls the real C++ renderer.
            rgb_cards=[make_card(geo,frame,title,sub,base) for frame in frames]
            # One palette for all frames keeps nonanimated pixels stable. Delta
            # encoding then avoids repeating the title, panel and every legend.
            sample=Image.new("RGB",(420,195*len(rgb_cards[::4])))
            for index,card in enumerate(rgb_cards[::4]):
                sample.paste(card.resize((420,195)),(0,195*index))
            common=sample.quantize(colors=128)
            cards=[card.quantize(palette=common,dither=Image.Dither.NONE) for card in rgb_cards]
            cards[0].save(args.output/(scene+".gif"),save_all=True,append_images=cards[1:],duration=100,loop=0,optimize=True,disposal=1)
    for p in sorted(args.output.glob("*")):print(p.name,p.stat().st_size)
if __name__=="__main__":main()
