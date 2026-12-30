# decor.hd : images du decor en BC7 avec toutes leurs reductions
import numpy as np,cv2,etcpak,struct,zlib,sys
from concurrent.futures import ThreadPoolExecutor
P=etcpak.BC7CompressBlockParams();P.init_perceptual_weights()
P.m_perceptual=True;P.m_uber_level=0
def bc7(a):
    h,w=a.shape[:2];H,W=(h+3)//4*4,(w+3)//4*4
    if (H,W)!=(h,w):a=np.pad(a,((0,H-h),(0,W-w),(0,0)),mode='edge')
    return etcpak.compress_bc7(np.dstack([a,np.full((H,W),255,'u1')]).tobytes(),W,H,P)
items=[]
def add(n,a):
    lv=[];x=a.astype('f4') if a.shape[0]<=4096 else None;cur=a;k=0
    while 1:
        h,w=cur.shape[:2];parts=[bc7(cur[r:r+1024]) for r in range(0,h,1024)] if h%4==0 else [bc7(cur)];d=b''.join(parts);z=zlib.compress(d,6);lv.append((w,h,z,len(d)));print(n,w,h,len(d)>>10,len(z)>>10,flush=True)
        if w==32:th=cur.copy()
        if w==1 and h==1:break
        cur=cv2.resize(cur,(max(1,w//2),max(1,h//2)),interpolation=cv2.INTER_AREA).reshape(max(1,h//2),max(1,w//2),3)
    items.append((n,th,lv))
import pickle,os
from PIL import Image;Image.MAX_IMAGE_PIXELS=None
for g in sys.argv[2:]:
    c='bc_%s.pkl'%g
    if not os.path.exists(c):
        if g in('sol','dehors'):
            a=np.array(Image.open('tex_sol.png' if g=='sol' else 'champ.png').convert('RGB'))[::-1]
            if g=='sol':a=np.clip((a/255.)**.9*255+.5,0,255).astype('u1')
            a=np.ascontiguousarray(a)
        else:a=np.load('hd_%s.npy'%g)
        n0=len(items);add(g,a);pickle.dump(items.pop(),open(c,'wb'))
    items.append(pickle.load(open(c,'rb')))
head=b'MXHD'+struct.pack('<i',len(items));size=8+sum(32+8+t.size+4+len(l)*24 for _,t,l in items);at=size;H=[head]
for n,t,l in items:
    b=n.encode().ljust(32,b'\0')+struct.pack('<2i',t.shape[1],t.shape[0])+t.tobytes()+struct.pack('<i',len(l))
    for w,h,z,k in l:b+=struct.pack('<2iQ2I',w,h,at,len(z),k);at+=len(z)
    H.append(b)
with open(sys.argv[1],'wb') as f:
    f.write(b''.join(H));assert f.tell()==size
    for _,_,l in items:
        for w,h,z,k in l:f.write(z)
    print('decor.hd',f.tell()/1e6,'Mo')
