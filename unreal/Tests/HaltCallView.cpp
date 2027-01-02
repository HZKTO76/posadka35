// №79. Та же посадка, что у стенда StationDriver. Поза CAR1 включает
// очки Царёва. Кадр без звонка снят в тот же момент основного цикла.
#define P35_PASSENGER_FRAME_LIBRARY
#include "PassengerFrame.cpp"
#include "PosadkaHaltCall.h"

int main(int argc,char** argv)
{
    if (argc!=7) return 2;
    const bool U=std::string_view(argv[4])=="utug";
    const bool After=std::string_view(argv[5])=="after";
    const int Tick=std::stoi(argv[6]);
    if ((!U && std::string_view(argv[4])!="hero") || (!After && std::string_view(argv[5])!="before") ||
        Tick<0 || Tick>=270) return 2;
    PosadkaGait::Library Gait;
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Model Rig;
    Load(Rig,fs::path(argv[1+int(U)])/"runtime"/(U ? "utug.rig":"hero.rig"));
    if (PosadkaUtug::IsWitness(Rig)!=U || !PosadkaOral::Fit(Rig,U)) return 3;
    PosadkaStory::Campaign Story;
    Story.Lead=U ? PosadkaStory::Hero::Tsarev:PosadkaStory::Hero::Utyug;
    PosadkaHalt::SpeakerCall Call;
    if (After) Call.Start(U);
    for (int I=0;I<Tick;++I) Call.Step(1./120.,true);
    PosadkaFace::Cue Face;
    Call.React(Face);
    Save(argv[3],Gait,Rig,nullptr,Tick/120.f,Story,&Face,true);
    return 0;
}
