"""From unreal/ via PYTHONPATH=Tests. Build a TyreOnset harness against local P35M road triangles.
Clipping rectangle and input/output coordinates are in the site's heading frame and cm.
WorldStatic covers only road material 63 and unpaved road 75. No Chaos, traffic or barriers.
"""
import argparse
import csv
import json
import os
from pathlib import Path
import subprocess
os.environ["OPENBLAS_NUM_THREADS"] = os.environ["OMP_NUM_THREADS"] = "1"
import numpy as np
import TyreOnset
from unittest.mock import patch
from RoadGrade import SITES, SURFACE, DATA, sections

HERE=Path(__file__).resolve().parent
WORLD=r"""
#include <fstream>
struct Face
{
    FVector A,B,C,N;
    int Site,Mesh,Section,FaceId;
};
struct World
{
    static inline std::vector<Face> All;
    static inline bool Penetrating=false;
    static inline int Calls=0;
    int Site=0;
    static void Load(const char* Path)
    {
        std::ifstream Input(Path);
        Face F{};
        while (Input >> F.Site >> F.Mesh >> F.Section >> F.FaceId >>
            F.A.X >> F.A.Y >> F.A.Z >> F.B.X >> F.B.Y >> F.B.Z >> F.C.X >> F.C.Y >> F.C.Z)
        {
            const auto N=FVector::CrossProduct(F.B-F.A,F.C-F.A);
            if (std::abs(N.Z)<1.e-10) continue;
            F.N=N*((N.Z<0. ? -1. : 1.)/std::sqrt(N.SizeSquared()));
            All.push_back(F);
        }
        if (All.empty()) throw std::runtime_error("no P35M faces");
    }
    bool LineTraceSingleByObjectType(FHitResult& Hit,FVector A,FVector B,
        const FCollisionObjectQueryParams&,const FCollisionQueryParams&)const
    {
        ++Calls;
        double Earliest=2.;
        const auto V=B-A;
        bool Found=false;
        for (std::size_t K=0;K<All.size();++K)
        {
            const Face& F=All[K];
            if (F.Site!=Site) continue;
            const double Den=FVector::DotProduct(V,F.N);
            if (Den>=-1.e-9) continue;
            const double T=FVector::DotProduct(F.A-A,F.N)/Den;
            if (T<0. || T>1. || T>=Earliest) continue;
            const auto P=A+V*T;
            const auto X=F.B-F.A,Y=F.C-F.A,Z=P-F.A;
            const double D=X.X*Y.Y-X.Y*Y.X;
            const double U=(Z.X*Y.Y-Z.Y*Y.X)/D;
            const double W=(X.X*Z.Y-X.Y*Z.X)/D;
            if (U< -1.e-7 || W< -1.e-7 || U+W>1.+1.e-7) continue;
            Found=true;
            Earliest=T;
            Hit.ImpactNormal=F.N;
            Hit.ImpactPoint=P;
            Hit.FaceIndex=int(K);
            Hit.bStartPenetrating=Penetrating;
        }
        return Found;
    }
    FHitResult Probe(FVector Center)const
    {
        FHitResult H;
        if (!LineTraceSingleByObjectType(H,Center+FVector{0,0,100.},Center-FVector{0,0,100.},
                FCollisionObjectQueryParams(0),FCollisionQueryParams(0,true,nullptr)))
            throw std::runtime_error("ray outside the exported road");
        return H;
    }
};
"""
INIT=r"""
    Car.Map.Site=Site;
    FVector Pos{-550.,0.,0.};
    PosadkaDrive::Contact WheelsAtStart[4];
    for (int J=0;J<4;++J)
    {
        auto& C=WheelsAtStart[J];
        const auto Base=Car.WheelBase(J);
        C.X=Base.X*.01; C.Y=Base.Y*.01;
        C.Height=Car.Map.Probe(Pos+Base).ImpactPoint.Z*.01; C.Hit=true;
        // Rig seeded LastRoad=0 on flat ground. Rebase the sample before driving.
        Car.Arches.Wheel[J].WasDown=false;
        Car.Arches.RoadHit(D,J,C.Height,true,Car.Spin[J]);
    }
    if (D.Tyres.Mask!=(1u<<I)) throw std::runtime_error("unexpected second strike at start");
    const PosadkaDrive::Road Start(WheelsAtStart,0.,0.);
    D.Pitch=Start.Pitch; D.Roll=Start.Roll;
    Pos.Z=100.*Start.Height;
    D.Vz=D.Vx*std::tan(Start.Pitch);
"""
END=r"""
        const auto Fresh=Car.Map.Probe(P.Location);
        const FVector N=Fresh.ImpactNormal;
        const auto Raw=P.Rotation.UnrotateVector(N)*P.Scale;
        const double H=FVector::DotProduct(P.Location-Fresh.ImpactPoint,N);
        const auto Travel=FVector{Pos.X-Old.X,Pos.Y-Old.Y,0.};
        const double Delta=-FVector::DotProduct(Travel,N);
        const double Along=FVector::DotProduct(Body.GetUpVector(),N);
        const bool Active=V[4]>0.;
        if (!Active || (std::abs(V[4]-Goal)>1.e-6 || std::abs(V[0]-Raw.X)>1.e-6 ||
            std::abs(V[1]-Raw.Y)>1.e-6 || std::abs(V[2]-Raw.Z)>1.e-6 || std::abs(V[3]-H)>3.e-6))
            throw std::runtime_error("contact mismatch");
        const Face& FaceAt=World::All[Fresh.FaceIndex];
        const double Reach=PosadkaTyres::RimPlane::AlongNormal(T,Id,I,
            (Body*Car.HubAngle(I)).UnrotateVector(N),Car.Spin[I]);
        std::cout<<Site<<','<<Id<<','<<Side<<','<<Wet<<','<<Camber<<','<<Step+1<<','<<Partial<<','
            <<T.Belt[I].Wear<<','<<H<<','<<PosadkaTyres::MaterialDrop(T,I)<<','<<T.Flange(I)<<','
            <<P.Scale.Y<<','<<P.Scale.X<<','<<Up.X<<','<<Up.Y<<','<<Up.Z<<','
            <<T.Air[I]<<','<<B.Loss()<<','<<B.Shift<<','<<B.Angle<<','<<B.Arc<<','<<V[4]<<','
            <<C.Tear<<','<<Speed<<','<<Raw.X<<','<<Raw.Y<<','<<Raw.Z<<','<<Delta<<','<<Along<<','
            <<Reach<<','<<D.Pitch<<','<<D.Roll<<','<<-100.*N.X/N.Z<<','<<-100.*N.Y/N.Z<<','
            <<P.Location.X<<','<<P.Location.Y<<','<<P.Location.Z<<','<<FaceAt.Mesh<<','<<FaceAt.Section<<','
            <<FaceAt.FaceId<<','<<Car.ContactPatch[I]<<','<<Car.RimFloor[I].PlaneDot(Fresh.ImpactPoint)<<','
            <<FVector::DotProduct(Car.RimFloor[I],N)<<','<<Goal<<','<<Car.SupportDrop[I]<<'\n';
        // Force a skipped visual hit, then confirm on the same pose.
        const auto Saved=Surface.CPD;
        Car.SetTornContact(I,false);
        if (Surface.CPD[4]!=0.f) throw std::runtime_error("stale weight");
        Car.SetTornContact(I,true);
        if (Surface.CPD!=Saved) throw std::runtime_error("recontact drift");
    }
}

int main(int Argc,char** Argv)
{
    if (Argc!=2) return 1;
    World::Load(Argv[1]);
    std::cout<<std::setprecision(15);
    std::cout<<"road,id,side,wet,camber,tick,partial,wear,height,drop,flange,width,scale,ux,uy,uz,air,loss,shift,angle,arc,weight,tear,speed,nx,ny,nz,delta,along,reach,pitch,roll,grade,cross,x,y,z,mesh,section,face,patch,plane_error,normal_dot,goal,support\n";
    for (const int Site: {52,122,8,38,281,208})
    for (const int Id: {3,17}) for (int Side:{-1,1}) for (int Wet:{0,1}) for (int Camber:{0,10,20})
    for (bool Part:{true,false}) for(int Hz:{120,60,30}) Capture(Id,Side,Wet,Camber,Hz,Part,Site);
}
"""


def source(path):
    return_input=Path.read_text
    def read_text(p,*a,**kw):
        return return_input(path if p==Path("Source/Posadka35/PosadkaCar.cpp") else p,*a,**kw)
    with patch.object(Path,"read_text",read_text):
        s=TyreOnset.source()
    s=s[:s.index('struct World\n')]+WORLD+s[s.index('FVector operator*(FVector A,FVector B)'):]
    s=s.replace('int Hz,bool Partial)', 'int Hz,bool Partial,int Site)')
    s=s.replace('    FVector Pos{};\n    for (int Step=0;Step<264;++Step)',INIT+'\n    for (int Step=0;Step<60;++Step)')
    s=s.replace('        Car.Step(Pos,Input);','        const auto Old=Pos;\n        Car.Step(Pos,Input);')
    s=s.replace('!Car.ContactPatch[I] || T.Overturned', 'T.Overturned')
    s=s[:s.index('        if (std::abs(V[4]-Goal)')]+END
    return s


def build(path, body):
    path.write_text(body,encoding="utf8")
    subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-O2','-Wall','-Wextra','-Wshadow','-Werror','-pedantic',
                    '-ITests','-ISource/Posadka35','-ISource/PosadkaBake/Private',str(path),'-o',str(path.with_suffix(''))],check=True)


def roads(folder):
    world=json.loads((DATA/'runtime/world.json').read_text())
    refs=list(csv.DictReader(Path('Docs/Handoff/HeelGrade/Sites.csv').open()))
    with (folder/'roads.txt').open('w') as target:
        for site,ref in zip(SITES,refs,strict=True):
            idx=site[0]
            assert int(ref['road'])==idx
            origin=np.array([float(ref[k]) for k in ('x_cm','y_cm','ground_z_cm')])
            yaw=np.radians(float(ref['yaw_deg']))
            c,s=np.cos(yaw),np.sin(yaw)
            rotate=np.array([[c,-s,0],[s,c,0],[0,0,1]])
            total=0
            for tile in world['tiles']:
                if not tile['mesh'] or np.max(abs(origin[:2]-np.array(tile['center'])[:2]))>25000.:
                    continue
                for section,mat,v,f in sections(tile):
                    if mat not in SURFACE or not f:continue
                    points=(np.array(v)*100.-origin)@rotate
                    xyz=points[np.array(f)]
                    lim=np.array([1300.,300.])
                    hits=(xyz[:,:,:2].min(1)<=lim).all(1)&(xyz[:,:,:2].max(1)>=-lim).all(1)
                    for face in np.flatnonzero(hits):
                        print(idx,int(tile["mesh"].split('_')[1]),section,face,*xyz[face].ravel(),file=target)
                        total+=1
            if not total:raise ValueError(site)
            print(idx,ref['street'],total)


def guard(folder, candidate):
    tests=(HERE/'BankGuard.inl').read_text(encoding='utf-8').replace('// GROUND',INIT)
    src=candidate[:candidate.index('static void Capture(')] + tests
    build(folder/'Guard.cpp',src)
    with (folder/'guard.csv').open('w') as stream:
        subprocess.run([str(folder/'Guard')],stdout=stream,check=True)
    with (folder/'guard.csv').open() as fp:
        rows=list(csv.DictReader(fp))
    at={}
    for row in rows:
        hz=int(row.pop('hz'))
        key=tuple(row[k] for k in ('id','side','wet','grade','cross','tick'))
        if hz==120:
            at[key]=row
        elif row!=at[key]:
            raise ValueError(('airborne replay',hz,row,at[key]))
    if len(rows)!=24*(56+28+14):
        raise ValueError('missing guard cases')
    print('72 release/landing cycles,',len(rows),'poses at 120/60/30,',
          sum(float(r['support'])<0. for r in rows),'without suspension load,',
          sum(float(r['support'])<0. and float(r['weight'])>0. for r in rows),'early visual contacts')


def capture(folder, exe, filename, body):
    build(folder/(exe+'.cpp'),body)
    data=subprocess.check_output([str(folder/exe),str(folder/'roads.txt')],text=True)
    header,*frames=data.splitlines()
    size=60+30+15
    if len(frames)!=size*288:
        raise ValueError('missing road runs')
    with (folder/filename).open('w') as stream:
        print(header,file=stream)
        for start in range(0,len(frames),size):
            block=frames[start:start+size]
            if block[1:60:2]!=block[60:90] or block[3:60:4]!=block[90:]:
                raise ValueError(('road replay changed with frame rate',block[0]))
            print(*block[:60],sep='\n',file=stream)


def compare(folder):
    def read(name):
        with (folder/name).open() as stream:
            return list(csv.DictReader(stream))
    before,after=read("poses.csv"),read("fixed.csv")
    view={"height","x","y","z","plane_error"}
    for a,b in zip(before,after,strict=True):
        if any(a[k]!=b[k] for k in a.keys()-view):
            raise ValueError(('physics changed',a,b))
    with (folder/'rim.csv').open('w') as stream:
        out=csv.writer(stream,lineterminator='\n')
        out.writerow(('state','count','loss','low_mm','below_1e-6_mm','below_0.1_mm'))
        for state,rows in (('base',before),('fixed',after)):
            gap=np.array([10.*(float(r['height'])-float(r['reach'])) for r in rows])
            loss=sum(float(r['weight'])<=0. for r in rows)
            if not np.isfinite(gap).all() or loss or (state=='fixed' and gap.min() < -1.e-6):
                raise ValueError(('invalid contact',state,loss,gap.min()))
            result=(state,len(rows),loss,gap.min(),int(sum(gap<-1.e-6)),int(sum(gap<-.1)))
            out.writerow(result)
            print(*result)


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root',type=Path)
    cli.add_argument('--before',required=True,type=Path,help='old PosadkaCar.cpp')
    cli.add_argument('--after',type=Path,default=Path('Source/Posadka35/PosadkaCar.cpp'))
    args=cli.parse_args()
    folder=args.root.resolve()
    folder.mkdir(parents=True,exist_ok=True)
    body=source(args.after)
    guard(folder,body)
    roads(folder)
    capture(folder,'Bank','poses.csv',source(args.before))
    capture(folder,'Fixed','fixed.csv',body)
    compare(folder)


if __name__=='__main__':
    main()
