# ambiances.dat : pour chaque ambiance et chaque partie, image du rapport (ambiance / plein jour), divisee par deux
import numpy as np,cv2,sys,os,struct,io,gc
from PIL import Image;Image.MAX_IMAGE_PIXELS=None
src=open('../g8/finish4.py').read();ns={};exec(src[:src.index("ev=float(")],ns);agx=ns['agx']
f6=open('../g9/fin6.py').read();e6=dict(np=np,cv2=cv2,os=os,gc=gc);exec("from pyoidn.denoise import denoise\n"+f6[f6.index("def fill("):f6.index("def ld(")]+f6[f6.index("def calme("):f6.index("def propre(")],e6);fill,coeur,calme,denoise=e6['fill'],e6['coeur'],e6['calme'],e6['denoise']
s0=src[src.index('    import pickle\n'):src.index('    L=egal(L,m')];code='def prep(g,np=np):\n'+s0+'    return egal\n';e2=dict(np=np,cv2=cv2,dil=ns['dil'],os=os);import pickle;e2['pickle']=pickle;exec(code,e2)
N=1024
def area(x,w):return cv2.resize(x,(w,w),interpolation=cv2.INTER_AREA) if x.shape[0]!=w else x
def load(f,cap):
    a=np.load(f).astype('f4');x=np.nan_to_num(a[...,:3]);m=a[...,3]>.5;return x,m
def net(x,m,cap):
    mk=coeur(m);x=calme(x,cap)*mk[...,None];n,lab=cv2.connectedComponents(mk.astype('u1'),connectivity=4);R=np.random.default_rng(3);c=np.repeat(R.random((n,1)).astype('f4')*.8+.2,3,1);c[0]=0;q=np.repeat(R.random((n,1)).astype('f4')*1.1-.55,3,1);q[0]=0
    d=np.array(denoise(np.ascontiguousarray(x),albedo=np.ascontiguousarray(c[lab]),normal=np.ascontiguousarray(q[lab]),hdr=True,filter_type='RT',clean_aux=True));return fill(np.maximum(d,0),mk)
def jour(g,k):
    f='d_%s_%s.npy'%(g,k) if g=='sol' else '../g9/h_%s_%s.npy'%(g,k);x,m=load(f,40);w=m.astype('f4')
    if x.shape[0]!=N:X=area(x*w[...,None],N);W=area(w,N);x=X/np.maximum(W,1e-3)[...,None];m=W>.5
    return x,m
EV=float(os.environ.get('EV',.8));KS=float(os.environ.get('KS',1.0))
SOL=np.array([3.6,1.88,.82],'f4')
MO={'soir':(np.array([1.10,.64,.40],'f4'),KS),'nuit':(np.zeros(3,'f4'),0),'pluie':(np.array([.44,.48,.54],'f4'),0)}
NEON={'soir':.86,'nuit':.80,'pluie':.95}
ID={'soir':2,'nuit':3,'pluie':4}
out=[]
G=[a for a in sys.argv[2:]]
for g in G:
    eg=None
    if g!='sol':
        d0=os.getcwd();os.chdir('../g9')
        try:eg=e2['prep'](g)
        except Exception as x:print('egal',repr(x)[:200])
        os.chdir(d0)
    eq=lambda x,mm,r:x if eg is None else fill(eg(x,mm,r),mm)
    Ld,m=jour(g,'lum');Ld=eq(net(Ld,m,40),m,8);Ln,mn=load('n_%s_lum.npy'%g,40);Ln=eq(net(Ln,mn,40),mn,8)
    try:Sd,ms=jour(g,'spec');Sd=net(Sd,ms,6);Sn,ms=load('n_%s_spec.npy'%g,6);Sn=net(Sn,ms,6)
    except FileNotFoundError as x:print('sans reflets',x);Sd=Sn=np.zeros_like(Ld)
    a,ma=load('d_sol_alb.npy' if g=='sol' else '../g8/b_%s_alb.npy'%g,1);w=ma.astype('f4');A=area(a*w[...,None],N)/np.maximum(area(w,N),1e-3)[...,None];A=fill(A,area(w,N)>.5);del a
    E=np.zeros_like(A)
    if g!='sol' and os.path.exists('../g8/b_%s_emi.npy'%g):
        e,me=load('../g8/b_%s_emi.npy'%g,99);E=area(e,N)
    S=None
    if os.path.exists('s_%s.npy'%g):S,msn=load('s_%s.npy'%g,20);S=eq(net(S,msn,20),msn,8)
    # le calcul de nuit ne peut pas etre plus clair que celui de jour : on aligne les niveaux
    X=np.maximum(Ld-Ln,0);XS=np.maximum(Sd-Sn,0);k=np.median((Ld/np.maximum(Ln,1e-4))[m].reshape(-1));print(g,'jour/nuit median %.3f'%k,'L jour %.3f'%np.median(Ld[m]),'ext %.3f'%np.mean(X[m]),'soleil max %.3f'%(S.max() if S is not None else 0),flush=True)
    def tone(L,Sp):
        o=(L*A+Sp*.8)*np.array([1.05,1,.94],'f4');o=o+E*(E.max(2,keepdims=True)>.02)
        if g=='coque':
            sat=A.max(2)-A.min(2);q=((sat<.05)&(A.min(2)>.35)).astype('f4')[...,None]*.8;lu=(o@np.array([.2126,.7152,.0722],'f4'))[...,None];tq=lu*np.array([1.01,1.,.985],'f4');lj=((Ld*A+Sd*.8)@np.array([.2126,.7152,.0722],'f4'))[...,None]
        return np.clip(np.nan_to_num(agx(o,EV)).astype('f4'),0,1)**.90
    T0=tone(Ld,Sd)
    for n,(c,ks) in MO.items():
        L=np.minimum(Ln,Ld)*NEON[n]+X*c;Sp=np.minimum(Sn,Sd)*NEON[n]+XS*c
        if ks and S is not None:L=L+S*SOL*ks
        r=(tone(L,Sp)+.004)/(T0+.004);r=np.clip(r,0,2);r=cv2.GaussianBlur(r,(0,0),.7)
        im=np.clip(r/2*255+.5,0,255).astype('u1');b=io.BytesIO();Image.fromarray(im).save(b,'JPEG',quality=94,subsampling=0);out.append((ID[n],g,b.getvalue()));print('  ',n,'moyen %.3f %.3f %.3f'%tuple(r[m].mean(0)),len(b.getvalue())>>10,'Ko',flush=True)
        if os.environ.get('VOIR'):cv2.imwrite('voir_%s_%s.png'%(g,n),im[:,:,::-1])
    gc.collect()
for n in ID:
    f='champ_%s.png'%n
    if os.path.exists(f):
        a=np.array(Image.open(f).convert('RGB'))[::-1];b=io.BytesIO();Image.fromarray(np.ascontiguousarray(a)).save(b,'JPEG',quality=93,subsampling=0);out.append((ID[n],'dehors',b.getvalue()));print('dehors',n,len(b.getvalue())>>10)
at=8+sum(4+24+8+4 for _ in out);H=[b'MXMO',struct.pack('<i',len(out))]
for i,g,b in out:H.append(struct.pack('<i',i)+g.encode().ljust(24,b'\0')+struct.pack('<QI',at,len(b)));at+=len(b)
open(sys.argv[1],'wb').write(b''.join(H)+b''.join(b for _,_,b in out));print(sys.argv[1],at/1e6,'Mo')
