# v101: weapons of the two older styles made anew: Festive SMG, Rifle and Shotgun, Minimal Bauble Launcher and Star Cannon,
# and the Minimal Icicle Rifle's stock. Smooth skins in the mod's own shiny materials (paint.hpp): a surface here is one of
# those and a colour. Snow, drops and embers are the Original style's. Same frame and part numbers as guns.py.
from guns import *
HAMMER=1
PLAIN,WOOD,BRICK,FUR,METAL,LACQ,ICE=0,1,2,4,5,6,7
PER={PLAIN:1.,WOOD:9.,BRICK:11.,FUR:18.,METAL:12.,LACQ:8.,ICE:7.}   # repeats per metre (paint.hpp)
PAINT={}
def mat(name,m,c): PAINT[name]=(m,np.array([c>>16&255,c>>8&255,c&255])/255); R[name]=None
mat('pred',LACQ,0xB4262B); mat('pdeep',LACQ,0x7C1820); mat('pgreen',LACQ,0x146A48); mat('pleaf',LACQ,0x2A9150); mat('pcream',LACQ,0xF6EDD6); mat('pgold',METAL,0xF0B04A); mat('pdark',METAL,0x2A3348)
mat('psteel',METAL,0x93A0B4); mat('pblue',LACQ,0x24428C); mat('pwood',WOOD,0x98552C); mat('pfur',FUR,0xF1F4FA); mat('pblack',PLAIN,0x0C0E12); mat('mgreen',LACQ,0x1E8052); mat('mnight',LACQ,0x2A3F92); mat('mbody',LACQ,0x34405A)
mat('pbrick',BRICK,0xC4604A); mat('bred',LACQ,0xD8322A); mat('bgreen',LACQ,0x2E9A48); mat('bblue',LACQ,0x2F62C4); mat('bamber',LACQ,0xF2B23A); mat('bpurple',LACQ,0x8A3FB0); mat('psilver',METAL,0xC4CCD8)
def per(t): return PER[PAINT[t][0]] if t in PAINT else 6.
class PKit(Kit):
    def turn(s,st,t,n=32,wrap=None,y=0.,x=0.,**k):
        q=np.asarray(st,float); L=np.hypot(*np.diff(q,axis=0).T).sum(); Kit.turn(s,st,t,n,max(1,round(2*np.pi*q[:,1].max()*per(t))) if wrap is None else wrap,y=y,x=x,vrep=max(.02,L*per(t)),**k)
def loft(k,st,t,n=28,p=3.4,ends=True,warp=None,**kw):   # one smooth skin through rounded sections (z,halfwidth,halfheight,y)
    st=np.array([(tuple(q)+(0,))[:5] for q in st],float); a=np.arange(n+1)*2*np.pi/n; cs=lambda f:np.sign(f)*np.abs(f)**(2/p); G=np.zeros((len(st),n+1,3))
    for i,(z,w,h,y,x) in enumerate(st): G[i]=np.stack([x+w*cs(np.cos(a)),y+h*cs(np.sin(a)),np.full(n+1,z)],-1)
    C=np.stack([st[:,4],st[:,3],st[:,0]],-1)
    if warp: G=warp(G); C=warp(C)
    F=np.zeros((len(st)-1,n,3))
    for i in range(len(st)-1):
        for j in range(n):
            q=nrm(np.cross(G[i+1,j]-G[i,j+1],G[i+1,j+1]-G[i,j])); F[i,j]=q*(1 if q@((G[i,j]+G[i+1,j+1])/2-(C[i]+C[i+1])/2)>0 else -1)
    N=np.zeros_like(G)
    for i in range(len(st)):
        for j in range(n+1): N[i,j]=nrm(np.sum([F[u,v%n] for u in (i-1,i) if 0<=u<len(F) for v in (j-1,j)],0))
    L=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(C,axis=0),axis=1))])*per(t); tn=max(1,round(4*np.hypot(st[:,1].max(),st[:,2].max())*1.3*per(t)))
    for i in range(len(st)-1):
        for j in range(n):
            I=((i,j),(i,j+1),(i+1,j+1),(i+1,j)); f=F[i,j]; NN=np.array([N[q] for q in I]); NN=np.where(((NN@f)<.72)[:,None],f,NN); k.quad([G[q] for q in I],t,[(q[1]/n*tn,L[q[0]]) for q in I],n=NN,**kw)
    if ends:
        for i,o in ((0,1),(-1,-2)):
            d=nrm(C[i]-C[o])
            for j in range(n): k.put([[C[i],G[i,j],G[i,j+1]]],[[d]*3],[[[.5,.5],[.5+.2*np.cos(a[j]),.5-.2*np.sin(a[j])],[.5+.2*np.cos(a[j+1]),.5-.2*np.sin(a[j+1])]]],t,**kw)
def rnd(z0,z1,w,h,y,r=.004): return [(z0,w-r,h-r,y),(z0+r*.3,w-r*.3,h-r*.3,y),(z0+r,w,h,y),(z1-r,w,h,y),(z1-r*.3,w-r*.3,h-r*.3,y),(z1,w-r,h-r,y)]
def band(k,st,z0,z1,t,by=.0011,r=.0015,n=28,p=3.0):   # a band lying on a lofted body
    st=np.array(st,float); o=np.argsort(st[:,0]); f=lambda z,j:np.interp(z,st[o,0],st[o,j]); q=[(z0,-.0004),(z0+r*.4,by*.7),(z0+r,by),(z1-r,by),(z1-r*.4,by*.7),(z1,-.0004)]
    loft(k,[(z,f(z,1)+b,f(z,2)+b,f(z,3)) for z,b in q],t,n,p)
def tor(k,z,r,w,t='pgold',y=0.,x=0.,n=32,m=8):
    b=np.arange(m+1)*2*np.pi/m; k.turn([(z-w*np.cos(q),r+w*np.sin(q)) for q in b],t,n,x=x,y=y)
def hoop(k,z,r,y,t='pgold',w=.006,h=.0022,n=36): k.turn([(z-w,r-.0012),(z-w,r+h*.6),(z-w*.6,r+h),(z+w*.6,r+h),(z+w,r+h*.6),(z+w,r-.0012)],t,n,y=y)
def pgrip(k,lean,t='pwood',cap='pgold',w=.0125,h=.108,d=.0200):
    k.at=T(rx=lean)@T(rx=90); loft(k,[(-.006,w*.95,d*1.05,0),(.012,w*.92,d*.96,.001),(.034,w*.93,d*.88,.002),(.060,w*1.02,d*.95,.000),(h-.020,w*1.02,d*1.02,-.002),(h-.008,w*1.04,d*1.10,-.003)],t,22,2.8); loft(k,rnd(h-.010,h,w*1.12,d*1.18,-.003,.003),cap,22,2.8); k.at=np.eye(4)
def tguard(k,t='pgold',z0=.016,z1=.078,y=-.030,top=.004):
    P=np.array([(0,top,z1),(0,-.012,z1+.002),(0,-.024,z1-.007),(0,y,z1-.022),(0,y,z0+.016),(0,y*.85,z0+.004),(0,y*.55,z0-.002)]); q=np.linspace(0,1,17); g=np.linspace(0,1,7)
    k.tube([(0,np.interp(a,g,P[:,1]),np.interp(a,g,P[:,2]),.0027) for a in q],t,10); k.tube([(0,.004,.050,.0030),(0,-.006,.0465,.0028),(0,-.014,.048,.0025),(0,-.020,.053,.0018)],t,8)
def rbow(k,x,y,z,s,t,dark,edge='pgold'):   # a real ribbon: broad curved loops with a gold hem, two cut tails
    w=.0105; q=np.linspace(0,1,15); X=np.interp(q,[0,.18,.36,.5,.64,.82,1],[0,.013,.028,.036,.031,.015,0]); Y=np.interp(q,[0,.18,.36,.5,.64,.82,1],[.001,.013,.0205,.013,.004,.0005,0]); f=lambda i:w*(.42+.58*np.sin(np.pi*min(1,max(0,q[i])))**.6)
    for sx in (-1,1):
        for i in range(14):
            for lo,hi,tt in ((-1,-.84,edge),(-.84,.84,t if i<7 else dark),(.84,1,edge)):
                P=np.array([[x+sx*X[i]*s,y+Y[i]*s,z+lo*f(i)*s],[x+sx*X[i+1]*s,y+Y[i+1]*s,z+lo*f(i+1)*s],[x+sx*X[i+1]*s,y+Y[i+1]*s,z+hi*f(i+1)*s],[x+sx*X[i]*s,y+Y[i]*s,z+hi*f(i)*s]]); N=nrm(np.cross(P[1]-P[0],P[3]-P[0])); N=N*(1 if (N[1]>0)==(i<7) else -1); k.quad(P,tt,n=np.tile(N,(4,1)))
        for i in range(4):   # the tails lie along the weapon, to the back
            g_=lambda u:np.array([x+sx*(.003+.017*u)*s,y+(.0025-.006*u*u)*s,z-(.004+.036*u)*s]); d=np.array([sx*.0058,-.0012,.0026])*s; A,B_=g_(i/4),g_((i+1)/4); k.quad(np.array([A-d,B_-d,B_+d+([0,0,-.005*s] if i==3 else 0),A+d]),t,n=np.tile(nrm(np.array([sx*.25,1.,-.2])),(4,1)))
    loft(k,rnd(z-.0085*s,z+.0085*s,.0072*s,.0066*s,y+.004*s,.003*s),t,16,2.6)
def garland(k,pts,r=.0060,seed=2):   # fir twigs: short needles round a cord
    g=np.random.default_rng(seed); pts=np.array(pts,float); L=np.linalg.norm(np.diff(pts,axis=0),axis=1); n=int(L.sum()/.0024); S=np.concatenate([[0],np.cumsum(L)]); tt=np.linspace(0,S[-1],n); C=np.stack([np.interp(tt,S,pts[:,j]) for j in range(3)],-1); D=nrm(np.gradient(C,axis=0))
    for c,d in zip(C,D):
        for _ in range(3):
            v=nrm(g.normal(size=3)+d*.6); w=nrm(np.cross(v,d))*.0012; e=c+v*r*(.8+.5*g.random()); k.put([[c-w,c+w,e]],[[nrm(v+[0,.5,0])]*3],[[[.1,.1],[.2,.1],[.1,.2]]],'pleaf',tint=np.array([.75,.9,.7])*(.55+.55*g.random()))
def bulbs(k,pts,r=.0048,cols=('bred','bamber','bgreen','bblue')):
    for i,p in enumerate(pts): k.turn([(p[2]-.0022,.0024),(p[2]+.0022,.0024)],'pgold',8,x=p[0],y=p[1]); k.ball(p[0],p[1]+r*.9,p[2],r,cols[i%len(cols)],12,8,sy=1.3)
def cane(k,pts,seg=24,once=.085,red='pred',white='pcream'):   # a candy cane: (y,z,r); a broad and a thin red wound round cream
    P=np.array(pts,float); s=np.concatenate([[0],np.cumsum(np.hypot(*np.diff(P[:,:2],axis=0).T))]); u=np.concatenate([np.linspace(a,b,max(2,int((b-a)/.0045)+1))[:-1] for a,b in zip(s,s[1:])]+[[s[-1]]])
    m=np.zeros_like(P); m[1:-1]=(P[2:]-P[:-2])/(s[2:]-s[:-2])[:,None]; m[0]=(P[1]-P[0])/(s[1]-s[0]); m[-1]=(P[-1]-P[-2])/(s[-1]-s[-2]); Q=[]
    for v in u:
        i=min(len(s)-2,np.searchsorted(s,v,'right')-1); h=s[i+1]-s[i]; t=(v-s[i])/h; Q.append((2*t**3-3*t*t+1)*P[i]+(t**3-2*t*t+t)*h*m[i]+(3*t*t-2*t**3)*P[i+1]+(t**3-t*t)*h*m[i+1])
    Q=np.array(Q); D=nrm(np.gradient(Q[:,:2],axis=0)); run=np.concatenate([[0],np.cumsum(np.hypot(*np.diff(Q[:,:2],axis=0).T))]); pat=[1,1,1,1,1,0,0,1,0,0,0,0]
    def c(i,j): a=2*np.pi*(j/seg+run[i]/once); n=np.array([np.cos(a),np.sin(a)*D[i,1],-np.sin(a)*D[i,0]]); return np.array([0,Q[i,0],Q[i,1]])+n*Q[i,2],n
    for i in range(len(Q)-1):
        for j in range(seg):
            q=[c(i,j),c(i,j+1),c(i+1,j+1),c(i+1,j)]; k.quad([a for a,_ in q],red if pat[j%12] else white,[(j/seg,run[i]*8),((j+1)/seg,run[i]*8),((j+1)/seg,run[i+1]*8),(j/seg,run[i+1]*8)],n=np.array([b for _,b in q]))
    return Q
def holly(k,x,y,z,s=1.):   # on his side of the weapon: two folded leaves standing off it, three berries
    W=[1.2,5.6,3.6,7.4,4.8,6.6,3.0,3.6,0]
    for d in (-1,1):
        g=lambda j,q:np.array([x-(.0012+.0034*np.sin(np.pi*j/8)*(1 if q==0 else .30))*s,y+(.0035*j/8+.001*q*W[j])*s,z+d*(.002+.030*j/8)*s])
        for j in range(8):
            for q in (-1,1): P=np.array([g(j,0),g(j+1,0),g(j+1,q),g(j,q)]); N=nrm(np.cross(P[1]-P[0],P[2]-P[0])); k.quad(P,'pleaf',n=np.tile(N*(1 if N[0]<0 else -1),(4,1)),tint=(1,1,1) if q>0 else (.72,.78,.75))
    for dy,dz in ((.0030,-.0036),(.0026,.0040),(-.0036,.0004)): k.ball(x-.0030*s,y+dy*s,z+dz*s,.0040*s,'bred',12,8)
def panel(k,sx,x,y,z,hz,hy,face,rim='pgold'):   # an inlaid panel in a gold frame, on one side
    k.at=T(sx*x,y,z,ry=sx*90); loft(k,[(-.001,hz,hy,0),(.0014,hz,hy,0),(.0020,hz-.0012,hy-.0012,0)],rim,32,6); loft(k,[(.001,hz-.0028,hy-.0028,0),(.0025,hz-.0028,hy-.0028,0)],face,32,6); k.at=np.eye(4)
def stars(k,sx,x,y,zs,t='pgold'):
    for z,r in zs: k.at=T(sx*x,y,z,ry=sx*90); k.star(0,0,0,r,t=t,d=.26,face=1); k.at=np.eye(4)

def f_smg():
    k=PKit(); y=.033; B=[(-.104,.0205,.0240,y),(.162,.0205,.0240,y)]
    loft(k,rnd(-.104,.162,.0200,.0235,y,.006),'pgreen',36)
    for z in (-.090,.150): band(k,B,z-.007,z+.007,'pgold',.0010,.002,36,3.4)
    panel(k,-1,.0195,y+.001,.030,.058,.0128,'pred'); stars(k,-1,.0220,y+.001,((-.006,.0058),(.030,.0086),(.066,.0058)))
    panel(k,1,.0195,y+.001,.030,.058,.0128,'pred'); stars(k,1,.0220,y+.001,((-.006,.0058),(.030,.0086),(.066,.0058)))
    k.turn([(.162,.0185),(.166,.0205),(.172,.0205),(.174,.0165)],'pred',y=.028); k.turn([(.172,.0135),(.300,.0135)],'pgold',20,y=.028)
    g=np.random.default_rng(3); k.id=TRIM                                          # tinsel: hundreds of thin bright strips; it twirls with every shot
    for i in range(680):
        z=.176+.120*g.random(); a=g.random()*6.283; o=np.array([np.cos(a),np.sin(a),0]); s_=np.array([-np.sin(a),np.cos(a),0]); b=np.array([0,.028,z])+o*.0125; e=b+o*(.0070+.0036*g.random())+np.array([0,0,(g.random()-.5)*.014])+s_*(g.random()-.5)*.006; w=nrm(s_*(g.random()-.5)+np.array([0,0,1])*(g.random()-.5))*.0012; k.put([[b-w,b+w,e]],[[nrm(o+(g.random(3)-.5)*1.1)]*3],[[[.3,.3],[.5,.3],[.4,.5]]],'pgold' if i%3 else 'bred')
    k.id=0
    k.turn([(.298,.0165),(.301,.0205),(.308,.0205),(.312,.0130)],'pred',y=.028); k.turn([(.310,.0118),(.348,.0112),(.362,.0150),(.374,.0205),(.379,.0212),(.380,.0195)],'pgold',y=.029); k.turn([(.380,.0195),(.352,.009)],'pblack',y=.029,cb='pblack')
    k.tube([(0,.040,.340,.0020),(0,.056,.340,.0018)],'pgold',8); k.at=T(0,.063,.340); tor(k,0,.0072,.0015,n=22,m=8); k.at=np.eye(4)
    loft(k,rnd(.166,.264,.0125,.0150,.001,.004),'pgreen',24); loft(k,rnd(.164,.266,.0136,.0045,-.013,.002),'pgold',24)   # what his left hand holds
    k.id=CLIP; k.at=T(-.013,-.044,.110,ry=90); loft(k,rnd(0,.026,.0385,.0385,0,.005),'pred',40,2)       # the drum
    for z in (.004,.022): tor(k,z,.0385,.0022,n=40)
    for z,f_ in ((-.0004,-1),(.0264,1)): tor(k,z,.0290,.0012,n=36,m=6); k.star(0,0,z,.0205,t='pgold',d=.16,face=f_)
    k.at=np.eye(4); k.id=0; loft(k,rnd(.094,.126,.0095,.0130,-.004,.003),'pdark',20,4)
    k.id=SLIDE; k.tube([(-.014,.0505,.128,.0024),(-.0255,.0525,.128,.0024)],'pgold',8); k.ball(-.0275,.0528,.128,.0056,'bred',14,10); k.id=0
    S=[(-.004,.0135,.0165,-.002),(.030,.0125,.0150,-.004),(.070,.0130,.0170,-.007),(.120,.0150,.0225,-.011),(.170,.0170,.0290,-.015),(.206,.0178,.0325,-.017)]
    k.at=T(0,.031,-.104,rx=-4)@T(ry=180); loft(k,S,'pwood',32,3.0); loft(k,rnd(.204,.216,.0186,.0338,-.017,.003),'pgold',32,3.0); band(k,S,-.003,.008,'pgold'); band(k,S,.080,.090,'pgold'); k.at=np.eye(4)
    k.id=DETAIL; rbow(k,0,y+.0232,-.050,.92,'pred','pdeep'); k.id=0
    garland(k,[(0,y+.0245,.140),(0,y+.0245,.000)],.0075); bulbs(k,[((-1)**i*.0050,y+.0275,.130-.0215*i) for i in range(6)],.0048)
    pgrip(k,-14); tguard(k); return k

def f_rifle():
    k=PKit(); y=.029; B=[(-.062,.0172,.0215,y),(.168,.0172,.0215,y)]
    loft(k,rnd(-.062,.168,.0168,.0210,y,.006),'pred',36)
    for z in (-.050,.156): band(k,B,z-.006,z+.006,'pgold',.0010,.002,36,3.4)
    for sx in (-1,1): panel(k,sx,.0163,y+.001,.040,.066,.0132,'pcream')
    holly(k,-.0186,y+.0005,.030,1.0); stars(k,-1,.0188,y+.001,((-.012,.0056),(.072,.0056))); stars(k,1,.0188,y+.001,((-.012,.0056),(.030,.0086),(.072,.0056)))
    cane(k,[(.036,.160,.0150),(.034,.172,.0176),(.032,.230,.0180),(.032,.330,.0178),(.032,.396,.0165)])
    hoop(k,.176,.0176,.034); hoop(k,.392,.0166,.032)
    S=[(.206,.0150,.0140,.012),(.216,.0166,.0166,.012),(.290,.0170,.0172,.012),(.366,.0160,.0160,.013),(.378,.0140,.0130,.014)]; loft(k,S,'pgreen',30,2.8)   # what his left hand holds
    for z in (.226,.358): band(k,S,z-.0035,z+.0035,'pgold')
    k.turn([(.390,.0100),(.660,.0088)],'pdark',24,y=.033); hoop(k,.520,.0094,.033,w=.005)
    k.turn([(.652,.0092),(.660,.0112),(.668,.0118),(.684,.0118),(.696,.0152),(.702,.0156),(.702,.0100)],'pgold',28,y=.033); k.turn([(.702,.0100),(.680,.006)],'pblack',20,y=.033,cb='pblack')
    k.tube([(0,.040,.612,.0022),(0,.058,.612,.0018)],'pgold',8); k.star(0,.063,.6125,.0078,t='pgold',d=.35); k.star(0,.063,.6115,.0078,t='pgold',d=.35,face=1)
    hoop(k,.612,.0090,.033,w=.004); k.id=TRIM; k.at=T(0,.021,.612,rx=90); k.turn([(-.002,.0008),(.000,.0040),(.006,.0056),(.011,.0078),(.0125,.0082),(.0125,.006)],'pgold',18); k.ball(0,0,.0128,.0030,'pdeep',8,6); k.at=np.eye(4); k.id=0   # a bell
    C=cane(k,[(.029,-.056,.0150),(.0275,-.072,.0158),(.021,-.120,.0166),(.012,-.180,.0176),(.0005,-.240,.0184),(-.0075,-.275,.0186),(-.0225,-.308,.0184),(-.047,-.318,.0180),(-.068,-.302,.0174),(-.074,-.276,.0168)])
    q=C[-1]; k.ball(0,q[0],q[1],q[2],'pcream',18,10); hoop(k,-.064,.0162,.029,w=.007,h=.0026)
    k.id=DETAIL; rbow(k,0,y+.0212,-.020,.95,'pgreen','pdeep2'); k.id=0
    def arc(G):   # the magazine curves forward as it goes down
        G=np.asarray(G,float); s=np.clip(G[...,2],0,.150); a=np.radians(6+36*s/.150); u=np.linspace(0,.150,61); au=np.radians(6+36*u/.150); yy=.010-np.concatenate([[0],np.cumsum(np.cos((au[1:]+au[:-1])/2)*np.diff(u))]); zz=.112+np.concatenate([[0],np.cumsum(np.sin((au[1:]+au[:-1])/2)*np.diff(u))]); f=G[...,2]-s
        return np.stack([G[...,0],np.interp(s,u,yy)+G[...,1]*np.sin(a)-f*np.cos(a),np.interp(s,u,zz)+G[...,1]*np.cos(a)+f*np.sin(a)],-1)
    M=[(.0,.0090,.0165,0)]+[(.0125*i,.0092,.0168,0) for i in range(1,12)]+[(.146,.0092,.0168,0)]; k.id=CLIP; loft(k,M,'pgreen',26,4.,warp=arc)
    for z0,z1 in ((.094,.106),(.142,.152)): loft(k,[(z0,.0088,.0164,0),(z0+.001,.0102,.0180,0),(z1-.001,.0102,.0180,0),(z1,.0088,.0164,0)],'pgold',26,4.,warp=arc)
    k.id=SLIDE; k.tube([(-.013,.0450,.128,.0023),(-.0235,.0470,.128,.0023)],'pgold',8); k.ball(-.0255,.0474,.128,.0054,'pgold',14,10); k.id=0
    pgrip(k,-17); tguard(k); return k

def f_shotgun():
    k=PKit(); ga=.049
    W_,H_,Y_=.0215,.0300,.027; Z0,Z1=-.058,.168; pr=11.
    for sx in (-1,1): k.quad([[sx*W_,Y_+H_,Z0],[sx*W_,Y_+H_,Z1],[sx*W_,Y_-H_,Z1],[sx*W_,Y_-H_,Z0]],'pbrick',[(v*pr*1.02,z*pr) for z,v in ((Z0,0),(Z1,0),(Z1,2*H_),(Z0,2*H_))],n=np.tile([sx*1.,0,0],(4,1)))
    k.quad([[-W_,Y_-H_,Z0],[-W_,Y_-H_,Z1],[W_,Y_-H_,Z1],[W_,Y_-H_,Z0]],'pbrick',[(v*pr,z*pr) for z,v in ((Z0,0),(Z1,0),(Z1,2*W_),(Z0,2*W_))],n=np.tile([0,-1.,0],(4,1)))
    for z in (-.057,.167): loft(k,rnd(z-.0045,z+.0045,.0230,.0314,.027,.0015),'pgold',28,8)
    for sx in (-1,1):
        for y_ in (-.0025,): k.tube([(sx*W_,y_,Z0,.0018),(sx*W_,y_,Z1,.0018)],'pgold',8)
    loft(k,rnd(-.067,.177,.0268,.0050,.0605,.002),'pwood',28,6); loft(k,rnd(-.064,.174,.0250,.0018,.0550,.001),'pgold',28,6)
    for sx in (-1,1):   # the hearth: embers behind a small grate
        X=sx*.0216; A=[(.045+.027*np.cos(t),.028+.016*np.sin(t)) for t in np.linspace(0,np.pi,17)]; A=[(.072,.006)]+A+[(.018,.006)]; c=(.045,.022)
        for (z0,y0),(z1,y1) in zip(A,A[1:]+A[:1]): k.put([[[X+sx*.0006,c[1],c[0]],[X+sx*.0006,y0,z0],[X+sx*.0006,y1,z1]]],[[[sx,0,0]]*3],[[[.5,.55],[(z0-.018)/.054,1-(y0-.006)/.038],[(z1-.018)/.054,1-(y1-.006)/.038]]],'ember',glow=.95)
        k.tube([(X+sx*.0008,y_,z_,.0026) for z_,y_ in A+A[:1]],'pgold',8,cap=False)
        for i in range(4): k.tube([(X+sx*.0016,.006,.0245+.0137*i,.0008),(X+sx*.0016,.033,.0245+.0137*i,.0008)],'pdark',6)

    loft(k,rnd(.166,.652,.0142,.0128,ga,.003),'pred',32,3.4); B=[(.16,.0142,.0128,ga),(.66,.0142,.0128,ga)]
    for z in (.182,.300,.430,.560,.644): band(k,B,z-.006,z+.006,'pgold',.0012,.002,32,3.4)
    k.turn([(.648,.0140),(.660,.0170),(.688,.0186),(.700,.0204),(.704,.0204),(.704,.0150)],'pgold',y=ga); k.turn([(.704,.0150),(.670,.013)],'pblack',y=ga,cb='pblack')
    snowcap(k,[(-.063,.0240,.004,.0650,0),(-.010,.0250,.0085,.0650,0),(.060,.0240,.006,.0650,0),(.120,.0250,.0090,.0650,0),(.173,.0240,.003,.0650,0)],hang=.007,seed=5); snowcap(k,[(.194,.0122,.002,ga+.0118,0),(.25,.0128,.0050,ga+.0118,0),(.36,.0122,.0030,ga+.0118,0),(.50,.0128,.0050,ga+.0118,0),(.630,.0122,.002,ga+.0118,0)],hang=.006,seed=6)
    k.turn([(.168,.0088),(.606,.0088)],'psteel',24,y=.021); k.turn([(.600,.0088),(.603,.0110),(.614,.0110),(.618,.0060)],'pgold',24,y=.021,cb='pgold'); loft(k,rnd(.580,.592,.0050,.0120,.032,.002),'pgold',20)
    k.id=SLIDE; k.turn([(.366,.0175),(.380,.0200),(.430,.0192),(.480,.0200),(.492,.0175)],'pred',y=.021)   # the pump: a stocking's leg
    for z in (.368,.490): k.turn([(z-.011,.0165),(z-.009,.0212),(z,.0228),(z+.009,.0212),(z+.011,.0165)],'pfur',28,y=.021)
    for sx in (-1,1): loft(k,[(q[0],q[1],q[2],q[3],sx*.0100) for q in rnd(.180,.362,.0012,.0034,.021,.0008)],'psteel',12)
    k.id=DETAIL; k.tube([(0,.000,.508,.0072),(0,-.014,.508,.0070),(0,-.024,.510,.0070),(0,-.029,.517,.0066),(0,-.030,.526,.0052)],'pred',12); k.ball(0,-.030,.527,.0054,'pcream',12,8); k.at=T(0,.000,.508,rx=90); k.turn([(-.004,.006),(-.003,.0092),(.003,.0092),(.004,.006)],'pfur',16); k.at=np.eye(4)
    k.id=0; S=[(-.006,.0150,.0205,-.002),(.030,.0140,.0190,-.004),(.080,.0145,.0215,-.007),(.140,.0165,.0290,-.012),(.200,.0180,.0375,-.017),(.234,.0184,.0410,-.018)]
    k.at=T(0,.026,-.054,rx=-8)@T(ry=180); loft(k,S,'pwood',34,3.0); loft(k,rnd(.232,.246,.0196,.0425,-.018,.003),'pgold',34,3.0); band(k,S,-.004,.009,'pgold',.0014); band(k,S,.082,.0885,'pgold'); k.at=np.eye(4)
    for sx in (-1,1): W=[(sx*.0282,.0560-.0065*abs(np.sin(np.pi*i/4)),-.060+.0145*i) for i in range(17)]; garland(k,W,.0062,3+sx); bulbs(k,[(sx*.0305,.0490-.0045*(i%2),-.052+.029*i) for i in range(8)],.0046)
    pgrip(k,-14); tguard(k); k.ball(0,ga+.0245,.655,.0042,'pgold',12,8); return k

def m_launcher():   # one clean tube, a drum of baubles you can count, a stock that grows out of it
    k=PKit(); y=.040
    k.turn([(.058,.0001),(.058,.0270),(.062,.0310),(.074,.0395),(.092,.0410),(.392,.0410)],'mgreen',40,y=y)
    for z in (.102,.255): hoop(k,z,.0410,y,'psteel',.006,.0020,40)
    k.turn([(.384,.0405),(.388,.0440),(.404,.0452),(.424,.0480),(.431,.0468),(.431,.0405)],'psteel',40,y=y); k.turn([(.431,.0405),(.360,.036)],'pblack',40,y=y,cb='pblack'); k.ball(0,y,.396,.0315,'bred',22,14,sz=.7)
    S=[(-.066,.0150,.0190,.028),(-.050,.0186,.0226,.029),(.000,.0204,.0254,.030),(.050,.0232,.0282,.033),(.078,.0242,.0296,.036)]; loft(k,S,'mbody',34,3.4)
    for sx in (-1,1): stars(k,sx,.0208,.032,((.006,.0105),))
    Q=[(-.170,.0140,.0290,.012),(-.160,.0150,.0305,.012),(-.120,.0145,.0245,.018),(-.085,.0135,.0185,.024),(-.056,.0145,.0180,.028)]; loft(k,Q,'pwood',32,3.0); loft(k,rnd(-.180,-.166,.0160,.0320,.012,.003),'mbody',32,3.0); band(k,[(-.068,.0150,.0190,.028),(-.05,.0152,.0194,.028)],-.067,-.057,'psteel',.0016)
    k.id=HAMMER   # about its own axle: PartMove puts it in place
    k.turn([(-.0335,.0001),(-.0335,.0230),(-.0300,.0255),(-.0265,.0230),(-.0265,.0001)],'psteel'); k.turn([(.0265,.0001),(.0265,.0230),(.0300,.0255),(.0335,.0230),(.0335,.0001)],'psteel'); k.turn([(-.030,.0125),(.030,.0125)],'mbody',20)
    for j,t in enumerate(('bred','bamber','bgreen','bblue','bpurple','psilver')):
        a=np.radians(60*j+30); c,s=np.cos(a),np.sin(a); k.ball(.0290*c,.0290*s,-.001,.0158,t,18,12,sz=1.35); k.at=T(.0290*c,.0290*s,.020); k.turn([(-.001,.0052),(.005,.0048),(.006,.0030)],'pgold',12,cb='pgold'); k.at=np.eye(4)
    k.id=0; H=np.array([(y+.038,.166),(y+.052,.170),(y+.0605,.182),(y+.062,.198),(y+.062,.242),(y+.0605,.258),(y+.052,.270),(y+.038,.274)]); q=np.linspace(0,1,25); g=np.linspace(0,1,8); k.tube([(0,np.interp(a,g,H[:,0]),np.interp(a,g,H[:,1]),.0045) for a in q],'mbody',12)
    k.ball(0,y+.0495,.408,.0036,'pgold',12,8); pgrip(k,-18,'pwood','mbody'); tguard(k,'psteel'); return k
def m_star():
    k=PKit(); y=.042
    k.turn([(.066,.0001),(.066,.0280),(.072,.0320),(.086,.0420),(.107,.0440),(.300,.0450),(.424,.0510)],'mnight',40,y=y)
    for z,r in ((.114,.0440),(.262,.0449),(.402,.0500)): hoop(k,z,r,y,'pgold',.006,.0022,40)
    pts=np.arange(11)*np.pi/5+np.pi/2; e=lambda r:np.where(np.arange(11)%2,r*.80,r)
    for (z0,r0),(z1,r1),t in (((.418,.0500),(.446,.0680),'pgold'),((.446,.0680),(.453,.0655),'pgold'),((.453,.0655),(.450,.0540),'pgold'),((.450,.0540),(.400,.0400),'pblack')):
        A,B=e(r0),e(r1)
        for j in range(10): k.quad([[A[j]*np.cos(pts[j]),y+A[j]*np.sin(pts[j]),z0],[B[j]*np.cos(pts[j]),y+B[j]*np.sin(pts[j]),z1],[B[j+1]*np.cos(pts[j+1]),y+B[j+1]*np.sin(pts[j+1]),z1],[A[j+1]*np.cos(pts[j+1]),y+A[j+1]*np.sin(pts[j+1]),z0]],t)
    k.turn([(.402,.0410),(.402,.0001)],'pblack',30,y=y)
    S=[(-.066,.0150,.0195,.028),(-.050,.0192,.0232,.029),(.000,.0208,.0258,.031),(.055,.0238,.0288,.035),(.086,.0250,.0306,.038)]; loft(k,S,'mnight',34,3.4)
    for sx in (-1,1):
        for z,r,x_ in ((-.026,.0075,.0204),(.004,.0095,.0213),(.040,.0115,.0232)): stars(k,sx,x_,.033,((z,r),))
    Q=[(-.170,.0140,.0290,.012),(-.160,.0150,.0305,.012),(-.120,.0145,.0245,.018),(-.085,.0135,.0185,.024),(-.056,.0145,.0180,.028)]; loft(k,Q,'pwood',32,3.0); loft(k,rnd(-.180,-.166,.0160,.0320,.012,.003),'pgold',32,3.0); band(k,[(-.068,.0150,.0195,.028),(-.05,.0152,.0198,.028)],-.067,-.057,'pgold',.0016)
    H=np.array([(y+.040,.146),(y+.055,.150),(y+.064,.162),(y+.066,.178),(y+.067,.226),(y+.065,.242),(y+.056,.254),(y+.041,.258)]); q=np.linspace(0,1,25); g=np.linspace(0,1,8); k.tube([(0,np.interp(a,g,H[:,0]),np.interp(a,g,H[:,1]),.0045) for a in q],'pgold',12)
    k.id=HAMMER; k.star(0,0,.004,.0400,t='pgold',d=.22,face=1); k.star(0,0,-.004,.0400,t='pgold',d=.22,face=-1); k.ball(0,0,0,.0125,'pcream',18,12); k.id=0
    pgrip(k,-18,'pwood','pgold'); tguard(k,'pgold'); return k
def m_stock():   # the Minimal Icicle Rifle's: one piece from the front to the butt
    k=PKit(); S=[(.294,.0100,.0095,.0135),(.291,.0128,.0130,.012),(.283,.0142,.0158,.0105),(.170,.0148,.0174,.010),(.050,.0144,.0160,.0105),(-.030,.0134,.0150,.010),(-.075,.0126,.0150,.009),(-.120,.0126,.0185,.006),(-.180,.0132,.0265,.000),(-.250,.0138,.0350,-.0065),(-.330,.0142,.0420,-.0120),(-.398,.0142,.0455,-.0150)]
    loft(k,S,'mgreen',34,3.0); loft(k,[(-.396,.0136,.0450,-.015),(-.399,.0152,.0470,-.0155),(-.408,.0152,.0470,-.0155),(-.411,.0136,.0450,-.015)],'mbody',34,3.0)
    loft(k,[(-.118,.0060,.0020,.0250),(-.135,.0100,.0068,.0270),(-.200,.0112,.0080,.0310),(-.275,.0112,.0070,.0330),(-.300,.0070,.0030,.0310)],'mgreen',26,2.6,tint=(.75,.8,.8))
    for a,b,t in ((-.336,-.325,'bred'),(-.347,-.336,'pcream'),(-.358,-.347,'bred')): band(k,S,a,b,t,.0012,.0014,34)
    band(k,S,.268,.277,'pgold',.0010,.0014,34)
    for sx in (-1,1): loft(k,[(q[0],q[1],q[2],q[3],sx*.0144) for q in rnd(.075,.255,.0012,.0022,.0110,.0009)],'pgold',12)
    for j in range(3):   # a snowflake let into his side
        k.at=T(-.0141,-.004,-.232)@T(rx=60*j); loft(k,[(q[0],q[1],q[2],0) for q in rnd(-.0190,.0190,.0012,.0017,0,.0008)],'pcream',10)
        for e in (-1,1):
            for d in (-1,1): k.at=T(-.0141,-.004,-.232)@T(rx=60*j)@T(0,0,e*.0095)@T(rx=d*e*45); loft(k,[(e*q[0],q[1],q[2],0) for q in rnd(0,.0070,.0011,.0013,0,.0006)],'pcream',10)
    k.at=np.eye(4); return k
mat('pdeep2',LACQ,0x0C4630)
MORE=[f_smg,f_rifle,f_shotgun,m_launcher,m_star,m_stock]
def m_bow():   # the Minimal Candy Knife's: tied round the cane, its face to the eye, the ends hanging down
    k=PKit(); k.id=CLIP; k.at=T(0,.026,0,rx=-90); k.turn([(-.0050,.0095),(-.0046,.0112),(.0046,.0112),(.0050,.0095)],'pgreen',24)
    for z in (-.0046,.0046): tor(k,z,.0110,.0007,n=24,m=6)
    k.at=T(0,.026,-.0098,rx=-90); rbow(k,0,0,0,.92,'pgreen','pdeep2'); k.at=np.eye(4); return k
MORE.append(m_bow)
def stock(y,z,lean,S,b0,butt):   # a Minimal stock: one smooth piece of wood with three candy bands and a dark end
    k=PKit(); k.at=T(0,y,z,rx=lean)@T(ry=180); loft(k,S,'mwood',34,3.4)
    for i,t in enumerate(('bred','pcream','bred')): band(k,S,b0+.0125*i,b0+.0125*(i+1),t,.0014,.0016,34,3.4)
    e=S[-1]; loft(k,rnd(butt-.002,butt+.008,e[1]+.0010,e[2]+.0014,e[3],.0025),'pdark',34,3.4); k.at=np.eye(4); return k
mat('mwood',WOOD,0x8C5A32)
def m_stock_smg(): return stock(.030,-.110,4,[(-.014,.0082,.0150,-.004),(-.004,.0094,.0172,-.004),(.050,.0094,.0176,-.004),(.105,.0094,.0184,-.0052),(.160,.0097,.0215,-.0088),(.222,.0100,.0245,-.0115)],.050,.221)
def m_stock_rifle(): return stock(.026,-.062,7,[(-.002,.0100,.0185,-.004),(.010,.0112,.0200,-.004),(.070,.0112,.0202,-.0042),(.125,.0112,.0214,-.0056),(.185,.0114,.0252,-.0092),(.252,.0117,.0285,-.0120)],.078,.251)
def m_stock_shotgun(): return stock(.026,-.052,8,[(-.004,.0100,.0200,-.006),(.008,.0113,.0220,-.006),(.075,.0113,.0222,-.0065),(.135,.0114,.0235,-.0085),(.200,.0117,.0272,-.0130),(.270,.0120,.0305,-.0165)],.081,.269)
MORE+=[m_stock_smg,m_stock_rifle,m_stock_shotgun]
