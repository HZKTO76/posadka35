// Численная проверка непрерывности переноса при неподвижном и вращающемся руле.
#include "PosadkaTransfer.h"
#include "PosadkaGait.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
using PosadkaLever::Get;
using PosadkaRig::Vec;
namespace
{
float Gap(Vec A,Vec B) {return std::sqrt((A+B*(-1.f)).Size2());}

struct Sample
{
    Vec Elbow,Wrist;
    float Bones[27*12]{};
    void Pose(const PosadkaGait::Library& Gait,float Angle,float Weight,bool Utug,bool Transfer)
    {
        Gait.Sample(0,0,0,0,0,0,std::clamp(Angle/.62f,-1.f,1.f),Bones);
        float Initial[27*12];
        std::memcpy(Initial,Bones,sizeof(Bones));
        const PosadkaBrakePose::Movement Move(Weight,true);
        if (Transfer)
        {
            // Сравниваем левую руку при том же угле до и после дожима.
            PosadkaTransfer::Pose{Initial,Utug,3.2f*Angle};
            PosadkaTransfer::Pose{Bones,Utug,3.2f*Angle,Move.Hand,Move.Angle};
        }
        else PosadkaLever::Reach{Bones,Utug,Move.Hand,true,Move.Angle};
        constexpr Vec Shoulder{-.1803f,1.383f,-.005f},Hinge{-.1803f,1.093f,-.005f},Base{-.1803f,.838f,-.005f};
        Elbow=Get(Bones,10).Point(Hinge);
        Wrist=Get(Bones,11).Point(Base);
        assert(Gap(Elbow,Get(Bones,9).Point(Hinge))<.0001f);
        assert(Gap(Wrist,Get(Bones,10).Point(Base))<.0001f);
        assert(Gap(Get(Bones,9).Point(Shoulder),Get(Initial,9).Point(Shoulder))<.0001f);
        assert(std::abs(Gap(Get(Bones,9).Point(Shoulder),Elbow)-.29f)<.0001f);
        assert(std::abs(Gap(Elbow,Wrist)-.255f)<.0001f);
        for (int J:{13,17})
        {
            const float X=J==13 ? .095f:-.095f;
            const Vec A{X,.08f,0},K{X,.50f,0},H{X,.94f,0};
            assert(Gap(Get(Bones,J).Point(H),Get(Initial,J).Point(H))<.0001f);
            assert(Gap(Get(Bones,J).Point(K),Get(Bones,J+1).Point(K))<.0001f);
            assert(Gap(Get(Bones,J+1).Point(A),Get(Initial,J+1).Point(A))<.0001f);
        }
        for (int J:{0,1,2,3,4,5,6,7,8,15,16,19,20,21,23,25,26})
            assert(std::memcmp(Bones+12*J,Initial+12*J,12*sizeof(float))==0);
    }
};
}
int main(int argc,char** argv)
{
    const bool Transfer=argc==3 && std::string_view(argv[2])=="--transfer";
    if (argc!=2 && !Transfer) return 2;
    std::ifstream F(argv[1],std::ios::binary);
    const std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(F),{}};
    PosadkaGait::Library Gait;
    assert(Gait.Load(Bytes.data(),Bytes.size()));
    std::puts("actor,poses,max_wrist_mm,max_elbow_mm,max_axis_deg");
    for (bool Utug:{false,true})
    {
        int Count=0;
        float Hand=0,Arm=0,Axis=0;
        for (int Path=0;Path<=42;++Path)
        {
            Sample Last;
            for (int I=0;I<=480;++I)
            {
                const float W=I/480.f;
                const float A=.74f*(Path==41 ? 2*W-1:Path==42 ? 1-2*W:(Path-20)/20.f);
                Sample P;
                P.Pose(Gait,A,W,Utug,Transfer);
                ++Count;
                if (I)
                {
                    Hand=std::max(Hand,Gap(P.Wrist,Last.Wrist));
                    Arm=std::max(Arm,Gap(P.Elbow,Last.Elbow));
                    for (int J:{9,10,11,12,22,24})
                        for (Vec V:{Vec{1,0,0},Vec{0,1,0},Vec{0,0,1}})
                            Axis=std::max(Axis,Gap(Get(P.Bones,J).Rotate(V),Get(Last.Bones,J).Rotate(V)));
                }
                Last=P;
            }
        }
        // Ограничение скачка между соседними отсчётами, в том числе на стыке с P35G.
        assert(Hand<.004f && Arm<.004f && Axis<.025f);
        std::printf("%s,%d,%.4f,%.4f,%.4f\n",Utug ? "utug":"hero",Count,Hand*1000,Arm*1000,114.59156f*std::asin(Axis*.5f));
    }
}
