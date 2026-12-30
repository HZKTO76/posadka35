// Внешняя сверка №22. Те же P35G, P35H, подъёмник и время камеры, что в игре.
#include "../Source/Posadka35/PosadkaWestStage.h"
#include "../Source/Posadka35/PosadkaWestDrive.h"
#include "../Source/Posadka35/PosadkaGurney.h"
#include "../Source/Posadka35/PosadkaRiverProps.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "../Source/Posadka35/PosadkaDelivery.h"
#include "WardExport.h"
#include <cstdio>
#include <cstdlib>
#include <iterator>

namespace
{
namespace W=PosadkaWest;
namespace fs=std::filesystem;
using Bones=std::array<float,27*12>;
template<class T> void Load(T& M,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Bytes.data(),Bytes.size()));
}
void Prop(const PosadkaStory::Handset::Mesh& M,const fs::path& File)
{
    std::ofstream Out(File,std::ios::binary);
    Out.exceptions(std::ios::badbit | std::ios::failbit);
    const std::uint32_t Header[]{0x4d353350,1,1,1,std::uint32_t(M.Vertices.size()),std::uint32_t(M.Indices.size())};
    static_assert(sizeof(M.Vertices[0])==36);
    Out.write(reinterpret_cast<const char*>(Header),sizeof(Header));
    Out.write(reinterpret_cast<const char*>(M.Vertices.data()),M.Vertices.size()*sizeof(M.Vertices[0]));
    Out.write(reinterpret_cast<const char*>(M.Indices.data()),M.Indices.size()*sizeof(M.Indices[0]));
}

struct Cast
{
    PosadkaRig::Model Writer,Pilot;
    PosadkaGait::Library Gait;
    Cast(const fs::path& Data,const fs::path& Friend)
    {
        Load(Gait,Data/"runtime/hero.gait");
        Load(Writer,Data/"runtime/hero.rig");
        Load(Pilot,Friend/"runtime/utug.rig");
        assert(!PosadkaUtug::IsWitness(Writer) && PosadkaPortrait::Fit(Writer) && PosadkaScalp::Fit(Writer));
        assert(PosadkaOral::Fit(Writer,false) && PosadkaUtug::IsWitness(Pilot) && PosadkaOral::Fit(Pilot,true));
    }
    void Place(const W::Escape& V,bool Driver,const fs::path& Folder) const
    {
        Bones B{};
        auto Cue=W::Face(V,Driver);
        float Blink=0.f;
        const bool Stand=Driver && V.LoadTime()<1.14;
        if (Stand)
        {
            PosadkaWard::Rescue R;
            R.T=V.Time;
            Cue=PosadkaWard::Look(R);
            Blink=PosadkaWard::Push(R,Gait,Pilot,B.data());
        }
        else if (Driver)
        {
            auto Layer=PosadkaDuoPose::State{}.Frame(W::Timecode(V),true,true);
            PosadkaFace::SeatEyes(Layer,Cue,true,W::Timecode(V));
            Layer.Gaze(Pilot,B.data(),float(V.Turn));
            Gait.Sample(W::Timecode(V),0,0,0,0,0,float(V.Turn),B.data(),&Layer.Posture);
            Blink=Layer.Closed;
        }
        else Blink=W::Patient(V,Gait,Writer,B.data(),Cue);
        const float Closed=Cue.Lids(Blink);
        for (float F:B) assert(std::isfinite(F));
        assert(Closed>=0.f && Closed<=1.0001f && Cue.Smile==0.f);
        if (!Folder.empty()) WardSkin(Folder/(Driver ? "utug.bin":"hero.bin"),Driver ? Pilot:Writer,B,Cue,Closed,Driver,Stand);
    }
};

void Frame(const W::Escape& V)
{
    const auto C=W::Shot(V);
    const auto B=W::Cot(V),S=W::Case(V);
    std::printf("%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n",
        C.Eye.X,C.Eye.Y,C.Eye.Z,C.Look.X,C.Look.Y,C.Look.Z,C.Fov,V.LoadTime(),V.Door(),B.X,B.Z,
        W::Dock(V),W::Fold(V),W::Lower(V),S.X,S.Y,S.Z,V.LeftLight(),V.RightLight(),V.At,V.Turn);
}
}
int main(int argc,char** argv)
{
    if (argc!=3 && argc!=5) return 2;
    Cast Actors(argv[1],argv[2]);
    W::Escape V;
    V.Begin(false,true,W::Path().Length());
    if (argc==5)
    {
        const fs::path Out=argv[3];
        const double T=std::atof(argv[4]);
        if (T<0.)
        {
            Prop(PosadkaBeat::Gurney(false),Out/"bed.p35");
            Prop(PosadkaRiver::Props::Satchel(),Out/"satchel.p35");
            return 0;
        }
        if (T<11.)
        {
            for (int I=0;I<std::lround(T*120);++I)
            {
                if (I==184) V.PressBelt();
                if (I==960 || I==1200) V.Honk();
                W::Path().Step(V,{true,false,0},1./120.);
            }
        }
        else if (T<14.) {V.Now=W::Stage::Question;V.Time=T-11.;}
        else {V.Now=W::Stage::Reply;V.Pick=3;V.Time=T-14.;}
        Actors.Place(V,false,Out);
        if (V.LoadTime()<1.14 || V.LoadTime()>=5.5) Actors.Place(V,true,Out);
        Frame(V);
        return 0;
    }
    std::puts("eye_x,eye_y,eye_z,aim_x,aim_y,aim_z,fov,time,door,cot_x,cot_z,ramp_x,ramp_scale,ramp_z,bag_x,bag_y,bag_z,left,right,distance,steer");
    int Frames=0;
    for (int Hz:{30,60,120})
    {
        V.Begin(false,true,W::Path().Length());
        for (int I=0;I<7*Hz;++I)
        {
            Actors.Place(V,false,{});
            Actors.Place(V,true,{});
            ++Frames;
            const auto B=W::Cot(V);
            if (V.Slide()>0.) assert(V.Hoist()==1.);
            if (V.Slide()<1.) assert(W::Pack(V)==0.);
            if (V.Slide()>0. && V.Slide()<1.) assert(V.Door()>99.9 && B.Z==62.);
            if (W::Pack(V)>0.) assert(W::Lower(V)==54.);
            if (Hz==60 && I%5==0) Frame(V);
            W::Path().Step(V,{},1./Hz);
        }
        assert(V.Running() && V.Door()==0. && W::Cot(V).X==-93.5);
        for (int Pick:{0,1,2,3})
        {
            V.Now=Pick ? W::Stage::Reply:W::Stage::Question;
            V.Pick=Pick;
            double PilotMouth=0.,PatientMouth=0.;
            for (int I=0;I<Hz*4;++I)
            {
                V.Time=double(I)/Hz;
                Actors.Place(V,false,{});
                Actors.Place(V,true,{});
                const auto A=W::Face(V,true),B=W::Face(V,false);
                assert(!A.Jaw || !B.Jaw);
                PilotMouth+=A.Jaw;PatientMouth+=B.Jaw;
                ++Frames;
            }
            assert(PatientMouth>0. && (Pick ? PilotMouth>0.:PilotMouth==0.));
        }
    }
    std::fprintf(stderr,"WestStage: %d paired frames, loading + question + three answers on P35H at 30/60/120 Hz\n",Frames);
}
