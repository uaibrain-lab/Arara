# Illustrations of Arara's Settings screens, drawn from the layout, colours and text in the code
# (uwp_library_canvas.cpp DrawSettings/DrawSettingsRow, ui_painter.h Palette/TypeRole, engine_settings.h).
import sys,re
from PIL import Image,ImageDraw,ImageFont,ImageFilter
repo,outdir=sys.argv[1],sys.argv[2]
S=2
def C(v):return '#%06x'%v
Canvas,Surface,Graphite,RowActive,Accent,Text,TextSecondary,TextHint,Warning=0x08090b,0x111315,0x1c1f23,0x26282b,0xf5f5f7,0xf5f5f7,0x92959a,0xb4b7bb,0xf0c27a
FONTS={}
def F(w,s):
    k=(w,s)
    if k not in FONTS:FONTS[k]=ImageFont.truetype(f'{repo}/dist/uwp/Assets/Fonts/Inter-{w}.ttf',int(s*S))
    return FONTS[k]
ROLE={'HeadlineLarge':('SemiBold',40),'LabelLarge':('Medium',15),'Label':('Medium',13),'Body':('Regular',15),'Caps':('SemiBold',12),'HeadlineSmall':('Medium',22),'Hint':('SemiBold',13)}
class Screen:
    def __init__(s):
        s.img=Image.new('RGBA',(1280*S,720*S),C(Canvas)+'ff')
        glow=Image.new('RGBA',s.img.size,(0,0,0,0));g=ImageDraw.Draw(glow)
        for (x,y,r,c) in [(250,120,300,(19,88,189,120)),(1100,80,260,(239,69,69,70)),(700,760,320,(245,199,53,45))]:
            g.ellipse([(x-r)*S,(y-r)*S,(x+r)*S,(y+r)*S],fill=c)
        s.img.alpha_composite(glow.filter(ImageFilter.GaussianBlur(160*S)))
        s.d=ImageDraw.Draw(s.img,'RGBA')
    def rect(s,x,y,w,h,r,col,a=1.0,outline=None,oa=0.0):
        fill=tuple(int(col>>k&255) for k in (16,8,0))+(int(255*a),)
        o=(255,255,255,int(255*oa)) if outline else None
        s.d.rounded_rectangle([x*S,y*S,(x+w)*S,(y+h)*S],radius=r*S,fill=fill)
        if o:
            layer=Image.new('RGBA',s.img.size,(0,0,0,0))
            ImageDraw.Draw(layer).rounded_rectangle([x*S,y*S,(x+w)*S,(y+h)*S],radius=r*S,outline=o,width=S)
            s.img.alpha_composite(layer);s.d=ImageDraw.Draw(s.img,'RGBA')
    def text(s,t,role,x,y,w,col,align='l',a=1.0):
        wt,sz=ROLE[role];f=F(wt,sz)
        if role=='Caps':t=' '.join(t.upper()) if False else t.upper()
        while s.d.textlength(t,font=f)>w*S and len(t)>2:t=t[:-2]+'…'
        tw=s.d.textlength(t,font=f)
        xx=x*S+(w*S-tw if align=='r' else (w*S-tw)/2 if align=='c' else 0)
        s.d.text((xx,y*S),t,font=f,fill=tuple(int(col>>k&255) for k in (16,8,0))+(int(255*a),))
        return tw/S
    def chevron(s,x,y,col,left=False):
        k=4;pts=[(x+k,y-k*1.6),(x-k,y),(x+k,y+k*1.6)] if left else [(x-k,y-k*1.6),(x+k,y),(x-k,y+k*1.6)]
        s.d.line([(px*S,py*S) for px,py in pts],fill=C(col),width=2*S,joint='curve')
    def glowfocus(s,x,y,w,h):
        gl=Image.new('RGBA',s.img.size,(0,0,0,0));ImageDraw.Draw(gl).rounded_rectangle([(x-2)*S,(y-2)*S,(x+w+2)*S,(y+h+2)*S],radius=14*S,fill=(255,255,255,60))
        s.img.alpha_composite(gl.filter(ImageFilter.GaussianBlur(10*S)));s.d=ImageDraw.Draw(s.img,'RGBA')
    def measure(s,t,role):
        wt,sz=ROLE[role];return s.d.textlength(t,font=F(wt,sz))/S
    def header(s,active=2):
        tabs=['Home','Library','Settings'];f=F('Medium',17)
        widths=[s.d.textlength(t,font=f)/S+40 for t in tabs];total=sum(widths)+8
        x=(1280-total)/2;y=34
        s.rect(x,y,total,44,22,Surface,0.85,outline=True,oa=0.08)
        cx=x+4
        for i,t in enumerate(tabs):
            if i==active:s.rect(cx,y+4,widths[i],36,18,Accent)
            s.d.text(((cx+20)*S,(y+12)*S),t,font=f,fill=C(Canvas if i==active else TextSecondary))
            cx+=widths[i]
        for lab,xx in (('LB',x-52),('RB',x+total+12)):
            s.rect(xx,y+8,40,28,14,Surface,0.9,outline=True,oa=0.15);s.text(lab,'Hint',xx,y+14,40,TextSecondary,'c')
    def prompt(s,btn,col,label,x,y):
        s.d.ellipse([x*S,y*S,(x+22)*S,(y+22)*S],fill=C(Surface),outline=col,width=2*S)
        s.text(btn,'Hint',x,y+3,22,int(col[1:],16),'c')
        return 30+s.text(label,'LabelLarge',x+30,y+1,300,TextHint)+24
    def row(s,r,x,y,w,h,focused):
        if focused:s.glowfocus(x,y,w,h)
        s.rect(x,y,w,h,12,RowActive if focused else Canvas,0.95 if focused else 0.48,outline=True,oa=0.15 if focused else 0.04)
        if focused:s.rect(x+3,y+10,3,h-20,1.5,Accent)
        mid=y+h/2;right=x+w-16
        kind,title,hint,value=r[:4];warn=len(r)>4 and r[4]
        if kind=='choice':
            tw=min(s.measure(value,'LabelLarge')+4,w*0.5-60);width=tw+60;right-=width
            s.rect(right,mid-16,width,32,9,Graphite,0.9)
            s.text(value,'LabelLarge',right+30,mid-10,tw,Text)
            ac=Text if focused else TextSecondary
            s.chevron(right+16,mid,ac,True);s.chevron(right+width-14,mid,ac)
        else:
            if kind=='open':s.chevron(right-4,mid,Text if focused else TextSecondary);right-=22
            if value:
                tw=min(s.measure(value,'LabelLarge')+4,w*0.5);right-=tw
                s.text(value,'LabelLarge',right,mid-10,tw,Warning if warn else Text if focused else TextHint)
        tw=max(1,right-(x+18)-20)
        if not hint:s.text(title,'LabelLarge',x+18,mid-10,tw,Text)
        else:
            s.text(title,'LabelLarge',x+18,y+7,tw,Text);s.text(hint,'Label',x+18,y+28,tw,TextHint if focused else TextSecondary)
    def settings(s,page,hint,rows,selected,category_focus=False):
        s.header()
        LX,LW,LT,LS,LH=64,360,132,66,58;PX=LX+LW+40;PW=1280-64-PX
        s.text('Settings','Caps',LX,96,LW,TextSecondary)
        cats=[('General','Player · English'),('Emulators','Switch · PS2 · Xbox 360 · GoW III · classics'),('Controls','Buttons for each console · assistant'),('File manager','Portal and USB drive')]
        for i,(t,sm) in enumerate(cats):
            x,y=LX,LT+i*LS;ch=i==1
            if ch and category_focus:s.glowfocus(x,y,LW,LH)
            s.rect(x,y,LW,LH,14,RowActive if ch else Surface,0.95 if ch else 0.44,outline=True,oa=0.16 if ch else 0.05)
            if ch:s.rect(x+4,y+12,3,LH-24,1.5,Accent)
            s.rect(x+12,y+(LH-36)/2,36,36,10,Graphite,0.85)
            ic=C(Text if ch else TextSecondary);cx,cy=(x+30)*S,(y+LH/2)*S;k=S
            if i==0:s.d.ellipse([cx-7*k,cy-7*k,cx+7*k,cy+7*k],outline=ic,width=2*k);s.d.ellipse([cx-2*k,cy-2*k,cx+2*k,cy+2*k],fill=ic)
            elif i==1:s.d.rounded_rectangle([cx-9*k,cy-6*k,cx+9*k,cy+5*k],radius=2*k,outline=ic,width=2*k);s.d.line([cx-4*k,cy+8*k,cx+4*k,cy+8*k],fill=ic,width=2*k)
            elif i==2:s.d.rounded_rectangle([cx-10*k,cy-5*k,cx+10*k,cy+6*k],radius=5*k,outline=ic,width=2*k);s.d.ellipse([cx+3*k,cy-1*k,cx+5*k,cy+1*k],fill=ic);s.d.line([cx-7*k,cy,cx-3*k,cy],fill=ic,width=2*k)
            else:s.d.polygon([cx-9*k,cy-6*k,cx-3*k,cy-6*k,cx-1*k,cy-3*k,cx+9*k,cy-3*k,cx+9*k,cy+7*k,cx-9*k,cy+7*k],outline=ic,width=2*k)
            s.text(t,'LabelLarge',x+56,y+10,LW-92,Text if ch else TextHint)
            s.text(sm,'Label',x+56,y+31,LW-92,TextHint if ch else TextSecondary,a=1 if ch else 0.9)
            s.chevron(x+LW-22,y+LH/2,Text if ch else TextSecondary)
        y=LT+4*LS+18
        s.rect(LX,y,LW,128,18,Surface,0.82)
        s.text('Games in the library','LabelLarge',LX+20,y+18,LW-40,TextSecondary)
        s.text('…','HeadlineLarge',LX+20,y+44,100,Text)
        s.text('Game folders','Label',LX+138,y+52,LW-158,TextSecondary)
        s.text('…','HeadlineSmall',LX+138,y+77,LW-158,Text)
        s.text(page,'HeadlineLarge',PX,122,PW,Text)
        s.text(hint,'Body',PX,176,PW,TextSecondary)
        vis=min(len(rows),7);first=selected-vis+1 if selected>=vis else 0
        ch=vis*58-6+24
        s.rect(PX,226-12,PW,ch,18,Surface,0.82,outline=True,oa=0.06)
        for i in range(first,first+vis):
            s.row(rows[i],PX+12,226+(i-first)*58,PW-24,52,i==selected)
        x=88;x+=s.prompt('A','#7bc96f','Select',x,668);s.prompt('B','#e06c6c','Back',x,668)
    def save(s,name):
        s.img.convert('RGB').resize((1280,720),Image.LANCZOS).save(f'{outdir}/{name}',optimize=True)

systems=[('Nintendo Entertainment System','Mesen'),('Super Nintendo','bsnes'),('Mega Drive','clownmdemu'),('Master System','Gearsystem'),('Game Gear','Gearsystem'),('Game Boy','mGBA'),('Game Boy Color','mGBA'),('Game Boy Advance','mGBA'),('PlayStation','SwanStation'),('Dreamcast','parallel-dc'),('PlayStation Portable','PPSSPP'),('GameCube / Wii','Dolphin'),('PC Engine / CD','Beetle PCE Fast'),('Sega Saturn','Beetle Saturn'),('Nintendo DS','melonDS'),('Nintendo 64','ParaLLEl-N64')]
emu=[('open','Nintendo Switch','','Eden'),('open','PlayStation 2','','XBSX2'),('open','Xbox 360','','Xenia'),('open','God of War III','','')]+[('open',n,'',c) for n,c in systems]
a=Screen();a.settings('Emulators','Default settings for each emulator.',emu,6);a.save('settings-emulators.png')
psx=[('open','Buttons',"Which Xbox button plays each of the console's",''),('value','BIOS','Needed for this console\'s games','scph5501.bin'),('open','Import BIOS','','Portal Arara'),('value','Emulator options','Open a game of this console once to see them here','')]
b=Screen();b.settings('PlayStation','Emulator SwanStation. For every game of this console.',psx,1);b.save('settings-playstation.png')
names=['Cross','Circle','Square','Triangle','L1','R1','L2','R2','L3','R3','Start','Select'];xb=['A','B','X','Y','LB','RB','LT','RT','LS','RS','Menu','View']
btn=[('choice',n,'',x) for n,x in zip(names,xb)]+[('open','Back to default','Every button as it first was','')]
c=Screen();c.settings('PlayStation · Buttons','For every game. Menu and View together open the game\'s menu.',btn,0);c.save('settings-playstation-buttons.png')
