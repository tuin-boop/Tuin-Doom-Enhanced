"""Build the standalone Attack Arena PWAD. Only geometry and Doom II thing IDs."""
import struct
from pathlib import Path
from math import atan2,pi

cast = [
    ('Shotgunner',9),('Chaingunner',65),('Spectre',58),('Lost Soul',3006),
    ('Hell Knight',69),('Baron',3003),('Revenant',66),('Mancubus',67),
    ('Arachnotron',68),('Pain Elemental',71),('Arch-vile',64),
    ('Cyberdemon',16),('Spider Mastermind',7),('Zombieman',3004),
    ('Imp',3001),('Pinky',3002),('Cacodemon',3005),('Squad',3002)
]

def pack(fmt,*v): return struct.pack('<'+fmt,*v)

def arena(gallery=False):
    xs=[-512,-448,-384,-320,-224,-192,192,224,320,384,448,512]
    ys=[-448,-384,-320,-224,-192,192,224,320,384,448]
    if gallery:
        xs=[-512,-448,-384,-320,-256,-192,-128,128,192,256,320,384,448,512]
        ys=[-448,-384,-288,-224,-160,-96,-32,32,96,160,224,288,384,448]
    nx,ny=len(xs)-1,len(ys)-1
    vertices=[(x,y) for y in ys for x in xs]
    sides=[]; lines=[]; edges={}; sectors=[]; segs=[]; leaves=[]; nodes=[]
    def sector(h,ceil,f,c,light):
        sectors.append(pack('hh8s8shhh',h,ceil,f.encode(),c.encode(),light,0,0))
    sector(0,256,'FLOOR4_8','CEIL5_2',178)
    sector(0,256,'FLAT20','CEIL5_2',196)
    sector(0,256,'FLOOR0_1','CEIL5_2',168)
    sector(8,216,'CEIL5_2','CEIL3_5',148)
    sector(0,236,'FLAT20','FLAT2',220)
    sector(40,196,'CEIL5_2','CEIL5_2',154)
    if gallery:sector(0,128,'FLAT20','CEIL5_2',210)
    def cell(x,y):
        if not (0<=x<nx and 0<=y<ny):return None
        a=min(x,nx-x-1);b=min(y,ny-y-1)
        if gallery and (x==0 or b==0):return 6
        if a==0 or b==0:return 5 if a+b<3 else 3
        if a==1 or b==1:return 4 if a+b==6 else 2
        if a==4 or b==3:return 1
        return 0
    def side(sec,other,tex):
        sides.append(pack('hh8s8s8sh',0,0,b'METAL2',b'STEP4',tex if other is None else b'-',sec))
        return len(sides)-1
    for y in range(ny):
        for x in range(nx):
            v=y*(nx+1)+x
            corners=[v,v+nx+1,v+nx+2,v+1]
            leaves.append(pack('HH',4,len(segs)))
            for i,(dx,dy) in enumerate([(-1,0),(0,1),(1,0),(0,-1)]):
                a,b=corners[i],corners[(i+1)%4]
                neighbor=cell(x+dx,y+dy)
                switch=(x==nx-1 and y==ny//2 and i==2) if gallery else (x==0 and y==4 and i==0)
                button=None
                if gallery:
                    if x==0 and i==0 and 2<=y<=10:button=y-2
                    if 2<=x<=5 and y==ny-1 and i==1:button=9+x-2
                    if 2<=x<=5 and y==0 and i==3:button=13+x-2
                tex=b'SW1EXIT' if switch else b'LITE5' if (x if dy else y) in (1,3,nx-2 if dy else ny-2) else b'STARGR2' if (x+y)%2 else b'COMPSPAN'
                if button is not None:tex=b'SW1COMP'
                s=side(cell(x,y),neighbor,tex)
                back=(b,a) in edges
                if back:
                    idx=edges[b,a];lines[idx][-1]=s
                else:
                    idx=len(lines);edges[a,b]=idx
                    lines.append([a,b,1 if neighbor is None else 4,27000+button if button is not None else 11 if switch else 0,0,s,-1])
                angle=round(atan2(vertices[b][1]-vertices[a][1],vertices[b][0]-vertices[a][0])*32768/pi)&65535
                segs.append(pack('6H',a,b,angle,idx,back,0))
    def box(x,y,X,Y):return ys[Y],ys[y],xs[x],xs[X]
    def split(x,y,X,Y):
        if X==x+1 and Y==y+1:return 32768+y*nx+x
        if X-x>=Y-y:
            mid=(x+X)//2;parts=[(mid,y,X,Y),(x,y,mid,Y)];axis=(xs[mid],ys[y],0,1)
        else:
            mid=(y+Y)//2;parts=[(x,y,X,mid),(x,mid,X,Y)];axis=(xs[x],ys[mid],1,0)
        children=[split(*p) for p in parts]
        nodes.append(pack('12h2H',*axis,*box(*parts[0]),*box(*parts[1]),*children))
        return len(nodes)-1
    split(0,0,nx,ny)
    # Tiny map. All block cells share one conservative line list.
    block=pack('4h',-576,-512,9,8)+pack('72H',*([76]*72))+pack('H',0)
    block+=pack(str(len(lines))+'H',*range(len(lines)))+pack('h',-1)
    return [('LINEDEFS',b''.join(pack('7h',*v) for v in lines)),('SIDEDEFS',b''.join(sides)),
            ('VERTEXES',b''.join(pack('hh',*v) for v in vertices)),('SEGS',b''.join(segs)),
            ('SSECTORS',b''.join(leaves)),('NODES',b''.join(nodes)),('SECTORS',b''.join(sectors)),
            ('REJECT',bytes(5)),('BLOCKMAP',block),('TUINARNA',b'')]

def build(dest):
    lumps=[];world=arena()
    rounds=[('Spawn gallery',None),*cast[1:],cast[0]]
    for i,(name,monster) in enumerate(rounds,1):
        things=[(-144,0,0,1), (156,0,180,monster),(-224,144,0,83),
                (-232,0,0,82),(-240,80,0,2049),(-240,-80,0,2049),(-224,-144,0,2006),
                (-304,-144,0,17),(-304,-80,0,17),(-304,80,0,17)]
        if monster is None:
            things=[(-332,0,180,1),*things[2:]]
        if name=='Squad':
            things.extend([(244,100,180,3001),(250,165,180,3001),(235,-128,180,65),
                           (288,20,180,9),(-120,74,0,2035)])
        lumps.extend([(f'MAP{i:02}',b''),('THINGS',b''.join(pack('5h',*t,7) for t in things)),*(arena(True) if monster is None else world)])
    body=bytearray(); directory=bytearray()
    for name,data in lumps:
        directory.extend(pack('ii8s',len(body)+12,len(data),name.encode()))
        body.extend(data)
    dest.write_bytes(pack('4sii',b'PWAD',len(lumps),12+len(body))+body+directory)
    dest.with_suffix('.txt').write_text('Attack Arena for Doom II\n\nEnable F4 > Monster AI > Adaptive Monster AI. The arena starts at maximum adaptation while enabled. MAP01 starts empty. Walk up to a portrait and press Use on its switch to spawn that monster. Turn toward the center of the arena. Use the east exit to advance from the gallery, the west exit in the other rounds, or type IDCLEV and a two-digit map number in play.\n\n'+'\n'.join(f'MAP{i:02}  {name}' for i,(name,_) in enumerate(rounds,1))+'\n')
if __name__=='__main__':build(Path(__file__).resolve().parents[2]/'test-maps'/'AttackArena.wad')
