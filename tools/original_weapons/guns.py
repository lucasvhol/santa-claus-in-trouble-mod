# The eight weapons of the Original style. Metres, round the grip: x right, y up, z along the barrel. What moves on its own
# carries the part's number of view_mesh.hpp (PartId); mouths, grips and hand places are those of the Festive models.
from kit import *
SLIDE,CLIP,TRIM,DETAIL=2,4,5,6
RED,GREEN,BLUE=(1.,.30,.22),(.30,.74,.42),(.34,.66,1.25)
CREAM,PEPPER,FROST,SOOT=(1.48,1.34,1.10),(1.15,.18,.13),(.62,1.06,1.40),(.40,.33,.36)   # v109, on 'toywood': the rifle and its bands, the Icicle Rifle, the shotgun's stock
def grip(k,lean,w=.0135,h=.108,d=.021,foot='iron',wood='plank1',tint=None):   # a crooked wooden grip in an iron shoe, held where his fist is
    k.at=T(rx=lean)@T(rx=90)   # stations go down
    # z(station) -> down; halfheight -> along the barrel
    k.slab([(-.006,w*.95,d*1.05,0),(.030,w*.86,d*.86,.002),(.070,w*1.0,d*.98,0),(h-.012,w*1.12,d*1.16,-.003)],wood,bev=.32,rep=1,tint=tint)
    k.slab([(h-.014,w*1.25,d*1.28,-.003),(h,w*1.32,d*1.36,-.004)],foot,bev=.25)
    k.at=np.eye(4)
def guard(k,z0=.018,z1=.076,y=-.028,top=.004,w=.0052):
    pts=[(0,top,z1),(0,y*.55,z1+.004),(0,y,z1-.012),(0,y,z0+.010),(0,y*.7,z0)]
    for a,b in zip(pts,pts[1:]):
        a,b=np.array(a),np.array(b); t=nrm(b-a); n=np.array([0,-t[2],t[1]])*.0022
        for q,s in ((n,1),(-n,-1)): k.quad(np.array([a+q-[w,0,0],b+q-[w,0,0],b+q+[w,0,0],a+q+[w,0,0]])[::s],'grey')
        for x,s in ((-w,1),(w,-1)): k.quad(np.array([a+n+[x,0,0],a-n+[x,0,0],b-n+[x,0,0],b+n+[x,0,0]])[::s],'grey')
    k.tube([(0,.004,.050,.0030),(0,-.006,.047,.0028),(0,-.018,.051,.0022)],'brass',6)
def bow(k,x,y,z,s=1.,t='ribbon',tails=True):   # as the presents have it: broad folded loops standing up, cut ends lying down
    w=.0105
    for sx in (-1,1):
        L=[(0,.001),(.010,.013),(.022,.021),(.033,.020),(.037,.012),(.031,.004),(.016,.000),(0,.000)]
        for i,((a,b),(c,d)) in enumerate(zip(L,L[1:])):
            f=lambda q:w*(.55+.45*min(1,q/.018)); P=np.array([[x+sx*a*s,y+b*s,z-f(a)*s],[x+sx*c*s,y+d*s,z-f(c)*s],[x+sx*c*s,y+d*s,z+f(c)*s],[x+sx*a*s,y+b*s,z+f(a)*s]])
            k.quad(P[::sx],t,((.05,i/7),(.05,(i+1)/7),(.95,(i+1)/7),(.95,i/7)),tint=(1,1,1) if i<4 else (.62,.58,.6))
        if tails:
            for zz in (-1,1):
                if zz*sx>0: continue
                P=np.array([[x,y+.002*s,z],[x+sx*.018*s,y-.001*s,z+zz*.030*s],[x+sx*.026*s,y-.002*s,z+zz*.021*s],[x+sx*.036*s,y-.002*s,z+zz*.022*s],[x+sx*.010*s,y+.002*s,z]])
                for q in ((0,1,2),(0,2,3),(0,3,4)): k.put([P[list(q)]],[[[0,1,0]]*3],[[[.1,.1],[.1,.9],[.9,.9]]],t)
    k.slab([(z-.0085*s,.0060*s,.0050*s,y+.004*s,x),(z,.0078*s,.0068*s,y+.0045*s,x),(z+.0085*s,.0060*s,.0050*s,y+.004*s,x)],t,bev=.4)
def snowcap(k,st,rep=2,hang=.012,seed=1):   # snow lying on something: stations (z,halfwidth,thickness,y,x): a soft lumpy cushion, dripping down its sides
    rng=np.random.default_rng(seed); st=np.array(st,float); L=st[-1,0]-st[0,0]; n=max(5,int(L/.020)); zs=np.linspace(st[0,0],st[-1,0],n+1); m=6
    C=lambda j:np.interp(zs,st[:,0],st[:,j]); w,h,y,x=(C(j) for j in (1,2,3,4)); a=np.linspace(0,np.pi,m+1); G=np.zeros((n+1,m+1,3))
    for i in range(n+1):
        e=np.sin(np.pi*i/n)**.35*.97+.03; l=1+.30*(rng.random(m+1)-.5); 
        G[i,:,0]=x[i]-np.sign(np.cos(a))*np.abs(np.cos(a))**.55*w[i]*(1.05 if 0<i<n else .85); G[i,:,1]=y[i]+np.sin(a)**.8*h[i]*1.7*e*l; G[i,:,2]=zs[i]
    N=np.zeros_like(G); 
    for i in range(n):
        for j in range(m):
            q=nrm(np.cross(G[i,j+1]-G[i,j],G[i+1,j]-G[i,j])); q=q*(1 if q[1]>=0 else -1)
            for u,v in ((i,j),(i+1,j),(i+1,j+1),(i,j+1)): N[u,v]+=q
    N=nrm(N)
    for i in range(n):
        for j in range(m):
            I=((i,j),(i+1,j),(i+1,j+1),(i,j+1)); k.quad([G[q] for q in I],'psnow',[(G[q][0]*9%1 if 0 else q[1]/m*.5+.2,(zs[q[0]]-zs[0])*7) for q in I],n=np.array([N[q] for q in I]))
    r=max(1,round(L/.085))
    for c in range(r):
        for sx,j in ((-1,0),(1,m)):
            for h0,h1 in ((0,.5),(.5,1)):
                z0,z1=zs[0]+L*(c+h0)/r,zs[0]+L*(c+h1)/r; f=lambda z,q:np.interp(z,zs,G[:,j,q]); o=sx*.0009
                k.quad([[f(z0,0)+o,f(z0,1)+.002,z0],[f(z1,0)+o,f(z1,1)+.002,z1],[f(z1,0)+o*.6,f(z1,1)-hang*1.5,z1],[f(z0,0)+o*.6,f(z0,1)-hang*1.5,z0]],'drip',((h0,.02),(h1,.02),(h1,1),(h0,1)),n=np.tile(nrm(np.array([sx,.6,0.])),(4,1)))
def lights(k,pts,cols=('red','amber','green','blue'),r=.0052):   # fairy lights: little glowing bulbs on a dark cord
    pts=np.array(pts,float); mid=[]
    for a,b in zip(pts,pts[1:]): mid+=[[*a,.0011],[*((a+b)/2-[0,.003,0]),.0011]]
    k.tube(mid+[[*pts[-1],.0011]],'black',4,cap=False)
    for i,p in enumerate(pts): k.turn([(p[2]-.0024,.0022),(p[2]+.0024,.0022)],'brass',5,x=p[0],y=p[1]+.0008); k.ball(p[0],p[1]+r*.95,p[2],r,cols[i%len(cols)],7,5,sy=1.35,glow=.38)
def key(k,x,y,z,s=1.):   # a wind-up key out of his side
    k.tube([(x+.016,y,z,.0036*s),(x-.012*s,y,z,.0036*s)],'brass',7)
    for sy in (-1,1):
        c=np.array([x-.0170*s,y+sy*.0112*s,z]); a=np.arange(9)*np.pi/4+np.pi/8; o,i_=.0128*s,.0056*s; e=lambda r,q,d:c+[r*np.cos(a[q]),r*np.sin(a[q]),d*.0026*s]
        for q in range(8):
            for d in (-1,1): k.quad([e(i_,q,d),e(o,q,d),e(o,q+1,d),e(i_,q+1,d)][::d],'brass',((.2,.2),(.2,.8),(.5,.8),(.5,.2)),n=np.tile([0,0,d*1.],(4,1)))
            for r,f in ((o,1),(i_,-1)): k.quad([e(r,q,-1),e(r,q,1),e(r,q+1,1),e(r,q+1,-1)][::f],'brass',((.2,.4),(.4,.4),(.4,.5),(.2,.5)))
def frill(k,z0,r0,z1,r1,y,t,n=10,rep=2):   # crimped paper: every other fold stands out
    a=np.arange(2*n+1)*np.pi/n; f=np.where(np.arange(2*n+1)%2,.80,1.12); e=lambda z,r,q,o:np.array([r*(f[q]*o+1-o)*np.cos(a[q]),y+r*(f[q]*o+1-o)*np.sin(a[q]),z])
    for q in range(2*n): k.quad([e(z0,r0,q,.4),e(z1+(.003 if q%2 else 0),r1,q,1),e(z1+(0 if q%2 else .003),r1,q+1,1),e(z0,r0,q+1,.4)],t,((q/n*rep/2%1,0),(q/n*rep/2%1,1),(q/n*rep/2%1+.09,1),(q/n*rep/2%1+.09,0)))
def cogwheel(k,y,z,r=.036,w=.0125,teeth=9):   # a cast wheel with square teeth, turning about x: the drum
    k.at=T(0,y,z,ry=90); k.turn([(-w*.7,.012),(-w*.7,r*.80),(-w,r*.84),(-w,r),(w,r),(w,r*.84),(w*.7,r*.80),(w*.7,.012)],'iron',18,6)
    k.turn([(-w*1.25,.0001),(-w*1.25,.0105),(-w,.0125),(w,.0125),(w*1.25,.0105),(w*1.25,.0001)],'brass',10,2)
    for j in range(teeth):
        k.at=T(0,y,z,ry=90)@T(rz=360/teeth*j)@T(ry=90)@T(rx=90); k.slab([(-r-.0095,w*.80,.0052,0),(-r+.002,w*.92,.0078,0)],'iron',bev=.2)
    for j in range(5):
        for sx in (-1,1): a=2*np.pi*j/5; k.at=T(sx*w*.72,y+.0205*np.cos(a),z+.0205*np.sin(a)); k.ball(0,0,0,.0035,'brass',6,4)
    k.at=np.eye(4)
def shotgun():     # Chimney Shotgun: bricks, a stone cap with snow, a plank stock with iron bands
    k=Kit()
    k.slab([(-.058,.0205,.0300,.026),(-.030,.0215,.0310,.027),(.110,.0195,.0275,.029),(.172,.0215,.0305,.029)],'rbrick',rep=2,bev=.10)
    k.slab([(-.066,.0245,.0060,.0600),(.060,.0232,.0052,.0585),(.180,.0250,.0062,.0605)],'carved',bev=.2,rep=1)
    
    for sx in (-1,1):   # the hearth: a glowing arch in an iron frame, both sides
        X=sx*.0222; A=[(.030+.026*np.cos(t),.030+.014*np.sin(t)) for t in np.linspace(0,np.pi,7)]; A=[(.056,.008)]+A+[(.004,.008)]; c=(.030,.022)
        for (z0,y0),(z1,y1) in zip(A,A[1:]+A[:1]):
            k.put([[[X,c[1],c[0]],[X,y0,z0],[X,y1,z1]]],[[[sx,0,0]]*3],[[[.5,.55],[(z0-.004)/.052,1-(y0-.008)/.036],[(z1-.004)/.052,1-(y1-.008)/.036]]],'ember',glow=.9)
            o=lambda z_,y_,e:np.array([X+sx*e[1],c[1]+(y_-c[1])*e[0],c[0]+(z_-c[0])*e[0]]); k.quad([o(z0,y0,(.96,.0022)),o(z1,y1,(.96,.0022)),o(z1,y1,(1.17,.0022)),o(z0,y0,(1.17,.0022))],'iron',n=np.tile([sx*1.,0,0],(4,1))); k.quad([o(z0,y0,(1.17,.0022)),o(z1,y1,(1.17,.0022)),o(z1,y1,(1.17,-.003)),o(z0,y0,(1.17,-.003))],'iron')
        for z in (() if sx<0 else (.018,.030,.042)): k.quad([[X+sx*.001,.008,z-.0012],[X+sx*.001,.008,z+.0012],[X+sx*.001,.041,z+.0012],[X+sx*.001,.041,z-.0012]],'black',n=np.tile([sx*1.,0,0],(4,1)))
    # v106: its near side is a stove's grate that falls open (hinged below): he feeds it through there
    k.id=DETAIL; X=-.0252; w=.0013
    for z in (.0060,.0220,.0380,.0540): h=.030+.0125*np.sqrt(max(0,1-((z-.030)/.026)**2)); k.tube([(X,.0085,z,w),(X,h,z,w)],'iron',5)
    for y,a,b in ((.0095,.004,.056),(.0250,.0045,.0555)): k.tube([(X-.0004,y,a,w*1.15),(X-.0004,y,b,w*1.15)],'iron',5)
    k.tube([(X,.030+.014*np.sin(t),.030+.026*np.cos(t),w*1.15) for t in np.linspace(0,np.pi,9)],'iron',5); k.ball(X-.0042,.0385,.030,.0036,'brass',7,5); k.id=0
    k.slab([(.168,.0225,.0185,.047),(.400,.0190,.0160,.049),(.640,.0215,.0185,.049)],'rbrick',rep=3,bev=.10)
    k.slab([(.632,.0270,.0235,.049),(.650,.0282,.0245,.049),(.672,.0262,.0230,.049)],'iron',bev=.16)
    k.turn([(.668,.0165),(.704,.0190)],'iron',10,2,y=.049); k.turn([(.704,.0190),(.704,.0135),(.672,.0125)],'black',10,y=.049,cb='black')
    snowcap(k,[(.185,.0200,.0030,.0645,0),(.250,.0205,.0085,.0640,0),(.330,.0190,.0050,.0635,0),(.430,.0195,.0095,.0640,0),(.540,.0195,.0050,.0650,0),(.622,.0210,.0080,.0660,0)],hang=.013,seed=3)
    snowcap(k,[(-.055,.0225,.0030,.0655,0),(-.005,.0235,.0090,.0645,0),(.070,.0225,.0060,.0635,0),(.150,.0238,.0085,.0655,0),(.176,.0235,.0030,.0665,0)],hang=.011)
    k.turn([(.172,.0105),(.610,.0098)],'grey',8,1,y=.018); k.slab([(.590,.0135,.0245,.030),(.606,.0135,.0245,.030)],'iron')
    # the pump: a stocking of his red cloth between two white cuffs
    k.id=SLIDE; k.turn([(.372,.0185),(.384,.0212),(.430,.0200),(.476,.0214),(.488,.0190)],'cloth',10,1,y=.019)
    for z in (.362,.486): k.turn([(z-.010,.0165),(z-.008,.0235),(z+.008,.0240),(z+.011,.0165)],'snow',10,2,y=.019)
    # the stock
    k.id=0
    k.at=T(0,.026,-.050,rx=-8)@T(ry=180)
    k.slab([(-.006,.0165,.0215,-.002),(.050,.0150,.0195,-.004),(.120,.0165,.0265,-.009),(.232,.0185,.0415,-.018)],'toywood',bev=.24,tint=SOOT)
    for z,w,h,y in ((.012,.0180,.0232,-.002),(.112,.0184,.0282,-.0085)): k.slab([(z-.008,w,h,y),(z+.008,w,h*1.03,y)],'iron',bev=.22)
    k.slab([(.228,.0205,.0435,-.018),(.246,.0210,.0450,-.019)],'iron',bev=.2)
    k.at=np.eye(4); lights(k,[(-.0262,.0572+.002*(i%2),-.055+.045*i) for i in range(6)]); grip(k,-14,wood='toywood',tint=SOOT); guard(k); k.star(0,.082,.655,.0085,d=.3); return k
def on(z,a,r,y=.041):   # a place on the barrel: x round it, y along it to the front, z straight out; a in degrees, 90 on top
    c,s=np.cos(np.radians(a)),np.sin(np.radians(a)); M=np.eye(4); M[:3,0]=(-s,c,0); M[:3,1]=(0,0,1); M[:3,2]=(c,s,0); M[:3,3]=(r*c,y+r*s,z); return M
def rivets(k,z,r,n,t='brass',s=.0032,a0=0,y=.041,way=0):   # studs round the barrel; way -1 / 1: on its back or front face
    for j in range(n):
        q=a0+360*j/n; a=np.radians(q); k.at=on(z,q,r-.0004,y=y) if not way else T(r*np.cos(a),y+r*np.sin(a),z,ry=180 if way<0 else 0)
        for i in range(5):   # a low cap of five sides
            c=[np.array([s*e*np.cos(w),s*e*np.sin(w),h]) for e,h in ((1.05,0),(.72,s*.75)) for w in (i*2*np.pi/5,(i+1)*2*np.pi/5)]; nn=[nrm(np.array([p_[0],p_[1],s*b])) for p_,b in zip(c,(.35,.35,1.1,1.1))]; top=np.array([0,0,s*1.0])
            k.quad([c[0],c[1],c[3],c[2]],t,((.1,.75),(.3,.75),(.3,.4),(.1,.4)),n=np.array([nn[0],nn[1],nn[3],nn[2]])); k.put([[c[2],c[3],top]],[[nn[2],nn[3],[0,0,1.]]],[[[.1,.4],[.3,.4],[.2,.25]]],t)
    k.at=np.eye(4)
def crescent(k,r,t='star',d=.0028,tip=50,n=9):   # a moon lying in its own xy, open to +x
    p=np.radians(tip); x,y=r*np.cos(p),r*np.sin(p); cx=.42*r; ri=np.hypot(x-cx,y); q=np.arctan2(y,x-cx); A=np.linspace(p,2*np.pi-p,n+1); B=np.linspace(q,2*np.pi-q,n+1)
    O=np.stack([r*np.cos(A),r*np.sin(A),0*A],-1); I=np.stack([cx+ri*np.cos(B),ri*np.sin(B),0*B],-1); M=(O+I)/2; w=np.linalg.norm(O-I,axis=1); w=w/w.max()
    for f in (-1,1):
        H=M+np.stack([0*w,0*w,f*d*w],-1)
        for i in range(n):
            for P_,uv in (([O[i],O[i+1],H[i+1],H[i]],((.1,.2),(.2,.2),(.2,.5),(.1,.5))),([H[i],H[i+1],I[i+1],I[i]],((.1,.5),(.2,.5),(.2,.85),(.1,.85)))):
                P_=np.array(P_); N=nrm(np.cross(P_[1]-P_[0],P_[2]-P_[0])+np.cross(P_[2]-P_[0],P_[3]-P_[0])+1e-12); N=N*(1 if N[2]*f>0 else -1); k.quad(P_,t,uv,n=np.tile(N,(4,1)))
ARMS=(((.50,.50),(1.,.50),(0,.115)),((.50,.50),(0,.49),(0,.115)),((.50,.50),(.495,0),(.105,0)),((.50,.50),(.50,1.),(.115,0)))   # the four straight branches of the game's snowy fir: root, end, half width
def branch(k,L,w,arm=0,lift=.35,droop=.0,tint=(1,1,1)):   # one fir branch: out of the ground (local z), bending over to +y; folded along its middle
    a,b,h=(np.array(q,float) for q in ARMS[arm]); st=[(.04,0.,.0),(.5,.55,.30),(1.,1.,.42)]; pr=None
    for f,out,up in st:
        y_=L*out; z_=L*(lift*np.sin(np.pi*.5*f)*1.15-droop*f*f); m=np.array([0,y_,z_]); u=a+(b-a)*(.06+.94*f); W=w*(.55+.45*min(1,f*2)); row=(m,m+[W,0,-W*.35],m+[-W,0,-W*.35],u,u+h*(.6+.4*min(1,f*2)),u-h*(.6+.4*min(1,f*2)))
        if pr is not None:
            for s,e in ((1,4),(2,5)):
                P_=np.array([pr[0],row[0],row[s],pr[s]]); N=nrm(np.cross(P_[1]-P_[0],P_[2]-P_[0])); N=N*(1 if N[2]>0 else -1); N=nrm(N+[0,0,.6]); k.quad(P_,'fir',(pr[3],row[3],row[e],pr[e]),n=np.tile(N,(4,1)),tint=tint)
        pr=row
def launcher():    # Bauble Launcher (v109): a toy maker's barrel of honey wood: painted bands, rivets, a garland of the game's own fir, glass baubles
    k=Kit(); y=.041; HON=(1.85,1.22,.50); HO1=(1.5,1.15,.6)
    k.slab([(-.075,.0205,.0170,.006),(.020,.0190,.0150,.006),(.118,.0215,.0165,.004)],'plank1',bev=.3,tint=HO1)
    k.turn([(-.108,.036),(-.090,.0425),(-.040,.0445),(.030,.0440),(.066,.0415)],'hplank',12,2,y=y,tint=HON)
    # its back: an iron hoop with rivets, a brass ring, the great painted bauble in it
    k.turn([(-.116,.0395),(-.116,.0450),(-.110,.0480),(-.092,.0480),(-.088,.0420)],'iron',12,4,y=y); k.turn([(-.1090,.0338),(-.1140,.0338),(-.1200,.0352),(-.1200,.0382),(-.1165,.0400)],'brass',12,1,y=y,tint=(1.35,)*3)
    rivets(k,-.1160,.0427,6,s=.0034,a0=0,way=-1); rivets(k,-.101,.0482,6,s=.0034,a0=30)
    k.turn([(-.110,.0350),(-.1101,.0001)],'black',12,y=y,flip=True)
    k.ball(0,y-.002,-.112,.0265,'dred',14,8,sz=.72);
    k.at=T(0,y+.0225,-.113,rx=-90); k.turn([(0,.0088),(.0062,.0078)],'brass',9,1,cb='brass'); k.at=np.eye(4)
    # the hoop in its middle and the garland over it
    k.turn([(-.030,.0440),(-.029,.0475),(-.013,.0475),(-.012,.0440)],'iron',12,4,y=y); rng=np.random.default_rng(5)
    for j in range(13):   # two rows of branches, one to the back and one to the front, thick on top and thinner to the sides
        a=90+(j-6)*16.5+rng.uniform(-4,4)
        for back in (0,1):
            if back and abs(j-6)>3: continue   # (low on its sides they would hang down over his glove)
            q=on(-.0215+(.004 if not back else -.004),a+(5 if back else -5),.0462)@T(rz=(180 if back else 0)+rng.uniform(-24,24)); k.at=q; branch(k,.030+.005*rng.random(),.0098,int(rng.integers(4)),.42)
    for a,t in ((62,'red'),(120,'red'),(150,'amber'),(182,'red'),(34,'amber'),(4,'red')):
        k.at=on(-.0215,a,.0565); k.ball(0,0,0,.0062,t,7,4)
    k.at=np.eye(4); bow(k,0,y+.0560,-.0215,1.0)
    # the painted band between two brass rims
    f=lambda z:np.interp(z,(-.040,.030,.066),(.0445,.0440,.0415))
    k.turn([(.006,f(.006)+.0012),(.030,f(.030)+.0012),(.050,f(.050)+.0012)],'folk',12,6,y=y)
    for z in (.0045,.0515): k.turn([(z-.0022,f(z)),(z-.0018,f(z)+.0026),(z+.0018,f(z)+.0026),(z+.0022,f(z))],'brass',12,2,y=y)
    k.turn([(.058,.0415),(.059,.0480),(.074,.0480),(.075,.030)],'iron',12,4,y=y); rivets(k,.0665,.0482,6,s=.0034,a0=0)
    # a brass plate with a star on both sides of the wood behind the garland, painted dots round it
    for a in (168,12,128): k.at=on(-.066,a,.0432); k.star(0,0,0,.0105 if a!=128 else .0085,d=.28,face=1); k.at=np.eye(4)
    k.turn([(.074,.020),(.208,.020)],'grey',10,2,y=y)
    for z in (.082,.200): k.turn([(z-.008,.020),(z-.008,.0520),(z-.005,.0545),(z+.005,.0545),(z+.008,.0520),(z+.008,.020)],'iron',14,5,y=y); rivets(k,z,.0545,6,s=.0032,a0=30)
    k.id=TRIM
    for j,t in enumerate(('red','amber','green','red','blue','green')):
        a=np.radians(60*j+30); X,Y=.0355*np.cos(a),y+.0355*np.sin(a); k.ball(X,Y,.141,.0215,t,9,6,sz=1.35)
        k.turn([(.1325,.0219),(.1380,.0220)],'ribbon' if t!='amber' else 'snow',9,1,x=X,y=Y); k.turn([(.1440,.0220),(.1495,.0219)],'snow' if t!='amber' else 'red',9,1,x=X,y=Y)
    k.id=0; k.turn([(.206,.030),(.222,.0370),(.300,.0350),(.352,.0390),(.392,.0440)],'hplank',12,2,y=y,tint=HON)
    for z,r in ((.228,.0372),(.318,.0365)): k.turn([(z-.008,r-.002),(z-.007,r+.0035),(z+.007,r+.0035),(z+.008,r-.002)],'iron',12,4,y=y); rivets(k,z,r+.0036,6,s=.0028,a0=30)
    k.turn([(.340,.0390),(.352,.0402),(.376,.0432)],'folk',12,6,y=y)
    k.turn([(.384,.0425),(.388,.0510),(.410,.0545),(.424,.0520),(.424,.0400),(.396,.0370)],'iron',12,4,y=y); k.turn([(.410,.0390),(.3601,.0360)],'black',12,y=y,cb='black'); rivets(k,.4240,.0462,8,s=.0034,a0=22.5,way=1); rivets(k,.401,.0535,6,s=.0034,a0=0)
    k.turn([(.250,.0366),(.2505,.0382),(.2885,.0374),(.289,.0358)],'ribbon',12,6,y=y)
    k.star(0,y+.0640,.404,.0100,d=.3)
    # two small baubles on a hook at its side: they swing
    k.id=DETAIL; h=np.array([-.0500,.0480,.0665]); k.tube([(-.0465,.0480,.0665,.0016),(*h,.0016)],'grey',5)
    for dx,dy,dz,r,t in ((-.0020,-.0340,-.0060,.0098,'red'),(-.0030,-.0215,.0085,.0080,'amber')):
        c=h+[dx,dy,dz]; k.tube([(*h,.0007),(*(c+[0,r*1.25,0]),.0007)],'ribbon',4,cap=False); k.ball(*c,r,t,9,7); k.at=T(c[0],c[1]+r*.92,c[2],rx=-90); k.turn([(0,r*.36),(r*.30,r*.32)],'brass',7,1,cb='brass'); k.at=np.eye(4)
    k.id=0
    grip(k,-15,.0145,tint=HO1); guard(k,top=-.006,y=-.034); return k
def knife():       # Candy Knife: a stout cane, thickest in its crook, slim where he holds it, tied with a present's bow and hung with a bell
    k=Kit(); B=.041; H=.122; c,s=np.cos(np.radians(108)),np.sin(np.radians(108)); p=[(0,-.121,0,.0050),(0,-.118,0,.0095),(0,-.112,0,.0122)]
    p+=[(0,z,0,.0130+.0035*np.clip((z-.02)/.08,0,1)) for z in np.linspace(-.098,H,10)]; D=np.array([-s,0,c])
    for t in np.linspace(0,np.pi,13)[1:]: p.append((*(D*B*(1-np.cos(t))+[0,H+B*1.04*np.sin(t),0]),.0168))
    for d,r in ((.014,.0168),(.027,.0163),(.034,.0140),(.039,.0095),(.0405,.0040)): p.append((*(D*2*B+[0,H-d,0]),r))
    k.id=CLIP; k.tube(p,'cane',12,1,vlen=.120)
    k.at=T(0,.040,0,rx=-90); k.turn([(-.0085,.0140),(-.0075,.0176),(.0075,.0180),(.0085,.0140)],'ribbon',12,3); k.at=np.eye(4)
    k.at=T(0,.042,0,ry=16)@T(0,0,-.0165,rx=-62); bow(k,0,0,0,1.0); k.at=np.eye(4)
    k.id=DETAIL; k.at=T(-.0185,.0235,-.0120); k.ball(0,0,0,.0072,'brass',8,6,sy=1.05); k.tube([(.004,.013,.002,.0010),(0,.006,0,.0010)],'grey',4,cap=False); k.slab([(-.0076,.0040,.0008,-.0015),(-.0070,.0040,.0008,-.0015)],'black'); k.at=np.eye(4); return k
def stud(k,p,way,t='brass',s=.0032):   # one low cap of five sides at p, facing way: 'l' 'r' 'u' 'b' 'f'
    A=k.at.copy(); k.at=A@T(*p)@{'l':T(ry=-90),'r':T(ry=90),'u':T(rx=-90),'b':T(ry=180),'f':np.eye(4)}[way]
    for i in range(5):
        c=[np.array([s*e*np.cos(w),s*e*np.sin(w),h]) for e,h in ((1.05,0),(.72,s*.75)) for w in (i*2*np.pi/5,(i+1)*2*np.pi/5)]; nn=[nrm(np.array([q[0],q[1],s*b])) for q,b in zip(c,(.35,.35,1.1,1.1))]
        k.quad([c[0],c[1],c[3],c[2]],t,((.1,.75),(.3,.75),(.3,.4),(.1,.4)),n=np.array([nn[0],nn[1],nn[3],nn[2]])); k.put([[c[2],c[3],[0,0,s]]],[[nn[2],nn[3],[0,0,1.]]],[[[.1,.4],[.3,.4],[.2,.25]]],t)
    k.at=A
def tinsel(k,pts,r=.0082,step=.0030,cols=('star','star','silver'),seed=3):   # a string of tinsel lying on something: thin bright blades standing every way
    g=np.random.default_rng(seed); P=np.array(pts,float); d=np.linalg.norm(np.diff(P,axis=0),axis=1); L=np.concatenate([[0],np.cumsum(d)]); i=0
    for s in np.arange(0,L[-1],step):
        c=np.array([np.interp(s,L,P[:,q]) for q in range(3)]); ax=nrm(P[min(np.searchsorted(L,s+1e-6),len(P)-1)]-P[max(np.searchsorted(L,s+1e-6)-1,0)]); u=nrm(np.cross(ax,[0,1.,0])); v=np.cross(u,ax)
        for j in range(6):
            a=g.uniform(-.22,1.22)*np.pi; o=u*np.cos(a)+v*np.sin(a)*(1 if np.sin(a)>0 else .25)+ax*g.uniform(-.5,.5); e=c+o*r*g.uniform(.65,1.1); w=nrm(np.cross(o,ax)+.3*ax)*.0019
            k.put([[c-w,c+w,e]],[[nrm(o+[0,.8,0])]*3],[[[.3,.3],[.5,.3],[.4,.15]]],cols[(i+j)%len(cols)],tint=(1.15,)*3 if (i+j)%3 else (.8,)*3)
        i+=1
def inlay(k,x,y,z0,z1,h,n,lip='brass',t='folk',tint=(1,1,1)):   # a painted panel let into the side at x, in a thin frame
    s=np.sign(x)
    for i in range(n):
        a,b=z0+(z1-z0)*i/n,z0+(z1-z0)*(i+1)/n; k.quad([[x,y+h,a],[x,y+h,b],[x,y-h,b],[x,y-h,a]],t,((0,0),(1,0),(1,1),(0,1)),n=np.tile([s*1.,.12,0],(4,1)),tint=tint)
    f=.0013
    for p,q in (((z0,y+h),(z1,y+h)),((z0,y-h),(z1,y-h)),((z0,y-h),(z0,y+h)),((z1,y-h),(z1,y+h))): k.tube([(x,p[1],p[0],f),(x,q[1],q[0],f)],lip,5)
def gear(k,x,y,z,r,w,teeth,t='brass',spokes=5):   # a flat wheel at his side, turning about x
    k.at=T(x,y,z,ry=-90); k.turn([(0,r*.42),(w,r*.42)],t,10,2); k.turn([(w,.0001),(w*1.3,r*.30),(w,r*.42)][::-1],t,10,1)
    k.turn([(0,r*.74),(0,r),(w,r),(w,r*.74)],t,16,4); k.turn([(w,r*.74),(0,r*.74)],t,16,4)
    for j in range(spokes): k.at=T(x,y,z,ry=-90)@T(rz=360/spokes*j); k.quad([[r*.38,-r*.10,w*.8],[r*.78,-r*.08,w*.8],[r*.78,r*.08,w*.8],[r*.38,r*.10,w*.8]],t,n=np.tile([0,0,1.],(4,1)))
    for j in range(teeth): k.at=T(x,y,z,ry=-90)@T(rz=360/teeth*j)@T(ry=90); k.slab([(r-.001,r*.13,w*.5,0),(r*1.20,r*.085,w*.42,0)],t,bev=0,rep=1)
    k.at=np.eye(4)
def holly(k,L,a,tint=(.16,.62,.20)):   # a holly leaf lying in its xz plane, tip along a, folded at the middle
    A=k.at.copy(); k.at=A@T(ry=a); st=((0,.05),(.16,.34),(.30,.20),(.46,.42),(.60,.22),(.76,.30),(1.,.0)); w=.42
    for (p,q),(p1,q1) in zip(st,st[1:]):
        for s in (-1,1): k.quad([[0,.10*L*np.sin(np.pi*p),p*L],[0,.10*L*np.sin(np.pi*p1),p1*L],[s*q1*w*2*L*.62,.02*L+.07*L*(q1>.28),p1*L],[s*q*w*2*L*.62,.02*L+.07*L*(q>.28),p*L]],'toywood',((p,.55),(p1,.55),(p1,.9),(p,.9)),n=np.tile(nrm(np.array([-s*.25,1.,0])),(4,1)),tint=tint)
    k.at=A
def pistol():      # Cracker Pistol (v110): a paper cracker in a red wooden toy frame: gold edges, three stars in a purple panel, a riveted back, holly under the bow
    k=Kit(); y=.034; W='toywood'; RD=(1.02,.17,.12); one=dict(vr=(.02,.48))
    k.turn([(-.010,.0085),(.082,.0085)],'grey',10,1,y=y); k.id=SLIDE
    k.slab([(-.066,.0150,.0165,y),(-.052,.0172,.0190,y),(.020,.0160,.0178,y),(.074,.0178,.0195,y)],W,bev=.22,tint=RD,**one)
    k.slab([(-.069,.0188,.0205,y),(-.055,.0195,.0212,y)],'iron','iron','iron','framed',bev=.22); k.slab([(-.0565,.0201,.0218,y),(-.0530,.0201,.0218,y)],'brass',bev=.22)
    k.slab([(.066,.0195,.0215,y),(.082,.0188,.0205,y)],'iron',bev=.22); k.slab([(.0630,.0201,.0221,y),(.0665,.0201,.0221,y)],'brass',bev=.22)
    for s in (-1,1):
        for e in (1,-1): k.tube([(s*(w+.0002),y+e*h*.76,z,.0011) for z,w,h in ((-.053,.0171,.0189),(.020,.0160,.0178),(.063,.0174,.0191))],'brass',5)
        inlay(k,s*.0176,y,-.012,.052,.0098,2,t='toywood',tint=(.62,.17,.86))
        for z,r in ((.0415,.0056),(.0235,.0070),(.0025,.0086)): k.at=T(s*.0177,y,z,ry=s*90); k.star(0,0,0,r,d=.3,face=1)
        k.at=np.eye(4)
        for z in (-.0455,-.0385,-.0315,-.0245): k.slab([(z-.0013,.0008,.0112,y),(z+.0013,.0008,.0112,y)],'iron',x=s*.0172)   # where he pulls it back
        for q in (-.0135,.0135): stud(k,(s*.0193,y+q*.98,.0745),'l' if s<0 else 'r',s=.0028)
        for q in (-1,1): stud(k,(s*.0132,y+q*.0150,-.0688),'b',s=.0028)
    k.star(0,y,-.0695,.0125,d=.35)
    k.slab([(-.058,.0042,.0050,y+.025),(-.050,.0042,.0040,y+.024)],'grey'); k.slab([(.068,.0026,.0050,y+.026),(.076,.0026,.0040,y+.025)],'brass')
    k.id=0; k.turn([(.078,.0125),(.090,.0150)],'iron',10,1,y=y); frill(k,.112,.0140,.086,.0215,y,'purple')
    k.turn([(.111,.0135),(.112,.0152),(.126,.0152),(.130,.0135)],'ribbon',10,1,y=y)
    k.turn([(.130,.0135),(.140,.0195),(.215,.0205),(.224,.0135)],'purple',10,2,y=y)
    k.turn([(.146,.0200),(.1465,.0208),(.1560,.0209),(.1565,.0201)],'folk',10,3,y=y); k.turn([(.1985,.0206),(.1990,.0214),(.2085,.0215),(.2090,.0206)],'folk',10,3,y=y)   # painted paper bands
    k.turn([(.168,.0216),(.169,.0222),(.186,.0222),(.187,.0216)],'ribbon',10,4,y=y)
    for a in (178,140,2,40): k.at=on(.177,a,.0220,y=y); k.star(0,0,0,.0062,d=.3,face=1)
    k.at=np.eye(4); k.turn([(.222,.0140),(.229,.0140)],'ribbon',10,1,y=y)
    k.id=DETAIL; frill(k,.228,.0140,.258,.0255,y,'purple'); k.id=0; k.turn([(.250,.0165),(.236,.011)],'black',10,y=y,flip=True,cb='black')
    k.slab([(-.040,.0125,.0100,.010),(.066,.0125,.0090,.012)],'plank1',bev=.3,tint=(1.25,1.08,.80))
    k.id=CLIP; k.at=T(rx=-13)@T(rx=90); k.slab([(.012,.0085,.0145,0),(.104,.0085,.0145,-.002)],'purple',bev=.2,rep=2); k.slab([(.108,.0150,.0255,-.004),(.116,.0145,.0245,-.004)],'brass',bev=.25); k.at=np.eye(4)
    k.id=0; bow(k,0,y+.0218,.177,.80)
    for a,z_ in ((228,24),(132,-24)): k.at=T(0,y+.0222,.1745,rz=z_); holly(k,.0215,a)
    k.at=np.eye(4)
    for q in ((-.0058,y+.0250,.1690),(.0004,y+.0258,.1650),(.0064,y+.0250,.1695)): k.ball(*q,.0032,'red',7,5)
    grip(k,-13,tint=(1.25,1.08,.80)); guard(k); return k
def smg():         # Tinsel SMG (v110): a wind-up toy: green painted planks with gold edges, a cog that turns on its key, a real cogwheel for a drum, tinsel with the lights in it, a scarf round the handguard
    k=Kit(); y=.034; G_=(.23,.62,.21); st=[(-.108,.0170,.0205,y),(-.060,.0195,.0230,y),(.060,.0180,.0212,y),(.160,.0198,.0228,y)]
    k.slab(st,'toywood',bev=.26,rep=1,tint=G_)
    for z in (-.100,.156): 
        k.slab([(z-.009,.0220,.0255,y),(z+.009,.0220,.0255,y)],'iron','iron','iron','framed',bev=.24)
        for s,w in ((-1,'l'),(1,'r')): [stud(k,(s*.0219,y+q,z),w) for q in (-.0135,.0135)]
        [stud(k,(q,y+.0254,z),'u') for q in (-.0115,.0115)]
    for s in (-1,1):   # gold lines along the edges
        for e in (1,-1): k.tube([(s*(w+.0002),q+e*h*.76,z,.0013) for z,w,h,q in ((-.090,.0179,.0212,y),(-.060,.0195,.0230,y),(.060,.0180,.0212,y),(.146,.0195,.0225,y))],'brass',5)
        inlay(k,s*.0205,y,.062,.140,.0112,3); inlay(k,s*.0207,y,-.082,-.004,.0118,3)
    k.slab([(-.050,.0135,.0100,.008),(.140,.0135,.0095,.009)],'iron',bev=.25)
    k.at=T(0,y+.0262,-.100,rx=-90); k.star(0,0,0,.0072,d=.3,face=1); k.at=np.eye(4)
    k.turn([(.164,.0190),(.176,.0245),(.235,.0225),(.292,.0245),(.304,.0195)],'knit',12,1,y=.027,vrep=1.5)
    k.id=DETAIL; k.at=T(-.021,.012,.283,rz=-14,rx=8); k.slab([(-.010,.0030,.030,-.020),(.010,.0030,.032,-.022)],'knit',bev=0,turn=True); k.id=0; k.at=np.eye(4)
    k.turn([(.300,.0125),(.345,.0120),(.362,.0190),(.380,.0215)],'iron',10,3,y=.029); k.turn([(.380,.0215),(.380,.0150),(.350,.010)],'black',10,y=.029,cb='black')
    k.turn([(.312,.0123),(.3122,.0150),(.3180,.0150),(.3182,.0123)],'brass',10,2,y=.029); k.turn([(.366,.0194),(.3662,.0222),(.3720,.0228),(.3722,.0205)],'brass',10,2,y=.029)
    k.id=CLIP; cogwheel(k,-.040,.108); k.id=0
    k.slab([(.090,.0095,.0130,-.004),(.126,.0095,.0130,-.004)],'iron',bev=.2)
    k.at=T(0,.030,-.112,rx=-4)@T(ry=180); k.slab([(-.004,.0150,.0170,-.003),(.060,.0135,.0160,-.006),(.140,.0155,.0220,-.010),(.200,.0175,.0310,-.014)],'toywood',bev=.26,tint=G_,vr=(.02,.48)); k.slab([(.196,.0200,.0335,-.014),(.212,.0205,.0350,-.015)],'iron',bev=.22); k.slab([(.040,.0162,.0192,-.005),(.056,.0162,.0195,-.006)],'iron',bev=.2)
    k.slab([(.074,.0162,.0205,-.0065),(.116,.0172,.0225,-.0085)],'knit',bev=.28,rep=1,turn=True)
    for q in (-.0085,.0085): stud(k,(q,.0141,.048),'u')
    k.star(0,-.015,.2125,.0125,d=.3,face=1); [stud(k,(u*.012,-.015+v*.024,.2121),'f') for u in (-1,1) for v in (-1,1)]
    k.at=np.eye(4); k.slab([(.330,.0026,.0100,.050),(.340,.0026,.0100,.050)],'grey'); k.star(0,.066,.334,.0085,d=.3)
    # the plate he is wound through, and on the key's axle a gold cog that turns with it
    k.at=T(-.0186,y+.001,.030,ry=-90); k.turn([(0,.0205),(.0022,.0200),(.0024,.0001)],'iron',14,3); k.at=np.eye(4)
    k.id=TRIM; gear(k,-.0222,y+.001,.030,.0150,.0030,9); key(k,-.0275,y+.001,.030,1.25)
    k.id=SLIDE; k.slab([(-.056,.0085,.0050,.0650),(-.040,.0105,.0070,.0660)],'iron',bev=.25); k.ball(0,.0745,-.048,.0046,'brass',7,5); k.id=0
    L=[((-1)**i*.0095,y+.0225,.146-.026*i) for i in range(6)]; tinsel(k,[(0,y+.0225,.152)]+L+[(.002,y+.0225,-.002)]); lights(k,L); grip(k,-14); guard(k); return k
def rifle():       # Candy Cane Rifle (v110): a carved cream stock, a body with painted panels and a bolt, red bands with gold lips; the cane is its barrel
    k=Kit(); W='toywood'; one=dict(vr=(.02,.48))
    def band(z0,z1,w,h,y,pin=True):
        k.slab([(z0,w,h,y),(z1,w,h,y)],W,bev=.24,tint=PEPPER,**one)
        for z in (z0,z1): k.slab([(z-.0016,w+.0006,h+.0006,y),(z+.0016,w+.0006,h+.0006,y)],'brass',bev=.24)
        if pin: [stud(k,(s*w,y+q*h*.48,(z0+z1)/2),'l' if s<0 else 'r') for s in (-1,1) for q in (-1,1)]
    k.at=T(0,.024,-.060,rx=7)@T(ry=180)   # the stock: thin at the wrist, a high comb, deep at the butt
    k.slab([(-.006,.0165,.0205,-.002),(.022,.0150,.0180,-.003),(.060,.0150,.0190,-.004),(.092,.0170,.0265,-.009),(.150,.0180,.0320,-.014),(.226,.0190,.0385,-.020)],W,bev=.24,rep=2,tint=CREAM,**one)
    k.slab([(.222,.0205,.0405,-.020),(.238,.0212,.0420,-.021),(.244,.0200,.0400,-.021)],W,bev=.2,tint=PEPPER,**one); k.slab([(.2190,.0208,.0408,-.0198),(.2222,.0211,.0411,-.0200)],'brass',bev=.2)
    k.star(0,-.021,.2445,.0165,d=.3,face=1); [stud(k,(u*.0115,-.021+v*.029,.2438),'f',s=.0036) for u in (-1,1) for v in (-1,1)]
    k.slab([(.118,.0190,.0315,-.0115),(.170,.0197,.0355,-.0155)],'knit',bev=.26,rep=1,turn=True)
    A=k.at.copy()
    for s in (-1,1):   # a peppermint in a gold ring on both cheeks
        k.at=A@T(s*.0150,-.0045,.062,ry=s*90); k.turn([(-.0010,.0124),(.0018,.0124),(.0024,.0112),(.0016,.0098)],'brass',14,2); k.ball(0,0,0,.0106,'cane',12,6,sz=.38)
    k.at=np.eye(4)
    k.slab([(-.070,.0195,.0250,.022),(-.020,.0205,.0265,.022),(.090,.0200,.0255,.023),(.158,.0195,.0235,.024)],W,bev=.2,rep=1,tint=CREAM,**one)
    band(-.074,-.056,.0225,.0278,.022); band(.144,.164,.0225,.0264,.024)
    for s in (-1,1): inlay(k,s*.0213,.0215,-.048,.044,.0150,3)
    k.slab([(-.058,.0150,.0070,.0475),(-.050,.0165,.0085,.0480),(.120,.0160,.0080,.0480),(.146,.0150,.0070,.0475)],'grey',bev=.3,tint=(1.25,1.3,1.45))   # the cover over the bolt
    for z in (-.036,.092): k.slab([(z-.0035,.0170,.0092,.0480),(z+.0035,.0170,.0092,.0480)],'brass',bev=.3)
    k.at=T(-.0207,.029,.088,ry=-90); k.slab([(-.0004,.036,.0068,0),(.0008,.035,.0060,0)],'black',bev=.2); k.at=np.eye(4)                # the slot its knob runs in
    k.tube([(-.0212,.0368,.052,.0012),(-.0212,.0368,.124,.0012)],'brass',5); k.tube([(-.0212,.0212,.052,.0012),(-.0212,.0212,.124,.0012)],'brass',5)
    k.slab([(.160,.0205,.0175,.012),(.200,.0215,.0190,.011),(.330,.0200,.0175,.012),(.408,.0180,.0150,.014)],W,bev=.28,rep=2,tint=CREAM,**one)
    band(.398,.414,.0205,.0243,.023,False); band(.270,.282,.0222,.0261,.020,False)
    k.tube([(0,.0345,.150,.0190),(0,.0345,.300,.0186),(0,.0338,.480,.0178),(0,.0332,.632,.0172)],'cane',12,1,vlen=.130)
    k.turn([(.622,.0170),(.626,.0212),(.640,.0212),(.646,.0185),(.690,.0178),(.692,.0205),(.704,.0205)],'iron',12,3,y=.033); k.turn([(.704,.0205),(.704,.0112),(.676,.0100)],'black',12,y=.033,cb='black'); k.turn([(.6300,.0210),(.6302,.0222),(.6358,.0222),(.6360,.0210)],'brass',12,2,y=.033)
    k.slab([(.596,.0050,.0050,.052),(.622,.0050,.0050,.052)],W,bev=.2,tint=PEPPER); k.slab([(.602,.0026,.0100,.062),(.612,.0026,.0100,.062)],'grey'); k.star(0,.074,.606,.0085,d=.3)
    k.slab([(.126,.0130,.0050,.056),(.142,.0130,.0050,.056)],W,bev=.2,tint=PEPPER)
    for x in (-1,1): k.slab([(.130,.0030,.0075,.064),(.138,.0030,.0075,.064)],'iron',x=x*.0085)
    # fir tucked behind the front band, along the cane
    g=np.random.default_rng(8)
    for j,(a,t_) in enumerate(((168,-16),(140,10),(118,-8),(12,16),(40,-10),(62,8))): k.at=on(.168,a,.0205,y=.034)@T(rz=t_); branch(k,.038+.006*g.random(),.0095,j%4,.30)
    k.at=np.eye(4)
    k.id=CLIP; k.at=T(0,-.004,.128,rx=8)@T(rx=90); k.slab([(-.002,.0125,.0225,0),(.060,.0122,.0215,.005),(.118,.0135,.0230,.017)],'purple',bev=.2,rep=1); k.slab([(.112,.0155,.0255,.0165),(.126,.0155,.0255,.0185)],'ribbon',bev=.2); k.at=np.eye(4)
    k.id=SLIDE; k.tube([(-.016,.030,.110,.0040),(-.031,.029,.110,.0036)],'grey',6); k.ball(-.036,.029,.110,.0088,'amber',8,6)
    k.id=DETAIL; bow(k,0,.0612,.030,1.15); 
    for a,z_ in ((232,30),(128,-30),(-52,30),(52,-30)): k.at=T(0,.0590,.028,rz=(24 if a in (232,-52) else -24)); holly(k,.027,a)
    k.at=np.eye(4)
    for p in ((-.0075,.0605,.0215),(.0010,.0600,.0165),(.0085,.0605,.0225)): k.ball(*p,.0040,'red',7,5)
    k.id=0
    lights(k,[((-1)**i*.0150,.0475,.200+.034*i) for i in range(6)]); grip(k,-17,wood=W,tint=CREAM); guard(k); return k
def snowflake(k,r,t='silver',full=True,d=.10,tint=(1.25,)*3,bend=0):   # a raised snowflake lying in its own xy, facing +z: six ridged arms, each with two pairs of twigs; bend: lies on a tube of that radius along y
    lie=lambda P:[p-[0,0,bend-np.sqrt(bend*bend-p[0]**2)] if bend else p for p in P]
    def bar(a,b,w,tip):   # a ridge from a to b, pointed at its end; a twig is all point
        A,B=np.array([*a,0.]),np.array([*b,0.]); u=nrm(B-A); s=np.array([-u[1],u[0],0]); H=np.array([0,0,d*r]); M=A+(B-A)*.82
        for f in (-1,1):
            n=nrm(s*f*.75+[0,0,1.])
            if tip: k.put([lie([A+H,B,A+s*f*w])],[[n]*3],[[[.2,.5],[.9,.4],[.2,.15]]],t,tint=tint); continue
            k.quad(lie([A+H,M+H*.9,M+s*f*w,A+s*f*w]),t,((.2,.5),(.8,.5),(.8,.15),(.2,.15)),n=np.tile(n,(4,1)),tint=tint); k.put([lie([M+H*.9,B,M+s*f*w])],[[n]*3],[[[.8,.5],[.95,.4],[.8,.15]]],t,tint=tint)
    for j in range(6):
        q=np.radians(60*j+90); e=lambda l,o=0.:np.array([l*np.cos(q+o),l*np.sin(q+o)]); bar((0,0),e(r),(.085 if full else .13)*r,not full)
        if full:
            for l,m in ((.40,.36),(.66,.27)):
                for f in (-1,1): bar(e(l*r),e(l*r)+e(m*r,f*np.radians(58)),.085*r,True)
def icicles(k,L,t='ice'):   # small ones hanging straight down: (x, y, z, length, thickness)
    A=k.at.copy()
    for x,y,z,l,w in L: k.at=T(x,y,z,rx=90); k.turn([(-.002,w*.9),(l*.25,w*.8),(l*.62,w*.42),(l,.0002)],t,5,1,soft=False)
    k.at=A
def icicle():      # Icicle Rifle (v110): ice-blue wood with silver edges, snowflakes in dark blue panels, blue stones on its silver rings; a cracked icicle in an iron socket with fir round it, small ones hanging, snow
    k=Kit(); b,e=.043,.093; body=[(-.350,.0200,.0520,-.026),(-.257,.0195,.0440,-.016),(-.174,.0175,.0335,-.006),(-.100,.0165,.0205,.006),(-.042,.0175,.0190,.007),(.040,.0195,.0210,.010),(.170,.0180,.0195,.010),(.290,.0190,.0190,.012)]
    k.slab(body,'toywood',bev=.26,rep=2,tint=FROST); k.slab([(-.166,.0192,.0338,-.006),(-.118,.0182,.0252,.003)],'enamel',bev=.27); k.slab([(.060,.0212,.0222,.010),(.150,.0206,.0214,.010)],'enamel',bev=.27)
    W=lambda z,c:np.interp(z,[q[0] for q in body],[q[c] for q in body])
    for sx in (-1,1):
        w='l' if sx<0 else 'r'
        for u in (1,-1):   # silver along its edges
            for zz in ((-.112,-.100,-.042,.040,.056),(.155,.170,.268)): k.tube([(sx*(W(z,1)+.0003),W(z,3)+u*W(z,2)*.75,z,.0012) for z in zz],'silver',5,tint=(1.15,)*3)
        inlay(k,sx*.0205,.0105,-.028,.048,.0112,2,lip='silver',t='enamel')   # three flakes in a panel
        for z,r,f in ((-.0125,.0072,False),(.0100,.0102,True),(.0325,.0072,False)): k.at=T(sx*.0208,.0105,z,ry=sx*90); snowflake(k,r,full=f)
        k.at=T(sx*.0212,.010,.105,ry=sx*90); snowflake(k,.0155)
        for z in (.080,.130): k.at=T(sx*.0212,.010,z,ry=sx*90); snowflake(k,.0068,full=False)
        k.at=T(sx*.0190,-.002,-.142,ry=sx*90)@T(rx=0); snowflake(k,.0190); k.at=np.eye(4)
        for z,x,y0,h in ((-.353,.0225,-.026,.036),(-.181,.0206,-.007,.0225)): [stud(k,(sx*x,y0+q*h,z),w,'blue',.0040) for q in (-1,1)]
        for q in (-1,1): stud(k,(sx*.0219,.012+q*.0125,.281),w,'blue',.0032)
    for z in (.060,.150): k.slab([(z-.003,.0218,.0228,.010),(z+.003,.0218,.0228,.010)],'silver',bev=.27)
    k.slab([(-.362,.0225,.0550,-.026),(-.344,.0225,.0540,-.026)],'silver',bev=.2); k.slab([(-.190,.0205,.0375,-.008),(-.172,.0202,.0358,-.006)],'silver',bev=.2); k.slab([(.270,.0220,.0230,.012),(.292,.0215,.0225,.012)],'silver',bev=.25)
    # the plate at its end
    k.slab([(-.3636,.0178,.0490,-.026),(-.3600,.0178,.0490,-.026)],'enamel',bev=.2); k.at=T(0,-.026,-.3638,ry=180); snowflake(k,.0172)
    for q in (-1,1): k.at=T(0,-.026+q*.0315,-.3638,ry=180); snowflake(k,.0088,full=False)
    k.at=np.eye(4)
    k.turn([(-.030,.0150),(-.029,.0170),(.262,.0165)],'grey',10,1,y=b,ca='grey')
    for z in (.010,.180): k.turn([(z-.008,.0150),(z-.007,.0198),(z+.007,.0198),(z+.008,.0150)],'iron',10,3,y=b); rivets(k,z,.0198,6,'silver',.0028,30,y=b)
    k.turn([(.256,.0170),(.262,.0235),(.300,.0225),(.330,.0190)],'iron',10,3,y=b); k.turn([(.246,.0165),(.2465,.0215),(.2555,.0225),(.256,.0165)],'silver',10,2,y=b)
    st=[(.322,.0170),(.360,.0205),(.400,.0180),(.500,.0155),(.600,.0115),(.700,.0072),(.794,.0004)]; k.turn(st,'ice',7,1.,y=b,soft=False,vrep=1.)
    for x,y,z,l,rx,ry in ((-.012,b-.008,.330,.15,6,-7),(.012,b+.004,.325,.12,-5,8),(-.004,b+.014,.325,.10,-10,-2)): k.at=T(x,y,z,rx=rx,ry=ry); k.turn([(0,.0095),(.02,.0100),(l*.6,.0062),(l,.0003)],'ice',6,1,soft=False)
    k.at=np.eye(4); g=np.random.default_rng(11)   # fir where the ice comes out of the iron
    for j,a in enumerate((196,170,146,122,98,74,50,26,0)): k.at=on(.2585,a+g.uniform(-5,5),.0212,y=b)@T(rz=g.uniform(-16,16)); branch(k,.040+.008*g.random(),.0098,j%4,.34)
    for a,t in ((158,'blue'),(133,'silver'),(60,'blue'),(182,'silver')): k.at=on(.2625,a,.0290,y=b); k.ball(0,0,0,.0048,t,7,4)
    k.at=np.eye(4)
    icicles(k,[(-.0190,b-.012,.300,.030,.0042),(-.0165,b-.013,.314,.020,.0034),(-.0205,b-.010,.287,.018,.0032),(.0190,b-.012,.304,.026,.0040),(.0195,b-.011,.290,.017,.0032)])
    # the spyglass
    k.turn([(-.112,.0215),(-.110,.0290),(-.092,.0290),(-.084,.0225),(-.050,.0180),(.150,.0175),(.196,.0265),(.206,.0305),(.236,.0305),(.238,.0240)],'enamel',12,1,y=e)
    for z,r in ((-.101,.0305),(.221,.0320),(-.046,.0192),(.146,.0192)): k.turn([(z-.006,r-.004),(z-.005,r),(z+.005,r),(z+.006,r-.004)],'silver',12,2,y=e)
    for z,r,n in ((-.101,.0305,8),(.221,.0320,6)): rivets(k,z,r,n,'blue',.0034,22.5,y=e)
    for z in (-.0355,.1350,.0400,.0960): k.turn([(z-.0018,.0170),(z-.0014,.0189),(z+.0014,.0189),(z+.0018,.0170)],'silver',12,1,y=e)
    for a in (165,125,15): k.at=on(.0675,a,.0178,y=e); snowflake(k,.0105 if a!=125 else .0070,full=a!=125,bend=.0178)
    k.at=np.eye(4)
    k.turn([(-.112,.0268),(-.1125,.0222),(-.106,.0210)],'silver',12,1,y=e,flip=True); k.turn([(-.1066,.0212),(-.1050,.0211)],'black',12,y=e,ca='bluecap'); k.ball(-.007,e+.008,-.1068,.0042,'snow',8,5,sz=.15)
    rivets(k,-.1121,.0246,8,'blue',.0026,0,y=e,way=-1)
    for z in (.006,.128): k.slab([(z-.009,.0080,.0150,.068),(z+.009,.0080,.0150,.068)],'silver',bev=.2); k.turn([(z-.010,.0170),(z-.009,.0212),(z+.009,.0212),(z+.010,.0170)],'iron',10,3,y=e); rivets(k,z,.0212,6,'silver',.0026,0,y=e)
    k.at=T(0,e,.068,rx=-90); k.turn([(.012,.0090),(.024,.0090),(.025,.0130),(.034,.0130)],'silver',10,2,cb='silver'); k.at=T(0,e+.0345,.068); k.ball(0,0,0,.0072,'blue',8,4,sy=.55); k.at=np.eye(4)
    snowcap(k,[(-.1115,.0120,.0016,e+.0286,0),(-.1010,.0140,.0042,e+.0288,0),(-.0900,.0095,.0020,e+.0275,0)],rep=1,hang=.006,seed=4); snowcap(k,[(.207,.0120,.0020,e+.0300,0),(.221,.0150,.0045,e+.0303,0),(.236,.0110,.0020,e+.0300,0)],rep=1,hang=.006,seed=6)
    icicles(k,[(-.0290,e-.011,.221,.024,.0036),(-.0262,e-.017,.2235,.015,.0028),(-.0305,e-.006,.2190,.013,.0026),(.0290,e-.011,.221,.021,.0034),(-.0288,e-.008,-.101,.012,.0026),(-.0268,e-.013,-.0995,.008,.0021)])
    k.id=CLIP; k.slab([(.080,.0118,.0195,-.028),(.120,.0118,.0185,-.027)],'enamel',bev=.2); k.slab([(.077,.0135,.0045,-.047),(.123,.0135,.0045,-.045)],'silver',bev=.25)
    for sx in (-1,1): k.at=T(sx*.0119,-.029,.100,ry=sx*90); snowflake(k,.0100,full=False)
    k.at=np.eye(4); k.id=SLIDE; k.turn([(-.050,.0112),(.040,.0112)],'grey',10,1,y=b)
    k.turn([(-.062,.0128),(-.060,.0145),(-.052,.0145),(-.050,.0132),(-.030,.0132)],'silver',10,1,y=b,ca='enamel'); k.at=T(0,b,-.0622,ry=180); snowflake(k,.0112); k.at=np.eye(4); k.tube([(-.012,b-.002,-.046,.0045),(-.034,b-.009,-.046,.0036)],'grey',6); k.ball(-.040,b-.011,-.046,.0115,'red',10,7)
    k.id=0; snowcap(k,[(.045,.0100,.0020,b+.014,0),(.085,.0105,.0050,b+.013,0),(.110,.0100,.0020,b+.014,0)],rep=1,hang=.008); snowcap(k,[(-.335,.0190,.0030,.0255,0),(-.290,.0195,.0075,.0260,0),(-.215,.0185,.0060,.0265,0),(-.196,.0185,.0025,.0275,0)],hang=.012)
    grip(k,-9,wood='toywood',tint=FROST); guard(k); return k
def starcannon():  # Star Cannon (v109): a stargazer's instrument: violet shingles, gold rings set with blue glass, the night in its middle, planets going round a small sun
    k=Kit(); y=.041; VIO=(1.10,.42,1.55); VW=(.62,.20,.84); f=lambda z:np.interp(z,(-.104,-.060,.030,.080),(.0400,.0455,.0450,.0400)); g=lambda z:np.interp(z,(.205,.225,.320,.392),(.0355,.0390,.0370,.0445))
    k.slab([(-.075,.0205,.0170,.006),(.020,.0190,.0150,.006),(.118,.0215,.0165,.004)],'toywood',bev=.3,tint=VW)
    k.turn([(-.104,.0400),(-.060,.0455),(.030,.0450),(.080,.0400)],'slate',12,2,y=y,tint=VIO)
    k.turn([(-.114,.0400),(-.114,.0475),(-.108,.0505),(-.090,.0500),(-.086,.0420)],'brass',12,2,y=y); k.turn([(-.114,.0400),(-.104,.0385)],'brass',12,2,y=y)
    k.turn([(-.106,.0500),(-.1055,.0520),(-.1035,.0520),(-.1030,.0500)],'star',12,1,y=y); k.turn([(-.096,.0500),(-.0955,.0518),(-.0935,.0518),(-.0930,.0500)],'star',12,1,y=y)
    rivets(k,-.1138,.0440,8,'blue',.0046,22.5,way=-1); 
    k.turn([(-.105,.0390),(-.1051,.0001)],'black',12,y=y); a=np.arange(13)*np.pi/6
    k.id=TRIM
    for j in range(12):
        P=np.array([[0,y,-.1062]]+[[.0385*np.cos(a[q]),y+.0385*np.sin(a[q]),-.1062] for q in (j,j+1)]); k.put([P],[[[0,0,-1]]*3],[[[.5,.5]]+[[.5+.47*np.cos(a[q]),.5-.47*np.sin(a[q])] for q in (j,j+1)]],'field',glow=.80,tint=(1.6,)*3)
    k.star(0,y,-.110,.0215,d=.35)
    k.id=0
    for z,r in ((.020,.0455),(.086,.0400)): k.turn([(z-.009,r-.003),(z-.008,r+.0040),(z+.008,r+.0040),(z+.009,r-.003)],'brass',12,2,y=y); rivets(k,z,r+.0040,8,'blue' if z<.05 else 'star',.0036,22.5)
    for z,q,s in ((-.052,150,.0125),(-.034,118,.0080),(-.068,96,.0070),(-.038,176,.0070),(-.052,30,.0125),(-.030,62,.0075),(-.066,196,.0070)): k.at=on(z,q,f(z)*.985); k.star(0,0,0,s,d=.30,face=1); k.at=np.eye(4)
    # the night in a glass, behind gold bars
    k.turn([(.092,.0352),(.140,.0366),(.190,.0352)],'sky',12,3,y=y,glow=.40)
    for j in range(6): q=np.radians(60*j+30); C,S_=np.cos(q),np.sin(q); k.tube([(.0385*C,y+.0385*S_,.092,.0023),(.0400*C,y+.0400*S_,.140,.0023),(.0385*C,y+.0385*S_,.190,.0023)],'brass',5,cap=False)
    k.turn([(.186,.0340),(.187,.0430),(.206,.0430),(.207,.0340)],'brass',12,2,y=y); rivets(k,.1965,.0430,8,'star',.0032,22.5)
    k.turn([(.205,.0355),(.225,.0390),(.320,.0370),(.392,.0445)],'slate',12,2,y=y,tint=VIO)
    for z,q,s in ((.250,140,.0105),(.272,105,.0070),(.288,165,.0075),(.250,40,.0105)): k.at=on(z,q,g(z)*.985); k.star(0,0,0,s,d=.30,face=1); k.at=np.eye(4)
    k.turn([(.300,.0360),(.301,.0425),(.317,.0425),(.318,.0360)],'brass',12,2,y=y); rivets(k,.309,.0425,8,'blue',.0032,22.5); k.turn([(.384,.0430),(.388,.0500),(.402,.0520),(.406,.0440)],'brass',12,2,y=y)
    for j in range(5):   # five gold rays run back from the points of its mouth, like a comet's tail
        q=np.pi/2+2*np.pi*j/5; C,S_=np.cos(q),np.sin(q); n=np.array([-S_,C,0]); R_=lambda r,z,w:np.array([r*C,y+r*S_,z])+n*w
        A,B=[R_(g(.326)*.97,.326,w) for w in (-.0010,.0010)],[R_(.0480,.402,w) for w in (-.0060,.0060)]; t0,t1=R_(g(.326)+.0030,.326,0),R_(.0640,.420,0)
        for i,s in ((0,-1),(1,1)): k.quad([A[i],B[i],t1,t0],'star',((.1,.1),(.9,.1),(.9,.5),(.1,.5)),n=np.tile(nrm(n*s*2+[C*.6,S_*.6,0]),(4,1)))
    pts=np.arange(11)*np.pi/5+np.pi/2; out=lambda r:np.where(np.arange(11)%2,r*.72,r)   # a star-shaped mouth, as the present's stars
    for (z0,r0),(z1,r1),t in (((.400,.0480),(.440,.0700),'star'),((.440,.0700),(.454,.0690),'brass'),((.454,.0690),(.454,.0560),'brass'),((.454,.0560),(.410,.0380),'black')):
        A,B=out(r0),out(r1)
        for j in range(10): 
            Q=np.array([[A[j]*np.cos(pts[j]),y+A[j]*np.sin(pts[j]),z0],[B[j]*np.cos(pts[j]),y+B[j]*np.sin(pts[j]),z1],[B[j+1]*np.cos(pts[j+1]),y+B[j+1]*np.sin(pts[j+1]),z1],[A[j+1]*np.cos(pts[j+1]),y+A[j+1]*np.sin(pts[j+1]),z0]]); N=nrm(np.cross(Q[1]-Q[0],Q[2]-Q[0])); o=Q.mean(0)-[0,y,Q[:,2].mean()]; N=N if N@o>0 or abs(N[2])>.9 else -N; k.quad(Q,t,((.1,.1),(.1,.8),(.8,.8),(.8,.1)),n=np.tile(N,(4,1)))
    # a moon for a sight
    k.tube([(0,y+.0420,.1965,.0022),(0,y+.0500,.1965,.0018)],'brass',5); k.at=T(0,y+.0600,.1965,rz=38); crescent(k,.0115); k.at=np.eye(4); k.star(.0035,y+.0600,.1965,.0042,d=.3)
    # the knob it is set with
    k.at=on(.020,180,.0480); k.turn([(0,.0060),(.0060,.0060),(.0062,.0100),(.0130,.0100),(.0140,.0085)],'brass',10,2,cb='enamel'); k.star(0,0,.0142,.0058,d=.3,face=1); k.at=np.eye(4)
    # planets on thin arms round a small sun: they turn
    Y=y+f(.053); k.at=T(0,Y-.001,.053,rx=-90); k.turn([(0,.0085),(.0030,.0080),(.0032,.0030),(.0150,.0022)],'brass',9,2); k.at=np.eye(4); k.id=DETAIL; h=Y+.0170
    k.ball(0,h,.053,.0072,'amber',9,6,glow=.35)
    for q,L,dy,r,t in ((20,.0220,.0,.0058,'blue'),(150,.0310,-.0030,.0070,'red'),(265,.0165,.0030,.0042,'green')):
        C,S_=np.cos(np.radians(q)),np.sin(np.radians(q)); p=np.array([L*C,h+dy,.053+L*S_]); k.tube([(0,h-.004,.053,.0010),(L*.55*C,h-.004+dy*.5,.053+L*.55*S_,.0010),(*(p-[0,r*.8,0]),.0010)],'brass',4,cap=False); k.ball(*p,r,t,8,6)
        if t=='red': k.at=T(*p,rx=68); k.turn([(-.0004,.0092),(0,.0126),(.0004,.0092)],'star',12,1); k.at=np.eye(4)
    k.id=0
    grip(k,-15,.0145,wood='toywood',tint=VW); guard(k,top=-.006,y=-.034); return k
GUNS={0:knife,1:pistol,2:smg,3:rifle,4:shotgun,5:icicle,6:launcher,7:starcannon}
# What his left hand brings in a reload: a shell, a bauble, a star.
def shell():
    k=Kit(); k.turn([(-.020,.0106),(.024,.0106),(.031,.0074)],'purple',10,1,cb='purple',tint=(1.25,)*3); k.turn([(.002,.0109),(.0022,.0113),(.0098,.0113),(.010,.0109)],'ribbon',10,3); k.turn([(-.032,.0100),(-.031,.0122),(-.028,.0122),(-.027,.0112),(-.018,.0112)],'brass',10,1,ca='brass'); return k
def bauble():
    k=Kit(); k.ball(0,0,0,.030,'dred',12,8); k.at=T(0,.0275,0,rx=-90); k.turn([(0,.0098),(.008,.0088)],'brass',9,1,cb='brass'); k.at=np.eye(4); k.tube([(.0045*np.cos(a),.0375+.0045*np.sin(a),0,.0011) for a in np.linspace(0,2*np.pi,9)],'grey',4,cap=False); return k
def topper():
    k=Kit(); k.star(0,0,-.004,.050,d=.3); k.star(0,0,.004,.050,d=.3,face=1); return k
ROUNDS=[shell,bauble,topper]
