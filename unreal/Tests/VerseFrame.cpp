// c++ -std=c++20 -O2 Tests/VerseFrame.cpp -o VerseFrame
// VerseFrame DATA OUT SECONDS [after]   or   VerseFrame --scan
// Reuse the same skinned export for the 2114 driver as in PassengerFrame.
#define P35_PASSENGER_FRAME_LIBRARY
#include "PassengerFrame.cpp"
#undef P35_PASSENGER_FRAME_LIBRARY
#include "../Source/Posadka35/PosadkaVerse.h"

namespace
{
PosadkaFace::Cue Sample(double Time,std::ostream& Log)
{
    PosadkaVerse::Recording R;
    R.Start(true,true,true);
    // Успешный дубль. Второй ответ влияет только на кадры после второго окна.
    while (R.T<Time)
    {
        R.Advance(std::min(1./60,Time-R.T),R.Window()!=0);
    }
    const auto C=PosadkaVerse::Expression(R);
    const auto V=PosadkaStory::Frame(PosadkaStory::Shot::Driver,R.T/8.);
    Log<<std::setprecision(10)<<R.T<<','<<R.Hits<<','<<C.Smile<<','<<C.Tension<<','
       <<C.Brow<<','<<C.Squint<<','<<C.Jaw<<','<<C.Round<<','<<C.Glance<<','<<C.Pitch<<','
       <<V.X<<','<<V.Y<<','<<V.Z<<','<<V.AimX<<','<<V.AimY<<','<<V.AimZ<<','<<V.Fov<<','
       <<std::quoted(R.Line())<<'\n';
    return C;
}
constexpr auto Header="t,hits,smile,tension,brow,squint,jaw,round,glance,pitch,x,y,z,ax,ay,az,fov,line\n";
}

int main(int argc,char** argv)
try
{
    if (argc==2 && std::string(argv[1])=="--scan")
    {
        std::cout<<Header;
        for (int I=0;I<=192;++I) Sample(I/24.,std::cout);
        return 0;
    }
    if (argc<4 || argc>5 || (argc==5 && std::string(argv[4])!="after")) return 2;
    const fs::path Data=fs::path(argv[1])/"runtime",Dir=argv[2];
    const double Time=std::stod(argv[3]);
    if (!(Time>=0 && Time<=8)) return 2;
    fs::create_directories(Dir);
    std::ofstream Log(Dir/"Verse.csv");
    Log<<Header;
    const auto Cue=Sample(Time,Log);
    if (!Log.flush()) throw std::runtime_error("Verse.csv");
    PosadkaGait::Library Gait;
    Load(Gait,Data/"hero.gait");
    Model Rig;
    Load(Rig,Data/"hero.rig");
    if (PosadkaUtug::IsWitness(Rig) || !PosadkaPortrait::Fit(Rig) || !PosadkaScalp::Fit(Rig) ||
        !PosadkaOral::Fit(Rig,false)) throw std::runtime_error("Expected Tsarev");
    PosadkaStory::Campaign C;
    C.Lead=PosadkaStory::Hero::Utyug; // Save exports the partner as the driver.
    const PosadkaFace::Cue Neutral{};
    if (argc==4) Save(Dir/"before.bin",Gait,Rig,nullptr,float(Time),C,&Neutral);
    Save(Dir/"after.bin",Gait,Rig,nullptr,float(Time),C,&Cue);
    return 0;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
