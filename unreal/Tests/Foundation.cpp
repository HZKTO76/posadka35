// c++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic unreal/Tests/Foundation.cpp -o Foundation
// ./Foundation unreal/Content/PosadkaData/runtime
// После сна каркаса проверяем поле усилителя 2104 и щитка 2114 в каждом кадре.
#include "../Source/Posadka35/PosadkaBodies.h"
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

static int Verify(const char* Runtime,int Model)
{
    using namespace PosadkaDamage;
    Bodies Car;
    std::ifstream Input(std::string(Runtime)+"/"+Bodies::File(Model)+".soft",std::ios::binary);
    const std::vector<std::uint8_t> Data(std::istreambuf_iterator<char>(Input),{});
    if (!Car.Load(Model,Data) || !Car.Select(Model)) return 2;
    auto& Shell=Car.Shell();
    auto& Rack=Car.Panels();
    Field Buffer,Reference;
    constexpr double Dt=1./120.;
    double Peak=0.;
    int Cases=0,Affected=0,Uploads=0;
    for (double Side:{0.,.25,.50,.70})
        for (double Speed:{5.,8.,11.,13.,16.,19.,22.,27.,33.})
        {
            Car.Repair();
            if (Car.SupportMoved()) return 1;
            const PosadkaSoft::Vec Hit{Side,.45,PosadkaPanels::Shapes[Model].FrontBumper-.01},Normal{0,0,-1};
            Shell.Hit(Hit,Normal,Speed,.2);
            Rack.Hit(Model,Hit,Normal,Speed,.2);
            int Step=0;
            for (;Shell.Active() && Step<120;++Step)
            {
                Shell.Step(Dt);
                Rack.Step(Dt,Shell,{});
            }
            if (Shell.Active() || !Car.Refresh()) return 1;
            const Field* Visible=&Car.CommitFoundation(Buffer);
            const Field AtSleep=*Visible;
            double Error=0.;
            for (;Rack.Active() && Step<360;++Step)
            {
                Rack.Step(Dt,Shell,{});
                if (Car.SupportMoved())
                {
                    Visible=&Car.CommitFoundation(Buffer);
                    ++Uploads;
                }
                const auto& Actual=Rack.Foundation(Car.Grid,Reference);
                if (Car.SupportMoved() || Visible->Texels.size()!=Actual.Texels.size() ||
                    std::memcmp(Visible->Texels.data(),Actual.Texels.data(),Actual.Texels.size()*sizeof(Pixel)))
                {
                    std::cerr<<"stale support at side "<<Side<<" speed "<<Speed<<" step "<<Step<<'\n';
                    return 1;
                }
                for (int I=0;I<Field::Band;++I)
                    Error=std::max(Error,(AtSleep.Texels[I].Vector()-Actual.Texels[I].Vector()).Length()*10.);
            }
            if (Error>.001) ++Affected;
            Peak=std::max(Peak,Error);
            ++Cases;
        }
    std::cout<<Bodies::File(Model)<<" "<<Affected<<"/"<<Cases<<" supports moved after sleep, peak old error "<<Peak
             <<" mm, "<<Uploads<<" updates, all fields identical to full rebuild\n";
    return Affected>0 && Peak>1. && Uploads>0 ? 0 : 1;
}

int main(int Count,char** Args)
{
    if (Count!=2) return 2;
    for (int Model:{0,3})
        if (const int Result=Verify(Args[1],Model)) return Result;
    return 0;
}
