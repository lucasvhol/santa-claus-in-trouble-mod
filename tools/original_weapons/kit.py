# The modelling kit of the Original weapon style (v100). A surface is a panel of one of the game's own pictures, read from
# the player's files when the game runs (only its name and rectangle are kept here), or one painted below.
import numpy as np
def nrm(a): return a/np.maximum(np.linalg.norm(a,axis=-1,keepdims=True),1e-9)
class Mesh:
    def __init__(s): s.P=[];s.N=[];s.U=[];s.C=[];s.T=[];s.G=[];s.I=[]
    def add(s,p,n,u,t,c=None,glow=0,part=0):   # p (m,3,3) triangles
        m=len(p); s.P.append(np.asarray(p,np.float32)); s.N.append(np.asarray(n,np.float32)); s.U.append(np.asarray(u,np.float32))
        s.C.append(np.ones((m,3,3),np.float32) if c is None else np.asarray(c,np.float32)); s.T+=[t]*m; s.G.append(np.full(m,glow,np.float32)); s.I.append(np.full(m,part))
    def done(s): return [np.concatenate(x) for x in (s.P,s.N,s.U,s.C)]+[s.T,np.concatenate(s.G),np.concatenate(s.I)]
# painted pieces of the game's own pictures: (picture, u0,v0,u1,v1)
R=dict(portal=('misc_01_c',.574,.572,.968,.966), shingle=('houses_01_c',.49,.50,.99,.75), bluecap=('exit_01_c',.02,.02,.58,.58),
 plank=('wood_01_c',.215,.565,.985,.985), plank1=('wood_01_c',.215,.655,.985,.735), pale=('wood_01_c',.01,.01,.60,.535), short=('wood_01_c',.63,.445,.985,.545),
 iron=('metal_01_c',.365,.318,.665,.612), ironA=('metal_01_c',.36,.012,.512,.305), ribs=('metal_01_c',.66,.012,.875,.300), hole=('metal_01_c',.685,.318,.985,.612),
 grey=('metal_01_c',.01,.60,.24,.725), greyb=('metal_01_c',.02,.40,.11,.60), framed=('metal_01_c',.612,.637,.995,.990), stripe=('metal_01_c',.0,.745,.495,.99),
 dark=('iron_01_c',.05,.05,.55,.55), purple=('misc_01_c',.004,.004,.246,.244), ribbon=('misc_01_c',.006,.262,.046,.75), rainbow=('misc_01_c',.056,.255,.412,.698), gold=('misc_01_c',.102,.714,.356,.970),
 tiles=('houses_01_c',.525,.01,.995,.405), carved=('houses_01_c',.01,.425,.202,.99), slate=('houses_01_c',.49,.50,.99,.98), hplank=('houses_01_c',.005,.005,.495,.40),
 brick=('buildwalls_01_c',.0,.0,.5,.5), snow=('snow_01_c',.1,.1,.6,.6), ice=('ice_01_c',.05,.05,.6,.6), cloth=('santa_claus_01_c',.33,.05,.62,.22),
 scarf=('snowman_01_c',.60,.02,.755,.72), carrot=('snowman_01_c',.855,.385,.985,.61), blackcloth=('santa_claus_01_c',.56,.77,.85,.95), glove=('santa_claus_01_c',.02,.03,.13,.20))
def own(name,fn,n=256): 
    y,x=np.mgrid[0:n,0:n]/n; R[name]=(np.clip(fn(x,y),0,1).astype(np.float32),0,0,1,1)
_rng=np.random.default_rng(4)
def strokes(n=256,sx=3,sy=40,a=1.,g=_rng):   # brush marks, as the game's cloth and wood have them
    g=g.random((n,n)); k=np.fft.fft2(g); fy=np.fft.fftfreq(n)[:,None]*sy; fx=np.fft.fftfreq(n)[None]*sx
    r=np.real(np.fft.ifft2(k*np.exp(-2*(np.pi**2)*(fx**2+fy**2)/4))); return (r-r.mean())/r.std()*a
S1=strokes(256,3,26); S2=strokes(256,30,30); S3=strokes(256,5,5)
def cane(x,y):   # wound stripes with thin ones beside them, dark painted seams, a worn cream, a painted shine
    p=((x+y)*2)%1; big=p<.46; thin=(p>.66)&(p<.76); red=big|thin
    d=np.min([np.abs(p-q) for q in (0,.46,.66,.76,1)],0); seam=np.clip(1-d/.030,0,1)
    c=np.where(red[...,None],np.array([.70,.10,.07]),np.array([.90,.85,.74])); m=np.where(big,np.abs(p-.23)/.23,0); c=c*(1.10-.30*m**2)[...,None]*(1+.05*S1+.05*S2)[...,None]
    s=np.exp(-((p-.14)/.045)**2)*big*.16; return c*(1-.55*seam)[...,None]+s[...,None]*np.array([1.,.7,.6])
own('cane',cane)
def ball(col,lo):
    def f(x,y):
        g=np.sin(np.pi*np.clip(y,0,1)); c=np.array(lo)+(np.array(col)-np.array(lo))*np.clip(1.25-y*1.15,0,1)[...,None]
        sp=np.exp(-(((x*2%1)-.45)**2/.008+(y-.27)**2/.006)); return (c+sp[...,None]*np.array([.5,.42,.36]))*(1+.05*S2)[...,None]
    return f
own('red',ball([.80,.13,.07],[.24,.02,.05])); own('green',ball([.20,.50,.12],[.03,.13,.06])); own('blue',ball([.16,.30,.78],[.03,.05,.28])); own('amber',ball([.98,.66,.12],[.52,.20,.02]))
def star(x,y):
    c=np.array([.98,.80,.20])*(1.12-.5*np.hypot(x-.5,y-.5))[...,None]; e=np.minimum(np.minimum(x,1-x),np.minimum(y,1-y)); return c*(1+.05*S2)[...,None]-np.clip(1-e/.07,0,1)[...,None]*np.array([.25,.40,.18])
own('star',star)
own('brass',lambda x,y:np.array([.80,.52,.14])*((1.15-.55*np.abs(y-.35))*(1+.07*S1+.06*S2))[...,None]-np.clip(1-np.minimum(y,1-y)/.09,0,1)[...,None]*np.array([.42,.32,.10]))
own('black',lambda x,y:np.full(x.shape+(3,),.02))
def redbrick(x,y):
    r=np.floor(y*4); bx=(x*2+.5*(r%2)); f=np.minimum(np.minimum(bx%1,1-bx%1)/2,np.minimum(y*4%1,1-y*4%1)/4); h=np.sin(r*12.9+np.floor(bx)*78.2)*43758.5%1
    c=np.array([.56,.21,.12])*(.78+.42*h)[...,None]+np.array([.02,.0,.05])*(h>.8)[...,None]; c=c*(1+.09*S3+.07*S2)[...,None]
    hi=np.exp(-((f-.026)/.008)**2)*.10; m=np.clip(1-(f-.006)/.012,0,1); return (c+hi[...,None])*(1-m)[...,None]+m[...,None]*np.array([.16,.12,.13])
own('rbrick',redbrick)
def drip(x,y):  # snow hanging over the edge in round drops: transparent below
    e=np.full_like(x,.30)
    for c,w,l in ((.07,.075,.34),(.20,.06,.12),(.33,.085,.55),(.47,.06,.20),(.60,.08,.40),(.72,.055,.10),(.84,.075,.62),(.95,.05,.18)):
        for o in (-1,0,1): e=np.maximum(e,.24+l*np.sqrt(np.clip(1-((x-c+o)/w)**2,0,1)))
    d=e-y; c=np.array([.93,.96,1.0])*(1+.02*S2)[...,None]-np.clip(1-d/.13,0,1)[...,None]**1.5*np.array([.36,.25,.13]); return np.concatenate([c,(d>0)[...,None].astype(float)],-1)
own('drip',drip)
own('psnow',lambda x,y:np.array([.91,.95,1.])*(1+.035*S3+.012*S2)[...,None]-np.clip(S3-.6,0,2)[...,None]*np.array([.09,.06,.02]))
own('felt',lambda x,y:np.array([.165,.33,.055])*(1+.065*S3+.035*S2)[...,None])
own('fur',lambda x,y:np.array([.80,.84,.90])*(1+.03*S3+.03*S2)[...,None]-np.clip(S3-.5,0,2)[...,None]*np.array([.07,.05,.02]))
own('rcloth',lambda x,y:np.array([.60,.085,.045])*(1+.05*S3+.03*S2)[...,None])
def ember(x,y):
    f=np.clip(1.25*(1-np.abs(x-.5)*1.7)*(y*1.15)+.16*S3,0,1)[...,None]; return np.array([.05,.02,.02])*(1-f)+f*np.array([1.,.42,.07])+np.clip(f-.72,0,1)*np.array([0,1.5,1.])
own('ember',ember)
def scarfk(x,y):   # knitted bands
    P=np.array([[.58,.10,.09],[.80,.72,.56],[.13,.30,.20],[.76,.48,.12]]); b=np.floor(y*4).astype(int)%4; k_=np.abs(((x*16+np.abs(((y*32)%1)-.5))%1)-.5)*2; return P[b]*(.72+.38*k_)[...,None]*(1+.05*S2)[...,None]
own('knit',scarfk)
own('enamel',lambda x,y:np.array([.13,.25,.52])*((1.2-.5*y)*(1+.07*S3+.05*S1))[...,None])
class Kit:
    def __init__(s): s.m=Mesh(); s.at=np.eye(4); s.id=0
    def put(s,p,n,u,t,glow=0,tint=None):
        A=s.at; p=np.asarray(p,float)@A[:3,:3].T+A[:3,3]; n=nrm(np.asarray(n,float)@A[:3,:3].T); assert t in R,t
        u=np.asarray(u,float)
        c=None if tint is None else np.broadcast_to(np.array(tint,float),p.shape); s.m.add(p,n,u,t,c,glow,s.id)
    def quad(s,P,t,uv=((0,0),(1,0),(1,1),(0,1)),n=None,**k):
        P=np.asarray(P,float); uv=np.asarray(uv,float); N=nrm(np.cross(P[1]-P[0],P[2]-P[0])+np.cross(P[2]-P[0],P[3]-P[0]))
        if n is None: n=np.stack([N]*4)
        s.put(P[[[0,1,2],[0,2,3]]],n[[[0,1,2],[0,2,3]]],uv[[[0,1,2],[0,2,3]]],t,**k)
    # a crooked box along z: stations (z, halfwidth, halfheight, y); every side gets a whole painted panel
    def slab(s,st,side,top=None,bot=None,end=None,rep=1,bev=.0,turn=False,x=0.,vr=None,**k):
        top=top or side; bot=bot or side; end=end or side; st=[(q+(0,))[:5] for q in st]; L=sum(1 for _ in st)-1; z0,z1=st[0][0],st[-1][0]
        f=lambda z:(z-z0)/(z1-z0)*rep
        def uvq(a,b): 
            (v0,v1)=vr or (0,1); q=((a,v0),(b,v0),(b,v1),(a,v1)); return [(v,u) for u,v in q] if turn else q
        for a,b in zip(st,st[1:]):
            A=lambda q,sx,sy:np.array([x+q[4]+sx*q[1],q[3]+sy*q[2],q[0]])
            bv=bev
            def wall(c0,c1,t):   # corners (sx,sy) from upper to lower edge
                aa,bb=f(a[0]),f(b[0]); 
                for i in range(max(1,int(np.ceil(bb-1e-6))-int(np.floor(aa+1e-6)))):
                    lo=max(aa,np.floor(aa+1e-6)+i); hi=min(bb,np.floor(aa+1e-6)+i+1); w=lambda f_,c:A(a,*c)+(A(b,*c)-A(a,*c))*((f_-aa)/(bb-aa))
                    Q=np.array([w(lo,c0),w(hi,c0),w(hi,c1),w(lo,c1)]); N=np.cross(Q[1]-Q[0],Q[2]-Q[0]); o=Q.mean(0)-np.array([x+(a[4]+b[4])/2,(a[3]+b[3])/2,Q[:,2].mean()])
                    s.quad(Q,t,uvq(lo-np.floor(lo+1e-6),hi-np.floor(lo+1e-6)),n=np.tile(nrm(N)*(1 if N@o>0 else -1),(4,1)),**k)
            if bv: 
                h=1-bv
                for c0,c1,t in (((-1,h),(-1,-h),side),((1,-h),(1,h),side),((h,1),(-h,1),top),((-h,-1),(h,-1),bot)): wall(c0,c1,t)
                for c0,c1 in (((-h,1),(-1,h)),((1,h),(h,1)),((-1,-h),(-h,-1)),((h,-1),(1,-h))): wall(c0,c1,side)
            else:
                for c0,c1,t in (((-1,1),(-1,-1),side),((1,-1),(1,1),side),((1,1),(-1,1),top),((-1,-1),(1,-1),bot)): wall(c0,c1,t)
        for q,o in ((st[0],1),(st[-1],-1)):
            P=[np.array([x+q[4]+o*i*q[1],q[3]+j*q[2],q[0]]) for i,j in ((-1,1),(1,1),(1,-1),(-1,-1))]; 
            if not bev: s.quad(P,end,n=np.tile([0,0,-o],(4,1)),**k)
            else:
                h=1-bev; E=[(-h,1),(h,1),(1,h),(1,-h),(h,-1),(-h,-1),(-1,-h),(-1,h)]; W=lambda i,j:[x+q[4]+o*i*q[1],q[3]+j*q[2],q[0]]; U=lambda i,j:[.5+.5*i,.5-.5*j]
                for e,f_ in zip(E,E[1:]+E[:1]): s.put([[W(0,0),W(*e),W(*f_)]],[[[0,0,-o]]*3],[[U(0,0),U(*e),U(*f_)]],end,**k)
    # turned round z: stations (z,r); n sides
    def turn(s,st,t,n=12,wrap=1,rep=None,y=0.,x=0.,ca=None,cb=None,soft=True,sq=None,vrep=1,flip=False,capn=0,**k):
        st=np.asarray(st,float); L=np.concatenate([[0],np.cumsum(np.hypot(*np.diff(st,axis=0).T))]); L/=L[-1]; a=np.arange(n+1)*2*np.pi/n+np.pi/n
        cs=np.stack([np.cos(a),np.sin(a)],-1)
        for i in range(len(st)-1):
            (z0,r0),(z1,r1)=st[i],st[i+1]; nz=(r0-r1); nr=(z1-z0)
            for j in range(n):
                P=[[x+r*cs[q,0],y+r*cs[q,1],z] for z,r,q in ((z0,r0,j),(z1,r1,j),(z1,r1,j+1),(z0,r0,j+1))]
                am=(a[j]+a[j+1])/2; N=[[nr*np.cos(b),nr*np.sin(b),nz] for b in ((a[j],a[j],a[j+1],a[j+1]) if soft else (am,)*4)]
                N=nrm(np.array(N,float))*(-1 if flip else 1); u0=(j*wrap/n)%1; u1=u0+wrap/n; v0,v1=L[i]*vrep,L[i+1]*vrep
                s.quad(P,t,((u0,v0),(u0,v1),(u1,v1),(u1,v0)),n=N,**k)
        for c,(z,r),o in ((ca,st[0],-1),(cb,st[-1],1)):
            if c:
                for j in range(n):
                    P=np.array([[x,y,z],[x+r*cs[j,0],y+r*cs[j,1],z],[x+r*cs[j+1,0],y+r*cs[j+1,1],z]]); U=np.array([[.5,.5],[.5+.5*cs[j,0],.5-.5*cs[j,1]],[.5+.5*cs[j+1,0],.5-.5*cs[j+1,1]]])
                    s.put([P],[[[0,0,o]]*3],[U],c,**k)
    def ring(s,z,r,w,t='iron',n=12,h=.003,**k): s.turn([(z-w,r-.001),(z-w,r+h*.7),(z-w*.6,r+h),(z+w*.6,r+h),(z+w,r+h*.7),(z+w,r-.001)],t,n,soft=True,**k)
    def ball(s,x,y,z,r,t,n=10,m=6,sy=1.,sz=1.,**k):
        a=np.arange(n+1)*2*np.pi/n; b=np.arange(m+1)*np.pi/m; p=lambda i,j:np.array([np.sin(b[j])*np.cos(a[i]),np.cos(b[j]),np.sin(b[j])*np.sin(a[i])])
        for i in range(n):
            for j in range(m):
                q=np.array([p(i,j),p(i+1,j),p(i+1,j+1),p(i,j+1)]); u=[(i/n,j/m),((i+1)/n,j/m),((i+1)/n,(j+1)/m),(i/n,(j+1)/m)]
                s.quad(q*[r,r*sy,r*sz]+[x,y,z],t,u,n=q,**k)
    def tube(s,pts,t,n=8,wrap=1,vlen=.1,cap=True,**k):   # pts (x,y,z,r) bent rod
        P=np.asarray(pts,float); T=nrm(np.gradient(P[:,:3],axis=0)); L=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(P[:,:3],axis=0),axis=1))])/vlen
        X=np.array([1.,0,0]) if abs(T[0][0])<.9 else np.array([0,1.,0]); fr=[]
        for i in range(len(P)):
            X=nrm(X-T[i]*(X@T[i])); fr.append((X,np.cross(T[i],X)))
        a=np.arange(n+1)*2*np.pi/n
        for i in range(len(P)-1):
            for j in range(n):
                f=lambda i,q:fr[i][0]*np.cos(a[q])+fr[i][1]*np.sin(a[q]); N=np.array([f(i,j),f(i+1,j),f(i+1,j+1),f(i,j+1)])
                Q=np.array([P[i,:3]+P[i,3]*N[0],P[i+1,:3]+P[i+1,3]*N[1],P[i+1,:3]+P[i+1,3]*N[2],P[i,:3]+P[i,3]*N[3]])
                fl=np.floor(L[i]); s.quad(Q,t,((j*wrap/n%1,L[i]-fl),(j*wrap/n%1,L[i+1]-fl),(j*wrap/n%1+wrap/n,L[i+1]-fl),(j*wrap/n%1+wrap/n,L[i]-fl)),n=N,**k)
        if cap:
            for i,o in ((0,-1),(-1,1)):
                for j in range(n):
                    c=P[i,:3]; q=[c+o*T[i]*P[i,3]*.35,c+P[i,3]*(fr[i][0]*np.cos(a[j])+fr[i][1]*np.sin(a[j])),c+P[i,3]*(fr[i][0]*np.cos(a[j+1])+fr[i][1]*np.sin(a[j+1]))]
                    s.put([q],[[o*T[i]]*3],[[[.5,.5],[.5,.45],[.55,.5]]],t,**k)
    def star(s,x,y,z,r,t='star',d=.3,n=5,face=-1,**k):   # a pressed star facing the eye
        a=np.pi/2+np.arange(2*n+1)*np.pi/n; rr=np.where(np.arange(2*n+1)%2,r*.47,r); o=np.stack([x+rr*np.cos(a),y+rr*np.sin(a),np.full(2*n+1,z)],-1); c=np.array([x,y,z+face*r*d])
        for j in range(2*n):
            N=nrm(np.cross(o[j]-c,o[j+1]-c)); N=N*np.sign(N[2]*face); s.put([[c,o[j],o[j+1]]],[[N]*3],[[[.5,.5],[.02+.0*j,.3],[.5,.3]]],t,**k)
            s.quad([o[j],o[j+1],o[j+1]-[0,0,face*r*.18],o[j]-[0,0,face*r*.18]],t,((.0,.0),(.1,0),(.1,.1),(0,.1)),**k)
    def screw(s,x,y,z,r=.0022,side=-1,t='grey'): 
        s.ball(x,y,z,r,t,6,4)
def T(x=0,y=0,z=0,rx=0,ry=0,rz=0,s=1.):
    a,b,c=np.radians([rx,ry,rz]); X=np.array([[1,0,0],[0,np.cos(a),-np.sin(a)],[0,np.sin(a),np.cos(a)]]); Y=np.array([[np.cos(b),0,np.sin(b)],[0,1,0],[-np.sin(b),0,np.cos(b)]]); Z=np.array([[np.cos(c),-np.sin(c),0],[np.sin(c),np.cos(c),0],[0,0,1]])
    M=np.eye(4); M[:3,:3]=X@Y@Z*s; M[:3,3]=[x,y,z]; return M
def bake(M,rays=40,reach=.05):   # what the game's light maps do: dark where parts meet
    P,N,U,C,TT,G,II=M; key=np.round(np.concatenate([P.reshape(-1,3)*2e3,nrm(N.reshape(-1,3))*4],-1)).astype(int); u,ix,inv=np.unique(key,axis=0,return_index=True,return_inverse=True); inv=inv.reshape(-1)
    o=P.reshape(-1,3)[ix]; n=nrm(N.reshape(-1,3)[ix]); g=np.random.default_rng(1); d=nrm(g.normal(size=(rays,3)))
    e1,e2,v0=P[:,1]-P[:,0],P[:,2]-P[:,0],P[:,0]; occ=np.zeros(len(o)); opaque=np.array([t not in ('drip','fir') for t in TT]); e1,e2,v0=e1[opaque],e2[opaque],v0[opaque]
    big=np.linalg.norm(np.cross(e1,e2),axis=1)>1.2e-6; e1,e2,v0=(q[big].astype(np.float32) for q in (e1,e2,v0)); tl,th=np.minimum(0,np.minimum(e1,e2))+v0,np.maximum(0,np.maximum(e1,e2))+v0
    order=np.lexsort((np.floor(o[:,1]/.02),np.floor(o[:,2]/.02))); o=o.astype(np.float32); n=n.astype(np.float32)
    for k in range(0,len(o),200):   # corners near each other together, with only the triangles they can reach
        I=order[k:k+200]; lo,hi=o[I].min(0)-reach,o[I].max(0)+reach; m=((th>=lo)&(tl<=hi)).all(1); E1,E2,V0=e1[m],e2[m],v0[m]
        if not m.any(): continue
        for r in d.astype(np.float32):
            D=np.where((n[I]@r)[:,None]<0,-r,r); DD=D[:,None]; OO=(o[I]+n[I]*.0012+D*.0006)[:,None]
            h=np.cross(DD,E2[None]); a=(E1*h).sum(-1); f=1/np.where(np.abs(a)<1e-12,1e-12,a); s_=OO-V0; uu=f*(s_*h).sum(-1); q=np.cross(s_,E1[None]); vv=f*(DD*q).sum(-1); t=f*(E2*q).sum(-1)
            hit=(uu>=0)&(vv>=0)&(uu+vv<=1)&(t>0)&(t<reach); occ[I]+=1-np.where(hit,t,reach).min(1)/reach
    ao=np.clip(1.08-1.05*occ/rays,.22,1); C=C*ao[inv].reshape(-1,3,1).astype(np.float32); return P,N,U,C,TT,G,II
# v109: every weapon a colour of its own. Wood painted over (it takes any tint), silver, and what the launcher and the cannon are decorated with.
def painted(x,y,rows=2,seed=7):   # painted planks, no colour of their own: the grain runs along x round a few knots
    g=np.random.default_rng(seed); r=np.floor(y*rows); f=y*rows-r; w=np.zeros_like(x); kn=np.zeros_like(x)
    for q in range(rows):
        for cx in (.22+.31*q,.71+.17*q):
            cy=.34+.32*g.random(); dx=(x-cx+.5)%1-.5; dy=(f-cy)/rows; d=np.exp(-(dx/.10)**2-(dy/.085)**2)*(r==q); w+=d*np.sign(dy+1e-6)*1.3; kn=np.maximum(kn,np.exp(-(dx/.020)**2-(dy/.014)**2)*(r==q))
    L,M,N=strokes(256,40,1.3,g=g),strokes(256,60,6,g=g),strokes(256,26,2.2,g=g)
    p=f*13+w*1.5+.30*M+r*.37; l=np.abs((p%1)-.5)*2; line=np.clip(1-l/.34,0,1)*np.clip(.62+.45*N,0,1)
    p2=f*5+w+.45*N; line2=np.clip(1-np.abs((p2%1)-.5)*2/.10,0,1)*np.clip(.5+.7*M,0,1)
    e=np.minimum(f,1-f)/rows; seam=np.clip(1-e/.018,0,1); hi=np.exp(-((f/rows-.036)/.012)**2)
    v=.70*(.95+.09*(r%2))*(1+.060*L+.050*M)-.13*line-.20*line2-.30*kn+.13*hi; v=v*(1.06-.16*f)
    return (np.clip(v,0,1)*(1-.80*seam))[...,None]*np.array([1.,1.,1.])
own('toywood',painted)
own('silver',lambda x,y:np.array([.70,.76,.84])*((1.18-.60*np.abs(y-.35))*(1+.06*S1+.06*S2))[...,None]-np.clip(1-np.minimum(y,1-y)/.09,0,1)[...,None]*np.array([.36,.34,.28]))
R['fir']=('fir_tree_01_c',.46924,.00977,.87207,.41357)
def poly(x,y,cx,cy,r,n=5,inner=.45,rot=0.):   # how far inside a star: >0 inside
    a=np.arctan2(y-cy,x-cx)+np.pi/2+rot; q=np.hypot(x-cx,y-cy); s=np.pi/n; f=np.abs(((a/(2*s))%1)-.5)*2; edge=r*(inner+(1-inner)*f**1.25); return edge-q
def folk(x,y):   # a painted band: red, a cream snowflake in every field, gold dots, a cream zigzag along both edges
    c=np.array([.60,.075,.05])*(1+.07*S1+.05*S2)[...,None]; put=lambda m,col:c*(1-m[...,None])+m[...,None]*np.array(col)*(1+.06*S2)[...,None]
    soft=lambda d,w=.012:np.clip(d/w+.5,0,1); dx,dy=x-.5,y-.5; q=np.hypot(dx,dy); a=np.arctan2(dy,dx)
    m=np.zeros_like(x)
    for j in range(4):
        t=j*np.pi/4; u=dx*np.cos(t)+dy*np.sin(t); v=-dx*np.sin(t)+dy*np.cos(t); m=np.maximum(m,soft(np.minimum(.022-np.abs(v),(.25 if j%2==0 else .19)-np.abs(u))))
        for e in (-1,1):
            for z in (.13,): 
                for s in (-1,1): w=np.abs(v-s*(np.abs(u)-z)); m=np.maximum(m,soft(np.minimum(np.minimum(.016-w,np.abs(u)-z),z+.075-np.abs(u))))
    c=put(m,[.93,.88,.74]); c=put(soft(.055-q),[.92,.62,.12])
    for cx in (0,1): c=put(soft(poly(x,y,cx,.5,.105,4,.42)),[.94,.66,.14])
    z=np.abs(((x*6)%1)-.5)*2*.06
    for e in (y,1-y):
        c=put(soft(.018-np.abs(e-.105-z),.010),[.93,.88,.74]); c=put(soft(.052-e),[.78,.50,.10]); c=put(soft(.008-np.abs(e-.060),.008),[.20,.05,.04])
    return c
own('folk',folk)
def dred(x,y):   # a glass bauble with a painted belt
    c=R['red'][0].astype(float)*1.0; soft=lambda d,w=.012:np.clip(d/w+.5,0,1); sh=(1.18-.75*y)[...,None]; put=lambda m,col:c*(1-m[...,None])+m[...,None]*np.array(col)*sh
    for e in (.36,.64): c=put(soft(.014-np.abs(y-e)),[.96,.68,.16])
    z=np.abs(((x*10)%1)-.5)*2; c=put(soft(.016-np.abs(y-(.44+.12*z))),[.95,.92,.82])
    X=((x*10)%1)/10; 
    for yy,ox in ((.415,.05),(.585,.0)): c=put(soft(.013-np.hypot(((x-ox+.05)%.1)-.05,(y-yy)*.62),.006),[.96,.68,.16])
    return c
own('dred',dred)
def sky(x,y):   # the night in a glass: a pale band of mist, gold stars, thin lines between some of them
    g=np.random.default_rng(11); m=np.exp(-((y-.5-.16*np.sin(2*np.pi*x))/.17)**2)*(1+.25*S3); c=np.array([.035,.05,.20])+m[...,None]*np.array([.16,.10,.30])+.012*S2[...,None]; soft=lambda d,w=.008:np.clip(d/w+.5,0,1)
    P=[(.12,.30,.050),(.30,.62,.036),(.47,.36,.060),(.66,.70,.042),(.83,.40,.052),(.95,.74,.030),(.20,.86,.030),(.55,.10,.030)]
    def line(a,b):
        t=np.clip(((x-a[0])*(b[0]-a[0])+(y-a[1])*(b[1]-a[1]))/((b[0]-a[0])**2+(b[1]-a[1])**2),0,1); return np.hypot(x-a[0]-t*(b[0]-a[0]),y-a[1]-t*(b[1]-a[1]))
    for i in range(4): k_=soft(.0045-line(P[i],P[i+1]),.006)*.45; c=c*(1-k_[...,None])+k_[...,None]*np.array([.75,.70,.95])
    for _ in range(46):
        cx,cy,r=g.random(),g.random(),.004+.006*g.random(); k_=soft(r-np.hypot(x-cx,y-cy),.006); c=c*(1-k_[...,None])+k_[...,None]*np.array([.85,.88,1.])
    for cx,cy,r in P: h=np.exp(-(np.hypot(x-cx,y-cy)/(r*1.3))**2)*.35; c=c+h[...,None]*np.array([.7,.5,.2]); k_=soft(poly(x,y,cx,cy,r)); c=c*(1-k_[...,None])+k_[...,None]*np.array([1.,.84,.30])
    return c
own('sky',sky)
def field(x,y):   # the level exit's round star field, painted anew: deep blue, a bright rim, a slow violet whirl, five gold stars
    dx,dy=(x-.5)/.47,(y-.5)/.47; q=np.hypot(dx,dy); a=np.arctan2(dy,dx); soft=lambda d,w=.02:np.clip(d/w+.5,0,1); g=np.random.default_rng(6)
    w=.5+.5*np.sin(3*a+7*q+.5*S3); c=np.array([.03,.07,.40])+(w*np.exp(-((q-.5)/.33)**2))[...,None]*np.array([.17,.05,.24])+.02*S2[...,None]
    e=np.exp(-((1-q)/.13)**2)*(1+.12*S3); c=c+e[...,None]*np.array([.30,.62,.62])
    for _ in range(40):
        t,r=g.random()*2*np.pi,.92*g.random()**.5; k_=soft(.010+.010*g.random()-np.hypot(dx-r*np.cos(t),dy-r*np.sin(t))); c=c*(1-k_[...,None])+k_[...,None]*np.array([.80,.88,1.])
    for j in range(5):
        t=np.pi/2+2*np.pi*(j+.0)/5; cx,cy=.66*np.cos(t),.66*np.sin(t); h=np.exp(-(np.hypot(dx-cx,dy-cy)/.17)**2)*.45; c=c+h[...,None]*np.array([.7,.45,.1]); k_=soft(poly(dx,dy,cx,cy,.135)); c=c*(1-k_[...,None])+k_[...,None]*np.array([1.,.80,.22])
    return c
own('field',field)
