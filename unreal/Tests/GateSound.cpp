#include "../Source/Posadka35/PosadkaGateSound.h"
#include "../Source/Posadka35/PosadkaGateTake.h"
#include <cassert>
#include <cstdio>
#include <fstream>

namespace
{
using PosadkaGate::Outdoor::Pcm;
int Peak(const Pcm& A,int From,int To)
{
    int Max=0;
    for (int I=96*From;I<96*To;++I) Max=std::max(Max,std::abs(int(A[I])));
    return Max;
}
}
int main(int argc,char** argv)
{
    assert(argc==3);
    std::ofstream Dialogue(argv[2],std::ios::binary);
    for (int I=0;I<8;++I)
    {
        const PosadkaGate::Take T{true,bool(I&4),bool(I&2),bool(I&1),5.};
        Dialogue<<I<<'\t'<<T.Opening()<<'\t'<<T.Answer()<<'\t'<<T.Closing()<<'\n';
    }
    assert(Dialogue.flush());
    const auto& Bed=PosadkaGate::Ambience();
    const auto& Answer=PosadkaGate::Reply();
    assert(Bed.size()==960000 && Answer.size()==480000 && Peak(Answer,0,4640)==0);
    Pcm Take=Bed;
    std::puts("time_ms,hit_peak,miss_peak,previous_peak");
    for (size_t I=0;I<Answer.size();++I)
    {
        const int Sample=int(Take[I])+Answer[I];
        assert(std::abs(Sample)<22000);
        Take[I]=int16_t(Sample);
    }
    for (int T:{2200,2580,4640})
    {
        const int Cue=Peak(Take,T,T+70),Quiet=Peak(Take,T-100,T-15);
        assert(Cue>3*Quiet);
        std::printf("%d,%d,%d,%d\n",T,Cue,Peak(Bed,T,T+70),Quiet);
    }
    for (int Hz:{30,60,120}) for (int I=3*Hz;I<=4*Hz;++I)
    {
        // Ответ включается с позиции на общей оси, звук встречи не зависит от момента нажатия.
        const size_t Skip=2*size_t(double(I)/Hz*48000.);
        assert(std::equal(Bed.begin(),Bed.begin()+Skip,Take.begin()));
        assert(Answer.size()>Skip && Peak(Answer,int(Skip/96),4730)>5000);
    }
    std::ofstream Out(argv[1],std::ios::binary);
    Out.write(reinterpret_cast<const char*>(Take.data()),Take.size()*2);
    return Out.flush() ? 0:1;
}
