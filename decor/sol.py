# image du sol : 16 x 9.2 m
import numpy as np,cv2
from PIL import Image
S=256;w,h=16*S,int(9.2*S);rng=np.random.default_rng(3)
def noise(k):
    a=rng.random((h//k+2,w//k+2)).astype('f4');return cv2.resize(a,(w,h),interpolation=cv2.INTER_CUBIC)-.5
n=sum(noise(k)*g for k,g in((512,.5),(160,.35),(60,.18),(18,.10),(4,.08),(1,.05)))
a=np.stack([.545+n*.055,.55+n*.055,.56+n*.055],2)
px=lambda x:(x+11)*S
py=lambda y:h-(y+6)*S
L=Image.open('logos/Logo MXRP MODING sur fond transparent-1.png').convert('RGBA');L=L.crop(Image.fromarray(((np.array(L)[:,:,3]>40)*255).astype('u1')).getbbox())
def rr(x0,x1,y0,y1,r,c,al=1):
    q=np.zeros((h,w),'u1');X0,X1,Y0,Y1=[int(round(v)) for v in(px(x0),px(x1),py(y1),py(y0))];R=int(r*S);cv2.rectangle(q,(X0+R,Y0),(X1-R,Y1),255,-1);cv2.rectangle(q,(X0,Y0+R),(X1,Y1-R),255,-1)
    for cx in(X0+R,X1-R):
        for cy in(Y0+R,Y1-R):cv2.circle(q,(cx,cy),R,255,-1,cv2.LINE_AA)
    m=(q/255.*al)[...,None];a[:]=a*(1-m)+np.array(c)*m*(1+n[...,None]*.25)
def logo(cx,cy,wid,rot=0):
    l=L.resize((int(wid*S),int(wid*S*L.height/L.width)),Image.LANCZOS)
    if rot:l=l.rotate(rot,expand=True)
    l=np.array(l)/255.;x=int(px(cx)-l.shape[1]/2);y=int(py(cy)-l.shape[0]/2);m=l[:,:,3:];r=a[y:y+l.shape[0],x:x+l.shape[1]];r[:]=r*(1-m)+l[:,:,:3]**2.2*.8*m
rr(-11.2,5.2,-1.93,-1.87,.0,(.42,.015,.02));rr(-11.2,5.2,-2.02,-1.965,.0,(.06,.062,.068))
R=np.full((h,w),.17,'f4')
fib=rng.random((h,w)).astype('f4');fa=cv2.GaussianBlur(fib,(0,0),sigmaX=2.2,sigmaY=.6);fb=cv2.GaussianBlur(fib,(0,0),sigmaX=.6,sigmaY=2.2);yy,xx=np.mgrid[0:h,0:w];weave=np.where(((xx//5)+(yy//5))%2==0,fa,fb);weave=(weave-weave.mean())/weave.std()
mel=cv2.GaussianBlur(rng.random((h,w)).astype('f4'),(0,0),1.1);mel=(mel-mel.mean())/mel.std()
def zone(x0,x1,y0,y1):return slice(int(py(y1)),int(py(y0))),slice(int(px(x0)),int(px(x1)))
for x in(0,-3,-6,-9): # tapis environnemental : tissu absorbant, bord en caoutchouc, couture
    X_,A_,B_=.55,-1.25,1.20
    rr(x-X_,x+X_,A_,B_,.035,(.012,.0125,.014));z=zone(x-X_,x+X_,A_,B_);R[z]=.62
    f=zone(x-X_+.035,x+X_-.035,A_+.035,B_-.035);g=np.array([.046,.049,.055])*(1+.20*weave[f]+.16*mel[f]+.35*n[f])[...,None];a[f]=np.maximum(g,.008);R[f]=1.0
    f=zone(x-X_+.035,x+X_-.035,-.80,-.765);a[f]=np.maximum(np.array([.40,.014,.018])*(1+.16*weave[f]+.12*mel[f])[...,None],.004)
for x in np.arange(-11,5,4):cv2.line(a,(int(px(x+.01)),0),(int(px(x+.01)),h),(.38,.385,.39),1,cv2.LINE_AA)
s=np.where(a<=.0031308,a*12.92,1.055*np.clip(a,0,1)**(1/2.4)-.055);Image.fromarray((np.clip(s,0,1)*255).astype('u1')).save('sol.png');print(w,h)
Image.fromarray((R*255).astype('u1')).save('sol_r.png')
