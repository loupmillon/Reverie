import sys; from kit import *
def big(style,rot,R):
    reset(); catcher(); body=IVORY() if style=='ivory' else BLACK(); k=R/27
    P=lambda l:[(a*k,b*k) for a,b in l]
    # jupe lisse, corps cannelé légèrement conique, couronne, coupelle
    turned('jupe',P([(0.01,0),(27,0),(27,3.4),(24.6,4.6),(10,4.8)]),body,r=1.0)
    turned('corps',P([(24.2,4.4),(21.8,19),(19.2,19.6),(18.6,18.7),(0.01,18.7)]),body,20,2.8*k,5*k,18.2*k,rot,sharp=.75,r=1.1)
    if style=='global': turned('coiffe',P([(18.2,18.2),(18.2,19.6),(17.4,20.2),(0.01,20.2)]),ALU(),r=.5,seg=256)
    else: turned('coiffe',P([(18.1,18.4),(18.1,19.3),(17.2,19.9),(14,19.3),(9,18.6),(4,18.25),(0.01,18.2)]),mat('c',(.83,.75,.575),.26,coat=.6,coatr=.2,sss=.1) if style=='ivory' else mat('c',(.014,.0135,.013),.26,coat=.5,coatr=.22,bump=.1,bscale=26,rings=True),r=.6,seg=256)
def micro(rot,R=15):
    reset(); catcher(); g=mat('gomme',(.020,.019,.018),.52,bump=.15,bscale=30)
    turned('base',[(0.01,0),(15,0),(15,1.6),(13.6,2.2),(5,2.2)],g,r=.6)
    turned('corps',[(13.4,1.8),(12.3,15.5),(10.6,17.6),(8.8,18.0),(0.01,17.7)],g,36,.75,2.6,16.2,rot,sharp=1.,r=1.4)
jobs={'ivory':(12,20,110,lambda a:big('ivory',a,27)),'black':(12,20,96,lambda a:big('black',a,22.5)),'global':(12,20,88,lambda a:big('global',a,20)),'micro':(5,36,66,micro)}
if __name__=='__main__':
    names=sys.argv[1].split(','); only=int(sys.argv[2]) if len(sys.argv)>2 else None
    for n in names:
        fr,fl,sz,fn=jobs[n]
        for i in range(fr):
            if only is not None and i!=only: continue
            fn(2*math.pi/fl*i/fr); shoot(f'{n}_{i:02d}',sz,sz)
