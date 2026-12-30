# etagere a bacs, mur avant droit : chaque bac a son contenu et son nom ecrit sur du scotch
for x in(.75,2.65,4.55):
    for q in(0,.5):
        box(G,x,-5.9+q,1.15,.045,.045,2.3,.003)
        for z in np.arange(.12,2.2,.12):rod(A2,(x,-5.9+q+(.0226 if q else -.0226),z),(x,-5.9+q+(.0232 if q else -.0232),z),.006,8)
def rr(a,b):return random.uniform(a,b)
def torus(m,c,ax,R_,r,n=20,k=8):
    ax=Vector(ax).normalized();u=ax.orthogonal().normalized();v=ax.cross(u);path(m,[Vector(c)+(u*math.cos(t)+v*math.sin(t))*R_ for t in np.linspace(0,math.tau,n+1)[:-1]],r,k,True)
def tilt():return Vector((rr(-.5,.5),rr(-.5,.5),1)).normalized()
def disc(m,c,ax,R_,ri,h,teeth=0,holes=0):
    n=teeth*2 or 28;ax=Vector(ax).normalized();u=ax.orthogonal().normalized();v=ax.cross(u);bm=bmesh.new();bm.loops.layers.uv.new('img');V_=[]
    for z in(-h/2,h/2):
        for R2 in(R_,ri):V_.append([bm.verts.new(Vector(c)+ax*z+(u*math.cos(i*math.tau/n)+v*math.sin(i*math.tau/n))*(R2*(1-(.09 if teeth and i%2 and R2==R_ else 0)))) for i in range(n)])
    o0,i0,o1,i1=V_
    for i in range(n):
        j=(i+1)%n;bm.faces.new((o0[i],o0[j],o1[j],o1[i]));bm.faces.new((i0[j],i0[i],i1[i],i1[j]));bm.faces.new((o1[i],o1[j],i1[j],i1[i]));bm.faces.new((o0[j],o0[i],i0[i],i0[j]))
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces);put(bm,m,False)
    for i in range(holes):
        t=i*math.tau/holes;p=Vector(c)+(u*math.cos(t)+v*math.sin(t))*(R_*.6+ri*.4);rod(A2,p-ax*(h/2+.0006),p+ax*(h/2+.0006),(R_-ri)*.13,10)
CU=mat('laiton',(.62,.42,.16),.35,.8);FO=mat('mousse',(.62,.50,.24),.95,noise=.12,scale=60);FR=mat('mousse_rouge',(.50,.04,.05),.95,noise=.12,scale=60)
def lathe(m,c,ax,pr,n=22,smooth=True):
    ax=Vector(ax).normalized();u=ax.orthogonal().normalized();v=ax.cross(u);R=[[Vector(c)+ax*h+(u*math.cos(t)+v*math.sin(t))*r for t in np.linspace(0,math.tau,n,endpoint=False)] for h,r in pr];bm=bmesh.new();bm.loops.layers.uv.new('img');G_=[[bm.verts.new(p) for p in r] for r in R]
    for a,b in zip(G_,G_[1:]):
        for q in range(n):bm.faces.new((a[q],a[(q+1)%n],b[(q+1)%n],b[q]))
    bm.faces.new(G_[0][::-1]);bm.faces.new(G_[-1]);bmesh.ops.recalc_face_normals(bm,faces=bm.faces);put(bm,m,smooth)
def pack(k,m,x,y,z,w,d,h,rz=0):
    box(m,x,y,z+h/2,w,d,h,.0015,rz);c,s_=math.cos(rz),math.sin(rz);lab(k,(x-s_*(d/2+.0008),y+c*(d/2+.0008),z+h/2),w*.97,(-s_,c,0),h=h*.94)
def screw(m,p,a,L,r,head='hex'):
    a=a.normalized();rod(m,p-a*L/2,p+a*L/2,r*.62,8);rod(m,p+a*L/2,p+a*(L/2+r*.25),r*1.75,14);rod(m,p+a*(L/2+r*.25),p+a*(L/2+r*1.3),r*1.45,6 if head=='hex' else 14)
def sprocket(m,c,ax,R_,ri,h,T,win=0):
    ax=Vector(ax).normalized();u=ax.orthogonal().normalized();v=ax.cross(u);out=[]
    for i in range(T):
        for f_,q in((.0,.90),(.22,.91),(.40,1.0),(.60,1.0),(.78,.91)):t=(i+f_)*math.tau/T;out.append((t,R_*q))
    inn=[(t,ri) for t,_ in out];bm=bmesh.new();bm.loops.layers.uv.new('img');V=[]
    for z_ in(-h/2,h/2):
        for ring_ in(out,inn):V.append([bm.verts.new(Vector(c)+ax*z_+(u*math.cos(t)+v*math.sin(t))*r) for t,r in ring_])
    n=len(out)
    for i in range(n):
        q=(i+1)%n
        for f_ in((V[0][i],V[0][q],V[2][q],V[2][i]),(V[1][q],V[1][i],V[3][i],V[3][q]),(V[2][i],V[2][q],V[3][q],V[3][i]),(V[0][q],V[0][i],V[1][i],V[1][q])):bm.faces.new(f_)
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces);put(bm,m,False)
    for i in range(win):t=i*math.tau/win;p=Vector(c)+(u*math.cos(t)+v*math.sin(t))*(ri+(R_-ri)*.30);rod(A2,p-ax*(h/2+.0004),p+ax*(h/2+.0004),(R_-ri)*.10,12);t+=math.pi/win;p=Vector(c)+(u*math.cos(t)+v*math.sin(t))*(ri+(R_-ri)*.52);rod(A2,p-ax*(h/2+.0004),p+ax*(h/2+.0004),(R_-ri)*.20,16)
def fill(k,x,y,z): # contenu du bac k : x,y au centre, z au fond ; pieces posees, jamais en l'air
    w,d=.185,.165;z0=z+.0285
    if k in(0,1):
        L_,r=((.026,.0042),(.042,.0056))[k]
        for i in range(150):
            q=rr(0,1);X_,Y_=x+rr(-w,w),y+rr(-d,d);pile=.040*max(0,1-abs(X_-x)/.2)*max(.25,1-abs(Y_-y+.02)/.19);a=Vector((rr(-1,1),rr(-1,1),rr(-.22,.22)));screw(CH if i%7 else CU,Vector((X_,Y_,z0+.005+pile*q)),a,L_,r)
    elif k==2:
        for i in range(170):X_,Y_=x+rr(-w,w),y+rr(-d,d);pile=.034*max(.1,1-abs(X_-x)/.2);a=Vector((rr(-.6,.6),rr(-.6,.6),1)).normalized();q=Vector((X_,Y_,z0+.004+pile*rr(0,1)));R_=.0085 if i%3 else .0062;disc(CH if i%6 else CU,q,a,R_,R_*.55,R_*.85,0,0);
    elif k==3:
        for i in range(190):X_,Y_=x+rr(-w,w),y+rr(-d,d);pile=.026*max(.1,1-abs(X_-x)/.2);R_=rr(.0075,.0135);disc(CH if i%5 else CU,(X_,Y_,z0+.002+pile*rr(0,1)),Vector((rr(-.45,.45),rr(-.45,.45),1)),R_,R_*.5,.0016)
    elif k==4: # joints en sachets et toriques a plat
        for i in range(5):px,py=x-.145+i*.072,y-.07;box(TRP,px,py,z0+.003+i*.002,.085,.12,.003,.001,rr(-.15,.15));[torus((A2,GRN,A2)[q%3],(px,py+(-.03+q*.03),z0+.0062+i*.002),(0,0,1),.012+.003*q,.0014,18,6) for q in range(3)]
        for i in range(9):torus((A2,CU,RD)[i%3],(x+rr(-.15,.15),y+rr(.02,.13),z0+.002+i*.0016),(rr(-.06,.06),rr(-.06,.06),1),rr(.022,.040),.0018,26,6)
    elif k==5: # roulements ranges a plat, par piles
        for i in range(5):
            for q in range(3):
                for h in range(1+(i+q)%3):c_=(x-.148+i*.074,y-.10+q*.085,z0+.007+h*.0135);disc(CH,c_,(0,0,1),.026,.0205,.012);disc(BL if (i+q)%2 else A2,c_,(0,0,1),.0205,.0160,.0105);disc(CH,c_,(0,0,1),.0160,.0115,.012)
    elif k==6: # bougies dans leur porte-bougies
        box(A,x,y-.02,z0+.012,.36,.20,.022,.003)
        for i in range(7):
            for q in range(3):
                p=Vector((x-.150+i*.050,y-.085+q*.065,z0+.023));rod(CH,p-Vector((0,0,.004)),p+Vector((0,0,.004)),.0055,12);rod(CH,p+Vector((0,0,.004)),p+Vector((0,0,.014)),.0098,6);lathe(WH,p+Vector((0,0,.014)),(0,0,1),[(0,.0070),(.006,.0068),(.007,.0062),(.010,.0066),(.012,.0058),(.030,.0048)],14);rod(CH,p+Vector((0,0,.044)),p+Vector((0,0,.052)),.0030,10)
    elif k==7: # joints spi : par paires empiles
        for i in range(4):
            for q in range(2):
                for h in range(3):c_=(x-.132+i*.088,y-.085+q*.105,z0+.006+h*.0125);lathe((A2,GRN,A2,BL)[(i+q)%4],c_,(0,0,1),[(-.005,.0365),(.005,.0365),(.0055,.034),(.0035,.0275),(-.005,.0270)],30);disc(CH,(c_[0],c_[1],c_[2]+.0058),(0,0,1),.0290,.0272,.0014)
    elif k==8: # plaquettes : boites, et deux paires sorties
        for i in range(4):pack('kPL',WH,x-.138+(i%3)*.004,y-.115+.0,z0+i*.030,.105,.075,.029,rr(-.03,.03))
        for i in range(3):pack('kPL',WH,x-.020,y-.115,z0+i*.030,.105,.075,.029,rr(-.03,.03))
        for i in range(4):
            c_=Vector((x-.13+i*.085,y+.085,z0+.004));q=rr(-.12,.12)
            for f_ in(0,1):
                zz=c_.z+f_*.0115;M=Matrix.Translation((c_.x,c_.y,zz))@Matrix.Rotation(q,4,'Z');poly(ST,[(-.036,-.020),(.030,-.022),(.040,-.010),(.040,.012),(.026,.022),(-.030,.020),(-.038,.008)],.0032,M);poly((A2,FR,A2,FO)[i],[(-.029,-.016),(.024,-.017),(.030,-.007),(.030,.009),(.021,.016),(-.024,.015)],.0055,M@Matrix.Translation((0,0,.0032)))
    elif k==9: # disques a plat, empiles avec leurs intercalaires
        for h,(R_,ox) in enumerate(((.112,0),(.112,.008),(.106,-.006),(.106,.004),(.112,.0))):
            sprocket(ST,(x+ox-.03,y-.005,z0+.003+h*.0085),(0,0,1),R_,.062,.0032,12,10)
            if h<4:disc(CB,(x+ox-.03,y-.005,z0+.0072+h*.0085),(0,0,1),.095,.066,.004)
        for q in range(2):disc(CH,(x+.150,y-.06+q*.10,z0+.004),(0,0,1),.030,.018,.006)
    elif k==10: # leviers : corps, lame galbee, boule
        for i in range(9):
            p=Vector((x-.165+i*.041,y-.120,z0+.012+.004*(i%2)));m=(AL,A2,AL,RD)[i%4];P_=[p+Vector((dx,dy,dz)) for dx,dy,dz in((0,0,0),(.006,.030,.001),(.012,.070,.002),(.013,.115,.002),(.008,.160,.002),(.000,.205,.001),(-.006,.235,.001))]
            path(m,P_[:3],.0072,10);path(m,P_[2:],.0052,10);bm=bmesh.new();bm.loops.layers.uv.new('img');bmesh.ops.create_uvsphere(bm,u_segments=14,v_segments=8,radius=.0088);put(bm,m,True,Matrix.Translation(P_[-1]));box(m,p.x,p.y+.006,p.z,.020,.026,.012,.003);rod(A2,p-Vector((0,0,.0068)),p+Vector((0,0,.0068)),.0045,12)
    elif k==11: # poignees par paires, cote gaz avec tube
        for i in range(8):
            q=i//4;p=Vector((x-.150+(i%4)*.092+(.02 if q else 0),y-.140,z0+.019+.036*q));m=(A2,RD,A2,BL)[i%4]
            lathe(m,p,(0,1,0),[(0,.0162),(.006,.0170),(.112,.0165),(.116,.0190),(.118,.0290),(.123,.0295),(.125,.0270)],22);[torus(m,p+Vector((0,.016+j*.0075,0)),(0,1,0),.0164,.0013,18,5) for j in range(12)]
            if i%2:rod(WH,p+Vector((0,.124,0)),p+Vector((0,.142,0)),.0138,18);rod(A2,p+Vector((0,.1421,0)),p+Vector((0,.1424,0)),.0115,18)
            else:rod(A2,p-Vector((0,.0004,0)),p-Vector((0,.0002,0)),.0120,18)
    elif k==12: # cables enroules et attaches
        for i in range(4):
            c_=Vector((x-.090+(i%2)*.180,y-.055+.012*(i//2),z0+.006+(i//2)*.022))
            for j in range(4):torus(A2 if i%2 else G,c_+Vector((rr(-.002,.002),rr(-.002,.002),j*.0048)),(rr(-.03,.03),rr(-.03,.03),1),.074-j*.0022,.0026,34,6)
            for t in(.4,2.6,4.7):p=c_+Vector((.071*math.cos(t),.071*math.sin(t),.007));torus(RD if i%2 else WH,p,(-math.sin(t),math.cos(t),0),.0115,.0014,14,5)
            p=c_+Vector((.066,.045,.010));rod(CH,p,p+Vector((.012,.055,.004)),.0036,10);rod(CU,p+Vector((.012,.055,.004)),p+Vector((.013,.063,.0045)),.0052,12)
    elif k==13: # durites de frein : tresse, raccords banjo
        for i in range(6):
            q=i*.055;P_=[(x-.150+q,y-.135,z0+.006),(x-.160+q,y-.060,z0+.010),(x-.120+q,y+.010,z0+.012),(x-.135+q,y+.080,z0+.010),(x-.105+q,y+.130,z0+.007)];m=(ST,A2,ST,RD)[i%4]
            C_=[Vector(p) for p in P_];S_=[C_[0].lerp(C_[1],t) for t in np.linspace(0,1,1)]
            for a in range(4):
                p0,p1,p2,p3=C_[max(a-1,0)],C_[a],C_[a+1],C_[min(a+2,4)]
                for t in np.linspace(0,1,6)[1:]:S_.append(.5*((2*p1)+(p2-p0)*t+(2*p0-5*p1+4*p2-p3)*t*t+(3*p1-p0-3*p2+p3)*t**3))
            path(m,S_,.0040,10)
            for e,f_ in((C_[0],C_[1]),(C_[4],C_[3])):v_=(e-f_).normalized();rod(CH,e-v_*.004,e+v_*.014,.0056,6);disc(CH,e+v_*.021,(0,0,1),.0092,.0050,.0085)
    elif k==14: # rayons en bottes tenues par un elastique
        for b_ in range(3):
            for i in range(19):t=i*2.4;q=.0024*math.sqrt(i);p=Vector((x-.115+b_*.115+q*math.cos(t)*2.2,y,z0+.013+q*math.sin(t)*2.2));rod(CH,p-Vector((0,.135,0)),p+Vector((0,.135,0)),.0016,6);rod(CU if b_==1 else CH,p+Vector((0,.128,0)),p+Vector((0,.141,0)),.0030,6)
            for q in(-.07,.07):torus(A2 if b_%2 else RD,(x-.115+b_*.115,y+q,z0+.013),(0,1,0),.0245,.0016,20,5)
    elif k==15: # repose-pieds : cadre ajoure, dents, chape
        for i in range(4):
            cx_,cy_,q=x-.128+i*.085,y+.005,rr(-.10,.10);M0=Matrix.Translation((cx_,cy_,z0+.016))@Matrix.Rotation(q,4,'Z');m=(ST,A2,ST,RD)[i]
            def bb(mm,a,b_,c_,w_,d_,h_):
                p=M0@Vector((a,b_,c_));box(mm,p.x,p.y,p.z,w_,d_,h_,.0015,q)
            for s in(-1,1):bb(m,s*.0285,0,0,.006,.098,.022)
            for q2 in(-.046,-.016,.016,.046):bb(m,0,q2,0,.054,.0055,.020)
            for s in(-1,1):
                for j in range(8):p=M0@Vector((s*.0285,-.042+j*.012,.011));rod(m,p,p+Vector((0,0,.0065)),.0032,4,.0008)
            for q2 in(-.046,.046):
                for j in(-.014,0,.014):p=M0@Vector((j,q2,.010));rod(m,p,p+Vector((0,0,.0065)),.0032,4,.0008)
            bb(m,0,-.062,-.001,.026,.028,.018);a_=M0@Vector((-.016,-.070,-.001));b_=M0@Vector((.016,-.070,-.001));rod(CH,a_,b_,.0052,12)
    elif k==16: # filtres a air : mousse sur cage
        for i in range(3):
            c_=(x-.128+i*.128,y-.03,z0);m=(FO,FR,FGR)[i];lathe(m,c_,(0,0,1),[(.004,.0585),(.020,.0590),(.050,.0550),(.085,.0490),(.100,.0430),(.108,.0330),(.112,.0180)],30);torus(A2,(c_[0],c_[1],z0+.005),(0,0,1),.0585,.0050,34,8);torus(m,(c_[0],c_[1],z0+.052),(0,0,1),.0548,.0014,30,5)
    elif k==17: # filtres a huile : boites et cartouches
        for i in range(3):
            for h in range(2):pack('kFH',WH,x-.128+i*.090,y-.110,z0+h*.052,.082,.060,.051,rr(-.03,.03))
        for i in range(5):
            c_=(x-.148+i*.074,y+.075,z0);rod(A2,c_,(c_[0],c_[1],z0+.004),.0235,22);[rod(PLI,(c_[0]+.0205*math.cos(t),c_[1]+.0205*math.sin(t),z0+.004),(c_[0]+.0205*math.cos(t),c_[1]+.0205*math.sin(t),z0+.044),.0030,6) for t in np.linspace(0,math.tau,22,endpoint=False)];rod(PLI,(c_[0],c_[1],z0+.004),(c_[0],c_[1],z0+.044),.0195,20);disc(A2,(c_[0],c_[1],z0+.046),(0,0,1),.0235,.0095,.004)
    elif k==18: # chaines : boites, une chaine sortie
        for i in range(2):
            for h in range(2):pack('kCH',WH,x-.105+i*.0,y-.115,z0+h*.052,.150,.085,.051,rr(-.02,.02)) if i==0 else pack('kCH',WH,x+.070,y-.115,z0+h*.052,.150,.085,.051,rr(-.02,.02))
        c_=Vector((x-.02,y+.065,z0+.0085));n_=0;th=0;R_=.018
        while R_<.068:
            p=c_+Vector((R_*math.cos(th)*1.5,R_*math.sin(th),0));box(CU,p.x,p.y,p.z,.0115,.0085,.0145,.002,th+math.pi/2);box(CH,p.x,p.y,p.z+.0076,.0125,.0062,.0016,.0005,th+math.pi/2);st_=.0125/(R_*1.25);th+=st_;R_+=.0165*st_/math.tau
    elif k==19: # pignons : piles a plat
        for i in range(4):
            for q in range(2):
                for h in range(1+(i*q+i)%3):c_=(x-.135+i*.090,y-.075+q*.105,z0+.005+h*.0098);sprocket((ST,CH,A2)[(i+h)%3],c_,(rr(-.02,.02),rr(-.02,.02),1),.0365+.002*(i%2),.0115,.0082,13+i%2);disc(ST,(c_[0],c_[1],c_[2]+.0044),(0,0,1),.0185,.0118,.0020)
    elif k==20: # couronnes : pile a plat
        for h,(m,ox,oy) in enumerate(((AL,0,0),(RD,.006,.003),(A2,-.005,-.004),(BL,.004,.002),(AL,-.003,.004))):sprocket(m,(x+ox-.02,y+oy,z0+.004+h*.0072),(0,0,1),.116,.070,.0060,50,6)
        for i in range(2):sprocket(A2 if i else RD,(x+.02,y+.0,z0+.048+i*.0072),(0,0,1),.106,.066,.0060,48,6)
    elif k==21: # chambres a air en boite, une pliee
        for h in range(2):pack('kCA',WH,x-.085,y-.105,z0+h*.062,.185,.105,.061,rr(-.02,.02))
        pack('kCA',WH,x+.110,y-.105,z0,.150,.105,.061,.03)
        for i in range(5):P_=[(x-.13+t*.26,y+.075+.036*math.sin(t*math.pi)*(1 if i%2 else -1)*.6,z0+.010+i*.0105) for t in np.linspace(0,1,9)];path(RU,P_,.0115,10)
        for s in(-1,1):torus(RU,(x+s*.132,y+.075,z0+.031),(0,1,0),.0215,.0105,18,8)
        torus(YE,(x+.02,y+.075,z0+.030),(1,0,0),.050,.0022,24,5);rod(CU,(x+.06,y+.110,z0+.035),(x+.062,y+.145,z0+.040),.0036,10)
    elif k==22: # valves
        for i in range(70):
            X_,Y_=x+rr(-w,w),y+rr(-d,d);p=Vector((X_,Y_,z0+.004+.022*rr(0,1)*max(.1,1-abs(X_-x)/.2)));a=Vector((rr(-1,1),rr(-1,1),rr(-.15,.15))).normalized();rod(CU,p,p+a*.030,.0030,8);rod(CH,p+a*.004,p+a*.008,.0062,6);rod((A2,RD,BL,AL)[i%4],p+a*.028,p+a*.040,.0042,10)
    else: # kits deco : pochettes rangees debout
        for i in range(9):
            yy=y-.140+i*.024;box((WH,A2)[i%2],x,yy,z0+.075,.345,.004,.150,.001,rx=.10);logo(LGW if i%2 else LGG,(x+(-.06 if i%2 else .06),yy+.0028,z0+.115),.13,(0,1,-.10)) if i in(8,7,5) else None;box((RD,YE,BL,GRN)[i%4],x-(.12 if i%2 else -.12),yy+.0024,z0+.118,.07,.0006,.030,0,rx=.10)
TRP=mat('sachet',(.55,.57,.60),.15);PLI=mat('papier_filtre',(.62,.55,.38),.9);FGR=mat('mousse_verte',(.10,.34,.10),.95,noise=.12,scale=60)
random.seed(21)
for k,z in enumerate((.18,.70,1.22,1.74,2.26)):
    box(G,2.65,-5.65,z,3.84,.52,.03,.003);box(AL,2.65,-5.388,z,3.84,.006,.034,.001)
    if k==4:
        for i in range(7):
            x=1.02+i*.545;w_,h_=.43+.04*(i%3),.27+.05*(i%2);box(CB,x,-5.65,z+.015+h_/2,w_,.4,h_,.003);box(TP,x,-5.65,z+.016+h_,.05,.402,.0015,0);box(TP,x,-5.4492,z+.015+h_-.05,.05,.0015,.10,0);lab('c%d'%i,(x,-5.4478,z+.015+h_*.42),.27,(0,1,0))
        continue
    if k==0: # bidons d'essence moules, mallettes d'outillage
        for i in range(5):
            x=4.18-i*.40;m=RD if i%2 else WH;y=-5.62;zz=z+.016
            R_=[]
            for hh,wx,dy in((0,.112,.078),(.012,.122,.086),(.10,.124,.088),(.22,.124,.088),(.262,.118,.083),(.285,.095,.070)):
                n=40;e=5.0;R_.append([bmesh and (x+wx*math.copysign(abs(math.cos(t))**(2/e),math.cos(t)),y+dy*math.copysign(abs(math.sin(t))**(2/e),math.sin(t)),zz+hh) for t in np.linspace(0,math.tau,n,endpoint=False)])
            bm=bmesh.new();bm.loops.layers.uv.new('img');G2=[[bm.verts.new(p) for p in r] for r in R_]
            for a_,b_ in zip(G2,G2[1:]):
                for q in range(40):bm.faces.new((a_[q],a_[(q+1)%40],b_[(q+1)%40],b_[q]))
            bm.faces.new(G2[0][::-1]);bm.faces.new(G2[-1]);put(bm,m,True)
            path(m,[(x-.075,y,zz+.272),(x-.070,y,zz+.318),(x-.045,y,zz+.330),(x+.005,y,zz+.330),(x+.025,y,zz+.318),(x+.030,y,zz+.276)],.0125,12)
            rod(m,(x+.075,y,zz+.268),(x+.075,y,zz+.300),.027,22);lathe(A2,(x+.075,y,zz+.298),(0,0,1),[(0,.032),(.004,.0335),(.024,.0335),(.028,.030)],24);[rod(A2,(x+.075+.0335*math.cos(t),y+.0335*math.sin(t),zz+.302),(x+.075+.0335*math.cos(t),y+.0335*math.sin(t),zz+.322),.0016,5) for t in np.linspace(0,math.tau,18,endpoint=False)]
            for s in(-1,1):
                for q in(.060,.100,.140,.180):box(m,x+s*.085,y+.0885,zz+q+.02,.040,.004,.010,.0018)
            lab('f%d'%i,(x,y+.0893,zz+.226),.19,(0,1,0))
        for i in range(4):
            x=2.10-i*.35;m=(A2,RD,BL,A2)[i];zz=z+.016;y=-5.62;box(m,x,y,zz+.060,.31,.34,.118,.014,seg=3);box(m,x,y,zz+.176,.31,.34,.106,.014,seg=3);box(RU,x,y,zz+.121,.300,.330,.006,0)
            for s in(-1,1):box(CH,x+s*.095,y+.172,zz+.124,.034,.006,.044,.002);box(CH,x+s*.095,y+.176,zz+.136,.026,.006,.012,.002)
            path(A2,[(x-.060,y+.170,zz+.074),(x-.056,y+.196,zz+.074),(x+.056,y+.196,zz+.074),(x+.060,y+.170,zz+.074)],.0085,10);[box(m,x-.10+j*.05,y+.1705,zz+.196,.006,.003,.055,.001) for j in range(5)] if 0 else None
            lab('m%d'%i,(x,y+.1708,zz+.186),.20,(0,1,0))
        continue
    for i in range(8):
        n_=((0,1,2,3,4,6,17,16),(10,11,12,15,8,9,13,7),(5,14,22,21,18,19,20,23))[k-1][i];x=4.308-i*.474;m=((G,G,G,G,RD,RD,RD,RD),(BL,BL,BL,BL,RD,RD,RD,A),(A,A,A,A,BL,BL,BL,G))[k-1][i];y=-5.65;w_,d_=.43,.44
        box(m,x,y,z+.022,w_,d_,.012,.002);box(m,x,y-d_/2+.006,z+.105,w_,.012,.17,.003)
        for s in(-1,1):box(m,x+s*(w_/2-.006),y,z+.095,.012,d_,.15,.003)
        box(m,x,y+d_/2-.006,z+.062,w_,.012,.088,.004);box(m,x,y+d_/2-.002,z+.107,w_,.024,.010,.003)
        lab('b%d'%n_,(x+random.uniform(-.02,.02),y+d_/2+.0012,z+.058),.25,(0,1,0),up=(random.uniform(-.04,.04),0,1));fill(n_,x,y,z+.0)
    for q,t in enumerate((('VISSERIE','MOTEUR'),('COMMANDES','FREINS ET FOURCHE'),('ROUES','TRANSMISSION'))[k-1]):xx=4.308-.474*(1.5+4*q);box(A2,xx,-5.383,z-.022,.262,.006,.070,.002);lab('z'+t,(xx,-5.3795,z-.022),.255,(0,1,0))
