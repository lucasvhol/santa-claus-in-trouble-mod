# v102: what the creatures throw and drop, made as the game's own things are (native/shooter/attack_fx.cpp places them):
# ice off a roof, a lump of burning coal, the hedgehog's quills, snowballs, the bauble over a head, clods of snow. Not shaded
# corner by corner as the weapons are: they are in the open.
import math
from kit import *
import kit
SNOW=(.70,.82,1.05)
_a=strokes(256,34,34); _b=strokes(256,16,16)
def coal_(x,y):   # black lumps with a few long glowing cracks
    e=np.minimum(np.abs(_a)/.16,np.abs(_b+.9*_a-.7)/.20); c=np.array([.10,.09,.12])*(1.05+.30*_b+.12*S3)[...,None]; w=np.clip(1-e,0,1)[...,None]; h=np.clip(1-e*2.4,0,1)[...,None]
    return c*(1-w)+w**.8*np.array([1.05,.30,.03])+h*np.array([.35,.55,.18])
own('coal',coal_)
def quill_(x,y):   # cream and brown bands to a black point
    P=np.array([[.86,.76,.56],[.30,.19,.13],[.80,.68,.47],[.24,.15,.11],[.93,.82,.60],[.10,.07,.08]]); e=np.array([0,.20,.36,.56,.72,.86,1.01]); c=np.zeros(x.shape+(3,)); yy=np.clip(y+.018*S1,0,.999)
    for i in range(6): c[(yy>=e[i])&(yy<e[i+1])]=P[i]
    return c*(1+.10*S1)[...,None]*(1.12-.45*np.abs(x*2%1-.4))[...,None]
own('quill',quill_)
def lump(k,p,r,t,seed,flat=1.,n=9,m=6,amp=.22,tint=None,glow=0):   # cut by hand
    g=np.random.default_rng(abs(int(seed))+500); D=nrm(g.normal(size=(7,3))); H=g.uniform(-1,1,7); a=np.arange(n+1)*2*np.pi/n; b=np.arange(m+1)*np.pi/m
    def pt(i,j):
        d=np.array([np.sin(b[j])*np.cos(a[i%n]),np.cos(b[j]),np.sin(b[j])*np.sin(a[i%n])]); return d*(1+amp*float((np.maximum(D@d,0)**2*H).sum()))
    for i in range(n):
        for j in range(m):
            q=np.array([pt(i,j),pt(i+1,j),pt(i+1,j+1),pt(i,j+1)]); k.quad(q*[r,r*flat,r]+np.asarray(p),t,[(i/n*2,j/m),((i+1)/n*2,j/m),((i+1)/n*2,(j+1)/m),(i/n*2,(j+1)/m)],n=nrm(q),tint=tint,glow=glow)
def snow(k,p,r,seed,tint=SNOW,flat=.85): lump(k,p,r,'psnow',seed,flat,8,5,.25,tint)
def icicle(L,r,seed):   # its point at 0, up along y, the snow it was torn off with on top
    k=Kit(); g=np.random.default_rng(seed); k.at=T(0,L,0)@T(rx=-90); n=6; st=[(0,.0),(.06,.07),(.20,.20),(.36,.40),(.52,.52),(.68,.80),(.84,.98),(1.,1.0)]; f=[g.uniform(.80,1.20) for _ in range(n)]
    tone=[[.62,.98,1.42],[.36,.62,1.10],[.98,1.22,1.46],[.44,.76,1.24],[.80,1.10,1.44],[.40,.68,1.14]]
    for i in range(len(st)-1):
        for j in range(n):
            q=[]
            for (z,w),e in ((st[i],j),(st[i+1],j),(st[i+1],j+1),(st[i],j+1)): a=e*2*np.pi/n+z*.7; w=w*f[e%n]*r*(1+.10*math.sin(z*17+e)); q.append([math.cos(a)*w+.06*r*math.sin(z*7),math.sin(a)*w,-L+z*L])
            N=nrm(np.cross(np.array(q[2])-q[0],np.array(q[3])-q[1])); m=(j+.5)*2*np.pi/n+st[i][0]*.7; N=np.tile(N*(1 if N[0]*math.cos(m)+N[1]*math.sin(m)>0 else -1),(4,1)); v0,v1=st[i][0]*1.6,st[i+1][0]*1.6
            k.quad(q,'ice',[(j/n,v0),(j/n,v1),((j+1)/n,v1),((j+1)/n,v0)],n=N,tint=np.array(tone[j])*(1.22-.40*st[i][0]),glow=.34)
            if i: a0,b0=np.array(q[0]),np.array(q[1]); w0=np.array(q[3])-a0; w1=np.array(q[2])-b0; o=nrm(np.array([a0[0],a0[1],0]))*.004; k.quad([a0+o,b0+o,b0+w1*.13+o,a0+w0*.13+o],'psnow',n=N,tint=(1.05,1.18,1.3),glow=.45)   # a white edge
    k.at=np.eye(4); snow(k,[0,L+.01,0],r*1.10,seed,(.84,.94,1.12),.42)
    for e in range(5): snow(k,[r*.72*math.cos(e*1.26+seed),L-.05,r*.72*math.sin(e*1.26+seed)],r*(.46-.1*(e%2)),seed+e,(.78,.90,1.12),1.15-.3*(e%2))
    return k
def a_icicle(): return icicle(2.1,.30,3)
def a_icicle2(): return icicle(1.4,.20,5)
def a_coal(): k=Kit(); lump(k,[0,0,0],1.,'coal',4,.95,14,10,.34,(1.25,1.1,1.0),.80); return k
def a_ember(): k=Kit(); lump(k,[0,0,0],1.,'coal',2,.68,8,5,.35,(1.15,1.05,1.),.62); return k
def a_quills():   # four in flight, their points ahead (z), their middle at 0
    k=Kit(); g=np.random.default_rng(3)
    for j,(a,b) in enumerate(((0,0),(.085,.03),(-.07,.055),(.015,-.085))): L=1.12-.12*j; k.at=T(a,b,-L*.5-.06*j,rx=g.uniform(-3,3),ry=g.uniform(-3,3)); k.turn([(0,.026),(L*.10,.050),(L*.45,.043),(L*.78,.024),(L,.0005)],'quill',8,wrap=2,ca='quill',tint=(1.35,)*3)
    k.at=np.eye(4); return k
def a_patch():   # and standing in a little heap of snow
    k=Kit(); g=np.random.default_rng(40)
    for j in range(7): a=j*2.4; q=.30*math.sqrt(j/7); snow(k,[math.cos(a)*q,.02,math.sin(a)*q],g.uniform(.17,.25),j,(.96,1.12,1.36),.50)
    for j in range(11):
        a=j*2.4+.4; q=.34*math.sqrt(j/11); L,r=g.uniform(.50,.78),g.uniform(.036,.050); k.at=T(math.cos(a)*q,.02,math.sin(a)*q,rx=math.sin(a)*(10+38*q/.34),rz=-math.cos(a)*(10+38*q/.34))@T(rx=-90,rz=j*40)
        k.turn([(0,r*.55),(L*.10,r),(L*.45,r*.86),(L*.78,r*.46),(L,.0005)],'quill',7,wrap=2,tint=(1.3,)*3)
    k.at=np.eye(4); return k
def ball(seed,red=False):   # v105: pressed in two mittens: flat places and finger dents, blue in the hollows, crumbs that stuck to it
    k=Kit(); g=np.random.default_rng(seed); n,m=26,18; D=nrm(g.normal(size=(9,3))); w=g.uniform(.76,.90,9)              # flats: cut off at w
    ax=nrm(g.normal(size=3)); side=nrm(np.cross(ax,g.normal(size=3))); F=[nrm(ax*1.0+side*o) for o in (-.62,-.21,.21,.62)]   # four fingers
    B=nrm(g.normal(size=(34,3))); h=g.uniform(-.085,.095,34); fine=nrm(g.normal(size=(120,3))); fh=g.uniform(-.035,.045,120)
    def r(d):
        q=1.02; q=min(q,float(np.min(np.where(D@d>.2,w/np.maximum(D@d,.2),9))));  return q+float((h*np.exp(-(1-B@d)/.045)).sum())+float((fh*np.exp(-(1-fine@d)/.006)).sum())-.14*sum(math.exp(-(1-float(f@d))/.022) for f in F)
    R=np.zeros((n+1,m+1)); V=np.zeros((n+1,m+1,3))
    for i in range(n+1):
        for j in range(m+1): t,p=(i%n)*2*np.pi/n,j*np.pi/m; d=np.array([math.sin(p)*math.cos(t),math.cos(p),math.sin(p)*math.sin(t)]); R[i,j]=r(d); V[i,j]=d*R[i,j]
    lo,hi=np.quantile(R,.06),np.quantile(R,.90); s=np.clip((R-lo)/(hi-lo),0,1)[...,None]; C=np.array([.37,.50,.89])*(1-s)+np.array([1.0,1.03,1.06])*s
    if red: C=np.array([.50,.40,.62])*(1-s)+np.array([.98,.92,.94])*s
    N=np.zeros_like(V)
    for i in range(n):
        for j in range(m): q=V[i,j],V[i+1,j],V[i+1,j+1],V[i,j+1]; f=np.cross(q[2]-q[0],q[3]-q[1]); f=f*np.sign(f@sum(q)); [N.__setitem__(e,N[e]+f) for e in ((i,j),(i+1,j),(i+1,j+1),(i,j+1))]
    N[0]=N[n]=N[0]+N[n]; N[:,0]=[0,1,0]; N[:,m]=[0,-1,0]; N=nrm(N)
    for i in range(n):
        for j in range(m):
            e=((i,j),(i+1,j),(i+1,j+1),(i,j+1)); P=np.array([V[q] for q in e]); uv=np.array([(q[0]/n*3,q[1]/m*1.5) for q in e]); 
            for t in ((0,1,2),(0,2,3)):
                t=list(t)
                if np.linalg.norm(np.cross(P[t[1]]-P[t[0]],P[t[2]]-P[t[0]]))>1e-9: k.put([P[t]],[np.array([N[e[q]] for q in t])],[uv[t]],'psnow',tint=[np.array([C[e[q]] for q in t])])
    for j in range(4): e=nrm(g.normal(size=3)); lump(k,e*(r(e)-.09),g.uniform(.16,.25),'psnow',seed*7+j,.8,8,5,.45,(.90,.96,1.04))
    if red:   # what it hides: red ice, standing out on all sides
        for j in range(9):
            y=1-2*(j+.5)/9; t=j*2.4; e=np.array([math.cos(t)*math.sqrt(1-y*y),y,math.sin(t)*math.sqrt(1-y*y)]); e=nrm(e+g.normal(size=3)*.12); L=g.uniform(.52,.80); X=nrm(np.cross(e,[.3,1,.2])); M=np.eye(4); M[:3,0]=X; M[:3,1]=np.cross(e,X); M[:3,2]=e; M[:3,3]=e*.72
            k.at=M; k.turn([(0,.17),(L*.45,.125),(L,.004)],'ice',5,soft=False,tint=(1.55,.20,.13),glow=.30)
        k.at=np.eye(4)
    return k
def a_ball1(): return ball(1)
def a_ball2(): return ball(3)
def a_ballr(): return ball(6,True)
def a_roll():   # a large one that has picked up twigs
    k=Kit(); g=np.random.default_rng(5); lump(k,[0,0,0],1.,'psnow',7,1.,20,14,.13,(.84,.95,1.12))
    for j in range(15): e=nrm(g.normal(size=3)); snow(k,e*.90,g.uniform(.20,.34),j,(.90,.99,1.12),1.)
    for j in range(9):
        a=j*2.4; y=1-2*(j+.5)/9; e=np.array([math.cos(a)*math.sqrt(1-y*y),y,math.sin(a)*math.sqrt(1-y*y)]); o=nrm(np.cross(e,g.normal(size=3))); b=e*.86
        k.tube([(*b,.037),(*(b+e*.26+o*.05),.029),(*(b+e*.46+o*.17),.015)],'plank',6); k.tube([(*(b+e*.24+o*.05),.021),(*(b+e*.36-o*.14),.010)],'plank',5)
    return k
def a_bauble():   # the mark: gold, a red band, its cap and ring above
    k=Kit(); n=18; z=.80
    for i in range(n):
        for j in range(12):
            q=[]; uv=[]
            for a,b in ((i,j),(i+1,j),(i+1,j+1),(i,j+1)): th=a*2*np.pi/n; ph=b*np.pi/12; q.append([math.sin(ph)*math.cos(th),math.cos(ph),math.sin(ph)*math.sin(th)]); uv.append((a/n*2,b/12))
            q=np.array(q); k.quad(q*z,'red' if j in(5,6) else 'amber',uv,n=q,tint=(1.25,1.2,1.1),glow=.35)
    for y0 in (.26,-.26): a=np.arange(25)*2*np.pi/24; rr=math.sqrt(1-y0**2)*z; k.tube([(rr*math.cos(t),y0*z,rr*math.sin(t),.028) for t in a],'brass',6,cap=False,glow=.3)
    k.at=T(0,.76,0)@T(rx=-90); k.turn([(0,.24),(.05,.25),(.20,.22),(.23,.10)],'brass',12,cb='brass',glow=.3); a=np.arange(13)*2*np.pi/12; k.at=T(0,1.10,0); k.tube([(.13*math.cos(t),.13*math.sin(t),0,.032) for t in a],'brass',6,cap=False,glow=.3)
    k.at=np.eye(4); return k
def clod(seed): k=Kit(); lump(k,[0,0,0],1.,'psnow',seed,.8,7,4,.30,SNOW); return k
def a_clod1(): return clod(11)
def a_clod2(): return clod(17)
ATTACKS=[a_icicle,a_icicle2,a_coal,a_ember,a_quills,a_patch,a_ball1,a_ball2,a_roll,a_bauble,a_clod1,a_clod2]
ATTACKS.append(a_ballr)
# v106: shapes for what were pictures lying on the ground.
def a_quill():   # one quill standing: its foot at 0, along y, 1 long, hot at the point
    k=Kit(); k.at=T(rx=-90); k.turn([(0,.046),(.10,.066),(.42,.057),(.76,.031)],'quill',7,wrap=2,vrep=.80,tint=(1.3,)*3)
    k.turn([(.76,.031),(.88,.017),(1.,.0005)],'amber',7,tint=(1.55,.62,.30),glow=.85); return k
def shard(k,L,r,seed,n=6):   # a crystal standing on 0, cut flat on every side, light and dark in turn
    g=np.random.default_rng(seed); f=[g.uniform(.78,1.22) for _ in range(n)]; top=np.array([g.uniform(-.25,.25)*r,L,g.uniform(-.25,.25)*r]); h=[g.uniform(.56,.74)*L for _ in range(n)]
    tone=[[.66,1.02,1.46],[.34,.60,1.10],[1.02,1.26,1.48],[.44,.74,1.22],[.84,1.12,1.46],[.38,.66,1.14]]; a=[(j+.12*g.uniform(-1,1))*2*np.pi/n for j in range(n)]
    P=lambda j,y,w:np.array([math.cos(a[j%n])*r*f[j%n]*w,y,math.sin(a[j%n])*r*f[j%n]*w])
    for j in range(n):
        A,B,C,D=P(j,0,.80),P(j+1,0,.80),P(j+1,h[(j+1)%n],1.),P(j,h[j],1.); o=nrm((A+B)*[1,0,1]); N=nrm(np.cross(D-A,B-A)); N=N*(1 if N@o>0 else -1); c=np.array(tone[j%6])
        hi=j%2==0; q=np.array([(.60,.90,1.20),(.80,1.02,1.22),(.70,.96,1.22)][j//2])   # (light sides nearly white, blue toward the foot)
        if hi: P4=[A,D,C,B]; k.put([[P4[0],P4[1],P4[2]],[P4[0],P4[2],P4[3]]],[[N]*3]*2,[[[0,1],[0,.4],[.3,.4]],[[0,1],[.3,.4],[.3,1]]],'psnow',tint=[[q*.42,q,q],[q*.42,q,q*.42]],glow=.40)
        else: k.quad([A,D,C,B],'ice',[(j/n,1),(j/n,.4),((j+1)/n,.4),((j+1)/n,1)],n=np.tile(N,(4,1)),tint=c*1.15,glow=.34)
        M=nrm(np.cross(C-D,top-D)); M=M*(1 if M@o>0 else -1); k.put([[D,C,top]],[[M]*3],[[[j/n,.4],[(j+1)/n,.4],[(j+.5)/n,0]]],'psnow' if hi else 'ice',tint=q*1.12 if hi else c*1.3,glow=.50)
def cluster(seed,L):
    k=Kit(); g=np.random.default_rng(seed+90)
    for j,(l,r,x,z,b) in enumerate(L): k.at=T(x,-.04,z,rx=math.degrees(z)*b,rz=-math.degrees(x)*b); shard(k,l,r,seed+j)
    k.at=np.eye(4)
    for j in range(3): a=j*2.09+seed; lump(k,[.17*math.cos(a),.0,.17*math.sin(a)],g.uniform(.13,.19),'psnow',seed+j,.5,7,3,.25,(.80,.92,1.12))
    return k
def a_crys1(): return cluster(3,((1.0,.155,.0,.0,0),(.66,.115,.17,.03,2.2),(.48,.10,-.15,.07,2.8),(.36,.085,.03,-.17,2.6)))
def a_crys2(): return cluster(8,((.86,.14,-.04,.0,1.),(.70,.12,.14,-.08,2.0),(.42,.095,-.12,-.12,2.8)))
def a_flake():   # a snowflake cut out of ice: every bar has an edge along its middle, one side light and one dark. In the plane of the picture, 1 to its points
    k=Kit(); H=.085
    def bar(p,q,w0,w1,h0,h1,tip=.0):
        p,q=np.array(p,float),np.array(q,float); d=nrm(q-p); s=np.array([-d[1],d[0],0]); L=q-d*tip
        for z in (1,-1):
            for e,c in ((1,(.86,1.05,1.24)),(-1,(.34,.56,.98))):
                Z=np.array([0,0,z]); a,b,m,n_=p+s*e*w0,L+s*e*w1,p+Z*h0,L+Z*h1; N=nrm(np.cross(b-a,m-a)); N=N*(1 if N@(Z+s*e*.5)>0 else -1)
                k.quad([m,n_,b,a],'psnow',[(0,.2),(1,.2),(1,.8),(0,.8)],n=np.tile(N,(4,1)),tint=c,glow=.42)
                if tip: k.put([[n_,b,q]],[[N]*3],[[[0,.2],[0,.8],[1,.5]]],'psnow',tint=np.array(c)*1.1,glow=.5)
    for i in range(6):
        a=math.radians(60*i+30); D=np.array([math.cos(a),math.sin(a),0]); bar(D*.10,D*1.0,.070,.056,H,H*.8,.10)
        for r,l in ((.44,.31),(.70,.22)):
            for t in (-58,58): b=a+math.radians(t); bar(D*r,D*r+np.array([math.cos(b),math.sin(b),0])*l,.052,.042,H*.75,H*.6,.07)
    for z in (1,-1):
        for i in range(6):
            a,b=math.radians(60*i),math.radians(60*i+60); p=np.array([.205*math.cos(a),.205*math.sin(a),0]); q=np.array([.205*math.cos(b),.205*math.sin(b),0]); m=np.array([0,0,z*H*1.7]); N=nrm(np.cross(p-m,q-m)); N=N*(1 if N[2]*z>0 else -1)
            k.put([[m,p,q]],[[N]*3],[[[.5,.5],[.2,.9],[.8,.9]]],'psnow',tint=((.95,1.12,1.26),(.52,.76,1.12))[i%2],glow=.5)
    return k
def a_star3(): k=Kit(); k.star(0,0,0,1.,d=.32,glow=.45); k.star(0,0,0,1.,d=.32,face=1,glow=.45); return k
ATTACKS+=[a_quill,a_crys1,a_crys2,a_flake,a_star3]
