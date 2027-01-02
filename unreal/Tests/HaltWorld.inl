// №79. Обе роли за рулём, поддержка Антона, два касания ладони,
// билет с корешком или без него. Здесь объекты мира UE подменены.
namespace HaltWorld
{
namespace X=PosadkaHalt;
static void Reject()
{
    for (int Fail=0;Fail<22;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Motel=HaltReview::Start(1);
        if (Fail==1) M.Motel.Halt={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Cot;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==6) M.Walker=&M.Foot;
        if (Fail==18) M.Parked.Overturned=true;
        if (Fail<7 || Fail==18) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Halt={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::Knuckle]->Alive=false;
            if (Fail==14) M.User.View=&M.Other;
            if (Fail==15) M.StarletLights[6]->Alive=false;
            if (Fail==16) M.StarletEye->Destroy();
            if (Fail==17) M.StarletRoom->Destroy();
            if (Fail==19) M.StarletParts[X::TearOff]->Alive=false;
            if (Fail==20) M.StarletParts[X::DoorLeaf]->Alive=false;
            if (Fail==21) M.StarletParts[X::Lever]->Alive=false;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.HaltStops==1 && !M.SpoolStops && !M.StudioStops);
        if (Fail==14) assert(M.User.View==&M.Other);
        if (Fail==11) assert(M.User.View==M.User.Pawn);
    }
}

// Отмена при нажатой ручке, за порогом и во время закрытия.
// Новый дубль в том же мире не должен получить старые трансформы.
static void Leave()
{
    for (double T:{22.22,23.67,26.25})
    {
        APosadkaMode M(false);
        for (int Plan:{1,3,5})
        {
            M.Motel=HaltReview::At(Plan,T);
            assert(M.StartStarlet() && M.UpdateStarlet());
            Verify(M);
            const auto* Leaf=M.StarletParts[X::DoorLeaf];
            const auto* Grip=M.StarletParts[X::Lever];
            if (Plan!=1) assert(Leaf->Rotation.Yaw==0. && Grip->Rotation.Pitch==0.);
            else if (T<23.) assert(Grip->Rotation.Pitch<-15.);
            else if (T<24.) assert(Leaf->Rotation.Yaw==84.);
            else assert(Leaf->Rotation.Yaw>0. && Leaf->Rotation.Yaw<84.);
            M.StopStarlet();Restored(M,true);
            assert(!Grip->Alive && !Leaf->Alive);
        }
    }
}

static unsigned long long Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    const bool Ticking=M.Car->Ticking=Plan!=2;
    const bool Hit=HaltReview::Hit(Plan),Partner=(Plan+Hz/60)%2!=0;
    M.Story.Lead=Partner ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
    N=HaltReview::Start(Plan);
    N.Halt.Partner=Partner;
    const auto Start=N;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Parts.Num()==X::Total && Lights.Num()==8 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    unsigned long long Seen=0;
    int Gap=0,Lift=0,Shown=0,Marked=0,Taps=0;
    bool Closed=false;
    const auto Initial=X::Contact(N.Halt);
    const double Rest=Parts[X::Jacket]->Rotation.Pitch-Parts[X::Knuckle]->Rotation.Pitch;
    for (int I=0;I<HaltReview::Length*Hz;++I)
    {
        const auto& V=N.Halt;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient->Visible && M.StarletFriend->Visible && !M.HaltStops);
        for (int J=0;J<Lights.Num();++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        for (int J=0;J<X::Total;++J) assert(Parts[J]->Visible==X::Visible(V,J));
        assert(Parts[X::Cot]->Visible && Parts[X::Jacket]->Visible && Parts[X::Knuckle]->Visible);
        const bool Paper=V.Now==X::Phase::After || V.Now==X::Phase::Review;
        assert(Parts[X::Ticket]->Visible==Paper && Parts[X::TearOff]->Visible==(Paper && V.Caught));
        if (Paper)
        {
            const auto Ticket=X::Place(V,X::Ticket);
            const auto* Card=Parts[X::Ticket];
            assert(Near(Card->Location,FVector(Ticket.X,Ticket.Y,Ticket.Z)));
            assert(std::abs(Card->Rotation.Pitch-X::Pitch(V,X::Ticket))<.0001);
            if (Parts[X::TearOff]->Visible)
            {
                assert(Near(Parts[X::TearOff]->Location,Card->Location));
                assert(Parts[X::TearOff]->Rotation.Pitch==Card->Rotation.Pitch);
            }
        }
        const auto Glint=X::Dimmer(V,7);
        assert(Glint>=0.f && Glint<=1.f);
        if (V.Pick!=1 || V.Now!=X::Phase::Source) assert(Glint==0.f);
        else if (V.T>=8.1 && V.T<=8.3) assert(Glint>.99f);
        Gap+=V.Window();
        Shown+=Paper;
        Marked+=Parts[X::TearOff]->Visible;
        const auto* Hand=Parts[X::Knuckle];
        const auto Contact=X::Contact(V);
        const double Span=(At(Contact)-Hand->Location).SizeSquared();
        assert(Span>78. && Span<82.);
        if (V.Now==X::Phase::Lift)
        {
            assert(M.StarletCut==718);
            Lift+=Contact.Z>Initial.Z+4.5;
        }
        const double Angle=Parts[X::Jacket]->Rotation.Pitch-Hand->Rotation.Pitch;
        // Отсчитываем сгиб от позы покоя, вычитая общий наклон туловища.
        const double Flex=std::abs(Angle-Rest);
        if (X::Touch(V)>.8) assert(Flex>5.);
        if (X::Touch(V)==0.) assert(Flex<.0001);
        if (Flex>5. && !Closed) ++Taps;
        Closed=Flex>5.;
        if (Closed) assert(V.Now==X::Phase::Listen && V.Pick==3);
        Seen|=Verify(M);
        HaltReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(N.Halt.Ready() && N.Halt.Pick==HaltReview::Choice(Plan) && N.Halt.Caught==Hit);
    assert(Gap==(Hit ? Hz/5+1:7*Hz/10) && Lift>0);
    assert((Seen>>16)==(Plan<=2 ? 7u:0u));
    assert(Shown>=12*Hz && Marked==(Hit ? Shown:0) && Taps==(Plan>=5 ? 2:0));
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%06llx\n",Hz,Plan,HaltReview::Length*Hz,M.User.Cuts,
        Gap,Lift,Taps,Shown,Marked,Seen);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.HaltStops==1 && !M.SpoolStops && !M.StudioStops && M.User.View==M.User.Pawn);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}

static int HaltCases()
{
    HaltWorld::Reject();
    HaltWorld::Leave();
    std::puts("hz,plan,frames,cuts,gap_frames,lift_frames,taps,ticket_frames,stub_frames,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3,4,5,6}) Seen|=HaltWorld::Run(Plan,Hz);
        assert(Seen==(1ull<<19)-1);
    }
    return 0;
}
