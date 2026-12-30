import numpy as np,cv2,sys,os,pickle,gc
src=open('../g8/finish4.py').read()
ns={}
exec(src[:src.index("ev=float(")],ns)          # dil, agx
dil,agx=ns['dil'],ns['agx']
ev=float(os.environ.get('EV',.8))
from pyoidn.denoise import denoise
from scipy.ndimage import map_coordinates
g=sys.argv[1];HI=int(sys.argv[2]) if len(sys.argv)>2 else 8192

def fill(x,m):                                   # bouche les vides avec les couleurs voisines, de proche en proche
    P=[(x*m[...,None],m.astype('f4'))]
    while min(P[-1][1].shape)>1:
        a,w=P[-1];h2,w2=max(1,(w.shape[0]+1)//2),max(1,(w.shape[1]+1)//2)
        a2=cv2.resize(a,(w2,h2),interpolation=cv2.INTER_AREA);b2=cv2.resize(w,(w2,h2),interpolation=cv2.INTER_AREA);on=b2>1e-6;a2=np.where(on[...,None],a2/np.maximum(b2,1e-6)[...,None],0);P.append((a2.astype('f4'),on.astype('f4')))
    c=P[-1][0]
    if c.ndim==2:c=c[...,None]
    for a,w in P[-2::-1]:
        u=cv2.resize(c,(w.shape[1],w.shape[0]),interpolation=cv2.INTER_LINEAR)
        if u.ndim==2:u=u[...,None]
        c=np.where((w>.5)[...,None],a,u).astype('f4')
    return c
def coeur(m):                                    # texels de bord mal couverts : on les reprend de l'interieur quand il y en a un
    e=cv2.erode(m.astype('u1'),np.ones((3,3),'u1'),borderValue=0)>0
    near=cv2.dilate(e.astype('u1'),np.ones((3,3),'u1'))>0
    return e|(m&~near)
def ld(k):
    f='h_%s_%s.npy'%(g,k);f=f if os.path.exists(f) else 'b_%s_%s.npy'%(g,k);a=np.load(f).astype('f4');print(f,a.shape,flush=True);return np.nan_to_num(a[...,:3]),a[...,3]>.5
def calme(x,cap):                                # points trop lumineux du calcul
    x=np.minimum(x,cap);med=cv2.medianBlur(np.ascontiguousarray(x),5);b=cv2.blur(x,(7,7));lim=np.maximum(med*4,b*3)+.01;return np.minimum(x,lim)
def propre(k,cap):
    x,m=ld(k);v=cv2.blur((x.sum(2)>0).astype('f4'),(5,5))>.06;mk=coeur(m)&v;x=calme(x,cap)
    n,lab=cv2.connectedComponents(mk.astype('u1'),connectivity=4);R=np.random.default_rng(3)
    c=np.repeat(R.random((n,1)).astype('f4')*.8+.2,3,1);c[0]=0;q=np.repeat(R.random((n,1)).astype('f4')*1.1-.55,3,1);q[0]=0
    x=x*mk[...,None];d=np.zeros_like(x);T=1024;O=48
    for r in range(0,x.shape[0],T):
        for k_ in range(0,x.shape[1],T):
            a0,a1,b0,b1=max(0,r-O),min(x.shape[0],r+T+O),max(0,k_-O),min(x.shape[1],k_+T+O);l=lab[a0:a1,b0:b1];w=np.array(denoise(np.ascontiguousarray(x[a0:a1,b0:b1]),albedo=np.ascontiguousarray(c[l]),normal=np.ascontiguousarray(q[l]),hdr=True,filter_type='RT',clean_aux=True));d[r:r+T,k_:k_+T]=w[r-a0:r-a0+T,k_-b0:k_-b0+T]
    gc.collect()
    return fill(np.maximum(d,0),mk),m
s0=src[src.index("    import pickle\n"):src.index("    L=egal(L,m")]
code="def prep(g,np=np):\n"+s0+"    return egal\n"
e2=dict(np=np,cv2=cv2,dil=dil,os=os,pickle=pickle);exec(code,e2);egal=e2['prep'](g)
L,m=propre('lum',40);L=egal(L,m,16*m.shape[0]//2048);L=fill(L,m)
S,ms=propre('spec',6);S=egal(S,ms,10*ms.shape[0]//1024);S=fill(S,ms);gc.collect()
E=None
if os.path.exists('b_%s_emi.npy'%g):
    E,me=ld('emi');E=dil(E,me,4)
if HI==8192:
    A=np.lib.format.open_memmap('/tmp/A_%s.npy'%g,'w+',dtype='f2',shape=(HI,HI,4))
    for q in range(4):A[(q//2)*4096:(q//2+1)*4096,(q%2)*4096:(q%2+1)*4096]=np.load('q_%s_alb_%d.npy'%(g,q))
else:A=np.load('b_%s_alb.npy'%g,mmap_mode='r')
H=W=HI
def up(x,r0,r1,interp):                          # bande agrandie
    f=H/x.shape[0];p=8;a=max(0,int(np.floor(r0/f))-p);b=min(x.shape[0],int(np.ceil(r1/f))+p);y=cv2.resize(x[a:b],(W,int(round((b-a)*f))),interpolation=interp);o=int(round(r0-a*f));return y[o:o+r1-r0]
out=np.zeros((H,W,3),'u1');mask=np.zeros((H,W),bool);rng=np.random.default_rng(1);B=512;P=24;K=HI/4096
for r in range(0,H,B):
    r0,r1=max(0,r-P),min(H,r+B+P);z=np.asarray(A[r0:r1]).astype('f4');M=z[...,3]>.5;mk=coeur(M);a=dil(np.nan_to_num(z[...,:3]),mk,10);md=cv2.dilate(M.astype('u1'),np.ones((3,3),'u1'),iterations=6)>0
    o=(np.maximum(up(L,r0,r1,cv2.INTER_CUBIC),0)*a+np.maximum(up(S,r0,r1,cv2.INTER_CUBIC),0)*.8)*np.array([1.05,1.0,.94],'f4')
    if E is not None:e=up(E,r0,r1,cv2.INTER_LINEAR);o=o+e*(e.max(2,keepdims=True)>.02)
    if g=='coque':
        sat=a.max(2)-a.min(2);k=((sat<.05)&(a.min(2)>.35)).astype('f4')[...,None]*.8;lu=(o@np.array([.2126,.7152,.0722],'f4'))[...,None];o=o+(lu*np.array([1.01,1.,.985],'f4')-o)*k
    t=np.nan_to_num(agx(o,ev)).astype('f4');t=np.clip(t+(t-cv2.GaussianBlur(t,(0,0),1.1*K))*(.75 if K==1 else .60),0,1)
    q0=r-r0;n=min(B,H-r);t=t[q0:q0+n]
    t=np.clip(t,0,1)**.90
    out[r:r+n]=np.clip(t*255+rng.random((n,W,1)),0,255).astype('u1');mask[r:r+n]=md[q0:q0+n]
del L,S,E,A;gc.collect()
if HI==8192:os.remove('/tmp/A_%s.npy'%g)
# vides bouches : les versions reduites n'ont plus de liseres noirs
lo=cv2.resize(out,(W//2,H//2),interpolation=cv2.INTER_AREA) if HI==8192 else out
mlo=(cv2.resize(mask.astype('u1'),(lo.shape[1],lo.shape[0]),interpolation=cv2.INTER_NEAREST)>0)&(cv2.erode(cv2.resize(mask.astype('u1'),(lo.shape[1],lo.shape[0]),interpolation=cv2.INTER_AREA),np.ones((3,3),'u1'))>0)
F=fill(lo.astype('f4'),mlo);F=np.clip(F+.5,0,255).astype('u1')
if HI==8192:
    U=cv2.resize(F,(W,H),interpolation=cv2.INTER_LINEAR);out=np.where(mask[...,None],out,U)
else:out=np.where(mask[...,None],out,F)
np.save('hd_%s.npy'%g,out);import resource;print('memoire',resource.getrusage(resource.RUSAGE_SELF).ru_maxrss>>10);print(g,'fini',out.shape,out[mask].mean(),flush=True)
