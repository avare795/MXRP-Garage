import pickle,numpy as np,struct,zlib,io,glob,cv2
from PIL import Image
exec(open('clips.py').read().split("if __name__")[0].split("out={}\ndef add")[0]) if 0 else None
B,par,RP0,clips=pickle.load(open('clips.pkl','rb'));IX={b:i for i,b in enumerate(B)};CH=pickle.load(open('chars.pkl','rb'))
G=lambda p:np.stack([-p[...,0],p[...,2],-p[...,1]],-1)
NM={'Construction_Male_02':('Marc','veste de travail',1),'Construction_Male_03':('Malik','combinaison',1),'Construction_Male_04':('Hugo','salopette',1),'Construction_Male_05':('Bruno','combinaison',1),'Construction_Male_06':('Nico','combinaison ouverte',1),'Male_Adult_17':('Yanis','sweat zippé, casquette',0),'Male_Adult_09':('Kenji','t-shirt, jean',0),'Male_Adult_11':('Lucas','chemise, jean',0),'Delivery_Male_01':('Sam','chemise à carreaux, bonnet',0),'Wood_Male_01':('Tony','chemise en jean, casquette',0),'Male_Adult_06':('Enzo','haut long, jean',0),'Male_Adult_14':('Paul','chemise, chino',0),'Business_Male_06':('Karim','chemise de manager',0),'Female_Adult_08':('Léa','t-shirt, jean',0),'Female_Adult_13':('Emma','gilet, jean',0)}
NM={k:(v[0],v[1],v[2],0) for k,v in NM.items()};DON=[('Male_Adult_17',('VesteH','veste du team',0,1)),('Female_Adult_04',('VesteF','veste du team',0,1))]
ALL=list(NM.items())+DON;HAND={}
def jpg(a,q=88):b=io.BytesIO();Image.fromarray(a).save(b,'JPEG',quality=q,subsampling=0);return b.getvalue()
def png(a):b=io.BytesIO();Image.fromarray(a).save(b,'PNG');return b.getvalue()
out=[b'CRW2',struct.pack('<iii',len(B),len(clips),len(ALL))]
for i,b in enumerate(B):out.append(b.encode().ljust(24,b'\0')+struct.pack('<i',par[i]))
for k,(q,p,fps,h) in clips.items():
    for f in range(1,len(q)):
        s=np.sign((q[f]*q[f-1]).sum(-1));s[s==0]=1;q[f]*=s[:,None]
    out.append(k.encode().ljust(12,b'\0')+struct.pack('<if3f',len(q),fps,*h)+p.astype('<f4').tobytes()+np.round(q*32767).astype('<i2').tobytes())
sheet=[]
for n,(nm,desc,mec,don) in ALL:
    c=CH[n];rest=np.stack([c['rest'][b][:3,3] for b in B]);par_=c['par']
    def to(b):
        while b not in IX:b=par_[b]
        return IX[b]
    W=np.zeros((len(c['v']),len(B)))
    for i,l in enumerate(c['W']):
        for b,w in l:W[i,to(b)]+=w
    W/=np.maximum(W.sum(1,keepdims=True),1e-9);o4=np.argsort(-W,1)[:,:4];w4=np.take_along_axis(W,o4,1);w4/=w4.sum(1,keepdims=True)
    parts=[];S='Bip01 '
    g=lambda ks:W[:,[i for i,b in enumerate(B) if any(k in b for k in ks)]].sum(1)
    hand=g(['Hand','Finger']);leg=g(['Pelvis','Thigh','Calf']);foot=g(['Foot','Toe']);headw=g(['Head','Neck'])
    for m,mn in enumerate(c['mats']):
        kind='body' if 'body' in mn else 'head' if 'head' in mn else 'opacity' if 'opacity' in mn else None
        if not kind:continue
        t=c['tri'][c['mi']==m]
        if not len(t):continue
        key={};idx=[]
        P=c['v'][c['lv'][t.ravel()]];uvs=c['uv'][t.ravel()];ns=c['n'][t.ravel()]
        for a in range(len(t)*3):
            k=(int(c['lv'][t.ravel()[a]]),)+tuple(np.round(uvs[a],5))+tuple(np.round(ns[a],2));idx.append(key.setdefault(k,len(key)))
        inv=np.zeros(len(key),int);inv[np.array(idx)]=np.arange(len(idx));vi=c['lv'][t.ravel()][inv]
        uv=uvs[inv].copy();uv[:,1]=1-uv[:,1];parts.append([kind,G(P[inv]),G(ns[inv]),uv,o4[vi],w4[vi],np.array(idx)])
        if kind=='body':body=(t,len(parts)-1)
    pref=[m for m in c['mats'] if 'body' in m][0].split('_')[0];T=c['tex']
    col=np.array(Image.open(T+pref+'_body_color.tga').convert('RGB'));nrm=np.array(Image.open(T+pref+'_body_normal.tga').convert('RGB').resize((2048,2048),Image.LANCZOS));hc=np.array(Image.open(T+pref+'_head_color.tga').convert('RGB').resize((2048,2048),Image.LANCZOS));hn=np.array(Image.open(T+pref+'_head_normal.tga').convert('RGB').resize((2048,2048),Image.LANCZOS))
    # masques haut / bas dans l'espace de la texture du corps
    mk=np.zeros((1024,1024,3),np.uint8);t=body[0]
    from scipy.sparse.csgraph import connected_components
    from scipy.sparse import coo_matrix
    uk={};ids=np.array([[uk.setdefault((int(c['lv'][l]),round(float(c['uv'][l][0]),4),round(float(c['uv'][l][1]),4)),len(uk)) for l in tri] for tri in t])
    _,cc=connected_components(coo_matrix((np.ones(len(ids)*2),(np.r_[ids[:,0],ids[:,0]],np.r_[ids[:,1],ids[:,2]])),shape=(len(uk),)*2),directed=False);isl=cc[ids[:,0]]
    cls=np.full(len(t),-1)
    for f,tri in enumerate(t):
        v=c['lv'][tri]
        if hand[v].mean()>.35 or headw[v].mean()>.6 or foot[v].mean()>.5 or c['v'][v][:,2].mean()<.085:continue
        cls[f]=1 if leg[v].mean()>.5 and c['v'][v][:,2].mean()<.95 else 0
    for i in np.unique(isl):
        m_=(isl==i)&(cls>=0)
        if m_.any():cls[m_]=np.bincount(cls[m_]).argmax()
    for f,tri in enumerate(t):
        k=cls[f]
        if k<0:continue
        q=c['uv'][tri]%1.0;q=np.stack([q[:,0]*1024,(1-q[:,1])*1024],1);L=[0,0,0];L[k]=255;cv2.fillPoly(mk,[np.round(q*16).astype(np.int32)],L,shift=4);cv2.polylines(mk,[np.round(q).astype(np.int32)],True,L,3)
    small=cv2.resize(col,(1024,1024),interpolation=cv2.INTER_AREA);hsv=cv2.cvtColor(small,cv2.COLOR_RGB2HSV).astype(int);ycc=cv2.cvtColor(small,cv2.COLOR_RGB2YCrCb).astype(int)
    if mec: # seulement le tissu bleu
        blue=(hsv[:,:,0]>95)&(hsv[:,:,0]<130)&(hsv[:,:,1]>70);both=blue;b2=cv2.GaussianBlur((both*255).astype(np.uint8),(0,0),1.2);mk[:]=0;mk[:,:,0]=b2
    else:
        skin=(ycc[:,:,1]>143)&(ycc[:,:,1]<180)&(ycc[:,:,2]>85)&(ycc[:,:,2]<125)
        if n in('Male_Adult_09','Male_Adult_11','Female_Adult_08','Female_Adult_13','Male_Adult_06'):
            sk=cv2.morphologyEx((skin*255).astype(np.uint8),cv2.MORPH_OPEN,np.ones((5,5)));sk=cv2.morphologyEx(sk,cv2.MORPH_CLOSE,np.ones((15,15)))
            if n!='Male_Adult_06':mk[:,:,0][sk>0]=0
        for k in(0,1):mk[:,:,k]=cv2.GaussianBlur(mk[:,:,k],(0,0),1)
    hp=np.zeros((1024,1024),np.uint8)
    for tri in body[0]:
        v=c['lv'][tri]
        if hand[v].mean()>.6:q=c['uv'][tri]%1.0;q=np.stack([q[:,0]*1024,(1-q[:,1])*1024],1);cv2.fillPoly(hp,[np.round(q*16).astype(np.int32)],255,shift=4)
    HAND[nm]=np.median(small[hp>0].astype(float),0)
    if don: # veste aux couleurs du team, peau reperee pour s'accorder a chaque visage
        for tri in body[0]:
            v=c['lv'][tri]
            if hand[v].mean()>.35:q=c['uv'][tri]%1.0;q=np.stack([q[:,0]*1024,(1-q[:,1])*1024],1);cv2.fillPoly(hp,[np.round(q*16).astype(np.int32)],255,shift=4);cv2.polylines(hp,[np.round(q).astype(np.int32)],True,255,3)
        d_=np.linalg.norm(small.astype(float)-HAND[nm],axis=2);hp[d_>120]=0;mk[:,:,2]=cv2.GaussianBlur(hp,(0,0),1.2)
        up=cv2.resize(mk[:,:,0],(col.shape[1],col.shape[0]),interpolation=cv2.INTER_CUBIC)[...,None]/255.;h2=cv2.cvtColor(col,cv2.COLOR_RGB2HSV).astype(int);lum=(col@np.array([.3,.59,.11]))[...,None];new=col.astype(float)
        def tint(m_,rgb,lo=.35,hi=2.2):
            med=np.median(lum[m_]);new[m_]=(np.array(rgb)*np.clip(lum/med,lo,hi))[m_]
        if nm=='VesteH':
            on=up[...,0]>.4;blue=on&(h2[...,0]>95)&(h2[...,0]<130)&(h2[...,1]>80)&(h2[...,2]>60);blk=on&~blue&(h2[...,2]<=80);wht=on&~blue&~blk
            tint(blue,(30,31,36));tint(wht,(52,54,60),.6,1.35);tint(blk,(150,18,22),.55,1.8)
        else:tint(up[...,0]>.4,(33,34,39))
        new=cv2.GaussianBlur(new.astype(np.float32),(0,0),.7);col=np.clip(col*(1-up)+new*up,0,255).astype(np.uint8);
        ins=(up[...,0]>.6);_,lb=cv2.distanceTransformWithLabels((~ins).astype(np.uint8),cv2.DIST_L2,5,labelType=cv2.DIST_LABEL_PIXEL);dd=cv2.distanceTransform((~ins).astype(np.uint8),cv2.DIST_L2,5);iy,ix=np.nonzero(ins);tab=np.zeros((lb.max()+1,3),np.uint8);tab[lb[iy,ix]]=col[iy,ix]
        full=cv2.resize(mk,(col.shape[1],col.shape[0]));near=(dd>0)&(dd<40)&(full[...,1]<60)&(full[...,2]<60);col=col.copy();col[near]=tab[lb[near]]
        small=cv2.resize(col,(1024,1024),interpolation=cv2.INTER_AREA)
    mean=[]
    for k in(0,1):
        s_=mk[:,:,k]>200;mean+=[float(np.median((small@np.array([.3,.59,.11]))[s_])) if s_.any() else 0]
    tex=[jpg(col,90),jpg(nrm,84),jpg(hc,91),jpg(hn,84),jpg(mk,85)]
    op=glob.glob(T+pref+'_opacity_color.tga')
    if op and any(p[0]=='opacity' for p in parts):
        a=np.array(Image.open(op[0]).convert('RGBA').resize((1024,1024),Image.LANCZOS));tex.append(png(a))
    # transferts du logo
    bt=[f for f in body[0]]
    def decal(box,back):
        x0,x1,y0,y1=box;tv=c['lv'][np.array(bt)];P=c['v'];cn=c['n'][np.array(bt)].mean(1);cen=P[tv].mean(1)
        ok=[]
        for f,(v,nn) in enumerate(zip(tv,cn)):
            if (nn[1]>.25 if back else nn[1]<-.25) and hand[v].mean()<.1 and g(['UpperArm','Forearm'])[v].mean()<.5:
                q=P[v]
                if q[:,0].max()>x0 and q[:,0].min()<x1 and q[:,2].max()>y0 and q[:,2].min()<y1:ok.append(f)
        if not ok:return
        L=np.array(bt)[ok].ravel();v=c['lv'][L];p=P[v]+c['n'][L]*.0025;u=(p[:,0]-x0)/(x1-x0);u=1-u if back else u
        uv=np.stack([u,1-(p[:,2]-y0)/(y1-y0)],1);parts.append(['dos' if back else 'poitrine',G(p),G(c['n'][L]),uv,o4[v],w4[v],np.arange(len(L))])
    zs=rest[IX[S+'Spine2'],2]
    if don or(mec and n!='Construction_Male_04'):decal((-.145,.145,zs-.075,zs+.086),True) # dos : ouvriers et veste du team
    if n=='Construction_Male_04':decal((-.07,.07,zs-.05,zs+.028),False) # salopette : bavette
    elif don or mec or nm=='Karim':decal((.040,.122,zs+.020,zs+.0655),False) # poitrine
    hdr=nm.encode().ljust(24,b'\0')+desc.encode().ljust(48,b'\0')+struct.pack('<iffii',mec|(don<<1),*mean,len(parts),len(tex))+b'@@JOIN%s@@'%nm.encode().ljust(12,b'\0')+G(rest).astype('<f4').tobytes()
    out.append(hdr)
    for k,p,nn,uv,b,w,i in parts:
        out.append(k.encode().ljust(12,b'\0')+struct.pack('<ii',len(p),len(i))+p.astype('<f4').tobytes()+np.round(np.clip(np.nan_to_num(nn),-1,1)*32767).astype('<i2').tobytes()+uv.astype('<f4').tobytes()+b.astype('u1').tobytes()+np.round(w*255).astype('u1').tobytes()+i.astype('<u2').tobytes())
    for x in tex:out.append(struct.pack('<i',len(x))+x)
    print(n,nm,[ (p[0],len(p[1]),len(p[6])//3) for p in parts],[len(x)//1024 for x in tex],np.round(mean),flush=True)
    sheet.append(np.hstack([cv2.resize(col,(256,256),interpolation=cv2.INTER_AREA),cv2.resize(mk,(256,256))]))
raw=b''.join(out)
import re
def fix(m):
    nm=m.group(1).rstrip(b'\0').decode();k={'Léa':1,'Emma':1}.get(nm,0);civ=[v[0] for v in NM.values() if not v[2] and v[0]!='Karim'];d=len(NM)+k if nm in civ else -1
    g=HAND[nm]/HAND[DON[k][1][0]];print(nm,d,g.round(2));return struct.pack('<i3f',d,*g)
raw=re.sub(rb'@@JOIN(.{12})@@',fix,raw,flags=re.S);open('equipe.dat','wb').write(raw);print(len(raw)/1e6)
r=[np.hstack(sheet[i:i+4]+[np.zeros_like(sheet[0])]*(4-len(sheet[i:i+4]))) for i in range(0,len(sheet),4)];Image.fromarray(np.vstack(r)).save('/tmp/mk.jpg');Image.fromarray(np.vstack(sheet[-2:])).resize((1536,1536)).save('/tmp/don.jpg')
