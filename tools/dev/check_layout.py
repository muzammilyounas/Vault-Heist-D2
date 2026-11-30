"""DEV-ONLY: checks the fixed graph layouts in levels/*.json (1000 x 600 space) for streets that pass through an unrelated district,
street labels (drawn at the street midpoint) that collide with each other, a district or another street, and districts that are too close.
usage: python3 -I tools/dev/check_layout.py     (run it from the project folder; prints 'issues: 0' when the layouts are clean)
Opposite directed streets between the same two districts (u->v and v->u) are drawn side by side by the renderer, so they are not reported."""
import json,glob,math,sys
def pdist(p,a,b):
    ax,ay=a;bx,by=b;px,py=p;dx,dy=bx-ax,by-ay
    L=dx*dx+dy*dy
    t=0 if L==0 else max(0,min(1,((px-ax)*dx+(py-ay)*dy)/L));return math.hypot(px-(ax+t*dx),py-(ay+t*dy))
def issues(g, verbose=False):
    V=g['vertices'];E=g['edges'];P=lambda i:(V[i]['x'],V[i]['y'])
    out=[]
    mids=[((P(e['from'])[0]+P(e['to'])[0])/2,(P(e['from'])[1]+P(e['to'])[1])/2) for e in E]
    nm=lambda i:V[i]['label']
    for i,e in enumerate(E):
        for k in range(len(V)):
            if k in (e['from'],e['to']): continue
            d=pdist(P(k),P(e['from']),P(e['to']))
            if d<50: out.append(f"edge {nm(e['from'])}-{nm(e['to'])} within {d:.0f} of vertex {nm(k)}")
            dm=math.hypot(mids[i][0]-P(k)[0],mids[i][1]-P(k)[1])
            if dm<55: out.append(f"label of {nm(e['from'])}-{nm(e['to'])} within {dm:.0f} of vertex {nm(k)}")
        for j in range(i+1,len(E)):
            dm=math.hypot(mids[i][0]-mids[j][0],mids[i][1]-mids[j][1])
            if dm<55: out.append(f"labels {nm(e['from'])}-{nm(e['to'])} and {nm(E[j]['from'])}-{nm(E[j]['to'])} only {dm:.0f} apart")
            f=E[j]
            if j!=i and len({e['from'],e['to'],f['from'],f['to']})==4:
                pass
    for i,e in enumerate(E):
        for j,f in enumerate(E):
            if i==j: continue
            if len({e['from'],e['to']}&{f['from'],f['to']})>0: continue
            d=pdist(mids[i],P(f['from']),P(f['to']))
            if d<22: out.append(f"label of {nm(e['from'])}-{nm(e['to'])} sits on street {nm(f['from'])}-{nm(f['to'])} ({d:.0f})")
    for i in range(len(V)):
        for j in range(i+1,len(V)):
            d=math.hypot(V[i]['x']-V[j]['x'],V[i]['y']-V[j]['y'])
            if d<90: out.append(f"vertices {nm(i)} {nm(j)} only {d:.0f} apart")
    return out
if __name__=="__main__":
    n=0
    for f in sorted(glob.glob('levels/act*.json')):
        for l in json.load(open(f))['levels']:
            for r,rd in enumerate(l.get('rounds',[l])):
                for s in issues(rd):
                    w=s.split()
                    if s.startswith('labels') and w[1].split('-')[::-1]==w[3].split('-') and ' 0 apart' in s: continue
                    print(f"{l['id']} r{r+1}: {s}"); n+=1
    print("issues:",n)
