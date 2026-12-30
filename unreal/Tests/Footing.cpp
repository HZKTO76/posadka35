// Из unreal/ без игровых данных. Проверяем вертикаль Three в метрах и зазор UE в см.
// c++ -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic Tests/Footing.cpp -o Saved/Footing
#include "../Source/Posadka35/PosadkaFooting.h"
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace PosadkaRig;
using Pose=std::array<float,27*12>;
constexpr float Epsilon=1.e-7f;
int Cases=0;

void Check(bool Valid,const char* Name)
{
    if (!Valid)
    {
        std::fprintf(stderr,"Footing failed: %s\n",Name);
        std::exit(1);
    }
}

Vertex Point(float Y,uint8_t Joint=15)
{
    Vertex V{};
    V.P={.011f,Y,-.017f};
    V.Joint[0]=Joint;
    V.Weight[0]=255;
    return V;
}

Pose Test(const char* Name,const Model& Rig,Pose M,float Run,float Air,float GapCm,float Expected)
{
    const Pose Before=M;
    const float Shift=PosadkaFooting::Align(Rig,M.data(),Run,Air,GapCm);
    Check(std::abs(Shift-Expected)<Epsilon,Name);
    for (size_t I=0;I<M.size();++I)
    {
        // Сдвигаются только 25 скелетных матриц. Глаза в системе головы.
        if (I/12<25 && I%12==7) Check(M[I]==Before[I]+Shift,Name);
        else Check(M[I]==Before[I],Name);
    }
    ++Cases;
    return M;
}
}

int main()
{
    Model Rig;
    Pose M{};
    for (int I=0;I<27;++I)
    {
        std::memcpy(M.data()+12*I,Identity.M,sizeof(Identity.M));
        M[12*I+3]=.013f*I;
        M[12*I+11]=-.005f*I;
        if (I!=15 && I!=19) M[12*I+7]=.001f*I;
    }
    auto& Feet=Rig.Parts[Body].Rest;
    Rig.Parts[Face].Rest.push_back(Point(-.05f));
    Test("empty body",Rig,M,0,0,2,0);
    Feet={Point(.02f),Point(.058f,19)};
    Check(PosadkaFooting::Align(Rig,nullptr,0,0,2)==0,"null pose");
    Test("walk",Rig,M,0,0,0,-.02f);
    Test("gap in cm",Rig,M,0,0,2,-.04f);
    Test("negative gap",Rig,M,0,0,-2,-.02f);
    Test("gap capped",Rig,M,0,0,9,-.06f);
    Test("run flight",Rig,M,1,0,0,0);
    Test("run floor gap",Rig,M,1,0,2,-.02f);
    Test("partial run",Rig,M,.25f,0,2,-.035f);
    Test("takeoff",Rig,M,0,.25f,2,-.03f);
    Test("airborne",Rig,M,0,1,2,0);
    Test("clamped weights",Rig,M,1.1f,-.4f,2,-.02f);
    Feet.push_back(Point(-.03f,19));
    Test("lowest boot",Rig,M,0,0,2,.01f);
    Test("run penetration",Rig,M,1,0,0,.03f);
    Test("in air below plane",Rig,M,0,1,0,0);
    Feet={Point(-.121f)};
    Test("deep outlier",Rig,M,0,0,2,0);
    Feet={Point(.121f)};
    Test("high outlier",Rig,M,0,0,2,0);
    Feet={Point(.13f,5)};
    M[5*12+7]=-.22f;
    Test("not a shoe",Rig,M,0,0,2,0);

    // Четыре разных поворота и смещения. Эталон — общий скиннинг P35H.
    auto V=Point(.025f);
    const uint8_t Joint[]={15,16,19,20},Weight[]={42,64,87,62};
    const Transform Mix[]={
        {{0,-1,0,0, 1,0,0,-.018f, 0,0,1,0}},
        {{1,0,0,0, 0,0,-1,-.028f, 0,1,0,0}},
        {{1,0,0,0, 0,1,0,-.032f, 0,0,1,0}},
        {{1,0,0,0, 0,0,1,.014f, 0,-1,0,0}}
    };
    for (int I=0;I<4;++I)
    {
        V.Joint[I]=Joint[I];
        V.Weight[I]=Weight[I];
        std::memcpy(M.data()+12*Joint[I],Mix[I].M,sizeof(Identity.M));
    }
    Feet={Point(.13f,5),V};
    const float Start=Bone(M.data(),V).Point(V.P).Y;
    const Pose Aligned=Test("skin weights",Rig,M,0,0,2,-.02f-Start);
    const float End=Bone(Aligned.data(),V).Point(V.P).Y;
    Check(std::abs(End+.02f)<Epsilon,"weighted contact");
    std::printf("Footing OK: %d poses + null, 25 bones + 2 local eyes, weighted contact %.4f mm\n",
                Cases,End*1000);
}
