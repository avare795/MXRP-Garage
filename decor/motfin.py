import numpy as np,struct,cv2
z=np.load('/tmp/mot.npz');A,O=z['A'],z['O'];m=A[...,3]>.5;ao=cv2.GaussianBlur(np.where(m,O[...,0],0).astype('f4'),(0,0),1.0)/np.maximum(cv2.GaussianBlur(m.astype('f4'),(0,0),1.0),1e-3)
c=A[...,:3]*(.16+.84*ao[...,None]**1.15);k=np.ones((3,3));mm=m.copy()
for _ in range(8):
    w=cv2.filter2D(mm.astype('f4'),-1,k);s=cv2.filter2D(c*mm[...,None],-1,k);g=(~mm)&(w>0);c[g]=s[g]/w[g][:,None];mm|=g
s=np.where(c<=.0031308,c*12.92,1.055*np.clip(c,1e-6,1)**(1/2.4)-.055);cv2.imwrite('../garage/moteur.jpg',(np.clip(s[::-1,:,::-1],0,1)*255).astype('u1'),[1,93])
p=z['p'][:,[0,2,1]];n=z['n'][:,[0,2,1]];u=z['u'].copy();u[:,1]=1-u[:,1];a=np.hstack([p,n,u]).astype('f4');q=np.round(a*np.array([2e4]*3+[1e2]*3+[4e4]*2)).astype('i8');_,i,inv=np.unique(q,axis=0,return_index=True,return_inverse=True);a=a[i];print(len(a),len(inv)//3,a[:,:3].min(0),a[:,:3].max(0))
open('../garage/moteur.bin','wb').write(struct.pack('<2i',len(a),len(inv))+a.tobytes()+inv.reshape(-1).astype('<u4').tobytes())
