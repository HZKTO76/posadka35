namespace WharfWorld
{
namespace X=PosadkaWharf;
using P=X::Phase;

static void Reject()
{
    for (int Fail=0;Fail<22;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Story.Lead=PosadkaStory::Hero::Utyug;
        M.Motel=WharfReview::Start(1);
        if (Fail==1) M.Motel.Wharf={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Drive;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==6) M.Walker=&M.Foot;
        if (Fail==7) M.Parked.Overturned=true;
        if (Fail==8) M.Stage.FailAt=X::Door;
        if (Fail<=8) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==9) M.Walker=&M.Foot;
            if (Fail==10) M.Motel.Wharf={};
            if (Fail==11) M.StarletFriend->Utug=false;
            if (Fail==12) M.StarletParts.pop_back();
            if (Fail==13) M.User.Pawn=&M.Other;
            if (Fail==14) M.StarletPatient->Utug=true;
            if (Fail==15) M.StarletParts[X::Drive]->Alive=false;
            if (Fail==16) M.User.View=&M.Other;
            if (Fail==17) M.StarletLights[7]->Alive=false;
            if (Fail==18) M.StarletEye->Destroy();
            if (Fail==19) M.StarletRoom->Destroy();
            if (Fail==20) M.StarletParts[X::Shadow]->Alive=false;
            if (Fail==21) M.StarletParts[X::Door]->Alive=false;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.WharfStops==1 && !M.HaltStops && !M.StudioStops);
        if (Fail==16) assert(M.User.View==&M.Other);
        if (Fail==13) assert(M.User.View==M.User.Pawn);
    }
}

// Водитель остаётся за рулём своей машины. Передача слова влияет на
// реплику и крупный план, но ни на роль, ни на сторону стола.
static void Run(int Plan,int Hz,bool Utug)
{
    APosadkaMode M(false);
    const auto Lead=Utug ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
    M.Story.Lead=Lead;
    const bool Ticking=M.Car->Ticking=Plan%2==0;
    auto& N=M.Motel;
    N=WharfReview::Start(Plan);
    const auto Start=N;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    const auto* Writer=M.StarletPatient;
    const auto* Friend=M.StarletFriend;
    assert(Parts.Num()==X::Total && Lights.Num()==8 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    unsigned long long Seen=0;
    int Listen=0,Door=0,Slide=0,Accepted=0,Answer=0;
    const bool Got=WharfReview::Hit(Plan),Pass=WharfReview::Pass(Plan);
    const int Pick=WharfReview::Choice(Plan),HitTick=Plan%4==0 ? 3420:3252;
    const auto Initial=Parts[X::Drive]->Location;
    const double Before=Parts[X::Host]->Location.X;
    assert(Before>0.);
    const int Frames=WharfReview::Ticks/(120/Hz);
    double PrevOpen=0.,PrevDisk=0.;
    for (int I=0;I<Frames;++I)
    {
        const int Tick=I*120/Hz;
        const auto& V=N.Wharf;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient==Writer && M.StarletFriend==Friend && !M.WharfStops);
        assert(Writer->Visible && Friend->Visible && !Writer->Utug && Friend->Utug);
        assert(Writer->Location.Y==47. && Friend->Location.Y==-47.);
        assert(V.Tape==WharfReview::Tape(Plan) && V.Sample==WharfReview::Sample(Plan) && V.Road==WharfReview::Road(Plan));
        assert(M.Story.Lead==Lead);
        assert(V.Passed==(Pass && Tick>3024) && V.Matched==(Got && Tick>HitTick));
        for (int J=0;J<Lights.Num();++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        for (int J=0;J<X::Total;++J) assert(Parts[J]->Visible);
        Seen|=Verify(M);
        const double Open=X::OpenDoor(V),Disk=X::DrawDisk(V);
        assert(Open>=PrevOpen && Disk>=PrevDisk && Open<=1. && Disk<=1.);
        assert(Near(Parts[X::Door]->Location,{0.,117.*Open,0.}));
        const double Host=Parts[X::Host]->Location.X;
        // Гоша выходит к свету только после того, как створка сдвинется.
        assert(Host>=0. && Host<=Before);
        if (Open<.4) assert(Host==Before);
        if (Open==1.) assert(Host==0.);
        assert(Near(Parts[X::Drive]->Location,Initial+FVector{-9.*Disk,9.*Disk,0.}));
        assert(Near(Parts[X::Bronze]->Location,{58.,-12.,95.}));
        if (V.Now==P::Listen)
        {
            ++Listen;
            if (V.Window()) ++Accepted;
            if (Open>0. && Open<1.) ++Door;
            if (Disk>0. && Disk<1.)
            {
                assert(V.Matched && V.Passed && M.StarletCut==780);
                ++Slide;
            }
        }
        if (V.Now==P::After)
        {
            assert(V.Heard && V.Matched==Got && V.Pick==Pick && Open==1. && Disk==double(Got));
            if (!V.Part())
            {
                assert(V.Say().Actor==(Pass ? X::Voice::Utug:X::Voice::Tsarev));
                assert(M.StarletCut==781 && (Story::Camera(N).Target.Y<0.)==Pass);
                ++Answer;
            }
        }
        PrevOpen=Open;PrevDisk=Disk;
        WharfReview::Next(N,Plan,Tick,Hz);
        assert(M.UpdateStarlet());
    }
    assert(N.Wharf.Ready() && N.Wharf.Pick==Pick && N.Wharf.Matched==Got && N.Wharf.Heard && N.Wharf.Passed==Pass);
    assert(Listen==27*Hz/5 && Door>Hz*2 && Answer==3*Hz);
    assert((Slide>0)==Got && (Accepted>0)==Pass);
    assert(Seen==(1ull<<17)-1 && M.User.Cuts==17);
    std::printf("%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%05llx\n",Hz,Plan,Utug ? "Utug":"Tsarev",
        Pick,Pass,Got,Frames,M.User.Cuts,Listen,Accepted,Slide,Door,Seen);
    // Повтор закрывает дверь и возвращает диск. При отмене восстанавливается вид водителя.
    N.Wharf.Advance(1./Hz,0,false,true);
    N.T=N.Wharf.T;N.Clock=N.Wharf.Clock;
    assert(M.UpdateStarlet() && N.Wharf.Now==P::Choice && !N.Wharf.Matched && !N.Wharf.Heard && !N.Wharf.Passed && !N.Wharf.Pick);
    Verify(M);
    assert(Near(Parts[X::Drive]->Location,Initial) && Near(Parts[X::Door]->Location,{}));
    N=Start;assert(M.UpdateStarlet());Verify(M);
    assert(M.Story.Lead==Lead && M.StarletPatient==Writer && M.StarletFriend==Friend);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.Story.Lead==Lead && M.WharfStops==1 && !M.GiftStops && M.User.View==M.User.Pawn && !Writer->Alive && !Friend->Alive);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
}
}
static int WharfCases()
{
    WharfWorld::Reject();
    std::puts("hz,plan,driver,pick,passed,matched,frames,cuts,listen_frames,window_frames,slide_frames,door_frames,shots_hex");
    for (int Hz:{30,60,120})
        for (int Plan=1;Plan<=WharfReview::Plans;++Plan)
            for (bool Utug:{false,true}) WharfWorld::Run(Plan,Hz,Utug);
    return 0;
}
