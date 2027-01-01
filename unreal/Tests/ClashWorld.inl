// №92. Запускаем настоящий PosadkaClashWorld.cpp в минимальном мире UE.
// Проверяем и обычный выход, и остановку в любой стадии сборки объектов.
namespace ClashWorld
{
namespace C=PosadkaClash;
using P=C::Phase;
using Hero=PosadkaStory::Hero;

static void Begin(APosadkaMode& M,int Plan)
{
    Loaded.clear();Missing=-1;MissingGlass=false;
    M.Parked.Home.Location={739.,173.,-57.};
    M.Civilians.Add(&M.CarA);
    M.Patrols.Add(&M.CarB);
    auto B=DeskReview::Book(Plan);
    const auto D=DeskReview::Path(Plan);
    assert(B.Record(D.Pick,true) && B.Page==92);
    B.Answered=D.Matched;
    M.Motel.Now=Step::Bed;M.Motel.Number=92;
    M.Story.Lead=Plan%2 ? Hero::Tsarev:Hero::Utyug;
    M.Motel.Clash.Begin(B,Plan%2==0);
}

static void VerifyVehicle(const USceneComponent* Part,const C::Drive::Vehicle& Pose)
{
    assert(IsValid(Part) && Part->Registered && Part->Visible);
    assert(Near(Part->Location,{Pose.X,Pose.Y,Pose.Z}));
    assert(Part->Rotation.Pitch==Pose.Pitch && Part->Rotation.Yaw==Pose.Yaw && Part->Rotation.Roll==Pose.Roll);
}

static void Stop(APosadkaMode& M,bool Ticking)
{
    const auto Lead=M.Story.Lead;
    M.StopStarlet();
    Restored(M,Ticking);
    assert(!M.bClashStream && M.Story.Lead==Lead && !M.Motel.Clash.Active());
    assert(!M.DeskStops && M.BendStops==1);
    for (const auto& Room:M.Stage.Rooms)
    {
        for (const auto& A:Room.Cars) assert(!A.Alive);
        for (const auto& A:Room.Meshes) assert(!A.Alive);
        for (const auto& A:Room.Lamps) assert(!A.Alive);
        for (const auto& A:Room.Cast) assert(!A.Alive);
    }
}

static void Reject()
{
    for (int I=0;I<C::Count;++I)
    {
        APosadkaMode M(false);
        Begin(M,1);
        if (I<C::Patrol) M.Stage.FailAt=I;
        else Missing=I-C::Patrol;
        assert(!M.StartClashWorld() && !M.Regions.Num());
        Stop(M,true);
    }
    for (int Fail=0;Fail<34;++Fail)
    {
        APosadkaMode M(Fail==0);
        Begin(M,2);
        if (Fail==1) M.Motel.Clash={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailEye=true;
        if (Fail==4) M.User.Refuse=true;
        if (Fail==5) M.Parked.Overturned=true;
        if (Fail==6) M.FailStream=1;
        if (Fail==29) M.PassAudio=nullptr;
        MissingGlass=Fail==7;
        if (Fail<=7) assert(!M.StartClashWorld());
        else
        {
            assert(M.StartClashWorld());
            if (Fail==8) M.StarletRoom->Destroy();
            if (Fail==9) M.StarletEye->Destroy();
            if (Fail==10) M.User.View=&M.Other;
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.Motel.Clash={};
            if (Fail==13) M.StarletPatient->Utug=true;
            if (Fail==14) M.StarletFriend->Utug=false;
            if (Fail==15) M.StarletParts.pop_back();
            if (Fail==16) M.StarletLights.pop_back();
            if (Fail==17) M.SpotCars.pop_back();
            if (Fail==18) M.StarletLights[0]->Alive=false;
            if (Fail==19) M.StarletParts[C::Crushed]->Alive=false;
            if (Fail==20) M.StarletParts[C::Flat]->Alive=false;
            if (Fail==21) M.StarletParts[C::Right]->Alive=false;
            if (Fail==22) M.SpotCars.back()->Alive=false;
            if (Fail==23) M.StarletParts[C::Left]->Registered=false;
            if (Fail==24) M.SpotCars[0]->Model=nullptr;
            if (Fail==25) M.SpotCars[2]->Registered=false;
            if (Fail==26) M.Motel.Now=Step::Closed;
            if (Fail==27) M.Walker=&M.Foot;
            if (Fail==28) M.FailStream=2;
            if (Fail==29) assert(!M.Audio.Muted && M.UpdateClashWorld());
            if (Fail==31)
            {
                M.StarletEye->Destroy();M.StarletEye=nullptr;
                M.User.View=M.User.Pawn;
                assert(!M.UpdateClashWorld());
            }
            if (Fail==32) M.Civilians.Add(nullptr);
            if (Fail==33) M.Patrols.Add(nullptr);
            if (Fail==30)
            {
                // При завершении карты не возвращаем камеру и не грузим город.
                M.StopStarlet(false);
                Restored(M,false);
                assert(!M.Refresh && M.Regions.Num()==1 && M.BendStops==1);
                continue;
            }
            if (Fail<28) assert(!M.UpdateClashWorld());
        }
        const bool Streamed=M.Regions.Num()!=0;
        Stop(M,true);
        assert(M.User.View==(Fail==10 ? &M.Other:M.User.Pawn));
        assert(M.Regions.Num()==(Streamed ? 2:0));
        assert(M.Refresh==int(Streamed && (Fail<27 || Fail==31)));
    }
}

static void VerifyClash(const APosadkaMode& M)
{
    const auto& V=M.Motel.Clash;
    const auto* Room=M.StarletRoom;
    const auto* Coach=M.StarletParts[C::Coach];
    assert(M.StarletParts.Num()==C::Patrol && M.SpotCars.Num()==5 && M.StarletLights.Num()==6);
    assert(Near(Room->Home.Location,{C::Road::X,C::Road::Y,0.}) && Room->Home.Rotation.Yaw==C::Road::Yaw);
    assert(M.User.View==M.StarletEye && M.User.Pawn==M.Car && !M.Car->Ticking);
    assert(Loaded.size()==5 && !M.BendStops && !M.Refresh && M.Regions.Num()==1);
    const auto Lens=C::Camera(V);
    assert(M.StarletCut==Lens.Cut && Lens.Cut>=1001 && Lens.Cut<=1008);
    const auto& View=M.StarletEye->Camera;
    assert(View.Horizontal && View.Ratio==2.39f && View.bConstrainAspectRatio && View.Fov==float(Lens.Fov));
    const auto ToWorld=[](C::Coord A)
    {
        const auto B=C::On({C::Road::X,C::Road::Y,0.,C::Road::Yaw},A);
        return FVector{B.X,B.Y,B.Z};
    };
    assert(Near(M.StarletEye->Home.Location,ToWorld(Lens.Eye)));
    assert(Near(M.StarletEye->Axis,ToWorld(Lens.Target)-ToWorld(Lens.Eye)));
    for (int I=0;I<C::Patrol;++I)
    {
        const auto* A=M.StarletParts[I];
        assert(A->Alive && A->Triangles && A->Registered && A->Owner==Room);
        const bool Inside=I>C::Coach && I<C::Tyre;
        if (Inside) assert(A->Parent==Coach);
        else {assert(A->Parent==&Room->Home);VerifyVehicle(A,C::Position(V,I));}
        if (I==C::Left || I==C::Right)
        {
            const double Side=I==C::Left ? -1.:1.;
            assert(Near(A->Location,{-215.,76.*Side,0.}) && A->Rotation.Yaw==-Side*V.DoorAngle());
        }
        else if (Inside) assert(!A->Location.SizeSquared() && !A->Placements);
        if (I==C::Pane) assert(A->Surface && A->Surface->Path=="/Game/Posadka/Materials/MI_2.MI_2");
        else assert(!A->Surface);
        if (I==C::Flat || I==C::Crushed)
            assert(A->Visible==((I==C::Crushed)==(V.ImpactAge()>1.e-6)));
        else assert(A->Visible);
    }
    for (int I=0;I<M.SpotCars.Num();++I)
    {
        const auto* A=M.SpotCars[I];
        VerifyVehicle(A,C::Position(V,C::Patrol+I));
        assert(A->Moving && !A->Solid && !A->Nav && !A->Overlap && A->Parent==&Room->Home);
        const std::string Key=C::Assets[I];
        assert(A->Model->Path=="/Game/Posadka/Meshes/SM_"+Key+".SM_"+Key);
    }
    const auto Spec=C::Lights(V);
    for (int I=0;I<M.StarletLights.Num();++I)
    {
        const auto* L=M.StarletLights[I];
        const auto& A=Spec[I];
        assert(L->Registered && L->Visible && L->Parent==&Room->Home && L->Shadows==(I==0));
        assert(L->Color.R==A.R && L->Color.G==A.G && L->Color.B==A.B && L->Range==A.Range);
        assert(L->Power==A.Power && Near(L->Location,{A.P.X,A.P.Y,A.P.Z}));
    }
    assert((Spec[2].Power>0.f)!=(Spec[3].Power>0.f));
    assert((Spec[4].Power>0.f)!=(Spec[5].Power>0.f));
    for (bool Friend:{false,true})
    {
        const auto* Actor=Friend ? M.StarletFriend:M.StarletPatient;
        const auto Mark=C::Where(V,Friend);
        assert(Actor->HasRole(Friend) && Actor->Parent==Coach && Actor->Visible && Actor->Stamp==V.Clock);
        assert(Near(Actor->Location,{Mark.X,Mark.Y,Mark.Z}) && Actor->Rotation.Yaw==Mark.Yaw);
    }
}

// Прямой захват и промах, штатная смена героя и отказ передачи ключей,
// одиночный рывок двери и повтор после перекоса.
static void Run(int Hz,int Plan)
{
    APosadkaMode M(false);
    Begin(M,Plan);
    auto& N=M.Motel;
    auto& V=N.Clash;
    auto& G=V.Game;
    const auto Start=N;
    const bool Ticking=M.Car->Ticking=Plan%2==0;
    const bool First=G.FirstUtug,Brace=(Plan-1)%4<2,Slip=Plan%3==0;
    assert(M.StartClashWorld() && !M.StartClashWorld());
    const auto Parts=M.StarletParts;
    const auto Cars=M.SpotCars;
    const auto Lights=M.StarletLights;
    const auto* View=M.StarletEye;
    const auto* Actor=M.StarletPatient;
    const auto* Partner=M.StarletFriend;
    assert(Near(M.Regions[0],{C::Road::X,C::Road::Y,0.}));
    assert(M.Audio.Muted==1 && M.CarA.Hidden==1 && M.CarB.Hidden==1);
    int Frames=0,Turns=0,Jammed=0,Impact=0;
    unsigned Seen=0;
    double Angle=0.;
    while (G.Now!=P::Done || V.T<1.8)
    {
        assert(Frames<Hz*24 && std::abs(V.Clock-Frames/double(Hz))<1.e-6);
        assert(Parts==M.StarletParts && Cars==M.SpotCars && Lights==M.StarletLights && View==M.StarletEye);
        assert(M.StarletPatient==Actor && M.StarletFriend==Partner);
        assert(V.WantsFriend()==(M.Story.Lead==Hero::Utyug));
        VerifyClash(M);
        const int Cut=M.StarletCut,Cuts=M.User.Cuts;
        Seen|=1u<<(Cut-1001);
        if (G.Now==P::Jam) ++Jammed;
        if (Parts[C::Crushed]->Visible && !Impact) Impact=Frames;
        if (Impact) assert(Parts[C::Crushed]->Visible && !Parts[C::Flat]->Visible);
        const double NewAngle=Parts[C::Left]->Rotation.Yaw;
        assert(NewAngle>=Angle && NewAngle<=98. && NewAngle-Angle<=217./Hz);
        Angle=NewAngle;
        const bool Swap=V.Transfer();
        const bool Key=G.Window() && G.T>G.Start()+.11 && (G.Now==P::Brace ? Brace:!Slip || G.Slipped);
        V.Advance(1./Hz,Key);
        if (Swap)
        {
            assert(M.UpdateClashWorld() && G.FirstUtug==First);
            if (Turns++==0)
            {
                V.Switch(First);
                assert(G.Blocked && V.Transfer());
            }
            else
            {
                M.Story.Lead=First ? Hero::Tsarev:Hero::Utyug;
                V.Switch(!First);
                assert(!G.Blocked && G.Now==P::Pull);
            }
        }
        N.Clock=V.Clock;N.T=V.T;
        assert(M.UpdateClashWorld() && M.User.Cuts==Cuts+int(M.StarletCut!=Cut));
        ++Frames;
    }
    assert(Turns==2 && G.Caught==Brace && G.Slipped==Slip && bool(Jammed)==Slip);
    assert(Angle==98. && Seen==255u && M.User.Cuts==8);
    assert(Impact && Impact/double(Hz)>=5.25-1.e-6 && Impact/double(Hz)<=5.25+1./Hz+1.e-6);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%02x\n",Hz,Plan,First,Brace,Slip,Frames,Impact,Jammed,M.User.Cuts,Seen);

    // Повтор с тем же набором компонентов сбрасывает смятие и створки.
    N=Start;M.Story.Lead=First ? Hero::Utyug:Hero::Tsarev;
    assert(M.UpdateClashWorld());VerifyClash(M);
    assert(Parts[C::Flat]->Visible && !Parts[C::Crushed]->Visible && !Parts[C::Left]->Rotation.Yaw);
    assert(!Parts[C::Right]->Rotation.Yaw && M.Audio.Muted==1);
    Stop(M,Ticking);
    assert(M.User.View==M.User.Pawn && !Actor->Alive && !Partner->Alive);
    assert(M.Refresh==1 && M.Regions.Num()==2 && Near(M.Regions[1],M.Parked.Home.Location));
}
}

static int ClashCases()
{
    ClashWorld::Reject();
    std::puts("hz,plan,utug_first,grip,slip,frames,impact_frame,jam_frames,cuts,shots_hex");
    for (int Hz:{30,60,120}) for (int Plan=1;Plan<=DeskReview::Plans;++Plan)
        ClashWorld::Run(Hz,Plan);
    return 0;
}
