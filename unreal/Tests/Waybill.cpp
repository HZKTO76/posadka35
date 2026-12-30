// Run from unreal/. No images, save slots or engine services needed.
#include "../Source/Posadka35/PosadkaWaybill.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <string_view>
#include <utility>

namespace
{
using PosadkaStory::Waybill;
using Phase=Waybill::Phase;
struct Desk
{
    Waybill W;
    int Hz;
    int Transfers=0;
    bool Allowed=true;

    explicit Desk(int Frames):Hz(Frames) { W.Start(); }
    bool Frame(int Arrow=0,bool Press=false,bool Held=false,bool Tab=false,bool Retry=false,bool Skip=false)
    {
        return W.Tick(1./Hz,Arrow,Arrow!=0,Press,Held,Tab,Retry,Skip,[&](){++Transfers; return Allowed;});
    }
    void Open()
    {
        // Ошибка в каждом из трёх полей должна объясняться именно этим заказом.
        for (auto [I,Word]:{std::pair{0,"лак"},std::pair{1,"банки"},std::pair{3,"Код"}})
        {
            while (W.Index!=I) assert(!Frame(1));
            assert(!Frame(0,true,true) && W.Step==Phase::File && W.Mismatch);
            assert(std::string_view(W.Hint()).find(Word)!=std::string_view::npos);
        }
        assert(!Frame(-1) && W.Index==Waybill::Wanted && !W.Mismatch);
        assert(!Frame(0,true,true) && W.Step==Phase::Pass);
        Allowed=false;
        assert(!Frame(0,false,false,true) && W.Refused && W.Step==Phase::Pass);
        Allowed=true;
        assert(!Frame(0,false,false,true) && !W.Refused && W.Step==Phase::Light);
        assert(!Frame(0,false,false,true) && Transfers==2);
    }
    void Aim(int Dir)
    {
        const int Ticks=W.Angle==0. ? Hz:Hz*2;
        for (int I=0;I<Ticks;++I)
        {
            assert(!Frame(Dir));
            assert(W.Contrast()>=0 && W.Contrast()<=1 && std::abs(W.Angle)<=1);
        }
        assert(W.Angle==Dir && W.Lit()==(Dir<0 ? 1:2) && W.Contrast()==1.);
    }
    void Snap(int Dir)
    {
        const int Before=W.Marks;
        const int Side=Dir<0 ? 1:2;
        assert(!(Before&Side));
        // Незавершённая выдержка. Лампа уже у упора, но движение сбивает фокус.
        for (int I=0;I<Hz/2-1;++I)
            assert(!Frame(0,!I,true) && W.Progress>0 && W.Marks==Before);
        assert(!Frame(Dir,false,true) && !W.Progress && W.Release);
        for (int I=0;I<Hz;++I) assert(!Frame(0,false,true) && !W.Progress && W.Marks==Before);
        assert(!Frame() && !W.Release);
        // Даже прерывание в последний кадр не даёт фрагмента.
        for (int I=0;I<Hz/2-1;++I) assert(!Frame(0,!I,true));
        assert(!Frame() && W.Marks==Before && W.Progress==0.);
        for (int I=0;I<Hz/2;++I) assert(!Frame(0,!I,true));
        assert(W.Marks==(Before|Side) && W.Shutter>0 && !W.Copied);
        for (int I=0;I<Hz;++I) assert(!Frame(0,false,true) && !W.Copied);
        assert(!W.Shutter && !Frame());
    }
};
void Run(int Hz,int Dir)
{
    Desk D(Hz);
    auto& W=D.W;
    D.Open();
    for (auto Dt:{0.,-1.,std::numeric_limits<double>::quiet_NaN()})
    {
        assert(!W.Tick(Dt,1,true,true,true,false,false,false,[]{return true;}));
        assert(!W.Progress && !W.Marks && W.Angle==0.);
    }
    // Нельзя навести свет, заранее зажав E, и получить снимок без нового нажатия.
    for (int I=0;I<Hz*2;++I) assert(!D.Frame(I<Hz ? Dir:0,!I,true));
    assert(!W.Progress && !W.Marks && W.Release);
    assert(!D.Frame());
    D.Snap(Dir);
    assert(W.Step==Phase::Light);
    const int Before=W.Marks;
    for (int I=0;I<Hz;++I) assert(!D.Frame(0,!I,true) && W.Marks==Before);
    assert(!D.Frame());
    auto Reset=D;
    assert(!Reset.Frame(0,true,true,false,true));
    assert(Reset.W.Step==Phase::Light && !Reset.W.Marks && !Reset.W.Angle && !Reset.W.Progress);
    D.Aim(-Dir);
    D.Snap(-Dir);
    assert(W.Step==Phase::Proof && !W.Copied);
    auto Skip=D;
    assert(Skip.Frame(0,true,true,true,true,true) && !Skip.W.Copied && !Skip.W.Open());
    assert(D.Frame(0,true,true) && W.Copied && !W.Open());
    assert(!D.Frame(0,true,true) && W.Copied);
    std::printf("%d,%d,%d,%d,%d,%d\n",Hz,Dir,Hz/2,Before,W.Marks,int(W.Copied));
    W.Start();
    assert(W.Step==Phase::File && !W.Copied && !W.Marks && !W.Progress && !W.Angle);
}
}
int main()
{
    std::puts("hz,first_direction,frames_per_photo,first_mask,both_mask,copy_confirmed");
    for (int Hz:{30,60,120}) for (int Dir:{-1,1}) Run(Hz,Dir);
}
