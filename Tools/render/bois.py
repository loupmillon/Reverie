# Noyer : coupe d'un tronc bruité (cernes), fibres, pores, moirage. Sortie couleur + relief.
import os
import numpy as np
from PIL import Image
TEX=os.path.join(os.path.dirname(os.path.abspath(__file__)),'tex',''); os.makedirs(TEX,exist_ok=True)
def noise(h,w,sy,sx,seed):
    r=np.random.default_rng(seed); gh,gw=int(h/sy)+3,int(w/sx)+3; g=r.random((gh,gw)).astype('f4')
    y=np.arange(h)/sy; x=np.arange(w)/sx; iy=y.astype(int); ix=x.astype(int); fy=(y-iy)[:,None]; fx=(x-ix)[None]
    fy=fy*fy*(3-2*fy); fx=fx*fx*(3-2*fx)
    a=g[iy][:,ix];b=g[iy][:,ix+1];c=g[iy+1][:,ix];d=g[iy+1][:,ix+1]
    return ((a+(b-a)*fx)*(1-fy)+(c+(d-c)*fx)*fy).astype('f4')
def wood(name,h,w,seed,centre,rings):   # fil vertical, w = travers, 4 px par px d'interface
    y,x=np.mgrid[0:h,0:w].astype('f4')
    warp=(noise(h,w,900,130,seed)-.5)*70+(noise(h,w,350,40,seed+1)-.5)*16+(noise(h,w,120,14,seed+2)-.5)*3
    along=(y-h*.45)/h
    u=x-w*centre+warp
    r=np.sqrt(u**2+(70+150*along+(noise(h,w,1400,400,seed+3)-.5)*90)**2)     # coupe presque parallèle au fil
    p=r/rings+ .35*noise(h,w,600,60,seed+4); f=p%1
    ring=np.clip(f/.82,0,1)**2.2*np.clip((1-f)/.10,0,1)                      # bois final : ligne sombre nette d'un côté
    amp=.55+.45*noise(1,int(p.max())+3,1,1,seed+5)[0][np.clip(p.astype(int),0,int(p.max())+1)]
    fib=.5*noise(h,w,260,2.2,seed+6)+.3*noise(h,w,120,1.2,seed+7)+.2*noise(h,w,500,6,seed+8)
    tone=noise(h,w,1100,90,seed+9)
    v=.60+.30*(fib-.5)*1.5+.26*(tone-.5)-.36*ring*amp
    # pores : petits traits sombres, plus denses dans le bois initial
    pore=np.zeros((h,w),'f4'); n=int(h*w/900); r2=np.random.default_rng(seed+20)
    py=r2.integers(0,h,n);px=r2.integers(0,w,n);L=r2.integers(14,70,n);A=r2.random(n)
    keep=r2.random(n)<np.where(f[py,px]<.4,1,.35); 
    for a,b,l,s in zip(py[keep],px[keep],L[keep],A[keep]):
        e=min(h,a+l); t=np.linspace(-1,1,e-a); pore[a:e,b]=np.maximum(pore[a:e,b],(1-t*t)*(.4+.6*s))
    # ondulation de la surface (chatoiement)
    chat=(noise(h,w,55,260,seed+30)-.5)*.10
    v=np.clip(v+chat-.30*pore,0,1)[...,None]
    d,m,l=[np.array(c,'f4')/255 for c in((52,27,15),(118,70,41),(176,117,73))]
    c=np.where(v<.5,d+(m-d)*v*2,m+(l-m)*(v*2-1))
    c=c*(1+np.array([.05,0,-.06],'f4')*(tone[...,None]-.5)*2)
    Image.fromarray((np.clip(c,0,1)*255).astype('u1')).save(f'{TEX}{name}.png')
    b=np.clip(.6+.25*(fib-.5)-.10*ring-.6*pore,0,1); Image.fromarray((b*255).astype('u1')).save(f'{TEX}{name}_b.png')
wood('cheekL',2760,200,1,.9,15); wood('cheekR',2760,200,41,-.2,17); wood('lip',3840,160,81,.3,14)
