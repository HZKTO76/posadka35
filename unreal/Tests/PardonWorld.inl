// №90. Проверяем реальные StartStarlet/UpdateStarlet/StopStarlet на объектах UE из StarletWorld.cpp.
namespace PardonWorld
{
namespace X=PosadkaPardon;
using P=X::Phase;
using Hero=PosadkaStory::Hero;

static void Reject()
{
    // Две соседние стороны передачи. Ведущий в машине и требуемый герой
    // при холодном старте, затем потеря того же соответствия после входа.
    for (bool Before:{true,false})
    {
        const auto State=PardonReview::At(1,Before ? 59.:61.);
        assert(State.Pardon.Now==(Before ? P::Switch:P::Raid));
        const auto Lead=Before ? Hero::Tsarev:Hero::Utyug;
        const auto Wrong=Before ? Hero::Utyug:Hero::Tsarev;
        for (int Fail=0;Fail<28;++Fail)
        {
            APosadkaMode M(Fail==0);
            M.Motel=State;
            M.Story.Lead=Fail==10 ? Wrong:Lead;
            if (Fail==1) M.Motel.Pardon={};
            if (Fail==2) M.Stage.FailRoom=true;
            if (Fail==3) M.Stage.FailAt=X::Plaza;
            if (Fail==4) M.Stage.FailAt=X::Drive;
            if (Fail==5) M.Stage.FailAt=X::Total-1;
            if (Fail==6) M.Stage.FailEye=true;
            if (Fail==7) M.User.Refuse=true;
            if (Fail==8) M.Walker=&M.Foot;
            if (Fail==9) M.Parked.Overturned=true;
            if (Fail<=10) assert(!M.StartStarlet());
            else
            {
                assert(M.StartStarlet());
                Verify(M);
                if (Fail==11) M.Story.Lead=Wrong;
                if (Fail==12) M.Motel.Pardon={};
                if (Fail==13) M.Walker=&M.Foot;
                if (Fail==14) M.StarletFriend->Utug=false;
                if (Fail==15) M.StarletPatient->Utug=true;
                if (Fail==16) M.User.View=&M.Other;
                if (Fail==17) M.User.Pawn=&M.Other;
                if (Fail==18) M.StarletParts.pop_back();
                if (Fail==19) M.StarletLights.back()->Alive=false;
                if (Fail==20) M.StarletEye->Destroy();
                if (Fail==21) M.StarletRoom->Destroy();
                if (Fail==22) M.StarletParts[X::Drive]->Alive=false;
                if (Fail==23) M.StarletParts[X::Watch]->Alive=false;
                if (Fail==24) M.StarletParts[X::Cursor]->Alive=false;
                if (Fail==25) M.StarletParts[X::Uniform]->Alive=false;
                if (Fail==26) M.StarletParts[X::Door]->Alive=false;
                if (Fail==27) M.Motel=PardonReview::At(1,Before ? 61.:59.);
                assert(!M.UpdateStarlet());
            }
            M.StopStarlet();Restored(M,true);
            assert(M.PardonStops==1 && !M.RotorStops && !M.LandingStops);
            assert(M.Story.Lead==(Fail==10 || Fail==11 ? Wrong:Lead));
            if (Fail==16) assert(M.User.View==&M.Other);
            if (Fail==17) assert(M.User.View==M.User.Pawn);
        }
    }
}

static void Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    N=PardonReview::Start(Plan);
    auto& V=N.Pardon;
    const auto Start=N;
    const auto D=PardonReview::Path(Plan);
    M.Story.Lead=Hero::Tsarev;
    const bool Ticking=M.Car->Ticking=Plan%2==0;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    const auto* Writer=M.StarletPatient;
    const auto* Friend=M.StarletFriend;
    assert(Parts.Num()==X::Total && Lights.Num()==8 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    const int Frames=PardonReview::Ticks/(120/Hz);
    unsigned long long Seen=0;
    int Transfers=0,Scan=0,Clue=0,Hand=0,Raid=0,Red=0,Blue=0;
    double LastClock=0.,Disc=38.,Door=0.,Step=0.;
    for (int I=0;I<Frames;++I)
    {
        const bool Room=I>=60*Hz;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient==Writer && M.StarletFriend==Friend && !M.PardonStops);
        assert(Writer->Visible==!Room && Friend->Visible==Room && !Writer->Utug && Friend->Utug);
        assert(V.Rescue==D.Rescue && V.Roma==D.Roma);
        assert(V.WantsFriend()==Room && M.Story.Lead==(Room ? Hero::Utyug:Hero::Tsarev));
        Seen|=Verify(M);
        for (int J=0;J<Lights.Num();++J)
            assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        assert(Parts[X::Plaza]->Visible==!Room && Parts[X::Suite]->Visible==Room);
        assert(Parts[X::Cursor]->Visible==(V.Now==P::Scan));
        assert(Parts[X::VoiceMail]->Visible==(V.Now==P::Message && D.Pick==2));
        if (V.Now==P::Scan)
        {
            ++Scan;
            assert(V.Sample==int(I>=21*Hz) && Parts[X::Playback]->Visible);
            const auto Offset=Parts[X::Cursor]->Location-Parts[X::Phone]->Location;
            assert(std::abs(std::sqrt(Offset.SizeSquared())-(V.Sample ? 0.:3.86))<1.e-6);
        }
        if (V.Now==P::Clue) ++Clue;
        if (V.Now>P::Scan) assert(V.Heard==D.Heard);
        if (V.Now>=P::Message) assert(V.Pick==D.Pick);
        if (V.Now==P::Pass)
        {
            ++Hand;
            assert(Parts[X::Watch]->Visible && !Parts[X::Phone]->Visible);
            assert(std::abs(V.Held-std::max(0.,I/double(Hz)-44.))<1.e-6);
        }
        if (V.Now>=P::Pass && !Room)
        {
            // На передаче диск проходит 17 см под рукой Царёва, затем
            // ещё 43 см под рукой Гоши. При склейке он остаётся на столе.
            const auto* Drive=Parts[X::Drive];
            assert(Drive->Visible && Drive->Location.X>=Disc-1.e-6);
            Step=std::max(Step,Drive->Location.X-Disc);
            Disc=Drive->Location.X;
            assert(std::abs(Drive->Location.Z-X::Level-.009)<1.e-6);
            if (V.Now==P::Trap && V.T<.26) assert(std::abs(Disc-55.)<1.e-6);
        }
        if (Room)
        {
            assert(!Parts[X::Drive]->Visible && Parts[X::Door]->Visible);
            assert(Parts[X::Door]->Rotation.Yaw<=Door+1.e-6);
            Door=Parts[X::Door]->Rotation.Yaw;
            if (V.Now==P::Raid) ++Raid;
        }
        if (Room || !Parts[X::Uniform]->Visible)
            assert(!Lights[4]->Power && !Lights[5]->Power);
        else
        {
            Red+=Lights[5]->Power>Lights[4]->Power;
            Blue+=Lights[4]->Power>Lights[5]->Power;
        }
        if (I) assert(std::abs(V.Clock-LastClock-1./Hz)<1.e-7);
        LastClock=V.Clock;
        const int Old=M.StarletCut,Cuts=M.User.Cuts;
        const auto Was=V.Now;
        PardonReview::Next(N,Plan,I*120/Hz,Hz);
        if (Was==P::Switch && V.Now==P::Raid)
        {
            assert(I+1==60*Hz);
            M.Story.Lead=Hero::Utyug;
            ++Transfers;
        }
        assert(M.UpdateStarlet() && M.User.Cuts==Cuts+int(Old!=M.StarletCut));
    }
    assert(Transfers==1 && V.Ready() && V.Pick==D.Pick);
    assert(Scan==6*Hz && Clue==(D.Heard ? 6:0)*Hz && Hand==3*Hz && Raid==12*Hz);
    assert(std::abs(Disc-98.)<1.e-6 && Step*Hz<=84. && std::abs(Door+106.)<1.e-6);
    assert(Red>Hz && Blue>Hz && Parts[X::Helmet]->Visible);
    const auto Bit=[](int Cut){return 1ull<<(Cut-940);};
    const auto Expected=(Bit(967)-1)^Bit(D.Pick==1 ? 951:950)^(D.Heard ? 0ull:Bit(947)|Bit(948));
    assert(Seen==Expected && M.User.Cuts==(D.Heard ? 26:24));
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.6f,%.6f,%07llx\n",
        Hz,Plan,D.Rescue,D.Roma,D.Heard,D.Pick,Frames,M.User.Cuts,Scan,Clue,Hand,Raid,Step,Door,Seen);

    // Из пентхауса назад к звонку на площади. Новое решение можно
    // принять с тем же результатом прослушивания. Повтор его сбрасывает.
    V.Advance(1./Hz,0,false,true);
    N.Clock=V.Clock;N.T=V.T;
    M.Story.Lead=Hero::Tsarev;
    assert(V.Now==P::Choice && !V.Pick && V.Heard==D.Heard && M.UpdateStarlet());
    Verify(M);
    N=Start;
    assert(M.UpdateStarlet());Verify(M);
    assert(!V.Heard && Writer->Visible && !Friend->Visible && Parts[X::Phone]->Visible);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.PardonStops==1 && !M.LandingStops && !M.RotorStops);
    assert(M.User.View==M.User.Pawn && !Writer->Alive && !Friend->Alive && M.Story.Lead==Hero::Tsarev);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
}
}

static int PardonCases()
{
    PardonWorld::Reject();
    std::puts("hz,plan,rescue89,roma86,heard,pick,frames,cuts,scan_frames,clue_frames,pass_frames,raid_frames,disc_step_cm,door_yaw_deg,shots_hex");
    for (int Hz:{30,60,120})
        for (int I=1;I<=PardonReview::Plans;++I) PardonWorld::Run(I,Hz);
    return 0;
}
