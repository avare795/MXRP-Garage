import pickle,numpy as np,struct
from cmu import load,fk
A=pickle.load(open('anims.pkl','rb'));RC,PC=A['ref']
face=('Eye','Mouth','Lip','lip','Mass','Jaw','Tong','Cheek','Nose','Can','corner')
B=[b for b in RC if not any(f in b for f in face)];IX={b:i for i,b in enumerate(B)}
par=[IX[PC[b]] if PC[b] in IX else -1 for b in B]
nr=lambda M:M/np.linalg.norm(M[...,:,:1],axis=-2,keepdims=True)
RR=np.stack([nr(RC[b][:3,:3]) for b in B]);RP=np.stack([RC[b][:3,3] for b in B])
S='Bip01 '
def rb(n):
    nb,dq,_,_=A[n];J=[nb.index(b) for b in B];D=nr(dq[:,J,:3,:3])@np.swapaxes(RR,1,2)[None];return D,dq[:,nb.index(S+'Pelvis'),:3,3].copy()
def ry(a):c,s=np.cos(a),np.sin(a);return np.array([[c,-s,0],[s,c,0],[0,0,1.]])
def pos(D,pel):
    P=np.zeros(D.shape[:2]+(3,))
    for i,p in enumerate(par):P[:,i]=pel if p<0 else P[:,p]+np.einsum('fij,j->fi',D[:,p],RP[i]-RP[p])
    return P
def minrot(a,b):
    a=a/np.linalg.norm(a);b=b/np.linalg.norm(b);c=a@b;v=np.cross(a,b);K=np.array([[0,-v[2],v[1]],[v[2],0,-v[0]],[-v[1],v[0],0]]);return np.eye(3)+K+K@K/(1+c)
C=np.array([[1,0,0],[0,0,-1],[0,1,0.]]) # y haut -> z haut, face -y
def cm(num,a,b):
    J,M,dt=load('../src3/cmu-mocap/data/062/62_%02d.bvh'%num);R,P=fk(J,M);ix={j['n']:k for k,j in enumerate(J)};sel=np.arange(a,b,4)
    mp={'Pelvis':'Hips','Spine':'LowerBack','Spine1':'Spine','Spine2':'Spine1','Neck':'Neck1','Head':'Head'}
    for s,q in(('L','Left'),('R','Right')):
        mp.update({s+' Clavicle':q+'Shoulder',s+' UpperArm':q+'Arm',s+' Forearm':q+'ForeArm',s+' Hand':q+'Hand',s+' Thigh':q+'UpLeg',s+' Calf':q+'Leg',s+' Foot':q+'Foot',s+' Toe0':q+'ToeBase'})
    nxt={'UpperArm':'Forearm','Forearm':'Hand','Thigh':'Calf','Calf':'Foot'}
    D=np.zeros((len(sel),len(B),3,3))
    for i,bn in enumerate(B):
        k=bn[len(S):]
        if k in mp:
            r=np.einsum('ij,fjk,kl->fil',C,R[ix[mp[k]]][sel],C.T);A_=np.eye(3);s=k[0]
            if k[2:] in nxt or k[2:]=='Hand':
                kk=k[2:]
                if kk=='Hand':A_=hold[s]
                else:
                    src=mp[k];dst=mp[s+' '+nxt[kk]];o=np.zeros(3);t=ix[dst]
                    while t!=ix[src]:o=o+J[t]['o'];t=J[t]['p']
                    A_=minrot(RP[IX[S+s+' '+nxt[kk]]]-RP[i],C@o)
                    if kk=='Forearm':hold[s]=A_
                    if kk=='UpperArm':hold={**(locals().get('hold') or {}),s:A_}
            if k[2:]=='Clavicle':hold=locals().get('hold') or {}
            D[:,i]=r@A_
        else:D[:,i]=D[:,par[i]] # doigts : prise plus bas
    pel=(C@P[0][sel].T).T
    leg=lambda P_,i,j:np.linalg.norm(P_[:,ix[i]]-P_[:,ix[j]],axis=1).mean()
    Pa=np.stack([p[sel] for p in P],1);sc=(np.linalg.norm(RP[IX[S+'L Thigh']]-RP[IX[S+'L Calf']])+np.linalg.norm(RP[IX[S+'L Calf']]-RP[IX[S+'L Foot']]))/(leg(Pa,'LeftUpLeg','LeftLeg')+leg(Pa,'LeftLeg','LeftFoot'));pel*=sc
    grip(D);P_=pos(D,pel);f=np.minimum(P_[:,IX[S+'L Foot'],2],P_[:,IX[S+'R Foot'],2]);pel[:,2]+=RP[IX[S+'L Foot'],2]-np.percentile(f,20)
    m=len(D)//2;w=slice(m-len(D)//6,m+len(D)//6);P_=pos(D,pel);h=(P_[w,IX[S+'L Hand']]+P_[w,IX[S+'R Hand']]).mean(0)/2-P_[w,0].mean(0);a=-np.pi/2-np.arctan2(h[1],h[0]);Q=ry(a);D=Q@D;pel=(Q@pel.T).T
    pel[:,:2]-=pel[:3,:2].mean(0);return D,pel
Dg,_=rb('m_drink_idle')
def grip(D,sides='LR'):
    hr=IX[S+'R Hand'];mir=np.diag([-1,1,1.])
    for s in sides:
        h=IX[S+s+' Hand']
        for i,b in enumerate(B):
            if S+s+' Finger' in b:
                src=IX[b.replace(S+s,S+'R')];rel=Dg[300,hr].T@Dg[300,src]
                if s=='L':rel=mir@rel@mir
                D[:,i]=D[:,h]@rel
out={}
def add(k,D,p,rate=1):out[k]=(D[::rate],p[::rate],30/rate)
for k,n in dict(table='m_work_table',mid='m_work_mid',lean='m_documents_idle',read='m_documents_check',note='m_documents_note',crin='m_crouch_in',crid='m_crouch_idle',crge='m_crouch_gestic',crout='m_crouch_out',text='m_cell_phone_textmessage',phone='m_cell_phone_talk_01',drink='m_drink_drinking',think='m_gestic_thoughtful_01',wait='m_idle_waiting_01',idle1='m_idle_neutral_01',idle2='m_idle_neutral_03',idle3='m_idle_look_around_01',idle4='m_idle_scratch_head_01',idle5='m_idle_stretch_arms_01',idle6='m_idle_dust_01',talk1='m_gestic_talk_neutral_01',talk2='m_gestic_talk_relaxed_01',talk3='m_gestic_talk_neutral_02',show='m_gestic_presentation_left_01',lis1='m_gestic_listen_neutral_01',lis2='m_gestic_listen_relaxed_01',lis3='m_gestic_listen_accept_01',laugh='m_gestic_laugh_low',wave='m_wave_01',walk='m_walk_neutral_01',tl60='m_turn_left_60',tl90='m_turn_left_90',tl180='m_turn_left_180',tr60='m_turn_right_60',tr90='m_turn_right_90',tr180='m_turn_right_180').items():
    D,p=rb(n);add(k,D,p,1 if k in('walk',) or k[0]=='t' and k[1] in 'lr' else 2)
for k,(n,a,b) in dict(bolt=(25,90,1280),bolt2=(2,90,990),screw=(4,200,1250)).items():
    D,p=cm(n,a,b);add(k,D,p,2)
# accroupi au travail : jambes et bassin de la capture accroupie, bras de la capture a la cle
D,p,_=out['bolt2'];n=len(D);w=np.arange(int(n*.35),int(n*.8));Ci,pi,_=out['crid'];k=np.abs((np.arange(len(w)*2)%(2*(len(Ci)-1)))-(len(Ci)-1))
seq=np.r_[w,w[::-1]];E=Ci[k].copy();sp=IX[S+'Spine2'];tilt=np.array([[1,0,0],[0,np.cos(.35),-np.sin(.35)],[0,np.sin(.35),np.cos(.35)]])
for i,b in enumerate(B):
    if any(x in b for x in('Clavicle','UpperArm','Forearm','Hand','Finger')):E[:,i]=D[seq][:,i]
out['crwork']=(E,pi[k],15)
F=np.array([[-1,0,0],[0,0,1],[0,-1,0.]]) # Blender -> jeu, face +z
def quat(R):
    q=np.empty(R.shape[:-2]+(4,));t=np.trace(R,axis1=-2,axis2=-1)
    q[...,3]=np.sqrt(np.maximum(0,1+t))/2;q[...,0]=np.sqrt(np.maximum(0,1+R[...,0,0]-R[...,1,1]-R[...,2,2]))/2;q[...,1]=np.sqrt(np.maximum(0,1-R[...,0,0]+R[...,1,1]-R[...,2,2]))/2;q[...,2]=np.sqrt(np.maximum(0,1-R[...,0,0]-R[...,1,1]+R[...,2,2]))/2
    q[...,0]=np.copysign(q[...,0],R[...,2,1]-R[...,1,2]);q[...,1]=np.copysign(q[...,1],R[...,0,2]-R[...,2,0]);q[...,2]=np.copysign(q[...,2],R[...,1,0]-R[...,0,1]);return q/np.linalg.norm(q,axis=-1,keepdims=True)
if __name__=='__main__':
    res={};tot=0
    for k,(D,p,fps) in out.items():
        P=pos(D,p);G=(F@D@F.T);pg=(F@p.T).T;P_=np.einsum('ij,fbj->fbi',F,P);pg[:,[0,2]]-=pg[0,[0,2]];h=(P_[:,IX[S+'L Hand']]+P_[:,IX[S+'R Hand']])/2;o=P_[0,0];m=slice(len(D)//3,2*len(D)//3)
        hx=P_[-1,IX[S+'L Thigh']]-P_[-1,IX[S+'R Thigh']];hs=P_[0,IX[S+'L Thigh']]-P_[0,IX[S+'R Thigh']];yaw=np.degrees(np.arctan2(hx[2],hx[0])-np.arctan2(hs[2],hs[0]))
        res[k]=(quat(G),pg,fps,h[m].mean(0)-[o[0],0,o[2]]);tot+=len(D);f=np.minimum(P_[:,IX[S+'L Foot'],1],P_[:,IX[S+'R Foot'],1])
        print('%-7s %4d im %2d ips fin %s mains %s pied %.3f %.3f yaw %.0f'%(k,len(D),fps,pg[-1].round(2),res[k][3].round(2),f.min(),f.max(),yaw))
    print(tot,len(B));pickle.dump((B,par,RP,res),open('clips.pkl','wb'))
    from PIL import Image,ImageDraw
    ns=['bolt','bolt2','screw','crwork','walk'];im=Image.new('RGB',(1800,len(ns)*190),'white');d=ImageDraw.Draw(im)
    for r,n in enumerate(ns):
        D,p,_=out[n];P=pos(D,p)
        for c in range(12):
            f=int(c*(len(D)-1)/11);o=(c*150+75,r*190+175)
            for side in(0,1):
                q=lambda v:(o[0]+(v[1]-p[0,1] if side else v[0]-p[0,0])*90+(35 if side else -35),o[1]-v[2]*92)
                for i,b in enumerate(B):
                    if par[i]>=0:d.line([q(P[f,par[i]]),q(P[f,i])],fill=(200,30,30) if ' R ' in b else (30,30,200) if ' L ' in b else (0,0,0),width=2)
        d.text((3,r*190+2),n,fill='green')
    im.save('/tmp/st2.png')
