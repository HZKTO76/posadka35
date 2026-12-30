// Standalone P35H exporter and foot-plant checks. Run Tests/CarryWalk.sh.
#include "../Source/Posadka35/PosadkaCarryStep.h"
#include "../Source/Posadka35/PosadkaCarryCamera.h"
#include "../Source/Posadka35/PosadkaKasperSeat.h"
#include "../Source/Posadka35/PosadkaKasperBlink.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "../Source/Posadka35/PosadkaKrosCue.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <iterator>
#include <limits>
#include <stdexcept>

namespace fs=std::filesystem;
using namespace PosadkaRig;
using namespace PosadkaCarry;
using Skeleton=std::array<float,27*12>;
static void Check(bool Ok,const std::string& What)
{
    if (!Ok) throw std::runtime_error(What);
}
template<class Load>
static void Read(const fs::path& File,Load LoadBytes)
{
    std::ifstream In(File,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    Check(!Data.empty() && LoadBytes(Data.data(),Data.size()),File.string());
}
static void Print(std::ostream& Stream,Vec V)
{
    Stream<<','<<V.X<<','<<V.Y<<','<<V.Z;
}

struct Pair
{
    Model U,K;
    Skeleton Rest{};
    std::array<std::vector<size_t>,2> Soles;
    explicit Pair(const fs::path& Root)
    {
        PosadkaGait::Library Gait;
        Read(Root/"hero.gait",[&](auto P,auto N){return Gait.Load(P,N);});
        Read(Root/"utug.rig",[&](auto P,auto N){return U.Load(P,N) && PosadkaUtug::IsWitness(U);});
        Read(Root/"kasper.rig",[&](auto P,auto N){return K.Load(P,N);});
        Read(Root/"kasper_carry.pose",[&](auto P,auto N)
        {
            return PosadkaKasper::Seat::Apply(K,P,N,PosadkaKasper::Seat::Kind::Carry);
        });
        Check(Pose(Gait,Rest.data()),"witness");
        const auto& V=U.Parts[Body].Rest;
        for (size_t I=0;I<V.size();++I)
            if (V[I].P.Y<.025f && V[I].Color[0]==102) Soles[V[I].P.X<0].push_back(I);
        for (const auto& S:Soles) Check(S.size()>100,"shoe topology");
    }

    void Capture(const fs::path& Prefix,float Time,bool Before=false) const
    {
        const auto Move=At(Before ? WalkEnd : Time);
        for (const bool Witness:{true,false})
        {
            const auto& Mesh=Witness ? U : K;
            const float T=Before ? 0.f : Time+(!Witness && Time>0 ? .52f : 0.f);
            Skeleton Bones=Rest;
            if (!Before && Witness) Check(Move.Apply(Bones.data()),"reach at "+std::to_string(Time));
            Mesh.Gaze(Bones.data(),T,2,!Witness);
            if (!Witness) Check(Look(K,Bones.data()),"look");
            const float Closed=Witness ? Blink(T) : PosadkaKasper::Blink(T);
            std::ofstream File(Prefix.string()+(Witness ? "-utug.bin" : "-kasper.bin"),std::ios::binary);
            File.write("WALK",4);
            for (int I=0;I<LayerCount;++I)
            {
                Skin(Mesh.Parts[I],Witness || I==Eyes ? Bones.data() : nullptr,Closed,[&](size_t,Vec P,Vec N,Vec Tn)
                {
                    if (!Witness)
                    {
                        P=Place(P,true);
                        N=Place(N,false);
                        Tn=Place(Tn,false);
                    }
                    if (!Before)
                    {
                        P=Move.World(P,true);
                        N=Move.World(N,false);
                        Tn=Move.World(Tn,false);
                    }
                    Check(P.Valid(300) && std::abs(N.Size2()-1)<.0001f && std::abs(Tn.Size2()-1)<.0001f &&
                          std::abs(Tn.Dot(N))<.001f,"invalid tangent basis");
                    File.write(reinterpret_cast<const char*>(&P),sizeof(P));
                    File.write(reinterpret_cast<const char*>(&N),sizeof(N));
                });
            }
            File.close();
            Check(File.good(),"capture write");
        }
    }
};

static float Length(Vec V) { return std::sqrt(V.Size2()); }
static void Sample(const Pair& Cast,int Hz,int Frame,float Time,std::ostream& Trace,std::ostream& Feet,
                   std::ostream& BodyPositions)
{
    const auto C=WalkingCamera(Time);
    const auto Move=At(Time);
    Trace<<Hz<<','<<Frame<<','<<Time;
    Print(Trace,C.Eye);
    Print(Trace,C.Aim);
    Trace<<','<<C.Lens<<','<<C.HorizontalFov();
    for (Vec P:{Move.Root,Move.Degrees,Move.Ankles[0],Move.Ankles[1]}) Print(Trace,P);
    Trace<<'\n';
    if (Frame>int(WalkEnd*Hz)) return;
    Skeleton Bones=Cast.Rest;
    Check(Move.Apply(Bones.data()),"reach at "+std::to_string(Time));
    if (Hz==120)
    {
        Skin(Cast.U.Parts[Body],Bones.data(),0,[&](size_t,Vec Position,Vec,Vec)
        {
            const Vec World=Move.World(Position,true);
            BodyPositions.write(reinterpret_cast<const char*>(&World),sizeof(World));
        });
    }
    Feet<<Hz<<','<<Frame<<','<<Time;
    for (int Side=0;Side<2;++Side)
    {
        const int J=13+4*Side;
        const auto Joint=[&](int Offset,float Height)
        {
            const Vec V=Step::Bind({0,Side ? 9.5f : -9.5f,Height});
            return Move.World(Step::Read(Bones.data(),J+Offset).Point(V).UE(100),true);
        };
        const auto Hip=Joint(0,94),Knee=Joint(1,50),Ankle=Joint(2,8);
        Check(std::abs(Length(Knee+Hip*(-1))-44)<.001f && std::abs(Length(Ankle+Knee*(-1))-42)<.001f,
              "leg length");
        Check(Length(Ankle+Move.Ankles[Side]*(-1))<.001f,"ankle position");
        float Low=999,Slip=0;
        for (const size_t I:Cast.Soles[Side])
        {
            const auto& V=Cast.U.Parts[Body].Rest[I];
            const Vec Now=Move.World(Bone(Bones.data(),V).Point(V.P).UE(100),true);
            const Vec Final=Bone(Cast.Rest.data(),V).Point(V.P).UE(100);
            Low=std::min(Low,Now.Z*10);
            const Vec Delta=Now+Final*(-1)+Step::End[Side]+Move.Ankles[Side]*(-1);
            Slip=std::max(Slip,Length(Delta)*10);
        }
        Feet<<','<<Low<<','<<Slip;
        Print(Feet,Knee);
    }
    Feet<<'\n';
}

int main(int Argc,char** Argv)
{
    const bool Clip=Argc==4 && std::string(Argv[3])=="--frames";
    const bool Cue=Argc==4 && std::string(Argv[3])=="--cue";
    if (Argc!=3 && !Clip && !Cue) return 2;
    Pair Cast(Argv[1]);
    if (Cue)
    {
        // Same wall time, different foot placement. These two frames precede
        // the facial response. Compare from a single fixed full-body camera.
        fs::create_directories(Argv[2]);
        LockSoles(Cast.U.Parts[Body],Cast.Rest.data());
        FitSuit(Cast.U.Parts[Body]);
        for (bool Hit:{true,false})
        {
            PosadkaStory::KrosCue Beat;
            Beat.Reset(PosadkaStory::Hero::Utyug);
            for (int I=0;I<240;++I) Beat.Advance(1./60.,Hit && I==96);
            Check((Beat.Result()==PosadkaStory::Outcome::Success)==Hit,"QTE state");
            const char* Key=Hit ? "hit":"miss";
            Cast.Capture(fs::path(Argv[2])/Key,float(Beat.Actors()));
            std::cout<<Key<<','<<Beat.Time<<','<<Beat.Actors()<<','<<std::quoted(Beat.Line())<<'\n';
        }
        return 0;
    }
    auto Invalid=At(0.f);
    Invalid.Ankles[0].X=200;
    auto Bones=Cast.Rest;
    Check(!Invalid.Apply(Bones.data()) && !At(0.f).Apply(nullptr),"invalid leg target");
    Check(At(-1.f).Root.X==At(0.f).Root.X && At(99.f).Root.X==At(WalkEnd).Root.X &&
          At(std::numeric_limits<float>::quiet_NaN()).Root.X==At(0.f).Root.X,"clip bounds");
    const fs::path Out=Argv[2],Stills=Out/"stills";
    fs::create_directories(Stills);
    Cast.Capture(Stills/"000",0,true);
    LockSoles(Cast.U.Parts[Body],Cast.Rest.data());
    FitSuit(Cast.U.Parts[Body]);
    std::ofstream Trace(Out/"walk.csv"),Feet(Out/"feet.csv");
    std::ofstream BodyPositions(Out/"body120.bin",std::ios::binary);
    Trace<<"hz,frame,time,x,y,z,aim_x,aim_y,aim_z,lens_mm,hfov_deg,rx,ry,rz,roll,pitch,yaw,lx,ly,lz,dx,dy,dz\n"
         <<std::setprecision(9);
    Feet<<"hz,frame,time,left_min_mm,left_drift_mm,left_knee_x,left_knee_y,left_knee_z,"
          "right_min_mm,right_drift_mm,right_knee_x,right_knee_y,right_knee_z\n"<<std::setprecision(9);
    for (const int Hz:{30,60,120})
    {
        double T=0;
        for (int Frame=0;Frame<=int(Duration*Hz);++Frame)
        {
            Sample(Cast,Hz,Frame,float(T),Trace,Feet,BodyPositions);
            T+=1.f/Hz;
        }
    }
    Trace.close();
    Feet.close();
    BodyPositions.close();
    Check(Trace.good() && Feet.good() && BodyPositions.good(),"telemetry");
    std::ofstream Times(Stills/"times.csv");
    Times<<"id,time\n000,0\n";
    int Id=1;
    for (float T:{0.f,1.25f,1.925f,2.55f,3.275f,WalkEnd})
    {
        const auto Key="00"+std::to_string(Id++);
        Cast.Capture(Stills/Key,T);
        Times<<Key<<','<<T<<'\n';
    }
    Times.close();
    Check(Times.good(),"times");
    if (Clip)
    {
        fs::create_directories(Out/"frames");
        for (int Frame=0;Frame<=int(24*WalkEnd);++Frame)
            Cast.Capture(Out/"frames"/std::to_string(1000+Frame).substr(1),Frame/24.f);
    }
    std::cout<<"Sole vertices "<<Cast.Soles[0].size()<<' '<<Cast.Soles[1].size()<<", 7 captures\n";
}
