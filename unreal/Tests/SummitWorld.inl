// №93. Царёв сажает вертолёт, Утюг открывает дверь. Владелец
// управления меняется один раз, актёры и камера остаются на месте.
namespace SummitWorld
{
namespace X=PosadkaSummit;
using P=X::Phase;
using Hero=PosadkaStory::Hero;

static void Begin(APosadkaMode& M,int Plan)
{
    M.Story.Lead=Hero::Tsarev;
    auto& N=M.Motel;
    N.Number=93;N.Now=Step::Bed;N.T=N.Clock=0.;
    for (int I=1;I<=DeskReview::Plans;++I)
    {
        auto Book=DeskReview::Book(I);
        assert(Book.Record(DeskReview::Path(I).Pick,true));
        Book.Answered=DeskReview::Path(I).Matched;
        assert(Book.Record(Plan,false));
        if (Book.Extra(86)==(Plan==2) && (Plan==1 || Book.Extra(91))) {N.Summit.Begin(Book);break;}
    }
    assert(N.Summit.Active() && !N.Summit.WantsFriend());
    M.VoiceTail.Arm(2.);
}

static void Release(APosadkaMode& M,bool Ticking,bool Resume=true)
{
    const auto Lead=M.Story.Lead;
    const int Cuts=M.User.Cuts;
    M.StopStarlet(Resume);
    Restored(M,Ticking && Resume);
    if (!Resume) assert(M.User.Cuts==Cuts);
    assert(M.Story.Lead==Lead && !M.Motel.Summit.Active());
    assert(!M.VoiceTail.End && M.SummitStops==1 && !M.TermsCaptain);
    for (const auto& Room:M.Stage.Rooms)
    {
        for (const auto& A:Room.Meshes) assert(!A.Alive);
        for (const auto& A:Room.Lamps) assert(!A.Alive);
        for (const auto& A:Room.Cast) assert(!A.Alive);
    }
}

static void PartWays(int Plan,int Hz,int Pick)
{
    APosadkaMode M(false);
    Begin(M,Plan);
    auto& N=M.Motel;
    auto& V=N.Summit;
    auto Book=DeskReview::Book(1);
    for (int I:{4,12,22,24,45,49,66,76}) Book.Choice[I]=2;
    assert(Book.Record(DeskReview::Choice(1),true) && Book.Record(Plan,false));
    V.Begin(Book);
    assert(V.Split && V.Arrive());
    M.Story.Lead=Hero::Utyug;
    const bool Ticking=M.Car->Ticking;
    assert(M.StartStarlet() && !M.TermsCaptain);
    const auto* Eye=M.StarletEye;
    const auto* Writer=M.StarletPatient;
    const auto* Friend=M.StarletFriend;
    int Frames=0,Flashes=0;
    bool Lit=false;
    while (true)
    {
        assert(++Frames<28*Hz);
        N.T=V.T;N.Clock=V.Clock;
        assert(M.UpdateStarlet());
        Verify(M);
        assert(M.StarletEye==Eye && M.StarletPatient==Writer && M.StarletFriend==Friend);
        assert(!M.TermsCaptain && M.StarletParts.Num()==X::Splash);
        for (int I=X::Weapons;I<X::Splash;++I) assert(!M.StarletParts[I]->Visible);
        const bool Flash=M.StarletLights[X::FlareLight]->Power>0.f;
        if (Flash)
        {
            assert(V.AtApart() && Pick==2 && V.T>=4.89999 && V.T<4.965);
            const auto& L=M.StarletLights[X::FlareLight]->Location;
            const auto A=X::Where(V,false);
            assert(std::hypot(L.X-A.X,L.Y-A.Y,L.Z-120.)<175.);
        }
        Flashes+=Flash && !Lit;
        Lit=Flash;
        if (V.Now==P::LastFrame) break;
        if (V.SwitchBack()) {V.Pass=false;M.Story.Lead=Hero::Tsarev;V.Cut(P::Select);continue;}
        if (V.Now==P::Select) {assert(V.Decide(Pick,false,false));continue;}
        if (V.CanAgree()) {assert(V.Decide(0,true,false));continue;}
        V.Advance(1./Hz,0,false,false);
    }
    assert(V.AtApart() && V.ApartTime()==9. && Flashes==(Pick==2));
    assert(M.Story.Lead==Hero::Tsarev && !V.WantsFriend());
    Release(M,Ticking);
}

static void Stalls()
{
    for (int Pick:{1,2,3}) for (int Offset=1;Offset<=100;++Offset)
    {
        X::Take V;
        V.Pick=Pick;
        V.DealMade=true;
        V.Cut(P::Stairs);
        V.Advance(.001*Offset,0,false,false);
        int Peaks=0;
        while (V.Now==P::Stairs)
        {
            if (PosadkaStairs::Pulse(V)>0.f) ++Peaks;
            V.Advance(.1,0,false,false);
        }
        assert(Peaks==(Pick==1 ? 2:Pick==2 ? 1:3));
        assert(PosadkaStairs::Pulse(V)==0.f);
    }
}

static void Reject()
{
    for (int Fail=0;Fail<21;++Fail)
    {
        APosadkaMode M(Fail==0);
        Begin(M,1);
        if (Fail==1) M.Motel.Summit={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Door;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==6) M.Parked.Overturned=true;
        if (Fail==7) M.Story.Lead=Hero::Utyug;
        if (Fail<=7) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            Verify(M);
            if (Fail==8) M.Walker=&M.Foot;
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletPatient->Utug=true;
            if (Fail==11) M.User.View=&M.Other;
            if (Fail==12) M.User.Pawn=&M.Other;
            if (Fail==13) M.StarletParts.pop_back();
            if (Fail==14) M.StarletLights.back()->Alive=false;
            if (Fail==15) M.StarletEye->Destroy();
            if (Fail==16) M.StarletRoom->Destroy();
            if (Fail==17) M.StarletParts[X::Door]->Alive=false;
            if (Fail==18) M.Story.Lead=Hero::Utyug;
            if (Fail==19) M.Motel.Summit={};
            if (Fail==20) M.TermsCaptain->Captain=false;
            assert(!M.UpdateStarlet());
        }
        Release(M,true);
        if (Fail==11) assert(M.User.View==&M.Other);
        if (Fail==12) assert(M.User.View==M.User.Pawn);
    }
}

// Срез после передачи. Неверный ведущий, прерывание карты и
// повтор без пересоздания персонажей во время открывания двери.
static void Interrupt()
{
    for (int Exit=0;Exit<3;++Exit)
    {
        APosadkaMode M(false);
        Begin(M,2);
        assert(M.StartStarlet());
        const auto* Eye=M.StarletEye;
        const auto* Friend=M.StarletFriend;
        const auto* Writer=M.StarletPatient;
        auto& N=M.Motel;
        auto& V=N.Summit;
        V.Cut(P::Relay);
        V.Handover(true);
        assert(V.WantsFriend());
        if (!Exit) assert(!M.UpdateStarlet());
        else
        {
            M.Story.Lead=Hero::Utyug;
            assert(M.UpdateStarlet());
            Verify(M);
            V.Advance(.01,0,false,true);
            assert(V.CodeUsed);
            for (int I=0;I<22;++I) V.Advance(.1,0,false,false);
            N.T=V.T;N.Clock=V.Clock;
            assert(M.UpdateStarlet());
            Verify(M);
            assert(M.StarletParts[X::Door]->Location.Y>0.);
            if (Exit==2)
            {
                Begin(M,2);
                assert(M.UpdateStarlet() && M.StarletEye==Eye);
                Verify(M);
                assert(M.StarletFriend==Friend && M.StarletPatient==Writer);
                assert(M.StarletParts[X::Door]->Location.Y==0.);
            }
        }
        Release(M,true,Exit!=1);
    }
}

#include "TwoYearsWorld.inl"
#include "LegacyWorld.inl"
#include "ShoreWorld.inl"

static void Run(int Plan,int Hz,int Number)
{
    APosadkaMode M(false);
    Begin(M,Plan);
    auto& N=M.Motel;
    auto& V=N.Summit;
    // Для третьего исхода проверяем все три версии кассеты.
    if (V.AtTower() && Number==3) V.DuoCredit=Hz==120;
    const bool Ticking=M.Car->Ticking=Plan==2;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lamps=M.StarletLights;
    const auto* Eye=M.StarletEye;
    const auto* Writer=M.StarletPatient;
    const auto* Friend=M.StarletFriend;
    int Frames=0,Cuts=0,Transfers=0,Opening=0;
    double Travel=0.;
    bool MovingLight=false,ChangedPower=false;
    std::vector<FVector> Locations;
    std::vector<float> Powers;
    for (const auto* L:Lamps) {Locations.push_back(L->Location);Powers.push_back(L->Power);}
    Verify(M);
    while (V.Now!=P::End)
    {
        assert(++Frames<60*Hz);
        const int Last=M.StarletCut,Before=M.User.Cuts;
        if (V.Now==P::Relay && V.T>1.)
        {
            V.Handover(false);
            assert(!V.Pass && V.Blocked && M.Story.Lead==Hero::Tsarev);
            assert(M.UpdateStarlet());
            Verify(M);
            V.Handover(true);
            assert(!V.Blocked && V.WantsFriend());
            M.Story.Lead=Hero::Utyug;
            ++Transfers;
        }
        const int Axis=std::abs(V.Offset+.31*V.Speed)<16. ? 0:V.Offset+.31*V.Speed>0. ? -1:1;
        const bool Retry=Plan==2 && !V.Attempts;
        const bool Hit=V.Now==P::Hold ? (Retry ? V.T>.5:V.Ready() && V.T>2.1):
            V.Now==P::Listen && V.T>=V.BeatAt();
        V.Advance(1./Hz,Retry ? 0:Axis,Hit,V.Now==P::Listen && V.Known && V.T>.83);
        N.T=V.T;N.Clock=V.Clock;
        assert(M.UpdateStarlet());
        Verify(M);
        Cuts+=Last!=M.StarletCut;
        assert(M.User.Cuts==Before+int(Last!=M.StarletCut));
        assert(M.StarletEye==Eye && M.StarletParts==Parts && M.StarletLights==Lamps);
        assert(M.StarletPatient==Writer && M.StarletFriend==Friend);
        assert((M.Story.Lead==Hero::Utyug)==V.WantsFriend());
        for (int I=0;I<M.StarletLights.Num();++I)
        {
            const auto* Light=M.StarletLights[I];
            MovingLight|=!Near(Light->Location,Locations[I]);
            ChangedPower|=Light->Power!=Powers[I];
        }
        const auto* Door=M.StarletParts[X::Door];
        if (V.Now==P::Unlock)
        {
            assert((M.StarletLights[13]->Power>0.)==(V.CodeUsed && V.T>=.94));
            if (V.T<1.54) assert(M.StarletCut==(V.CodeUsed ? 1043:1041));
        }
        if (V.Now>=P::Unlock)
        {
            assert(Door->Visible && Door->Location.Y>=Travel && Door->Location.Y<=185.);
            Travel=Door->Location.Y;
            Opening+=Travel>0. && Travel<185.;
        }
        else if (Door->Visible) assert(Door->Location.Y==0.);
    }
    assert(Transfers==1 && V.WantsFriend() && V.CodeUsed==(Plan==2));
    assert(V.Taps==(Plan==2 ? 0:2) && V.Attempts==Plan-1);
    assert(MovingLight && ChangedPower);
    assert(Travel==185. && Opening>Hz/2 && Cuts>1);
    if (Number==2) std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%.1f\n",Hz,Plan,Frames,Cuts,V.Attempts,
                Transfers,V.Taps,int(V.CodeUsed),Opening,Travel);
    assert(V.EnterOffice() && !V.EnterOffice());
    int InsideFrames=0;
    double Height=0.;int Flashes=0;
    do
    {
        assert(++InsideFrames<40*Hz);
        N.T=V.T;N.Clock=V.Clock;
        assert(M.UpdateStarlet());
        Verify(M);
        assert(M.StarletEye==Eye && M.StarletParts==Parts && M.StarletLights==Lamps);
        assert(M.StarletPatient==Writer && M.StarletFriend==Friend && V.WantsFriend());
        assert(!M.StarletParts[X::Door]->Visible && M.StarletParts[X::Room+int(PosadkaDisc::Drive)]->Visible);
        for (int I=0;I<X::FinalLight-1;++I)
            assert((M.StarletLights[I]->Power>0.)==(I>=PosadkaDisc::RoofLamps));
        for (int I=X::FinalLight;I<M.StarletLights.Num();++I) assert(!M.StarletLights[I]->Power);
        if (M.StarletLights[X::FinalLight-1]->Power>0.f)
        {
            assert(!V.DealMade && V.Now==P::Leave && V.T>=.99999 && V.T<1.083);
            ++Flashes;
        }
        Height=std::max(Height,M.StarletParts[X::Room+int(PosadkaDisc::Drive)]->Location.Z);
        if (V.Now==P::Done) break;
        V.Advance(1./Hz,V.Now==P::Choice ? (Plan==1 ? -1:1):0,
                  V.Now==P::Chime && V.T>=1.65 && !V.Pressed,false);
    } while (true);
    assert(Flashes==(Plan==1 ? 0:int(std::ceil(.083*Hz))));
    assert(Height>=115. && V.Signal==(Plan==1) && V.Distract==(Plan==2));
    assert(V.Arrive());
    int LastFrames=0,Bursts=0,Foam=0,TapeFrames=0;
    bool Lit=false;
    const auto* Captain=M.TermsCaptain;
    assert(bool(Captain)==V.AtTower());
    float Bright=0.f,Dim=1.e9f;
    for (;;)
    {
        assert(++LastFrames<(V.AtYears() ? 44:V.AtShore() || V.AtTape() || V.AtLegacy() ? 38:V.AtStay() ? 41:32)*Hz);
        N.T=V.T;N.Clock=V.Clock;
        assert(M.UpdateStarlet());Verify(M);
        assert(M.StarletEye==Eye && M.StarletParts==Parts && M.StarletLights==Lamps);
        assert(M.StarletPatient==Writer && M.StarletFriend==Friend);
        const int Base=V.AtTower() ? X::Splash+int(PosadkaTape::Count):
            V.CanMeet() ? X::Total:V.CanReach() ? X::Yard+1:V.AtBridge() ? X::Yard:X::Splash;
        assert(M.StarletParts.Num()==Base+(V.CanLegacy() ? int(PosadkaLegacy::Count):0));
        if (V.AtLegacy()) assert(V.Pass && !V.AtWave() && !Writer->Visible && !Friend->Visible);
        if (V.AtTape())
        {
            assert(Number==3 && V.Pass && !V.AtStairs() && !Writer->Visible && !Friend->Visible);
            assert(V.TapeCue()==(Hz==30 ? 49:Hz==60 ? 50:51));
            assert(std::abs(V.TapeTime()-double(TapeFrames)/Hz)<1.e-6);
            assert(M.StarletCut==PosadkaTape::Camera(V).Cut);
            ++TapeFrames;
        }
        for (int I=0;I<M.StarletParts.Num();++I)
        {
            bool Show=I==X::HardDisk || (I>=X::Outside && I<X::Weapons);
            if (V.AtYears()) Show=I>=X::Yard && I<X::Total;
            if (V.AtLegacy()) Show=I>=Base;
            if (V.AtStay())
            {
                assert(!Writer->Visible && Friend->Visible && Friend->Stamp==N.Clock);
                Show=PosadkaStay::Visible(V,I-X::Splash);
            }
            if (V.AtTape())
            {
                const int J=I-X::Splash;
                Show=PosadkaTape::Visible(V,J);
                if (J==PosadkaTape::Supply || J==PosadkaTape::Pickup)
                    assert(M.StarletParts[I]->Rotation.Roll==Story::Position(N,I).Roll);
            }
            if (V.AtBog())
            {
                assert(!Writer->Visible && !Friend->Visible);
                Show=PosadkaBog::Visible(V,I-X::Splash);
                if (Show)
                {
                    const auto Scale=M.StarletParts[I]->Scale;
                    assert(Scale.X==1. && Scale.Y==1. && Scale.Z==1.);
                }
            }
            if (V.AtShore() && I==X::Yard) Show=true;
            if (I>=X::Splash && I<X::Yard && (V.AtWave() || V.AtShore()))
            {
                const auto F=PosadkaWave::Surface(V,I-X::Splash);
                Show=F.Show;
                if (Show)
                {
                    const auto K=M.StarletParts[I]->Scale;
                    assert(std::abs(K.X-F.Size.X)<.0001 && std::abs(K.Y-F.Size.Y)<.0001 && std::abs(K.Z-F.Size.Z)<.0001);
                    Foam|=1<<(I-X::Splash);
                }
            }
            if (I>=X::Weapons && I<X::Splash && V.AtStairs())
            {
                Show=I==X::Weapons+2 || (Number==3 && I==X::Weapons+1 && PosadkaStairs::Armed(V,true)) ||
                    (Number!=1 && I==X::Weapons && PosadkaStairs::Armed(V,false));
                if (Show) assert(M.StarletParts[I]->Rotation.Roll==Story::Position(N,I).Roll);
            }
            assert(M.StarletParts[I]->Visible==Show);
        }
        assert(Captain==M.TermsCaptain);
        if (Captain)
        {
            assert(Captain->HasCaptain() && Captain->Visible==V.AtStairs());
            if (V.AtStairs()) assert(Captain->Stamp==N.Clock && Captain->Location.X==391.);
        }
        const bool Flash=M.StarletLights[X::FlareLight]->Power>0.f;
        Bursts+=Flash && !Lit;
        Lit=Flash;
        if (Flash)
        {
            assert(V.AtStairs() || V.AtWave());
            const auto& At=M.StarletLights[X::FlareLight]->Location;
            if (V.AtWave())
            {
                const auto Target=X::Where(V,V.T>5.3);
                assert(std::hypot(At.X-Target.X,At.Y-Target.Y,At.Z-120.)<175.);
                assert(Number==1 && ((V.T>=4.89999 && V.T<4.965) || (V.T>=5.65999 && V.T<5.725)));
            }
            else if (At.X<260.) assert(Number==3 && V.T>=5.34999 && V.T<5.415);
            else assert((V.T>=4.59999 && V.T<4.665) || (Number!=2 && V.T>=6.19999 && V.T<6.265));
        }
        int Shadows=0;
        for (int I=0;I<M.StarletLights.Num();++I)
        {
            const int J=I-X::FinalLight;
            if (M.StarletLights[I]->Shadows && M.StarletLights[I]->Power>0.f) ++Shadows;
            const float Power=M.StarletLights[I]->Power;
            if (V.AtStay())
            {
                assert((Power>0.f)==(J==2 || J==5 || J==10 || (J==11 && PosadkaStay::Message(V)) ||
                    (J==12 && PosadkaStay::Headlights(V.StayTime())>0.f)));
            }
            else if (V.AtBog() || V.AtTape()) assert((Power>0.f)==(J==2 || J==5 || J==10 || J==11));
            else if (V.AtYears()) assert((Power>0.f)==(I>=X::DawnLight && (I<X::DawnLight+5 || PosadkaTwoYears::Indicator(V.YearsTime())>0.f)));
            else if (V.AtLegacy())
            {
                if (I<X::DawnLight) assert(Power==0.f);
            }
            else if (I>=X::DawnLight) assert(Power==0.f);
            else if (I!=X::FlareLight) assert((Power>0.f)==(J>=0 && ((J>=8 && J<=10) || (J<6)==V.DealMade)));
            if (J==8 && !V.AtLegacy() && !V.AtYears() && !V.AtBog() && !V.AtTape() && !V.AtStay()) {Bright=std::max(Power,Bright);Dim=std::min(Power,Dim);}
        }
        assert(Shadows==2);
        if (V.Now==P::LastFrame) break;
        if (V.SwitchBack()) {V.Pass=false;M.Story.Lead=Hero::Tsarev;continue;}
        if (V.Now==P::Select && V.T>1.) {assert(V.Decide(Number,false,false));continue;}
        if (V.CanAgree()) {assert(V.Decide(0,true,false));continue;}
        const bool Hit=V.CanShare() || (V.CanFeed() && !V.Feed) || (V.CanCopy() && !V.CopyTape);
        V.Advance(1./Hz,0,V.OnWaveBeat() || (Hit && Hz!=30),false);
    }
    assert(TapeFrames==(V.AtTower() && Number==3 ? 6*Hz+1:0));
    if (TapeFrames)
    {
        assert(V.AtTape() && V.TapeTime()==6. && !V.Cue());
        assert(M.StarletParts[X::Splash+int(PosadkaTape::Local)]->Visible==(Hz==30));
        assert(M.StarletParts[X::Splash+int(PosadkaTape::Tsarev)]->Visible==(Hz!=30));
        assert(M.StarletParts[X::Splash+int(PosadkaTape::Utug)]->Visible==(Hz==120));
    }
    assert(Bright>15.f*Dim);
    assert(Bursts==(V.AtBridge() ? (Number==1 ? 2:0):Number==2 ? 1:Number==3 ? 3:2));
    if (V.AtBridge()) assert(V.Rhythm && (V.Reunited() ? V.AtYears():V.Reached() ? V.AtShore():V.MoneyForCar ? V.AtLegacy():V.AtWave()));
    assert(Foam==(!V.AtBridge() || Number==1 ? 0:V.WaveEnding==5 ? 27:63));
    Begin(M,Plan);
    assert(M.UpdateStarlet());
    Verify(M);
    assert(M.StarletEye==Eye && M.StarletParts[X::Door]->Visible && !M.StarletParts[X::Room]->Visible);
    V.Cut(P::Relay);V.Handover(true);M.Story.Lead=Hero::Utyug;
    V.Cut(P::Grab);assert(M.UpdateStarlet());Verify(M);
    Release(M,Ticking);
    assert(M.Story.Lead==Hero::Utyug && M.User.View==M.Car);
}
}
static int SummitCases()
{
    SummitWorld::Stalls();
    SummitWorld::Reject();
    SummitWorld::Interrupt();
    std::puts("hz,plan,frames,cuts,go_arounds,transfers,taps,code,opening_frames,travel_cm");
    for (int Hz:{30,60,120}) {
        for (int I:{1,2,3}) SummitWorld::Run(1,Hz,I);
        SummitWorld::Run(2,Hz,1);
        SummitWorld::Run(2,Hz,2);
        for (bool Answered:{false,true}) for (bool Knock:{false,true}) SummitWorld::Shore(Hz,Answered,Knock);
        for (bool Local:{false,true})
        {
            SummitWorld::Years(Hz,Local);
            for (int Pick:{1,2}) SummitWorld::Legacy(Hz,Local,Pick);
        }
        for (int Plan:{1,2}) for (int Pick:{1,2,3}) SummitWorld::PartWays(Plan,Hz,Pick);
    }
    return 0;
}
