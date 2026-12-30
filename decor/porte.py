import numpy as np,struct,cv2,pickle
g=pickle.load(open('geo.pkl','rb'));p,n,u=g['porte'];p=p.reshape(-1,3,3);n=n.reshape(-1,3,3);u=u.reshape(-1,3,2)
A=np.load('b_porte_alb.npy').astype('f4');O=cv2.resize(np.load('b_porte_ao.npy').astype('f4'),(2048,2048),interpolation=cv2.INTER_LINEAR);m=A[...,3]>.5;ao=cv2.GaussianBlur(np.where(m,O[...,0],0),(0,0),1.5)/np.maximum(cv2.GaussianBlur(m.astype('f4'),(0,0),1.5),1e-3)
c=A[...,:3]*(.35+.65*np.clip(ao,0,1)[...,None]);k=np.ones((3,3));mm=m.copy()
for _ in range(8):
    w=cv2.filter2D(mm.astype('f4'),-1,k);s=cv2.filter2D(c*mm[...,None],-1,k);q=(~mm)&(w>0);c[q]=s[q]/w[q][:,None];mm|=q
s=np.where(c<=.0031308,c*12.92,1.055*np.clip(c,1e-6,1)**(1/2.4)-.055);cv2.imwrite('../garage/porte.jpg',(np.clip(s[::-1,:,::-1],0,1)*255).astype('u1'),[1,92])
cc=p.mean(1);pan=np.clip(np.floor(cc[:,2]/(3.1/5)),0,4);dw=cc[:,0]<-10.5;pan[dw]=np.where(cc[dw,1]<-4.36,5,6);print('fond',dw.sum());pan=np.repeat(pan,3);P=p.reshape(-1,3)[:,[0,2,1]];N=n.reshape(-1,3)[:,[0,2,1]];U=u.reshape(-1,2).copy();U[:,1]=1-U[:,1]
a=np.hstack([P,N,U,pan[:,None]]).astype('f4');q=np.round(a*np.array([2e4]*3+[1e2]*3+[4e4]*2+[1])).astype('i8');_,i,inv=np.unique(q,axis=0,return_index=True,return_inverse=True);a=a[i];print(len(a),len(inv)//3,a.min(0),a.max(0))
open('../garage/porte.bin','wb').write(struct.pack('<2i',len(a),len(inv))+a.tobytes()+inv.reshape(-1).astype('<u4').tobytes())
