// №76. Переходы камер и возврат к игре, с подменой объектов UE.
namespace SilenceWorld
{
namespace X=PosadkaSilence;
static void Reject()
{
    for (int Fail=0;Fail<20;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Story.Lead=PosadkaStory::Hero::Tsarev;
        M.Motel=SilenceReview::Start(1);
        if (Fail==1) M.Motel.Silence={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Desk;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==6) M.Walker=&M.Foot;
        if (Fail==18) M.Story.Lead=PosadkaStory::Hero::Utyug;
        if (Fail<7 || Fail==18) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Silence={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::Fader]->Alive=false;
            if (Fail==14) M.User.View=&M.Other;
            if (Fail==15) M.StarletLights[6]->Alive=false;
            if (Fail==16) M.StarletEye->Destroy();
            if (Fail==17) M.StarletRoom->Destroy();
            if (Fail==19) M.Story.Lead=PosadkaStory::Hero::Utyug;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.SilenceStops==1 && !M.MeetStops && !M.StudioStops);
        if (Fail==14) assert(M.User.View==&M.Other);
        if (Fail==11) assert(M.User.View==M.User.Pawn);
    }
}

static unsigned long long Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    M.Story.Lead=PosadkaStory::Hero::Tsarev;
    auto& N=M.Motel;
    const bool Ticking=M.Car->Ticking=Plan!=2;
    N=SilenceReview::Start(Plan);
    const auto Start=N;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Parts.Num()==X::Total && Lights.Num()==9 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    unsigned long long Seen=0;
    int Fading=0,Warn=0,Unplug=0;
    for (int I=0;I<SilenceReview::Length*Hz;++I)
    {
        const auto& V=N.Silence;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient->Visible && M.StarletFriend->Visible && !M.SilenceStops);
        for (int J=0;J<Lights.Num();++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        assert(Parts[X::Phone]->Visible==V.Mechanic && Parts[X::Tow]->Visible==V.Towed);
        if (V.Now==X::Phase::Listen)
        {
            if (V.Warning>0.) {++Warn;assert(V.Monitor!=V.Motor && V.Fade==0.);}
            if (V.Fade>0.) {++Fading;assert(V.Monitor==V.Motor && !V.Muted);}
            for (int J:{1,2}) assert(Parts[X::LampOne+J-1]->Visible==(V.Monitor==J));
        }
        if (V.Now==X::Phase::After && V.Pick==2 && V.T>3.151)
        {
            ++Unplug;
            assert(!X::Live(V) && Lights[8]->Power==0.f);
        }
        if (V.Now>=X::Phase::Quiet) assert(V.Fade==1. && V.Muted);
        Seen|=Verify(M);
        SilenceReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(N.Silence.Ready() && N.Silence.Pick==SilenceReview::Choice(Plan));
    assert(N.Silence.Marked==(Plan!=2));
    // В 9,50 с игрок нажал E на ключах. Удачная метка в 10,60 с снимает предупреждение.
    // Без метки оно гаснет само в 10,70 с.
    assert(Fading==9*Hz/10-1 && Warn==(Plan==2 ? 12:11)*Hz/10 && (Unplug>0)==(Plan==2));
    std::printf("%d,%d,%d,%d,%d,%d,%d,%06llx\n",Hz,Plan,SilenceReview::Length*Hz,M.User.Cuts,Fading,Warn,Unplug,Seen);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.SilenceStops==1 && !M.MeetStops && !M.StudioStops && M.User.View==M.User.Pawn);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}

static int SilenceCases()
{
    SilenceWorld::Reject();
    std::puts("hz,plan,frames,cuts,fader_frames,warning_frames,unplugged_frames,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3,4}) Seen|=SilenceWorld::Run(Plan,Hz);
        assert(Seen==(1ull<<17)-1);
    }
    return 0;
}
