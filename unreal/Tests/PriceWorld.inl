namespace PriceWorld
{
namespace X=PosadkaPrice;
using P=X::Phase;

static void Reject()
{
    for (int Fail=0;Fail<26;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Story.Lead=PosadkaStory::Hero::Tsarev;
        M.Motel=PriceReview::Start(1);
        if (Fail==1) M.Motel.Price={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Keycap;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==6) M.Walker=&M.Foot;
        if (Fail==7) M.Parked.Overturned=true;
        if (Fail==8) M.Story.Lead=PosadkaStory::Hero::Utyug;
        if (Fail<=8) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==9) M.Walker=&M.Foot;
            if (Fail==10) M.Motel.Price={};
            if (Fail==11) M.StarletFriend->Utug=false;
            if (Fail==12) M.StarletParts.pop_back();
            if (Fail==13) M.User.Pawn=&M.Other;
            if (Fail==14) M.StarletPatient->Utug=true;
            if (Fail==15) M.StarletParts[X::Keycap]->Alive=false;
            if (Fail==16) M.User.View=&M.Other;
            if (Fail==17) M.StarletLights[7]->Alive=false;
            if (Fail==18) M.StarletEye->Destroy();
            if (Fail==19) M.StarletRoom->Destroy();
            if (Fail==20) M.StarletParts[X::CallLight]->Alive=false;
            if (Fail==21) M.Story.Lead=PosadkaStory::Hero::Utyug;
            if (Fail==22) M.StarletParts[X::LiveLight]->Alive=false;
            if (Fail==23) M.StarletParts[X::Recorder]->Alive=false;
            if (Fail==24) M.StarletParts[X::RecordLight]->Alive=false;
            if (Fail==25) M.StarletParts[X::Selector]->Alive=false;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.PriceStops==1 && !M.WharfStops && !M.GiftStops);
        if (Fail==16) assert(M.User.View==&M.Other);
        if (Fail==13) assert(M.User.View==M.User.Pawn);
    }
}

static void Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    M.Story.Lead=PosadkaStory::Hero::Tsarev;
    const bool Ticking=M.Car->Ticking=Plan%2==0;
    auto& N=M.Motel;
    N=PriceReview::Start(Plan);
    const auto Start=N;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    const auto* Writer=M.StarletPatient;
    const auto* Friend=M.StarletFriend;
    assert(Parts.Num()==X::Total && Lights.Num()==8 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    unsigned long long Seen=0;
    int Listen=0,Rings=0,Live=0,Record=0,Press=0,Calls=0,Leaving=0;
    bool Calling=false;
    double Travel=0.;
    const auto* Shadow=Parts[PosadkaWharf::Shadow];
    const bool Got=PriceReview::Hit(Plan);
    const int Pick=PriceReview::Choice(Plan);
    const auto Initial=Parts[X::Keycap]->Location;
    const int Frames=PriceReview::Ticks/(120/Hz);
    for (int I=0;I<Frames;++I)
    {
        const auto& V=N.Price;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient==Writer && M.StarletFriend==Friend && !M.PriceStops);
        assert(Writer->Visible && Friend->Visible && !Writer->Utug && Friend->Utug);
        assert(V.Signal==PriceReview::Signal(Plan) && M.Story.Lead==PosadkaStory::Hero::Tsarev);
        for (int J=0;J<Lights.Num();++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        assert(Parts[X::Keycap]->Visible && Parts[X::Recorder]->Visible && Parts[X::Selector]->Visible);
        Seen|=Verify(M);
        assert(Writer->Location.Y==47. && Friend->Location.Y==-47.);
        // Последнее положение диска из №83 не меняется от выбора у окна.
        assert(Near(Parts[PosadkaWharf::Drive]->Location,V.Signal==2 ? FVector{38.,37.,95.}:FVector{47.,28.,95.}));
        assert(Near(Parts[PosadkaWharf::Door]->Location,{0.,117.,0.}));
        if (V.Now==P::Listen || V.Now==P::After || V.Ready()) assert(Shadow->Visible==(Pick==1));
        if (Shadow->Visible && Shadow->Location.Y< -10.)
        {
            assert(Pick==2 && V.Now==P::Source);
            ++Leaving;
        }
        assert(Parts[X::CallLight]->Visible==(Lights[6]->Power>0.));
        assert(Parts[X::LiveLight]->Visible==(Lights[4]->Power>0.));
        if (!Calling && Parts[X::CallLight]->Visible)
        {
            const double At=Calls ? 3.45:1.05;
            assert(std::abs(At-V.T)<=1./Hz+1.e-6);
            ++Calls;
        }
        Calling=Parts[X::CallLight]->Visible;
        if (Parts[X::RecordLight]->Visible)
        {
            assert(Pick==1 && V.Pick==1);
            ++Record;
        }
        if (Parts[X::LiveLight]->Visible)
        {
            assert(Got && V.Matched && !Parts[X::CallLight]->Visible);
            ++Live;
        }
        if (Parts[X::CallLight]->Visible)
        {
            assert(V.Now==P::Listen);
            ++Rings;
        }
        if (V.Now==P::Listen)
        {
            ++Listen;
            if (Parts[X::Keycap]->Location.Z<Initial.Z-.01)
            {
                assert(Got && V.Matched && M.StarletCut==803);
                Travel=std::max(Travel,Initial.Z-Parts[X::Keycap]->Location.Z);
                ++Press;
            }
        }
        if (V.Now==P::After)
        {
            assert(V.Heard && V.Matched==Got && V.Pick==Pick);
            if (V.Part()==4)
            {
                assert(V.Say().Actor==X::Voice::Gosha);
                assert(Parts[X::LiveLight]->Visible==Got);
            }
        }
        PriceReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(N.Price.Ready() && N.Price.Pick==Pick && N.Price.Matched==Got && N.Price.Heard);
    assert(Listen==27*Hz/5 && Rings>0 && (Press>0)==Got && (Live>0)==Got && (Record>0)==(Pick==1));
    assert(Calls==2 && (Leaving>0)==(Pick==2) && std::abs(Travel-(Got ? .3:0.))<1.e-5);
    assert(Seen==(1ull<<20)-1 && M.User.Cuts==20);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%05llx\n",Hz,Plan,PriceReview::Signal(Plan),Pick,Got,
        Frames,M.User.Cuts,Listen,Rings,Live,Press,Record,Seen);
    // Даже после успешного звонка возврат к выбору освобождает клавишу и гасит индикаторы.
    N.Price.Advance(1./Hz,0,false,true);
    N.T=N.Price.T;N.Clock=N.Price.Clock;
    assert(M.UpdateStarlet() && N.Price.Now==P::Choice && !N.Price.Matched && !N.Price.Heard && !N.Price.Pick);
    Verify(M);
    assert(Shadow->Visible && Near(Parts[X::Keycap]->Location,Initial));
    assert(!Parts[X::LiveLight]->Visible && !Parts[X::CallLight]->Visible && !Parts[X::RecordLight]->Visible);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.PriceStops==1 && !M.WharfStops && M.User.View==M.User.Pawn && !Writer->Alive && !Friend->Alive);
    assert(M.Story.Lead==PosadkaStory::Hero::Tsarev);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
}
}
static int PriceCases()
{
    PriceWorld::Reject();
    std::puts("hz,plan,signal,pick,matched,frames,cuts,listen_frames,call_frames,live_frames,press_frames,record_frames,shots_hex");
    for (int Hz:{30,60,120})
        for (int Plan=1;Plan<=PriceReview::Plans;++Plan) PriceWorld::Run(Plan,Hz);
    return 0;
}
