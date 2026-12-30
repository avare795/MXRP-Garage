import numpy as np,struct,zlib,hashlib,pickle,sys
from PIL import Image
geo=pickle.load(open('geo.pkl','rb'));q_=geo['bureau'][0].reshape(-1,3,3);c_=q_.mean(1)
for s_ in(-1,1):
    k_=(abs(q_[:,:,0]-(-5.72+.262))<.047).all(1)&(abs(q_[:,:,1]-(-5.56+s_*.118))<.022).all(1)&(abs(q_[:,:,2]-.535)<.045).all(1);print('platine',k_.sum());q_[k_]-=np.array([0,s_*.05,.16])
geo['bureau']=(q_.reshape(geo['bureau'][0].shape),)+tuple(geo['bureau'][1:]);order=['sol','coque','meuble','meuble2','meuble3','objets','bureau','vestiaire','dehors']
p_,n_,u_=geo['objets'];q_=p_.reshape(-1,3,3).mean(1);k_=np.zeros(len(q_),bool) # support retire : le plugin affiche celui du jeu
for c_ in(-3,-6,-9):k_|=(np.abs(q_[:,0]-c_)<.42)&(np.abs(q_[:,1])<.42)&(q_[:,2]<.55)
print('supports',k_.sum());geo['objets']=(p_.reshape(-1,3,3)[~k_],n_.reshape(-1,3,3)[~k_],u_.reshape(-1,3,2)[~k_])
g_=17;xs=np.linspace(-11,5,g_+1);ys=np.linspace(-6,3.2,g_+1);T=[]
for i in range(g_):
    for j in range(g_):a,b,c,d=(xs[i],ys[j],0),(xs[i+1],ys[j],0),(xs[i+1],ys[j+1],0),(xs[i],ys[j+1],0);T+=[[a,b,c],[a,c,d]]
T=np.array(T,'f4');geo['sol']=(T,np.tile(np.array([0,0,1],'f4'),(len(T),3,1)),np.stack([(T[...,0]+11)/16,(T[...,1]+6)/9.2],-1).astype('f4'))
tail=open('/mnt/user-data/uploads/Codex/2026-12-27/je/work/stand16.map','rb').read()[-248:]
V=[];F=[];FM=[];nv=0
for m,g in enumerate(order):
    p,n,u=geo[g];p=p.reshape(-1,3)[:,[0,2,1]];n=n.reshape(-1,3)[:,[0,2,1]];u=u.reshape(-1,2)
    a=np.hstack([p,n,u]).astype('f4');k=np.round(a*np.array([2e4]*3+[2e2]*3+[2e5]*2)).astype('i8');_,i,inv=np.unique(k,axis=0,return_index=True,return_inverse=True)
    V.append(a[i]);f=inv.reshape(-1,3);ok=(f[:,0]!=f[:,1])&(f[:,1]!=f[:,2])&(f[:,0]!=f[:,2]);f=f[ok];F.append(f+nv);FM.append(np.full(len(f),m));nv+=len(i)
V=np.concatenate(V);F=np.concatenate(F);FM=np.concatenate(FM);C=V[F][:,:,:3].mean(1);print('sommets',len(V),'faces',len(F))
rg=np.random.default_rng(5);nodes=[];of=[];cnt=0
# subdivision du sol pour que chaque zone ait ses objets
def build(ix):
    global cnt
    me=len(nodes);nodes.append(None);P=V[F[ix]][:,:,:3].reshape(-1,3);bb=(*P.min(0),*P.max(0))
    if len(ix)<=2600:
        ix=ix[np.argsort(FM[ix],kind='stable')];subs=[];st=cnt
        for m in np.unique(FM[ix]):
            q=ix[FM[ix]==m];subs.append((0,int(m),cnt,len(q),int(F[q].min()),int(F[q].max()-F[q].min()+1)));of.append(q);cnt+=len(q)
        nodes[me]=(bb,(0,0,len(ix),st,len(subs)),subs);return me+1
    ax=np.argmax(C[ix].max(0)-C[ix].min(0));o=ix[np.argsort(C[ix][:,ax],kind='stable')];h=int(len(o)*(.42+.16*rg.random()));a=build(o[:h]);b=build(o[h:]);nodes[me]=(bb,(a,b,0,0,0),[]);return me+1
nodes.append(None);fl=np.where(FM==0)[0];rest=np.where(FM!=0)[0]
old=build(fl);r2=build(rest);P=V[F].reshape(-1,V.shape[1])[:,:3];nodes[0]=((*P.min(0),*P.max(0)),(old,r2,0,0,0),[]);F2=F[np.concatenate(of)]
# sommets reordonnes selon l'usage, pour des plages courtes
perm=np.full(len(V),-1);seq=F2.ravel();_,first=np.unique(seq,return_index=True);o=seq[np.sort(first)];perm[o]=np.arange(len(o));V=V[o];F2=perm[F2]
out=[b'MAP\0',struct.pack('<i',len(order))]
for m in range(len(order)):out.append(struct.pack('<i6f4f3i',2,1,1,1,1,1,1,0,0,0,0,m+1,0,0))
n=len(V);N=V[:,3:6]/np.maximum(np.linalg.norm(V[:,3:6],axis=1,keepdims=True),1e-9);T=np.cross(N,np.where(np.abs(N[:,1:2])<.9,[[0,1,0]],[[1,0,0]]));T/=np.linalg.norm(T,axis=1,keepdims=True)
out+=[struct.pack('<i',n),V[:,:3].astype('f4').tobytes()]+[V[:,6:8].astype('f4').tobytes()]*3+[np.ones((n,4),'f4').tobytes(),N.astype('f4').tobytes(),np.hstack([T,np.ones((n,1))]).astype('f4').tobytes(),struct.pack('<i',len(F2)),F2.astype('i4').tobytes(),struct.pack('<i',len(nodes))]
counts=set()
for bb,h,subs in nodes:
    out.append(struct.pack('<6f5i',*bb,*h))
    for s in subs:
        v=F2[s[2]:s[2]+s[3]];s=(s[0],s[1],s[2],s[3],int(v.min()),int(v.max()-v.min()+1));out.append(struct.pack('<6i',*s));counts.add(s[3]*3)
out.append(struct.pack('<i',len(order)))
for g in order:
    im=Image.open('tex_%s.png'%g if g!='dehors' else 'champ.png').convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM);im=im if g=='dehors' else im.point([min(255,round(255*(i/255)**.90)) for i in range(256)]*3+list(range(256)));raw=im.tobytes();c=zlib.compressobj(9,zlib.DEFLATED,-15);z=c.compress(raw)+c.flush()+b'\0'*8
    out.append(('nolighting_'+g+'.tga').encode().ljust(100,b'\0')+struct.pack('<3i',0,*im.size)+hashlib.md5(raw).digest()+struct.pack('<4i',0,len(z),0,0)+z);print(g,im.size,len(z)//1024)
out.append(tail);b=b''.join(out);open('bg.map','wb').write(b);print('sol',[s for n in nodes for s in n[2] if s[1]==0],sum(s[3]*3==1734 for n in nodes for s in n[2]));k=sorted(c for c in counts if c>=100);open('counts.inc','w').write(','.join(map(str,k)));print(len(b)/1e6,'noeuds',len(nodes),'comptes',len(k))
