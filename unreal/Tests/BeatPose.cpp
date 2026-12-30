// Сетки и штрихи мимики из рабочего рига P35H. Экспорт обеих поз необязателен.
#define P35_PASSENGER_FRAME_LIBRARY
#include "PassengerFrame.cpp"
#include "../Source/Posadka35/PosadkaBeatPose.h"
#include <cassert>
int main(int argc,char** argv)
{
    if (argc!=4 && argc!=5) return 2;
    const fs::path Dir(argv[3]);
    fs::create_directories(Dir);
    PosadkaGait::Library Library;
    Load(Library,fs::path(argv[1])/"runtime/hero.gait");
    std::ofstream Report(Dir/"beat-face.csv");
    Report<<"hz,driver,line,mix,answered,frames,jaw_max,squint_max,yaw_max\n";
    using namespace PosadkaBeat;
    int Frames=0;
    for (bool Driver:{false,true})
    {
        Model Rig;
        const std::string Name=Driver ? "utug":"hero";
        Load(Rig,fs::path(argv[1+int(Driver)])/"runtime"/(Name+".rig"));
        assert(PosadkaUtug::IsWitness(Rig)==Driver);
        if (!Driver) assert(PosadkaPortrait::Fit(Rig) && PosadkaScalp::Fit(Rig));
        assert(PosadkaOral::Fit(Rig,Driver));
        Drive Ride;
        assert(Expression(Ride,Driver,0)==PosadkaFace::Cue{});
        Ride.Taken=true;
        for (int Hz:{30,60,120}) for (int L=0;L<3;++L) for (int Mix=0;Mix<4;++Mix)
        for (bool Answered:{false,true})
        {
            Ride.Line=L;
            float Jaw=0,Squint=0,Yaw=0;
            for (int I=0;I<52*Hz/10;++I)
            {
                Ride.T=double(I)/Hz;
                Ride.Hit=Answered && I>=3*Hz;
                Ride.At=Ride.Hit ? 3.:-1.;
                const auto Face=Expression(Ride,Driver,Mix);
                assert(Face.Smile==0.f && Face.Tension>=0 && Face.Tension<=1 && Face.Lids(1)==1);
                assert(Face.Squint>=0 && Face.Squint<.6f && std::abs(Face.Glance)<.1f);
                if (Driver ? Ride.T<3.:Ride.T>2.3) assert(Face.Jaw==0);
                const float Time=float(18.+Ride.T);
                const auto Frame=Hands(Ride,Time);
                float Joints[27*12]{};
                auto Layer=PosadkaDuoPose::State{}.Frame(Time,Driver,true);
                if (!Driver) PosadkaPassenger::Focus(Frame,Layer);
                PosadkaFace::SeatEyes(Layer,Face,Driver,Time);
                Layer.Gaze(Rig,Joints,0.f);
                Library.Sample(Time,0,0,0,0,0,0,Joints,&Layer.Posture);
                if (!Driver) PosadkaPassenger::Pose(Frame,Joints);
                for (float X:Joints) assert(std::isfinite(X));
                Jaw=std::max(Jaw,Face.Jaw); Squint=std::max(Squint,Face.Squint);
                if (!Driver) Yaw=std::max(Yaw,std::abs(Frame.HeadYaw));
                ++Frames;
            }
            assert(Jaw>0 && (Driver || Yaw>22));
            Report<<Hz<<','<<Driver<<','<<L<<','<<Mix<<','<<Answered<<','<<52*Hz/10<<','<<Jaw<<','<<Squint<<','<<Yaw<<'\n';
        }
        if (argc==5)
        {
            Ride.Line=1;Ride.T=1.23;Ride.Hit=false;Ride.At=-1.;
            constexpr float Time=19.23f;
            const auto F=Hands(Ride,Time);
            const auto Line=Expression(Ride,Driver,1);
            PosadkaStory::Campaign C;
            C.Lead=Driver ? PosadkaStory::Hero::Tsarev:PosadkaStory::Hero::Utyug;
            Save(Dir/(Name+".bin"),Library,Rig,Driver ? nullptr:&F,Time,C,&Line);
            if (!Driver)
                std::ofstream(Dir/"phone.csv")<<"x,y,z,pitch,yaw,roll\n"<<F.X<<','<<F.Y<<','<<F.Z<<','<<F.Pitch<<','<<F.Yaw<<','<<F.Roll<<'\n';
        }
    }
    std::cout<<"Beat face: "<<Frames<<" poses with both rigs OK\n";
}
