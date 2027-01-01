// PivotClip <PosadkaData> <выходной файл>. Вторая сборка с заголовками
// 0f66837 даёт прежнюю позу на том же пути, с тем же поворотом корпуса.
#include "PosadkaPlant.h"
#include <array>
#include <cassert>
#include <fstream>
#include <iterator>
#include <string>

namespace
{
template<class T> void Load(T& Value,const std::string& File)
{
    std::ifstream Input(File,std::ios::binary);
    const std::vector<unsigned char> Bytes{std::istreambuf_iterator<char>(Input),{}};
    assert(Input && Value.Load(Bytes.data(),Bytes.size()));
}
}

int main(int argc,char** argv)
{
    assert(argc==3);
    using namespace PosadkaLocomotion;
    PosadkaGait::Library Clips;
    PosadkaRig::Model Model;
    Load(Clips,std::string(argv[1])+"/runtime/hero.gait");
    Load(Model,std::string(argv[1])+"/runtime/hero.rig");
    std::ofstream Stream(argv[2],std::ios::binary);
    constexpr int Hz=120;
    constexpr float Dt=1.f/Hz;
    State S;
    Feet Ground;
    Root R;
    for (int I=-Hz;I<2*Hz;++I)
    {
        // Смена направления в 0,7 с. Линейное торможение до нуля и разгон назад.
        const double Speed=std::clamp(200.-1350.*(I/double(Hz)-.70),-200.,200.);
        R.X+=Speed/Hz;
        if (Speed<-5.)
            R.Yaw+=std::min((180.-R.Yaw)*(1.-std::exp(-12./Hz)),420./Hz);
        S.Advance(R,Dt,false,0);
        std::array<float,326> Record{};
        Record[0]=float(R.X*.01);
        Record[1]=float(R.Yaw);
        float* B=Record.data()+2;
        PosadkaGait::UpperBody Act;
        S.Act(Act);
        Clips.Sample(1.f+I*Dt,S.Phase,S.Move*S.Amplitude,S.Run,0,0,2.f,B,&Act);
        PosadkaFooting::Align(Model,B,S.Run,0,0);
        Ground.Apply(S,B,Model,0,[](auto){return Floor{};});
        if (I>=0 && I%3==0) Stream.write(reinterpret_cast<const char*>(Record.data()),sizeof(Record));
    }
    assert(Stream.flush() && Stream.tellp()==80*326*4);
}
