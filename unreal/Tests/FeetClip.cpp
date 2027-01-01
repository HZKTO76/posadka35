// 4 секунды по 18 кадров/с из расчёта 90 Гц. Обе версии используют
// одну траекторию в метрах, поза до правки определяется версией 9e05a6d.
#include "../Source/Posadka35/PosadkaPlant.h"
#include <array>
#include <cassert>
#include <fstream>
#include <iterator>
#include <string>

namespace
{
template<class T> void Load(T& D,const std::string& Name)
{
    std::ifstream F(Name,std::ios::binary);
    std::vector<unsigned char> Data{std::istreambuf_iterator<char>(F),{}};
    assert(D.Load(Data.data(),Data.size()));
}
}

int main(int argc,char** argv)
{
    assert(argc==3);
    using namespace PosadkaLocomotion;
    PosadkaGait::Library G;
    PosadkaRig::Model Model;
    Load(G,std::string(argv[1])+"/runtime/hero.gait");
    Load(Model,std::string(argv[1])+"/runtime/hero.rig");
    std::ofstream Out(argv[2],std::ios::binary);
    Feet Ground;
    State S;
    Root R;
    float Phase=0,Move=0;
    constexpr float Dt=1.f/90;
    for(int I=0;I<360;++I)
    {
        const float T=I*Dt;
        const float Speed=100*Smooth((T-.17f)/.19f)*Smooth((2.02f-T)/.12f)+
                          175*Smooth((T-2.38f)/.22f)*Smooth((3.58f-T)/.19f);
        R.X+=Speed*Dt;
        S.Advance(R,Dt,false,0);
        Phase=std::fmod(Phase+Speed*Dt/159.f,1.f);
        Move+=std::clamp(Speed/200.f-Move,-Dt*9,Dt*9);
        for (bool New:{false,true})
        {
            std::array<float,325> Frame{};
            Frame[0]=float(R.X*.01);
            float* B=Frame.data()+1;
            PosadkaGait::UpperBody A;
            if (New) S.Act(A);
            G.Sample(T,New ? S.Phase:Phase,New ? S.Move*S.Amplitude:Move,0,0,0,2,B,&A);
            PosadkaFooting::Align(Model,B,0,0,0);
            if (New) Ground.Apply(S,B,Model,0,[](auto){return Floor{};});
            if (I%5==0) Out.write(reinterpret_cast<const char*>(Frame.data()),sizeof(Frame));
        }
    }
    assert(Out.flush() && Out.tellp()==72*2*325*4);
}
