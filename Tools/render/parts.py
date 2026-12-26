import sys; from kit import *
METAL=lambda:mat('plaque',(.10,.088,.075),.38,metal=1,bump=.3,bscale=18)
def screw(x,y,z,r,m,dark,a=.5):
    o=turned('vis',[(r,0),(r,.5),(r*.8,1.1),(0.01,1.35)],m,r=.4); o.location=(x/10,y/10,z/10)
    c=rrect('fente',r*1.7,r*.34,.1,z+1.05,z+1.45,dark,.02,(x,y)); c.rotation_euler=(0,0,a)
def lever():
    reset(); catcher(); m=METAL(); d=mat('vide',(.002,.002,.002),.8)
    rrect('plaque',20,84,4,0,1.8,m,.6); rrect('fente',5,56,2.4,1.5,1.86,d,.02)
    n=mat('nickel',(.75,.72,.66),.25,metal=1); screw(0,36,1.8,3.2,n,d,.6); screw(0,-36,1.8,3.2,n,d,-.4)
    shoot('lever',36,100)
def tip(hot):
    reset(); catcher(); i=IVORY()
    v=[];f=[];N=40;M=26 # embout évasé : superellipse qui s'élargit puis s'arrondit
    prof=[(a*1.22,b*1.22,z) for a,b,z in [(3.2,2.6,0),(3.3,2.7,2),(4.0,3.0,5),(5.6,4.0,8),(6.7,4.9,10.5),(7.0,5.2,12.2),(6.6,4.9,13.6),(5.2,3.9,14.6),(2.6,2.0,15.1),(.01,.01,15.2)]]
    for a,b,z in prof:
        for j in range(N):
            t=2*math.pi*j/N; c,s=math.cos(t),math.sin(t); e=.72; v.append((a/10*math.copysign(abs(c)**e,c),b/10*math.copysign(abs(s)**e,s),z/10))
    for k in range(len(prof)-1):
        for j in range(N): a=k*N+j;b=k*N+(j+1)%N; f.append((a,b,b+N,a+N))
    o=mesh('embout',v,f,i); s=o.modifiers.new('s','SUBSURF'); s.levels=s.render_levels=2
    shoot('tip',40,40)
def button(name,w,h,col,down):
    # touche moulée dans un puits noir : dos haut, arête, face avant en pente (elle bascule quand on appuie)
    reset(); catcher(); rrect('cadre',w+10,h+10,4,-6,1.4,mat('cadre',(.010,.0095,.009),.30,bump=.2,bscale=20),.7)
    rrect('puits',w+4,h+4,2.4,1.2,1.5,mat('vide',(.001,.001,.001),.9),.02)
    m=mat('touche',col,.27,coat=.5,coatr=.08,sss=.10,bump=.10,bscale=8)
    H=[(-.5,3.2),(-.42,4.2),(-.06,6.6),(.06,9.6),(.42,9.0),(.5,7.6)] if not down else [(-.5,1.9),(-.42,2.4),(-.06,3.4),(.06,5.4),(.42,7.2),(.5,6.2)]
    pr=[];K=36
    for i in range(K+1):
        y=-.5+i/K
        for (a,za),(b,zb) in zip(H,H[1:]):
            if a<=y<=b+1e-6: t=(y-a)/(b-a); t=t*t*(3-2*t); pr.append((y*h,za+(zb-za)*t)); break
    nx=24; v=[];f=[]
    for y,z in pr:
        for i in range(nx+1):
            u=-1+2*i/nx; edge=max(0,abs(u)-.80)/.20; q=max(0,abs(y)-(h/2-3))/3; x=u*(w/2-3*(1-math.sqrt(max(0,1-q*q)))); ze=z-1.6*edge**2.6+ .35*(u*u)*(1 if y<0 else 0)
            cy=max(0,abs(y)/(h/2)-.9)/.1; v.append((x/10,(y)/10,(ze-1.0*cy**2)/10))
    r=nx+1
    for k in range(K):
        for i in range(nx): a=k*r+i; f.append((a,a+1,a+r+1,a+r))
    rim=[i for i in range(r)]+[k*r+nx for k in range(1,K+1)]+[K*r+i for i in range(nx-1,-1,-1)]+[k*r for k in range(K-1,0,-1)]
    b0=len(v); v+=[(v[i][0],v[i][1],.0) for i in rim]; n=len(rim)
    for j in range(n): f.append((rim[(j+1)%n],rim[j],b0+j,b0+(j+1)%n))
    mesh('touche',v,f,m); shoot(name,w+28,h+28)
IV=(.80,.715,.545); AM=(.46,.085,.013)
J={'lever':lever,'tip':lambda:tip(0),'oct_up':lambda:button('oct_up',30,46,IV,0),'oct_dn':lambda:button('oct_dn',30,46,IV,1),
   'off_up':lambda:button('off_up',86,46,AM,0),'off_dn':lambda:button('off_dn',86,46,AM,1)}
if __name__=='__main__':
    for n in (sys.argv[1].split(',') if len(sys.argv)>1 else J): J[n]()
