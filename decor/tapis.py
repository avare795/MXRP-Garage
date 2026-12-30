# Tapis de stand en haute definition : couleur (1024 x 2280, 1,10 x 2,45 m) et fibres repetees (512 x 512, 9 cm)
import numpy as np,cv2
from PIL import Image
from scipy.ndimage import gaussian_filter
W,H=1024,2280;rng=np.random.default_rng(11);S=W/1.10
def nz(sx,sy,w=W,h=H,seed=None):
    a=gaussian_filter(rng.random((h,w)).astype('f4'),(sy,sx),mode='wrap');return (a-a.mean())/a.std()
yy,xx=np.mgrid[0:H,0:W].astype('f4');X=(xx+.5)/S-.55;Y=(yy+.5)/S  # Y=0 devant
base=np.array([.036,.038,.043]);a=np.ones((H,W,3),'f4')*base
# chine : fibres claires et foncees
m=.16*nz(.7,.7)+.13*nz(1.8,1.8)+.07*nz(40,40)+.05*nz(120,120);a*=(1+m)[...,None]
f=nz(.8,.8);a+=np.where(f>2.1,.045,0)[...,None]*np.array([1,1.02,1.08])
L=2.45
# motif ton sur ton : chevrons larges au centre
ch=(np.abs(X)*.75+Y)%.22;z=(np.abs(X)<.36)&(Y>.42)&(Y<L-.13);w=np.clip(1-np.abs(ch-.05)/.045*1.0,0,1)>0;edge=cv2.GaussianBlur((w&z).astype('f4'),(0,0),1.2);a*=(1+.42*edge)[...,None]
def band(x0,x1,c,soft=.8):
    q=cv2.GaussianBlur(((X>x0)&(X<x1)&(Y>.052)&(Y<L-.052)).astype('f4'),(0,0),soft);a[:]=a*(1-q[...,None])+np.array(c)*(1+.10*nz(.7,.7)[...,None]+.10*nz(2,2)[...,None])*q[...,None]
for s in(-1,1):
    lo,hi=sorted((s*.440,s*.462));band(lo,hi,(.36,.010,.014));lo,hi=sorted((s*.425,s*.431));band(lo,hi,(.30,.31,.33))
q=cv2.GaussianBlur(((Y>.395)&(Y<.417)&(np.abs(X)<.425)).astype('f4'),(0,0),.8);a=a*(1-q[...,None])+np.array([.36,.010,.014])*(1+.1*nz(.7,.7)[...,None])*q[...,None]
q=cv2.GaussianBlur(((Y>.380)&(Y<.386)&(np.abs(X)<.425)).astype('f4'),(0,0),.8);a=a*(1-q[...,None])+np.array([.30,.31,.33])*q[...,None]
# bordure : galon noir surpique
d=np.minimum(np.minimum(X+.55,.55-X),np.minimum(Y,L-Y));g=d<.034
gal=np.array([.012,.012,.0135])*(1+.10*np.sin((xx+yy)*1.1)+.12*nz(.8,.8))[...,None];a=np.where(g[...,None],gal,a)
k=np.clip((d-.034)/.010,0,1);a*=np.where(g,1,.45+.55*k)[...,None]   # creux au pied du galon
along=np.where(np.minimum(X+.55,.55-X)<np.minimum(Y,L-Y),Y,X)
for off in(.010,.0265):
    st=(np.abs(d-off)<.0011)&(((along*1000)%5.6)<3.9);a=np.where(st[...,None],np.array([.30,.31,.33])*.8,a);a=np.where(((np.abs(d-off-.0016)<.0007)&(((along*1000)%5.6)<3.9))[...,None],a*.5,a)
a*=(1-.55*np.clip(1-d/.004,0,1))[...,None]
s=np.where(a<=.0031308,a*12.92,1.055*np.clip(a,1e-6,1)**(1/2.4)-.055);Image.fromarray((np.clip(s,0,1)*255).astype('u1')).save('tapis.jpg',quality=91,subsampling=0)
# fibres bouclees : hauteur, relief et teinte, raccord sans couture
N=512;hgt=np.zeros((N,N),'f4');n=46;c=N/n
for j in range(n):
    for i in range(n):
        cx=(i+.5+(j%2)*.5)*c+rng.normal(0,.9);cy=(j+.5)*c+rng.normal(0,.9);r=c*(.60+.12*rng.random());hh=.7+.3*rng.random();an=rng.random()*3.14;X0=np.arange(int(cx-r-2),int(cx+r+3));Y0=np.arange(int(cy-r-2),int(cy+r+3));u,v=np.meshgrid(X0-cx,Y0-cy);d2=(u*u+v*v)/(r*r);z=hh*np.sqrt(np.clip(1-d2,0,1))*(1+.16*np.sin((u*np.cos(an)+v*np.sin(an))*1.7));iy,ix=np.meshgrid(Y0%N,X0%N,indexing='ij');hgt[iy,ix]=np.maximum(hgt[iy,ix],z)
hgt=gaussian_filter(hgt,.8,mode='wrap')+.04*nz(.7,.7,N,N)
gx=np.roll(hgt,-1,1)-np.roll(hgt,1,1);gy=np.roll(hgt,-1,0)-np.roll(hgt,1,0);k=1.7;nn=np.stack([-gx*k,-gy*k,np.ones_like(gx)],2);nn/=np.linalg.norm(nn,axis=2,keepdims=True)
Image.fromarray(np.dstack([((nn*.5+.5)*255),np.clip(hgt,0,1)*255]).astype('u1'),'RGBA').save('fibres.png')
