"""Original pixel scenery. Rebuild from repository root with Python and Pillow."""
from pathlib import Path
import random,math
from PIL import Image,ImageDraw
out=Path(__file__).resolve().parents[1]/'reference/Content/Art'
out.mkdir(exist_ok=True,parents=True)
def mix(a,b,x):
    return tuple(round(u+(v-u)*x) for u,v in zip(bytes.fromhex(a),bytes.fromhex(b)))
def box(x,y,w,h,c):
    if w>0 and h>0:d.rectangle((x,y,x+w-1,y+h-1),fill=c)
def wire(x,y,X,Y,n,c):
    d.line([(x+int((X-x)*t/60),int(y+(Y-y)*t/60+4*n*t*(60-t)/3600)) for t in range(61)],c)
def disc(x,y,r,c):d.ellipse((x-r,y-r,x+r,y+r),c)
for stage,(top,mid,low,far,near,mx,my) in enumerate([
 ('131534','50458a','f38e90','79588d','3c366a',363,74),
 ('081a34','15567c','73d3c8','356e8b','1a4065',96,75),
 ('241442','99467a','ffc678','a05177','553264',322,70)]):
    random.seed(752+stage)
    ran=random.randint
    im=Image.new('RGB',(480,270));d=ImageDraw.Draw(im)
    for y in range(270):
        t=min(y/162,1)
        color=mix(top,mid,t/.63) if t<.63 else mix(mid,low,(t-.63)/.37)
        box(0,y,480,1,color)
    for i in range(145):
        x,y=ran(2,478),ran(1,130)
        col=random.choice(['#a5c6ef','#fff2bd','#978ac9'])
        box(x,y,1,1,col)
        if i%17==0:box(x-1,y,3,1,col);box(x,y-2,1,5,col)
    for radius,weight in [(46,.045),(38,.07),(31,.12)]:
        overlay=Image.new('RGBA',im.size)
        ImageDraw.Draw(overlay).ellipse((mx-radius,my-radius,mx+radius,my+radius),(255,220,154,int(255*weight)))
        im.paste(overlay,mask=overlay);d=ImageDraw.Draw(im)
    disc(mx,my,24,'#fff2cb')
    for x,y,r in [(-10,-8,4),(7,11,3),(10,8,1),(-3,-11,2),(-11,4,2),(-6,6,1)]:
        disc(mx+x,my+y,r,'#ffe8b7')
    for _ in range(21):
        x=ran(-30,460);y=ran(67,139)
        if abs(mx-x)<46 and y<my+11: continue
        for j in range(4):
            w=ran(11,53);h=ran(1,4)
            box(x+ran(-10,20),y-j*2,w,h,mix(mid,low,min(.96,(y-54)/100+j*.045)))
    for i,base in enumerate([far,near,'201e43']):
        x=-8
        while x<480:
            w=ran(8,24)+4*i
            y=ran(111+i*22,152+i*23)
            main=mix(base,'171634',ran(0,18)/100)
            edge=mix(base,'141331',.33)
            box(x,y,w,270-y,main);box(x,y,w//4,270-y,edge)
            if ran(0,2):box(x+3,y-4,w//2,4,main)
            if ran(0,3)==0:box(x+4,y-12,1,12,edge);box(x+4,y-13,1,1,'#ffa98f')
            for row in range(y+4,239,5+i):
                lit=ran(0,10)<3
                for col in range(x+2,x+w-2,4+i):
                    if ran(0,2)==0:continue
                    win=random.choice(['f7a27d','ffe69d','8bd6d4']) if lit else '9581ad'
                    box(col,row,ran(1,2+i),2,mix(base,win,ran(30,75)/100 if lit else .25))
            x+=w+ran(0,3)
    def tower(x,y):
        c='#312851' if stage!=1 else '#193956'
        box(x-2,y,5,63,c);box(x-1,y-16,3,18,c);box(x,y-27,1,12,c)
        for j in range(17):
            box(x-3-j,y+17+j*4,2*(j+3)+1,1,c)
        for side in [-1,1]:
            d.line((x,y+4,x+side*19,y+80),c,2)
            d.line((x,y+28,x+side*12,y+52),c)
        box(x-6,y+6,13,3,c);box(x-8,y+16,17,4,c)
        box(x-7,y+17,15,1,'#ffb28c');box(x,y-28,1,2,'#ff8c80')
    tower([281,342,158][stage],[103,96,99][stage])
    # Rooftop utilities, insulators and suspended wires.
    for x,y in [(13,87),(464,106)]:
        c='#191934';box(x,y,4,111,c);box(x-10,y+9,25,3,c);box(x-7,y+23,19,2,c)
        for a in [-7,-1,9]:box(x+a,y+4,3,6,c)
        wire(x+1,y+10,x+(-87 if x<40 else 87),y-37,13,c)
        wire(x+3,y+24,x+(-81 if x<40 else 81),y-30,22,c)
    wire(15,98,166,157,24,'#302349');wire(15,99,166,158,28,'#302349')
    wire(465,117,380,170,12,'#241e42')
    for x,y in [(452,104),(446,103),(442,108)]:
        d.line((x-2,y-1,x,y,x+2,y-2),'#201e43')
    im.save(out/f'Sky{stage}.png')
# Roof tile, lit windows and ladder. This texture is cropped per platform.
im=Image.new('RGBA',(100,120),'#16152e');d=ImageDraw.Draw(im)
for y in range(6,120,6):
    for x in range((y%12)-10,100,12):
        box(x,y,11,5,random.choice(['#201e3b','#211e3d','#24203f','#1c1b36']))
for x in [7,34,61,88]:
    for y in [17,48,79]:
        box(x-2,y-2,18,22,'#11142c')
        for j in [0,8]:
            for k in [0,9]:
                box(x+j,y+k,6,7,random.choice(['#ed946f','#ffd488','#464065','#343256']))
        box(x-3,y+18,20,2,'#554069')
box(0,0,100,2,'#ffc085');box(0,2,100,3,'#995474');box(0,5,100,2,'#442c52')
for x in range(0,100,9):box(x,2,1,3,'#562e54')
im.save(out/'House.png')
# Cat in profile, with separately animated scarf, paws, tail and eyes in HUD.
im=Image.new('RGBA',(32,26));d=ImageDraw.Draw(im)
c='#101123'
d.polygon([(8,20),(7,14),(11,10),(12,3),(17,7),(22,6),(26,2),(27,12),(29,14),(27,17),(21,19),(19,22),(10,22)],fill=c)
d.ellipse((5,13,20,22),c)
d.polygon([(13,6),(14,10),(16,8)],'#c07089');d.polygon([(25,5),(23,8),(25,9)],'#c07089')
d.line((7,15,11,11,12,4),'#89779f');d.line((17,7,22,6,26,2),'#bb95aa')
box(11,17,10,2,'#f8755d');box(12,17,6,1,'#ffb664')
im.save(out/'Cat.png')
# Each glyph is five hand-drawn columns, least significant bit at the top.
font={
'A':'7e0909097e','B':'7f49494936','C':'3e41414122','D':'7f4141221c',
'E':'7f49494941','F':'7f09090901','G':'3e41414979','H':'7f0808087f',
'I':'00417f4100','J':'204040403f','K':'7f08142241','L':'7f40404040',
'M':'7f020c027f','N':'7f0204087f','O':'3e4141413e','P':'7f09090906',
'Q':'3e4151215e','R':'7f09192946','S':'2649494932','T':'01017f0101',
'U':'3f4040403f','V':'1f2040201f','W':'7f2018207f','X':'6314081463',
'Y':'0304780403','Z':'6151494543','0':'3e5149453e','1':'00427f4000',
'2':'6251494946','3':'2241494936','4':'1814127f10','5':'2745454539',
'6':'3e49494932','7':'0161190503','8':'3649494936','9':'264949493e',
'!':'00005f0000','?':'0201590906','-':'0808080808','/':'6010080403',
'+':'08083e0808',':':'0000360000','.':'0000600000','>':'0041221408',
'<':'0008142241',"'":'0000030000'}
im=Image.new('RGBA',(16*8,8*10));d=ImageDraw.Draw(im)
for letter,cols in font.items():
    x=ord(letter)%16*8;y=ord(letter)//16*10
    for j,col in enumerate(bytes.fromhex(cols)):
        for k in range(7):
            if col>>k&1:box(x+j+1,y+k+1,1,1,'white')
im.save(out/'Letters.png')
