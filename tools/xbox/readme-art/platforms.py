import sys
from PIL import Image,ImageDraw,ImageFont,ImageFilter
repo,out=sys.argv[1],sys.argv[2];S=2;W,H=1280*S,640*S
F=lambda w,s:ImageFont.truetype(f'{repo}/dist/uwp/Assets/Fonts/Inter-{w}.ttf',int(s*S))
img=Image.new('RGBA',(W,H),'#08090b')
glow=Image.new('RGBA',(W,H),(0,0,0,0));g=ImageDraw.Draw(glow)
for (x,y,r,c) in [(200,80,280,(19,88,189,110)),(1150,560,280,(239,69,69,70)),(640,700,300,(245,199,53,40))]:
    g.ellipse([(x-r)*S,(y-r)*S,(x+r)*S,(y+r)*S],fill=c)
img.alpha_composite(glow.filter(ImageFilter.GaussianBlur(150*S)));d=ImageDraw.Draw(img,'RGBA')
d.text((64*S,48*S),'PLATFORMS',font=F('SemiBold',14),fill='#92959a')
d.text((64*S,72*S),'One app, every engine inside it',font=F('SemiBold',36),fill='#f5f5f7')
cards=[('Nintendo Switch','Eden · Jadyx Direct3D 12','console'),('PlayStation 2','XBSX2 (PCSX2)','console'),('Xbox 360','Xenia Canary','dev'),('God of War III','SpartanPort · gow3_xbox','console'),
('NES','Mesen','dev'),('Super Nintendo','bsnes','dev'),('Mega Drive','clownmdemu','dev'),('Master System · Game Gear','Gearsystem','dev'),
('Game Boy · Color · Advance','mGBA','dev'),('PlayStation','SwanStation','console'),('Dreamcast','parallel-dc (Flycast)','dev'),('PSP','PPSSPP','dev'),
('GameCube · Wii','Dolphin','dev'),('PC Engine · CD','Beetle PCE Fast','dev'),('Sega Saturn','Beetle Saturn','dev'),('Nintendo DS','melonDS','dev'),
('Nintendo 64','ParaLLEl-N64','dev')]
cols=4;cw,ch,gx,gy=278,80,14,10;x0,y0=64,132
for i,(n,e,s) in enumerate(cards):
    c,r=i%cols,i//cols;x,y=x0+c*(cw+gx),y0+r*(ch+gy)
    d.rounded_rectangle([x*S,y*S,(x+cw)*S,(y+ch)*S],radius=16*S,fill=(17,19,21,215))
    ol=Image.new('RGBA',(W,H),(0,0,0,0));ImageDraw.Draw(ol).rounded_rectangle([x*S,y*S,(x+cw)*S,(y+ch)*S],radius=16*S,outline=(255,255,255,22),width=S);img.alpha_composite(ol);d=ImageDraw.Draw(img,'RGBA')
    d.text(((x+18)*S,(y+12)*S),n,font=F('SemiBold',17),fill='#f5f5f7')
    d.text(((x+18)*S,(y+38)*S),e,font=F('Medium',13),fill='#b4b7bb')
    col,lab=((123,201,111),'Runs on Xbox') if s=='console' else ((240,194,122),'In development')
    d.ellipse([(x+18)*S,(y+61)*S,(x+26)*S,(y+69)*S],fill=col)
    d.text(((x+32)*S,(y+57)*S),lab,font=F('Medium',12),fill='#92959a')
d.text((64*S,600*S),'Status on the development branch, December 27, 2026. Bring your own games, BIOS and keys.',font=F('Medium',14),fill='#92959a')
img.convert('RGB').resize((1280,640),Image.LANCZOS).save(out,optimize=True)
