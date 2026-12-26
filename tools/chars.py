import glob,os
r=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..');s=set(map(chr,range(32,127)))
for f in glob.glob(r+'/src/*.cpp')+glob.glob(r+'/src/*.h'): s|={c for c in open(f,encoding='utf8').read() if ord(c)>126}
open(r+'/data/chars.txt','w',encoding='utf8',newline='').write(''.join(sorted(s)));print(len(s),'glyphs')
