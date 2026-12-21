import re,sys
from PIL import Image,ImageDraw,ImageFont,ImageFilter
repo=sys.argv[1];out=sys.argv[2]
S=2;W,H=1280*S,720*S
svg=open(repo+'/dist/uwp/Assets/AraraLockup.svg').read()
polys=[(m.group(1),[tuple(map(float,p.split(','))) for p in m.group(2).split()]) for m in re.finditer(r'<polygon fill="(#[0-9A-Fa-f]{6})" points="([^"]+)"',svg)]
F=lambda w,s:ImageFont.truetype(f'{repo}/dist/uwp/Assets/Fonts/Inter-{w}.ttf',s*S)
img=Image.new('RGB',(W,H),'#101114')
# Soft glows in the bird's colors, as the home screen's backdrop.
glow=Image.new('RGB',(W,H),'#101114');g=ImageDraw.Draw(glow)
for (x,y,r,c) in [(300,250,330,'#1358BD'),(520,560,300,'#7a1f24'),(980,120,320,'#5a4410'),(1150,650,260,'#103a78')]:
    g.ellipse([(x-r)*S,(y-r)*S,(x+r)*S,(y+r)*S],fill=c)
glow=glow.filter(ImageFilter.GaussianBlur(170*S))
img=Image.blend(img,glow,0.85)
d=ImageDraw.Draw(img)
# The lockup: bird and wordmark, from the app's own SVG.
sc=2.55*S;ox,oy=70*S,150*S
for fill,pts in polys:
    d.polygon([(ox+x*sc,oy+y*sc) for x,y in pts],fill=fill)
# Text.
x0=560*S
d.text((x0,150*S),'XBOX SERIES X|S · DEVELOPER MODE',font=F('SemiBold',18),fill='#92959a')
d.text((x0,188*S),'One library.',font=F('Bold',58),fill='#f5f5f7')
d.text((x0,256*S),'Multiple systems.',font=F('Bold',58),fill='#f5f5f7')
d.text((x0,346*S),'A controller-first gaming hub: one library, one menu',font=F('Regular',22),fill='#c9cbd0')
d.text((x0,376*S),'and one portal for every engine.',font=F('Regular',22),fill='#c9cbd0')
chips=['Nintendo Switch','PlayStation 2','Xbox 360','God of War III','NES','SNES','Mega Drive','Master System','Game Boy','GBA','PlayStation','Dreamcast','PSP','GameCube','Wii']
cf=F('Medium',17);x,y=x0,440*S;maxx=1220*S
for c in chips:
    w=d.textlength(c,font=cf)+28*S
    if x+w>maxx:x=x0;y+=48*S
    d.rounded_rectangle([x,y,x+w,y+36*S],radius=18*S,fill='#1c1f23',outline='#2c3036',width=S)
    d.text((x+14*S,y+8*S),c,font=cf,fill='#e6e7ea')
    x+=w+10*S
d.text((x0,640*S),'v0.5.0.2  ·  open source, GPL-3.0  ·  github.com/uaibrain-lab/Arara',font=F('Medium',17),fill='#92959a')
img.resize((1280,720),Image.LANCZOS).save(out,optimize=True)
