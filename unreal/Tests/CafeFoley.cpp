// c++ -std=c++20 -O2 -UNDEBUG Tests/CafeFoley.cpp -o /tmp/CafeFoley
// /tmp/CafeFoley [intro.s16le return.s16le] > Cafe.csv    (48 kHz stereo)
#include "../Source/Posadka35/PosadkaCafeFoley.h"
#include "../Source/Posadka35/PosadkaCafe.h"
#include <cassert>
#include <cstdio>
#include <fstream>

namespace
{
using PosadkaCafe::Foley;
using PosadkaEncore::Detail::Ms;
using Audio=std::vector<int16_t>;
bool Same(const Audio& A,const Audio& B,int From,int To)
{
    return std::equal(A.begin()+2*From*Ms,A.begin()+2*To*Ms,B.begin()+2*From*Ms);
}
double Rms(const Audio& Clip,int Begin,int End)
{
    double Energy=0.;
    for (int I=2*Begin*Ms;I<2*End*Ms;++I) Energy+=double(Clip[I])*Clip[I];
    return std::sqrt(Energy/(2*Ms*(End-Begin)));
}
void Write(const Audio& Clip,const char* Path)
{
    std::ofstream Out(Path,std::ios::binary);
    Out.write(reinterpret_cast<const char*>(Clip.data()),std::streamsize(Clip.size()*sizeof(int16_t)));
    Out.close();
    assert(Out);
}
}

int main(int argc,char** argv)
{
    using PosadkaCafe::Take;
    static_assert(Take::Duration==10. && Take::Signal==2.4 && Take::Switch==6.35);
    // The late key and default voice message both settle before the first
    // differing sample. Verify against the live scene clock after replay.
    for (int Hz:{30,60,120}) for (int Pick:{1,2,3}) for (bool Press:{false,true})
    {
        Take Shot;
        Shot.Open=true;
        Shot.Pick=Pick;
        for (int I=1;I<=10*Hz;++I)
        {
            const bool Done=Shot.Advance(1./Hz,Press && I==36*Hz/10-1);
            assert(Done==(I==10*Hz));
            if (I>=36*Hz/10) assert(Shot.Actual()==(Press ? Pick:2));
            assert(Shot.Author()==(I*100>=635*Hz));
        }
    }
    assert(argc==1 || argc==3);
    const auto Intro=Foley(false,1,false),Return=Foley(true,1,true);
    if (argc==3)
    {
        Write(Intro,argv[1]);
        Write(Return,argv[2]);
    }
    std::puts("scene,pick,paid,peak_l,peak_r,street_rms,steam_rms,signal_rms,action_rms,keys_rms,cut_rms,door_rms,tail_rms");
    for (bool Back:{false,true}) for (int Pick:{1,2,3}) for (bool Paid:{false,true})
    {
        const auto Clip=Foley(Back,Pick,Paid);
        assert(Clip.size()==2*10*48000 && Clip==Foley(Back,Pick,Paid));
        if (Pick==2) assert(Clip==Foley(Back,0,Paid));
        assert(Same(Intro,Clip,0,4100));
        assert(Same(Intro,Clip,5000,6345));
        assert(!Clip[0] && !Clip[1] && !Clip.back() && !Clip[Clip.size()-2]);
        int L=0,R=0,Diff=0;
        for (int I=0;I<int(Clip.size());I+=2)
        {
            L=std::max(L,std::abs(int(Clip[I])));
            R=std::max(R,std::abs(int(Clip[I+1])));
            Diff+=Clip[I]!=Clip[I+1];
        }
        assert(Diff>6*48000 && L<30000 && R<30000);
        const double Before=Rms(Clip,2250,2399),Signal=Rms(Clip,2400,2415);
        assert(Rms(Clip,580,1100)>Before && Signal>1.3*Before);
        if (Back)
        {
            assert(Same(Clip,Return,4100,4736)==Paid);
            assert(Same(Clip,Return,4736,6350));
            assert(Same(Clip,Return,6350,6980)==(Pick!=3));
            assert(Same(Clip,Return,6980,10000));
            assert(Rms(Clip,4736,4750)>2*Rms(Clip,4620,4735));
            assert(Rms(Clip,9220,9550)>100.);
        }
        else
        {
            assert(Same(Clip,Intro,4100,4980)==(Pick==1));
            assert(Same(Clip,Intro,4980,10000));
            assert(Rms(Clip,6349,6351)<40.);
            assert(Rms(Clip,6720,7540)>480.);
            assert(Rms(Clip,7870,7890)>800.);
            assert(!Rms(Clip,8080,10000));
        }
        if (Pick==3)
        {
            const int T=Back ? 6350:4100;
            assert(Rms(Clip,T,T+40)>2*Rms(Clip,T-60,T));
            assert(Rms(Clip,T+278,T+318)>2*Rms(Clip,T+208,T+277));
        }
        std::printf("%s,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f\n",
            Back ? "return":"intro",Pick,int(Paid),L,R,Before,Rms(Clip,580,1100),Signal,
            Rms(Clip,4100,4500),Rms(Clip,4736,4750),Rms(Clip,6350,6390),Rms(Clip,7870,7890),Rms(Clip,8100,10000));
    }
}
