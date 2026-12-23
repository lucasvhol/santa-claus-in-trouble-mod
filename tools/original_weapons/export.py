# Writes native/resources/original_weapons.bin (read by native/shooter/original_art.cpp): python export.py
import sys,struct,os,hashlib
from guns import *
from polished import MORE,PAINT
from attacks import ATTACKS
from plain import PLAINER
OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../native/resources/original_weapons.bin')
ALL=list(GUNS.values())+ROUNDS+MORE   # 8 weapons, 3 rounds, then the polished ones (view_mesh_look4.inc)
PLAIN=len(ALL); ALL+=ATTACKS; SHADED=len(ALL); ALL+=PLAINER   # v102: the attacks are not shaded corner by corner (attack_fx.cpp); v110: the Simple look's own
def one(j):
    m=ALL[j]().m.done()
    if PLAIN<=j<SHADED: return m
    keep=os.environ.get('SCIT_BAKE_KEEP')   # a folder: shading worked out before is taken from there
    if not keep: return bake(m,32)
    p=os.path.join(keep,hashlib.sha1(b''.join(np.ascontiguousarray(q).tobytes() for q in (m[0],m[1],m[3]))+repr(m[4]).encode()).hexdigest()+'.npy')
    if os.path.exists(p): m[3]=np.load(p); return m
    r=bake(m,32); np.save(p,r[3]); return r
def main():
    from concurrent.futures import ProcessPoolExecutor
    with ProcessPoolExecutor(6) as e: M=list(e.map(one,range(len(ALL))))
    names=['felt','fur','rcloth']   # first: his mittens, cuffs and sleeves (original_art.hpp)
    for m in M: names+=[t for t in dict.fromkeys(m[4]) if t not in names and t not in PAINT]
    o=[struct.pack('<4sI',b'SCW1',len(names))]
    for n in names:
        pic,*r=R[n]; own=not isinstance(pic,str); o.append(struct.pack('<16s32s4fI',n.encode(),b'' if own else pic.encode(),*r,1 if own else 2 if n in ('fir',) else 0))   # 2: with what is see-through in it
        if own:
            a=np.ones(pic.shape[:2]+(4,)); a[...,:3]=pic[...,2::-1]; a[...,3]=pic[...,3] if pic.shape[2]>3 else 1; assert a.shape==(256,256,4); o.append((np.clip(a,0,1)*255+.5).astype(np.uint8).tobytes())
    o.append(struct.pack('<I',len(M)))
    for j,(P,N,U,C,T0,G,I) in enumerate(M):
        F=np.cross(P[:,1]-P[:,0],P[:,2]-P[:,0]); ok=np.linalg.norm(F,axis=1)>1e-12; P,N,U,C,G,I,F=(q[ok] for q in (P,N,U,C,G,I,F)); T0=[t for t,q in zip(T0,ok) if q]   # (no triangles without a face)
        N=nrm(N); w=np.linalg.norm(N,axis=-1)<.5; N=np.where(w[...,None],nrm(F)[:,None,:],N)   # a tip where the sides cancel out: the face's own way
        T_=np.array([-1-PAINT[t][0] if t in PAINT else names.index(t) for t in T0]); col0=np.array([PAINT[t][1] if t in PAINT else (.5,.5,.5) for t in T0]); groups=sorted(set(zip(I.tolist(),T_.tolist()))); o.append(struct.pack('<I',len(groups))); nv=0
        for i,t in groups:
            m=(I==i)&(T_==t); p=P[m].reshape(-1,3); n=nrm(N[m].reshape(-1,3)); c=np.clip((C[m]*col0[m][:,None]).reshape(-1,3),0,1); g=np.repeat(G[m],3)   # half: the game's pictures are drawn times two; the mod's materials have their colour here, and their grain along u
            q=(c*255+.5).astype(np.uint32); col=((255-(np.clip(g,0,1)*255).astype(np.uint32))<<24)|q[:,0]<<16|q[:,1]<<8|q[:,2]
            v=np.zeros(len(p),np.dtype([('p','<f4',3),('n','<f4',3),('c','<u4'),('u','<f4',2)])); v['p']=np.round(p,6); v['n']=np.round(nrm(n),4); v['c']=col; v['u']=np.round(U[m].reshape(-1,2)[:,::-1] if t<0 else U[m].reshape(-1,2),4)
            k,ix=np.unique(v.view('V36'),return_inverse=True); ix=ix.reshape(-1); assert len(k)<65536; nv+=len(k); o.append(struct.pack('<iiI',i,t,len(k))+k.tobytes()+struct.pack('<I',len(ix))+ix.astype('<u2').tobytes())
        print(j,len(P),'triangles',nv,'corners, parts',sorted(set(I.tolist())),'box',P.reshape(-1,3).min(0).round(3),P.reshape(-1,3).max(0).round(3))
    open(OUT,'wb').write(b''.join(o)); print(len(names),names,os.path.getsize(OUT))
if __name__=='__main__': main()
