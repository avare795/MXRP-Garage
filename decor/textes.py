import numpy as np,json,random
from PIL import Image,ImageDraw,ImageFont,ImageFilter
random.seed(3);rng=np.random.default_rng(3);F=lambda n,s:ImageFont.truetype(n+'.ttf',s)
A=Image.new('RGB',(4096,4096),(40,42,46));R={};cx=cy=0;rowh=0
def place(k,im):
    global cx,cy,rowh
    if cx+im.width>4096:cx=0;cy+=rowh+8;rowh=0
    assert cy+im.height<=4096,k
    A.paste(im,(cx,cy));R[k]=(cx/4096,1-(cy+im.height)/4096,(cx+im.width)/4096,1-cy/4096,im.width/im.height);cx+=im.width+8;rowh=max(rowh,im.height)
def grain(im,g):
    a=np.array(im).astype('f4');n=rng.normal(0,g,a.shape[:2]);n2=np.array(Image.fromarray(rng.normal(0,1,(im.height//16+2,im.width//16+2)).astype('f4')).resize(im.size,3))*g*1.2;return Image.fromarray(np.clip(a+(n+n2)[...,None],0,255).astype('u1'))
def fit(t,fn,w,h):
    s=h
    while s>8:
        f=F(fn,s);b=f.getbbox(t)
        if b[2]-b[0]<=w and b[3]-b[1]<=h:return f,b
        s-=2
def tape(t,w=420,h=110,col=(226,214,176),ink=(18,18,24),fn='pm'):
    im=Image.new('RGB',(w,h),col);d=ImageDraw.Draw(im)
    for i in range(w//7):x=i*7+random.randint(-2,2);d.line((x,0,x+random.randint(-3,3),h),fill=tuple(int(c*random.uniform(.955,1.01)) for c in col),width=random.randint(1,4)) # crepe
    return grain(im,4)
BINS=['VIS M6','VIS M8','ÉCROUS','RONDELLES','JOINTS','ROULEMENTS','BOUGIES','SPI FOURCHE','PLAQUETTES','DISQUES','LEVIERS','POIGNÉES','CÂBLES GAZ','DURITES FREIN','RAYONS','REPOSE-PIEDS','FILTRES AIR','FILTRES HUILE','CHAÎNES','PIGNONS','COURONNES','CHAMBRES À AIR','VALVES','KITS DÉCO']
INK=[(18,18,24),(18,18,24),(20,38,120),(150,18,22)]
for i,t in enumerate(BINS):place('b%d'%i,tape(t,ink=INK[(i*5+i//4)%4],col=(228,216,178) if i%5 else (232,232,228)))
for i,t in enumerate(['CASQUES','GANTS','LUNETTES','ROLL-OFF','GENOUILLÈRES','BÂCHES','CHIFFONS','DIVERS']):place('c%d'%i,tape(t,520,130))
for i,t in enumerate(['SP98','MÉLANGE 2%','SP98','MÉLANGE 3%','HUILE USÉE']):place('f%d'%i,tape(t,420,120,(236,236,232),(150,18,22) if i%2 else (18,18,24)))
for i,t in enumerate(['HUILE FOURCHE','KIT PISTON 250','JOINTS MOTEUR','NE PAS TOUCHER !']):place('e%d'%i,tape(t,460,110))
def plate(t,num=None):
    im=Image.new('RGB',(560,150),(20,22,26));d=ImageDraw.Draw(im);d.rectangle((0,0,559,149),outline=(96,100,108),width=5);d.rectangle((0,0,26,149),fill=(176,20,28));return grain(im,2)
for t in('MARC','MALIK','KARIM','ENZO','HUGO','KENJI','AVARE 795'):place('n'+t,plate(t))
for t in('VISSERIE','MOTEUR','COMMANDES','FREINS ET FOURCHE','ROUES','TRANSMISSION'):place('z'+t,plate(t))
for i,t in enumerate(('CLÉS DYNAMO','EXTRACTEURS','SUSPENSION','MULTIMÈTRE')):place('m%d'%i,tape(t,460,120))
im=Image.new('RGB',(600,150),(150,14,20));d=ImageDraw.Draw(im);d.rectangle((0,0,599,149),outline=(235,235,235),width=5);f,b=fit('AIR 50L',  'bc',330,96);d.text((30,75-(b[3]+b[1])/2),'AIR 50L',font=f,fill=(245,245,245));f,b=fit('10 BAR','bc',170,54);d.text((400,75-(b[3]+b[1])/2),'10 BAR',font=f,fill=(255,214,90));place('comp',im)
# etiquettes de flacons
for i,(t,s,c) in enumerate((('CHAIN LUBE','OFF ROAD',(176,20,28)),('BRAKE','CLEANER',(28,60,150)),('OIL 10W40','4T RACING',(20,22,26)),('GREASE','LITHIUM',(210,140,16)),('SILICONE','SHINE',(60,64,70)),('FLUID','DOT 4',(24,110,60)))):
    im=Image.new('RGB',(420,300),(238,238,236));d=ImageDraw.Draw(im);d.rectangle((0,0,420,96),fill=c);d.rectangle((0,262,420,300),fill=c)
    for k in(0,1): 
        x=105+k*210;f,b=fit(t,'bc',196,64);d.text((x-(b[2]+b[0])/2,48-(b[3]+b[1])/2),t,font=f,fill=(255,255,255));f,b=fit(s,'bc',180,54);d.text((x-(b[2]+b[0])/2,140-(b[3]+b[1])/2),s,font=f,fill=(24,26,30))
        for j in range(4):d.line((x-70,190+j*15,x+70-20*(j%2),190+j*15),fill=(150,150,150),width=4)
    place('l%d'%i,im)
def carton(a,b,c,col):
    im=Image.new('RGB',(520,300),col);d=ImageDraw.Draw(im);d.rectangle((0,200,520,300),fill=(20,22,26));f,q=fit(a,'bc',480,130);d.text((20,40-q[1]),a,font=f,fill=(255,255,255));f,q=fit(b,'bc',300,60);d.text((20,250-(q[3]+q[1])/2),b,font=f,fill=(255,214,90));f,q=fit(c,'bc',150,50);d.text((360,250-(q[3]+q[1])/2),c,font=f,fill=(235,235,235));return grain(im,3)
place('kCH',carton('CHAIN 520','MX HEAVY DUTY','114 L',(176,20,28)));place('kCA',carton('INNER TUBE','HEAVY DUTY','80/100-21',(24,60,150)));place('kPL',carton('BRAKE PADS','SINTERED MX','FR / RR',(200,90,16)));place('kFH',carton('OIL FILTER','4T 250-450','x1',(28,110,60)))
# notices et feuilles
TX=[] # (zone, police, x, y, largeur max, hauteur, alignement, couleur, rotation, texte)
def sheet(title,lines,w=420,h=594,z='s0'):
    im=Image.new('RGB',(w,h),(244,243,238));d=ImageDraw.Draw(im);d.rectangle((0,0,w,64),fill=(24,26,30));TX.append((z,'bc',20,32,w-40,40,'l',(255,255,255),0,title));y=86
    for t in lines:d.rectangle((24,y+6,46,y+28),outline=(40,40,48),width=3);TX.append((z,'ka',58,y+17,w-70,30,'l',(26,34,90),0,t));y+=46
    return im
place('s0',sheet('CONTRÔLE AVANT COURSE',['Tension chaîne','Serrage rayons','Pression pneus','Niveau huile','Plaquettes','Câble gaz','Filtre à air','Visserie','Carburant','Coupe-circuit'],z='s0'))
place('s1',sheet('COUPLES DE SERRAGE',['Axe roue AV  35 Nm','Axe roue AR 100 Nm','Té sup.  22 Nm','Té inf.  15 Nm','Culasse  40 Nm','Vidange  20 Nm','Bougie  12 Nm','Étrier  25 Nm'],z='s1'))
# planning mural 2,42 x 1,08 m
W,H=3400,1517;im=Image.new('RGB',(W,H),(241,242,243));d=ImageDraw.Draw(im);d.rectangle((0,0,W,170),fill=(20,22,26));d.rectangle((0,170,W,180),fill=(176,20,28))
d.text((56,28),'MXRP',font=F('bc',120),fill=(255,255,255));TX.append(('p','bc',330,88,1500,112,'l',(222,224,228),0,'PLANNING ATELIER'));TX.append(('p','pm',3340,92,1000,72,'r',(255,214,90),0,'du lundi au vendredi'))
x0=300;cw=(W-x0-40)//5;y0=190;rh=[110,560,560];D=['LUNDI','MARDI','MERCREDI','JEUDI','VENDREDI'];blk,blu,red,grn=(24,26,32),(24,52,150),(180,24,28),(18,110,54)
for i,t in enumerate(D):
    TX.append(('p','pm',x0+cw*i+cw/2,y0+60,cw-60,72,'c',blk,0,t))
for i in range(6):d.line((x0+cw*i,y0,x0+cw*i,H-40),fill=(90,94,100),width=5)
for y in(y0+118,y0+118+555,H-40):d.line((40,y,x0+cw*5,y),fill=(90,94,100),width=5)
d.line((40,y0+118,40,H-40),fill=(90,94,100),width=5)
for t,y in(('MATIN',y0+118+278),('APRÈS-\nMIDI',y0+673+278)):
    TX.append(('p','pm',170,y,480,72,'c',blk,90,t.replace('-\n','-')))
T=[[('Vidange KX 250',blk,1),('Filtre à air x3',blk,1),('Laver les motos',blu,1)],[('Pneu AR YZ 250',blk,1),('Rayons à retendre',red,1),('Commande pièces',blu,1)],[('Suspension AV',blk,1),('Joints spi',blk,0),('Roulement roue',red,0)],[('Kit déco 795',blu,0),('Plaquettes AV/AR',blk,0),('Jeu soupapes',red,0)],[('Contrôle visserie',blk,0),('Plein + bidons',blk,0),('Charger camion',blu,0)]]
U=[[('Embrayage SX-F',red,1),('Kit chaîne',blk,1)],[('Essai piste 14 h',grn,1),('Réglage carbu',blk,0)],[('Moteur : piston',red,0),('Segments + joints',red,0)],[('Essai piste 15 h',grn,0),('Nettoyer atelier',blk,0)],[('DÉPART COURSE',red,0),('Rdv 17 h 30',grn,0)]]
for G,yb in((T,y0+150),(U,y0+705)):
    for i,c in enumerate(G):
        for k,(t,col,done) in enumerate(c):
            x=x0+cw*i+26;y=yb+k*165+random.randint(-6,10);d.rectangle((x,y+16,x+46,y+62),outline=(70,74,80),width=5)
            if done:d.line((x+6,y+38,x+20,y+58,x+56,y+4),fill=grn,width=10,joint='curve')
            TX.append(('p','pm',x+70+random.randint(-3,3),y+38,cw-112,58,'l',col,0,t))
def note(t,x,y,c,rot):
    n=Image.new('RGBA',(230,215),c+(255,));TX.append(('p','ka',x+122,y+118,190,40,'m',(30,32,40),rot,t));n=n.rotate(rot,expand=True,resample=3);im.paste(n,(x,y),n);d.ellipse((x+n.width//2-17,y+4,x+n.width//2+17,y+38),fill=(176,20,28))
note('Appeler\nle four-\nnisseur !',x0+cw*4-250,y0+1000,(255,226,96),-5);note('Pneus\nneufs\nreçus',x0+cw*2-262,y0+1000,(150,214,240),4);note('Casque\nà rendre',x0+cw*1-262,y0+1000,(255,176,196),-3)
s=np.array(im).astype('f4');m=np.array(Image.fromarray(rng.normal(0,1,(24,54)).astype('f4')).resize((W,H),3))*2.2;im=Image.fromarray(np.clip(s+m[...,None],0,255).astype('u1'))
if cx:cx=0;cy+=rowh+8;rowh=0
place('plan',im);A.save('textes.png');json.dump(R,open('textes.json','w'));print(cy+rowh)
A.resize((1400,1400)).save('/tmp/tx.jpg')

json.dump(TX,open('ecrits.json','w'),ensure_ascii=False,indent=0);print(len(TX),'ecrits')
