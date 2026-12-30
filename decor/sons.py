# Bruitages : uniquement de vrais enregistrements CC0 (Kenney, OpenGameArt, Freesound)
import numpy as np,struct,re,wave
src=open('../g5/sons.py').read();exec(src[:src.index("S={}")])
S={};N=lambda n:norm(load(n),1)
def cut(x,L,o=.12):return fade(trim(x)[:int(L*SR)],.002,o)
rollq=fade(lp(rng.normal(0,1,int(.55*SR)),700)*np.sin(np.pi*np.linspace(0,1,int(.55*SR)))**.8,.08,.12);rollq/=np.abs(rollq).max()
for i,(a,b) in enumerate((('doorOpen_1','doorClose_3'),('doorOpen_2','doorClose_4'))):
    S[f'tiroir+{i}']=mix(1.0,(0,lp(N('metalLatch'),5000),.5),(.05,rollq,.16),(.10,lp(cut(N(a),.7),4200),.55))
    S[f'tiroir-{i}']=mix(1.0,(0,rollq,.16),(.42,lp(cut(N(b),.5),4500),.9),(.44,lp(N('impactMetal_medium_00%d'%i),3500),.16))
for i,n in enumerate(('impactMetal_light_001','impactMetal_light_002','impactMetal_light_004')):S[f'outil{i}']=lp(cut(load(n),.35),6000)
for j,n in enumerate(('wrench-1','wrench-2')):
    x=trim(load(n));print(n,len(x)/SR);S[f'cliquet{j}']=lp(cut(x,1.1,.2),7000)
for i in range(1,5):S[f'chiffon{i-1}']=lp(cut(load(f'cloth{i}'),.5),5000)
for i in range(5):S[f'pas{i}']=lp(trim(load(f'footstep_concrete_00{i}')),4500)
ty=load('typing-1');S['clavier']=fade(ty[:int(3.9*SR)],.02,.2)
S['crayon0']=cut(load('pencil-1'),1.2);S['crayon1']=cut(load('pencil-2'),1.2);S['page']=trim(load('page_turn-1'))
for i in range(2):S[f'pneu{i}']=lp(cut(load(f'impactSoft_medium_00{i}'),.3),1200)
S['roue-']=lp(cut(load('impactSoft_heavy_002'),.5),900);S['roue+']=lp(cut(load('handleSmallLeather'),.6),4500)
S['boit']=fade(load('drink-2'),.005,.05)
q=int(3.3*SR);tt=np.linspace(0,1,q);base=lp(rng.normal(0,1,q),420)*.55+bp(rng.normal(0,1,q),500,1600)*.10
wob=1+.35*np.sin(2*np.pi*4.5*tt*3.3);S['porte']=mix(3.7,(0,norm(fade(base*wob,.25,.35).astype('f4'),1),.45),(.02,lp(N('metalLatch'),3500),.30),*[(.35+k*.62,lp(N('impactMetal_light_00%d'%(k%4)),2600),.10) for k in range(5)],(3.22,lp(cut(N('doorClose_4'),.4),2200),.75))
n=6*SR;f=np.fft.rfftfreq(n,1/SR);sp=(1/np.maximum(f,60)**1.0)*np.exp(-f/900)*np.exp(2j*np.pi*rng.random(len(f)));sp[f<45]=0;x=np.fft.irfft(sp,n);S['air']=(x/np.abs(x).max()).astype('f4')
LV={'tiroir':.55,'outil':.22,'cliquet':.40,'chiffon':.30,'pas':.30,'clavier':.35,'crayon':.22,'page':.28,'pneu':.35,'roue-':.55,'roue+':.35,'boit':.25,'air':.4,'porte':.55}
o=[struct.pack('<i',len(S))]
for k,x in S.items():
    lv=[v for a,v in LV.items() if k.startswith(a)][0];x=norm(x.astype('f8'),lv);print(k,round(len(x)/SR,2),end=' ');o.append(k.encode().ljust(16,b'\0')+struct.pack('<i',len(x))+(x*32767).astype('<i2').tobytes())
open('../garage/sons.bin','wb').write(b''.join(o));print(len(S))
