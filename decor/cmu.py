# CMU BVH -> positions
import numpy as np,glob,sys
from PIL import Image,ImageDraw
def load(fn):
    L=open(fn).read().split('\n');J=[];st=[];i=0;ch=0
    while 'MOTION' not in L[i]:
        w=L[i].split()
        if w and w[0] in('ROOT','JOINT'):J.append(dict(n=w[1],p=st[-1] if st else -1));cur=len(J)-1
        elif w and w[0]=='End':J.append(dict(n='End',p=st[-1],c=[],ci=0));cur=len(J)-1
        elif w and w[0]=='{':st.append(cur)
        elif w and w[0]=='}':st.pop()
        elif w and w[0]=='OFFSET':J[cur]['o']=np.array(list(map(float,w[1:])))
        elif w and w[0]=='CHANNELS':J[cur]['c']=w[2:];J[cur]['ci']=ch;ch+=int(w[1])
        i+=1
    M=np.array([list(map(float,l.split())) for l in L[i+3:] if l.strip()]);return J,M,float(L[i+2].split()[-1])
def fk(J,M):
    F=len(M);R=[];P=[]
    for j in J:
        r=np.tile(np.eye(3),(F,1,1));t=np.tile(j['o'],(F,1))
        for k,c in enumerate(j['c']):
            v=M[:,j['ci']+k]
            if 'position' in c:t=t.copy();t[:,'XYZ'.index(c[0])]=v+ (0)
            else:
                a=np.radians(v);C,S=np.cos(a),np.sin(a);q=np.zeros((F,3,3));x='XYZ'.index(c[0]);y,z=(x+1)%3,(x+2)%3;q[:,x,x]=1;q[:,y,y]=C;q[:,z,z]=C;q[:,y,z]=-S;q[:,z,y]=S;r=r@q
        if j['p']<0:R.append(r);P.append(t)
        else:R.append(R[j['p']]@r);P.append(P[j['p']]+np.einsum('fij,fj->fi',R[j['p']],t))
    return R,P
if __name__=='__main__':
    fs=sorted(glob.glob('../src3/cmu-mocap/data/062/*.bvh'));W=12;im=Image.new('RGB',(W*150,len(fs)*170),'white');d=ImageDraw.Draw(im)
    for r,fn in enumerate(fs):
        J,M,dt=load(fn);R,P=fk(J,M);h=max(p[0,1] for p in P)-min(p[0,1] for p in P);s=150/h*.95;d.text((3,r*170),fn[-9:-4]+' %d im %.0f ips'%(len(M),1/dt),fill='green')
        for c in range(W):
            f=int(c*(len(M)-1)/(W-1));o=(c*150+75,r*170+165);b=P[0][f];gy=0
            for side in(0,1):
                q=lambda p:(o[0]+((p[f]-b)[2 if side else 0])*s+(33 if side else -33),o[1]-(p[f][1])*s)
                for k,j in enumerate(J):
                    if j['p']>=0:d.line([q(P[j['p']]),q(P[k])],fill=(200,30,30) if 'Right' in J[j['p']]['n'] else (30,30,200) if 'Left' in J[j['p']]['n'] else (0,0,0),width=2)
    im.save('/tmp/cmu.png')
