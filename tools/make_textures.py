import sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter
R=sys.argv[1]
a1=Image.open(R+'/art/raw/ads1.png').convert('RGB').resize((1024,1024),Image.LANCZOS)
out=Image.new('RGB',(2048,1024))
cells=[a1.crop((c*256,r*256,c*256+256,r*256+256)) for r in range(4) for c in range(4)]
import os
if os.path.exists(R+'/art/raw/ads3.png'):
    a=Image.open(R+'/art/raw/ads3.png').convert('RGB').resize((1024,1024),Image.LANCZOS); cells+=[a.crop((c*256,r*256,c*256+256,r*256+256)) for r in range(4) for c in range(4)]
else: cells+=cells[::-1]
for i,c in enumerate(cells): out.paste(c,((i%8)*256,(i//8)*256))
out.save(R+'/data/tex/ads.png')
W=["電脳酒場","雨宿横丁","龍門飯店","夜光遊戯","義体修理","天蓋薬局","極楽湯屋","二四時間","ネオン街","ラーメン","質屋・銀","麻雀荘華","空中タクシー","未来商会","カラオケ館","無限ホテル","第八階層","サイバー堂","寿司ドローン","闇市場口","占いの館","珈琲・宵","酒池肉林","記憶買取","星屑劇場","充電スタンド","人工知能","金魚銀行","深夜食堂","合成肉店","雨具専門","極東電機"]
fs=['DelaGothicOne-Regular','MPLUS1p-Bold','ReggaeOne-Regular','DotGothic16-Regular']
S=Image.new('L',(2048,2048))
for i,t in enumerate(W):
    w,h=128,1024; im=Image.new('L',(w*2,h*2),0); d=ImageDraw.Draw(im); n=len(t); cellh=(h*2-90)/n; fsz=int(min(200,cellh*.94)); f=ImageFont.truetype(f'{R}/data/fonts/{fs[i%4]}.ttf',fsz)
    for k,ch in enumerate(t):
        cy=45+cellh*(k+.5)
        if ch=='ー': 
            g=Image.new('L',(fsz,fsz),0); ImageDraw.Draw(g).text((fsz/2,fsz/2),ch,font=f,fill=255,anchor='mm'); g=g.rotate(-90); im.paste(g,(int(w-fsz/2),int(cy-fsz/2)),g)
        else: d.text((w,cy),ch,font=f,fill=255,anchor='mm')
    if i%3!=1: d.rounded_rectangle((12,12,w*2-13,h*2-13),18,outline=255,width=9)
    if i%3==0: d.rounded_rectangle((30,30,w*2-31,h*2-31),12,outline=120,width=3)
    core=im.resize((w,h),Image.LANCZOS); gl=core.filter(ImageFilter.GaussianBlur(9)); 
    from PIL import ImageChops
    m=ImageChops.lighter(core,gl.point(lambda v:int(v*.55))); S.paste(m,((i%16)*128,(i//16)*1024))
S.save(R+'/data/tex/signs.png')
f=Image.open(R+'/art/raw/facade.png').convert('RGB').resize((1024,1024)); f.save(R+'/data/tex/facade.png')
for n in ['mei','kagura','kuro','doc']: Image.open(f'{R}/art/raw/face_{n}.png').convert('RGB').resize((320,320),Image.LANCZOS).save(f'{R}/data/tex/face_{n}.png')
Image.open(R+'/art/raw/title.png').convert('RGB').resize((1536,1024)).save(R+'/data/tex/title.jpg',quality=90)
