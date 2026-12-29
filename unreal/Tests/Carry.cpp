// Run from unreal/ via Tests/Carry.sh. Both frames in stage coordinates, centimetres.
#include "../Source/Posadka35/PosadkaCarry.h"
#include "../Source/Posadka35/PosadkaKasperSeat.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <iterator>
#include <stdexcept>
namespace fs=std::filesystem;
using namespace PosadkaRig;

static void Check(bool Ok,const char* What)
{
    if (!Ok) throw std::runtime_error(What);
}
template<class Load>
static void Read(const fs::path& File,Load Apply)
{
    std::ifstream In(File,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    Check(!Bytes.empty() && Apply(Bytes.data(),Bytes.size()),File.string().c_str());
}

int main(int Argc,char** Argv)
{
    if (Argc!=3) return 2;
    const fs::path Root=Argv[1],Out=Argv[2];
    fs::create_directories(Out);
    std::ofstream Trace(Out/"camera.csv");
    Trace<<"hz,frame,time,x,y,z,aim_x,aim_y,aim_z,lens_mm,hfov_deg\n"<<std::setprecision(9);
    for (const int Hz:{30,60,120})
    {
        double Time=0;
        float Previous=0;
        for (int Frame=0;Frame<=int(PosadkaCarry::Duration*Hz);++Frame)
        {
            const auto C=PosadkaCarry::Camera(float(Time));
            Check(C.Lens>=Previous-.0001f && C.Lens<=76.001f,"camera moved backwards");
            Previous=C.Lens;
            Trace<<Hz<<','<<Frame<<','<<Time<<','<<C.Eye.X<<','<<C.Eye.Y<<','<<C.Eye.Z<<','
                 <<C.Aim.X<<','<<C.Aim.Y<<','<<C.Aim.Z<<','<<C.Lens<<','<<C.HorizontalFov()<<'\n';
            Time+=1.f/Hz;
        }
    }
    Trace.close();
    Check(Trace.good(),"camera.csv");

    PosadkaGait::Library G;
    float Bones[27*12]{};
    Check(!PosadkaCarry::Pose(G,Bones),"missing gait");
    Read(Root/"hero.gait",[&](auto P,auto N){return G.Load(P,N);});
    Check(!PosadkaCarry::Pose(G,nullptr),"null output");
    for (const bool Witness:{true,false})
    {
        Model M;
        const std::string Name=Witness ? "utug" : "kasper";
        Read(Root/(Name+".rig"),[&](auto P,auto N){return M.Load(P,N);});
        Check(PosadkaUtug::IsWitness(M)==Witness,"role");
        for (const bool Carry:{false,true})
        {
            if (Witness)
            {
                if (Carry) Check(PosadkaCarry::Pose(G,Bones),"carry");
                else G.Sample(.23f,0,0,0,0,0,2,Bones);
            }
            else if (Carry)
            {
                using namespace PosadkaKasper::Seat;
                Read(Root/"kasper_seated.pose",[&](auto P,auto N){return !Apply(M,P,N,Kind::Carry);});
                Read(Root/"kasper_carry.pose",[&](auto P,auto N)
                {
                    Check(!Apply(M,P,N),"carry as sitting");
                    Check(!Apply(M,P,N-1,Kind::Carry),"truncated pose");
                    P[N-1]^=1;
                    Check(!Apply(M,P,N,Kind::Carry),"corrupt pose");
                    P[N-1]^=1;
                    return Apply(M,P,N,Kind::Carry);
                });
                for (int I=0; I<1440; ++I)
                {
                    M.Gaze(Bones,I/120.f+.52f,2,true);
                    Check(PosadkaCarry::Look(M,Bones),"gaze range");
                }
            }
            M.Gaze(Bones,0,2,!Witness);
            if (Carry && !Witness) Check(PosadkaCarry::Look(M,Bones),"Kasper gaze");
            const auto File=Out/((Carry ? "after-" : "before-")+Name+".bin");
            std::ofstream Stream(File,std::ios::binary);
            Stream.write("WALK",4);
            size_t Faces=0;
            for (int I=0;I<LayerCount;++I)
            {
                const auto& S=M.Parts[I];
                if (I!=Glasses) Faces+=S.Index.size()/3;
                Skin(S,Witness || I==Eyes ? Bones : nullptr,0,[&](size_t,Vec P,Vec N,Vec T)
                {
                    if (!Witness)
                    {
                        P=Carry ? PosadkaCarry::Place(P,true) : P+Vec{0,75,0};
                        if (Carry)
                        {
                            N=PosadkaCarry::Place(N,false);
                            T=PosadkaCarry::Place(T,false);
                        }
                    }
                    Check(P.Valid(300) && std::abs(N.Size2()-1)<.0001f &&
                          std::abs(T.Size2()-1)<.0001f && std::abs(T.Dot(N))<.001f,"frame");
                    Stream.write(reinterpret_cast<const char*>(&P),sizeof(P));
                    Stream.write(reinterpret_cast<const char*>(&N),sizeof(N));
                });
            }
            Stream.close();
            Check(Stream.good(),"write");
            std::cout<<File.filename()<<" "<<Faces<<" visible triangles\n";
        }
    }
}
