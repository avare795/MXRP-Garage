import numpy as np,cv2,sys,os
def dil(a,m,n):
    a=a.copy();m=m.copy();k=np.ones((3,3),np.float32)
    for _ in range(n):
        w=cv2.filter2D(m.astype('f4'),-1,k,borderType=cv2.BORDER_CONSTANT);s=cv2.filter2D(a*m[...,None],-1,k,borderType=cv2.BORDER_CONSTANT);g=(~m)&(w>0);a[g]=s[g]/w[g][:,None];m|=g
        if m.all():break
    return a
def agx(c,ev):
    c=np.maximum(c,0)*2**ev
    M=np.array([[.842479062253094,.0784335999999992,.0792237451477643],[.0423282422610123,.878468636469772,.0791661274605434],[.0423756549057051,.0784336,.879142973793104]])
    v=np.log2(np.maximum(c@M.T,1e-10));v=np.clip((v+12.47393)/(4.026069+12.47393),0,1)
    x=v;v=15.5*x**6-40.14*x**5+31.96*x**4-6.868*x**3+.4298*x**2+.1191*x-.00232
    lum=(v@[.2126,.7152,.0722])[...,None];v=np.clip(v,0,1)**1.28;v=lum+(v-lum)*1.0 if 0 else v;l=(v@[.2126,.7152,.0722])[...,None];v=l+(v-l)*1.10
    I=np.array([[1.19687900512017,-.0980208811401368,-.0990297440797205],[-.0528968517574562,1.15190312990417,-.0989611768448433],[-.0529716355144438,-.0980434501171241,1.15107367264116]])
    return np.clip(v@I.T,0,1) # deja en espace d'affichage
ev=float(os.environ.get('EV',.8))
import pyoidn
from pyoidn.denoise import denoise
DK=dict(hdr=True,filter_type='RTLightmap')
def ld(g,k):a=np.load('b_%s_%s.npy'%(g,k)).astype('f4');return a[...,:3],a[...,3]>.5
def clean(x,m,cap):
    x=np.minimum(np.nan_to_num(x),cap);x=dil(x,m,10);return np.ascontiguousarray(x.astype('f4'))
for g in sys.argv[1:]:
    A,M=ld(g,'alb');H,W=M.shape;a=dil(A,M,8);L,m=ld(g,'lum');S,ms=ld(g,'spec')
    def guide(x,mk,cap):
        x=np.minimum(np.nan_to_num(x),cap);h,w=mk.shape;n,lab=cv2.connectedComponents(mk.astype('u1'),connectivity=8);R=np.random.default_rng(3);c=np.repeat(R.random((n,1)).astype('f4')*.8+.2,3,1);c[0]=0;v=np.repeat(R.random((n,1)).astype('f4')*1.1-.55,3,1);v[0]=0
        q=v[lab];x=np.ascontiguousarray(x.astype('f4')*mk[...,None]);al=np.ascontiguousarray(c[lab])
        d=np.array(denoise(x,albedo=al,normal=np.ascontiguousarray(q),hdr=True,filter_type='RT',clean_aux=True));return dil(d,mk,10)
    L=guide(L,m,40);S=guide(S,ms,6)
    import pickle
    from scipy.ndimage import map_coordinates
    p_,n_,u_=pickle.load(open('geo.pkl','rb'))[g];p_=p_.reshape(-1,3,3);n_=n_.reshape(-1,3,3);u_=u_.reshape(-1,3,2)
    def couture(): # aretes communes a deux morceaux de la planche de texture
        q=np.unique(np.round(p_.reshape(-1,3)*5e3).astype('i8'),axis=0,return_inverse=True)[1].reshape(-1,3);N=len(q);T=np.tile(np.arange(N),3);i0=np.repeat([0,1,2],N);i1=np.repeat([1,2,0],N);a_=q[T,i0];b_=q[T,i1];sw=a_>b_;i0,i1=np.where(sw,i1,i0),np.where(sw,i0,i1);lo=np.minimum(a_,b_).astype('i8');hi=np.maximum(a_,b_);key=lo*(q.max()+1)+hi;o_=np.argsort(key,kind='stable');k=key[o_];j=np.where((k[1:]==k[:-1])&(lo[o_][1:]!=hi[o_][1:]))[0];A_=o_[j];B_=o_[j+1]
        ua0,ua1,ub0,ub1=u_[T[A_],i0[A_]],u_[T[A_],i1[A_]],u_[T[B_],i0[B_]],u_[T[B_],i1[B_]]
        d=np.maximum(np.abs(ua0-ub0).max(1),np.abs(ua1-ub1).max(1));nd=np.minimum((n_[T[A_],i0[A_]]*n_[T[B_],i0[B_]]).sum(1),(n_[T[A_],i1[A_]]*n_[T[B_],i1[B_]]).sum(1));s_=(d>3/4096)&(nd>.9);return ua0[s_],ua1[s_],u_[T[A_]].mean(1)[s_],ub0[s_],ub1[s_],u_[T[B_]].mean(1)[s_]
    SE=couture();print(g,'coutures',len(SE[0]),flush=True)
    def egal(x,mk,R=16):
        h,w=mk.shape;lab=cv2.connectedComponents(mk.astype('u1'),connectivity=8)[1];y=x.copy();sz=np.array([w,h])
        for it in range(3):
            bl=cv2.blur(y,(3,3));C=np.zeros((h,w,3),'f4');Wt=np.zeros((h,w),'f4')
            le=np.maximum(np.linalg.norm((SE[1]-SE[0])*sz,axis=1),1)
            for k in range(1,64,2):
                # un point tous les 1,5 pixels environ
                nk=np.clip((le/1.5).astype(int),1,32);on=(k//2)<nk;t=((k//2+.5)/nk)[:,None]
                P0=(SE[0]*(1-t)+SE[1]*t);P1=(SE[3]*(1-t)+SE[4]*t);ins=lambda P,c:P*sz+(c-P)*sz/np.maximum(np.linalg.norm((c-P)*sz,axis=1,keepdims=True),1e-6)*np.minimum(1.3,np.linalg.norm((c-P)*sz,axis=1,keepdims=True))
                a_=ins(P0,SE[2])[on]-.5;b_=ins(P1,SE[5])[on]-.5
                if not len(a_):break
                sa=np.stack([map_coordinates(bl[...,c],[a_[:,1],a_[:,0]],order=1,mode='nearest') for c in range(3)],1);sb=np.stack([map_coordinates(bl[...,c],[b_[:,1],b_[:,0]],order=1,mode='nearest') for c in range(3)],1);dl=(sb-sa)/2
                for q_,v_ in((a_,dl),(b_,-dl)):
                    xi=np.clip(np.round(q_[:,0]).astype(int),0,w-1);yi=np.clip(np.round(q_[:,1]).astype(int),0,h-1);np.add.at(C,(yi,xi),v_);np.add.at(Wt,(yi,xi),1)
            on=Wt>0;C[on]/=Wt[on][:,None];ds,li=cv2.distanceTransformWithLabels((~on).astype('u1'),cv2.DIST_L2,5,labelType=cv2.DIST_LABEL_PIXEL)
            ix=np.zeros(li.max()+1,'i8');ix[li[on]]=np.flatnonzero(on);near=ix[li];cor=C.reshape(-1,3)[near];same_=(lab.reshape(-1)[near]==lab)&mk;r_=R/(1+it);fa=np.where(same_,np.exp(-(ds/r_)**2),0)[...,None].astype('f4');cor=cor*fa
            y=np.maximum(y+cor,0)
        return dil(np.where(mk[...,None],y,0),mk,10)
    L=egal(L,m,16*m.shape[0]//2048);S=egal(S,ms,10*ms.shape[0]//1024)
    f=lambda x:np.maximum(cv2.resize(x,(W,H),interpolation=cv2.INTER_CUBIC),0)
    o=(f(L)*a+f(S)*.8)*np.array([1.05,1.0,.94],'f4')
    if os.path.exists('b_%s_emi.npy'%g):
        E,me=ld(g,'emi');E=cv2.resize(dil(E,me,4),(W,H),interpolation=cv2.INTER_LINEAR);o=o+E*(E.max(2,keepdims=True)>.02)
    if g=='coque':
        sat=a.max(2)-a.min(2);k=((sat<.05)&(a.min(2)>.35)).astype('f4')[...,None]*.8;lu=(o@[.2126,.7152,.0722])[...,None];o=o+(lu*[1.01,1.,.985]-o)*k
    o=o.astype('f4');t=np.concatenate([np.nan_to_num(agx(o[r:r+256],ev)).astype('f4') for r in range(0,H,256)]);del o;t=np.clip(t+(t-cv2.GaussianBlur(t,(0,0),1.1))*.75,0,1);rng=np.random.default_rng(1);cv2.imwrite(os.environ.get('OUTT','tex_')+'%s.png'%g,np.clip(t[::-1,:,::-1]*255+rng.random((H,W,1)),0,255).astype('u1'),[cv2.IMWRITE_PNG_COMPRESSION,3]);print(g,t[M].mean(),flush=True)
