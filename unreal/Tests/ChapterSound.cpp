// Стенд формирования стерео без аудиоустройства UE.
#include "../Source/Posadka35/PosadkaChapterSound.h"
#include <cassert>
#include <cstdio>
#include <fstream>

int main(int argc,char** argv)
{
    using PosadkaChapters::RoofReply;
    auto Intro=RoofReply(false),Reply=RoofReply(true);
    assert(Reply==RoofReply(true));
    constexpr int Ms=48;
    assert(Reply.size()==1323*Ms*2 && Intro.size()==673*Ms*2);
    assert(std::equal(Intro.begin()+55*Ms*2,Intro.end(),Reply.begin()+705*Ms*2));
    std::puts("start_ms,end_ms,left_peak,right_peak");
    auto Check=[&](int Start,int End,bool Left,bool Right)
    {
        int L=0,R=0;
        for (int I=Start*Ms; I<End*Ms; ++I)
        {
            L=std::max(L,std::abs(int(Reply[I*2])));
            R=std::max(R,std::abs(int(Reply[I*2+1])));
        }
        assert((Left ? L>3000:L==0) && (Right ? R>5000:R==0) && L<32000 && R<32000);
        std::printf("%d,%d,%d,%d\n",Start,End,L,R);
    };
    Check(0,44,false,false);
    Check(44,454,true,false);
    Check(454,705,false,false);
    Check(705,983,true,true);
    Check(983,1273,true,true);
    Check(1273,1323,false,false);
    if (argc==2)
    {
        std::ofstream Out(argv[1],std::ios::binary);
        Out.write(reinterpret_cast<const char*>(Reply.data()),std::streamsize(Reply.size()*sizeof(int16_t)));
        Out.close();
        assert(Out);
    }
}
