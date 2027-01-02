// №43. Сведение записи у стены со звуком трубы в обеих последовательностях.
// Стенд подменяет объекты движка, запускает игровые обработчики сцены.
namespace WallWorld
{
namespace X=PosadkaWall;
using P=X::Phase;
static unsigned long long Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    N=WallReview::Start(Plan);
    const auto Start=N;
    auto& V=N.Dub;
    const bool Ticking=M.Car->Ticking=(Plan==1);
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto* Eye=M.StarletEye;
    const auto Props=M.StarletParts;
    const auto Lights=M.StarletLights;
    assert(Props.Num()==X::Total && Lights.Num()==5 && M.Stage.Guests.empty());
    auto Previous=X::Camera(V);
    int Listen[3]{},Voices[4]{},Windows=0,Copy=0,Sequence=0;
    unsigned long long Seen=Verify(M);
    for (int Frame=0;Frame<46*Hz;++Frame)
    {
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Props);
        assert(M.StarletPatient->Visible && !M.StarletPatient->Utug && M.StarletPatient->Location.Y==-69.);
        assert(M.StarletFriend->Visible && M.StarletFriend->Utug && M.StarletFriend->Location.Y==55.);
        for (int I=0;I<Lights.Num();++I)
            assert(Lights[I]->Visible && Lights[I]->Power>0.f && Lights[I]->Shadows==(I<2));
        const auto Shot=X::Camera(V);
        if (Shot.Cut==Previous.Cut)
            assert(std::hypot(Shot.Eye.X-Previous.Eye.X,Shot.Eye.Y-Previous.Eye.Y,Shot.Eye.Z-Previous.Eye.Z)<2.);
        Previous=Shot;
        for (int I=0;I<Props.Num();++I)
        {
            const auto* A=Props[I];
            assert(A->Visible==X::Show(V,I));
            if (A->Visible)
                assert(Near(A->Location,At(X::PiecePosition(V,I))) && !A->Rotation.Yaw && !A->Rotation.Pitch);
        }
        assert(Props[X::Workshop]->Visible && Props[X::Bench]->Visible);
        for (int Channel=1;Channel<=3;++Channel)
        {
            const auto* Pad=Props[X::Pad1+Channel-1];
            assert(Pad->Visible==(V.Marked(Channel) || (V.Hit && Channel==V.Channel)));
            if (Pad->Visible) assert(Near(Pad->Location,{44.,-69.+8.*(Channel-2),102.18}));
        }
        const auto* Cursor=Props[X::Cursor];
        const bool Preview=Frame>=41*Hz && Frame<45*Hz;
        assert((V.Now==P::Preview)==Preview);
        assert(Cursor->Visible==(V.Listening() || Preview));
        assert(Props[X::FullScreen]->Visible==(Frame>=30*Hz && Plan==1));
        assert(Props[X::ShortScreen]->Visible==(Frame>=30*Hz && Plan==2));
        if (Preview)
        {
            const double Y=6.-5.39+10.78*(Frame-41*Hz)/(4.*Hz);
            assert(Near(Cursor->Location,{44.,Y,101.30}));
            assert(Shot.Cut==(Frame<43*Hz ? 214:204));
        }
        if (V.Listening())
        {
            assert(V.Channel>=1 && V.Channel<=3 && !V.Assist);
            if (!V.T) Sequence=10*Sequence+V.Channel;
            const double Y=(V.Channel==2 ? 6.:-28.)-5.39+10.78*Listen[V.Channel-1]/(5.*Hz);
            assert(Near(Cursor->Location,{44.,Y,101.14}));
            ++Listen[V.Channel-1];
            assert(!V.Marked(V.Channel));
            if (V.Channel==3) assert(V.Mask==3);
        }
        Windows+=V.Window();
        if (V.Now==P::Voices)
        {
            assert(V.Mask==7 && !V.Pick);
            const auto Speaker=V.Part()==0 ? X::Voice::Viper:V.Part()==1 ? X::Voice::Dyusha:
                V.Part()==2 ? X::Voice::Tsarev:X::Voice::Utug;
            assert(V.Speaker()==Speaker);
            ++Voices[V.Part()];
        }
        if (V.Now==P::Copy)
        {
            assert(V.Mask==7 && V.Pick==Plan);
            ++Copy;
        }
        WallReview::Next(N,Plan,Frame*(120/Hz),Hz);
        assert(M.UpdateStarlet());Seen|=Verify(M);
    }
    assert(V.Ready() && V.Mask==7 && V.Pick==Plan && Sequence==(Plan==1 ? 123:213));
    for (int Count:Listen) assert(Count==5*Hz);
    for (int Count:Voices) assert(Count==2*Hz);
    assert(Copy==4*Hz && Windows==3*(Hz/5+1));
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%03llx\n",Hz,Plan,46*Hz,M.User.Cuts,Sequence,
        Listen[0],Listen[1],Listen[2],Windows,Voices[0]+Voices[1]+Voices[2]+Voices[3],Copy,Seen);
    N=Start;
    assert(M.UpdateStarlet() && !V.Mask && !V.Pick);
    Verify(M);M.StopStarlet();Restored(M,Ticking);
    assert(M.WallStops==1 && !M.LetterStops && !M.DuetStops);
    for (const auto* Part:Props) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
static unsigned long long Miss(int Hz)
{
    unsigned long long Seen=0;
    APosadkaMode M(false);
    auto& N=M.Motel;
    N=WallReview::Start(1);
    auto& V=N.Dub;
    assert(M.StartStarlet());
    const auto StepOnce=[&](int Key,bool E)
    {
        V.Advance(1./Hz,Key,E);
        N.Clock=V.Clock;N.T=V.T;
        assert(M.UpdateStarlet());Seen|=Verify(M);
    };
    for (int I=0;I<4*Hz;++I) StepOnce(0,false);
    for (int Channel:{1,2,3})
    {
        assert(V.Now==P::Select && V.Mask==(1<<(Channel-1))-1);
        if (Channel<3) {StepOnce(3,false);assert(V.Now==P::Select);}
        StepOnce(Channel,false);assert(V.Listening() && V.Channel==Channel);
        StepOnce(0,true);assert(V.Now==P::Miss && !V.Marked(Channel));
        StepOnce(1,false);
        for (int I=1;I<2*Hz;++I)
        {
            assert(V.Now==P::Miss && !M.StarletParts[X::Cursor]->Visible);
            StepOnce(0,false);
        }
        assert(V.Now==P::Select);
        StepOnce(Channel,false);
        for (int I=0;I<5*Hz && V.Listening();++I) StepOnce(0,false);
        assert(V.Now==P::Miss && !V.Marked(Channel));
        StepOnce(2,false);
        for (int I=1;I<2*Hz;++I)
        {
            assert(V.Now==P::Miss && !V.Assist);
            StepOnce(0,false);
        }
        assert(V.Listening() && V.Assist && V.T==0.);
        for (int I=0;I<15*Hz;++I) StepOnce(0,false);
        assert(V.Assist && V.Listening() && V.Window() && !V.Hit);
        assert(!M.StarletParts[X::Pad1+Channel-1]->Visible);
        assert(Near(M.StarletParts[X::Cursor]->Location,{44.,(Channel==2 ? 6.:-28.)+5.39,101.14}));
        StepOnce(0,true);
        assert(M.StarletParts[X::Pad1+Channel-1]->Visible);
        for (int I=0;I<Hz && V.Listening();++I) StepOnce(0,false);
        assert(V.Now==(Channel==3 ? P::Voices:P::Select) && V.Marked(Channel));
    }
    for (int I=0;I<8*Hz;++I) StepOnce(0,false);
    assert(V.Now==P::Choose);
    StepOnce(3,false);assert(V.Now==P::Voices && !V.Pick);
    M.StopStarlet();Restored(M,true);
    return Seen;
}
static void Reject()
{
    for (int Fail=0;Fail<14;++Fail)
    {
        APosadkaMode M(false);
        M.Motel=WallReview::Start(2);
        if (!Fail) M.Motel.Dub={};
        if (Fail==1) M.Stage.FailRoom=true;
        if (Fail==2) M.Stage.FailAt=X::Pad2;
        if (Fail==3) M.Stage.FailEye=true;
        if (Fail<4) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==4) M.StarletParts[X::Cursor]->Alive=false;
            if (Fail==5) M.StarletLights[4]->Alive=false;
            if (Fail==6) M.User.View=&M.Other;
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Dub={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::Bench]->Alive=false;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.WallStops==1 && !M.LetterStops && !M.DuetStops);
    }
}
}
static int WallCases()
{
    WallWorld::Reject();
    std::puts("hz,plan,frames,cuts,sequence,wall_frames,pipe_frames,difference_frames,hit_frames,voice_frames,copy_frames,cuts_hex");
    for (int Hz:{30,60,120})
    {
        auto Seen=WallWorld::Miss(Hz);
        for (int Plan:{1,2}) Seen|=WallWorld::Run(Plan,Hz);
        assert(Seen==0x7ff);
    }
    return 0;
}
