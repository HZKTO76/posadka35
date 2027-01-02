// №21. Иерархия компонентов настоящая, вместо движка стенд RiverWorld хранит
// привязки, локальные трансформации и входы в деформацию персонажа.
namespace WardChecks
{
using PosadkaBeat::Cot;
using PosadkaWard::PullOver;

static void Park(APosadkaMode& M,int Page=21)
{
    M.Drive(Page);
    M.Car->Location=Point(PullOver,0.,-25.3);
    M.Car->Front={std::cos(PullOver.Yaw),std::sin(PullOver.Yaw),0.};
}
static void Walk(APosadkaMode& M,double Behind=1.65)
{
    M.User.Pawn=M.Walker=&M.Player;
    M.Player.Location=Point({Cot.X,Cot.Y,Cot.Yaw-std::numbers::pi/2.},Behind,68.);
    M.User.View.Yaw=FMath::RadiansToDegrees(PullOver.Yaw);
}
static void Missing(const APosadkaMode& M)
{
    const auto& V=M.WardRun;
    assert(!M.Scene.Live() && !M.ClinicCart && !M.WardBase && !M.WardPatient && !M.bWardAnimated);
    assert(!V.Ready && !V.AtGrip && !V.Ground);
}
static void Assembled(const APosadkaMode& M)
{
    const auto* A=M.ClinicCart;
    const auto* Bed=M.WardBase;
    const auto* Hero=M.WardPatient;
    assert(M.Scene.Live()==1 && IsValid(A) && IsValid(Bed) && IsValid(Hero));
    assert(A->Root && A->Root->Registered && A->Meshes.size()==1 && A->Boxes.empty());
    assert((A->GetActorLocation()-Point(Cot,0.,-21.5)).SizeSquared()<1.e-10);
    assert(Close(A->Root->Angle.Yaw,FMath::RadiansToDegrees(Cot.Yaw)));
    assert(Bed->Visible && Bed->Owner==A && Bed->Parent==A->Root && Bed->Registered);
    static const auto Count=PosadkaBeat::Gurney(false).Indices.size()/3;
    assert(Count && Bed->Triangles==Count);
    assert(Hero->Visible && Hero->Owner==A && Hero->Parent==Bed && Hero->HasRole(false) && !Hero->HasRole(true));
    const auto& B=A->Box;
    assert(B.Alive && B.Parent==Bed && B.Registered && B.NoOverlap && B.Query && B.Static && B.Blocks);
    assert((B.Extent-FVector{47.,112.,53.}).SizeSquared()==0.);
    assert((B.At-FVector{0.,0.,53.}).SizeSquared()==0.);
}
static void Failures()
{
    {
        APosadkaMode M;
        Park(M);
        M.PartnerDriving=false;
        M.StepRiverWorld();
        Missing(M);
        M.PartnerDriving=true;
        M.StepRiverWorld();
        Assembled(M);
        M.PartnerDriving=false;
        M.StepRiverWorld();
        Missing(M);
    }
    {
        APosadkaMode M;
        Park(M,22);
        Walk(M,-2.25); // персонаж на месте уже выкаченной кровати
        M.StepRiverWorld();
        Missing(M);
        Walk(M,-.6);   // на месте старой кровати стоять безопасно
        M.UpdateRiverWorld();
        Assembled(M);
        assert(M.WardBase->At.Y==225. && M.WardRun.Ready);
        M.WardPatient->Alive=false;
        M.StepRiverWorld();
        Assembled(M);
        assert(M.WardBase->At.Y==225. && M.Scene.Spawns==2);
    }
    int Failed=0;
    for (int Ray=1;Ray<=4;++Ray) for (auto F:{Fault::Miss,Fault::Inside,Fault::Wall,Fault::NaN})
    {
        APosadkaMode M;
        Park(M);
        M.Scene.FailRay=Ray;
        M.Scene.Error=F;
        M.StepRiverWorld();
        Missing(M);
        assert(M.Scene.Traces==Ray && !M.Scene.Spawns);
        M.StepRiverWorld();
        Assembled(M);
        Clear(M);
        Missing(M);
        ++Failed;
    }
    for (int I=0;I<3;++I)
    {
        APosadkaMode M;
        Park(M);
        if (I==0) M.Scene.FailSpawn=1;
        if (I==1) M.Scene.FailMesh=1;
        if (I==2) M.Scene.FailPatient=1;
        M.StepRiverWorld();
        Missing(M);
        M.StepRiverWorld();
        Assembled(M);
        assert(M.Scene.Spawns==2 && M.WardRun.Ready && !M.WardRun.AtGrip);
        Clear(M);
        ++Failed;
    }
    for (double Sign:{-1.,1.}) for (bool Lateral:{false,true})
    {
        APosadkaMode M;
        Park(M);
        auto& W=M.Scene;
        auto& Rise=Lateral ? W.CartCrossfall:W.CartGrade;
        Rise=Sign*16.;
        M.StepRiverWorld();
        Missing(M);
        Rise=Sign*4.;
        M.StepRiverWorld();
        Assembled(M);
        const auto& Angle=M.ClinicCart->Root->Angle;
        assert(Close(Angle.Pitch,FMath::RadiansToDegrees(std::atan(W.CartGrade*.01))));
        assert(Close(Angle.Roll,-FMath::RadiansToDegrees(std::atan(W.CartCrossfall*.01))));
        Clear(M);
        ++Failed;
    }
    for (int Lost=0;Lost<4;++Lost)
    {
        APosadkaMode M;
        Park(M);
        M.Car->Location=Point(Cot,3.69,-25.);
        M.StepRiverWorld();
        Missing(M);
        Park(M);
        Walk(M);
        M.StepRiverWorld();
        Missing(M);
        assert(M.Scene.Traces==0);
        Walk(M,2.5);
        M.StepRiverWorld();
        Assembled(M);
        Walk(M);
        M.StepRiverWorld();
        assert(M.WardRun.AtGrip);
        auto* Cart=M.ClinicCart;
        if (Lost==0) Cart->Destroy();
        if (Lost==1) M.WardBase->Alive=false;
        if (Lost==2) M.WardPatient->Alive=false;
        if (Lost==3) M.WardPatient->Available=false;
        M.StepRiverWorld();
        assert(!IsValid(Cart) && !M.WardRun.Ready && !M.WardRun.AtGrip && !M.Scene.Live());
        Walk(M,2.5);
        M.StepRiverWorld();
        Assembled(M);
        assert(M.ClinicCart!=Cart && M.Scene.Spawns==2 && !M.WardRun.AtGrip);
        Clear(M);
        Missing(M);
    }
    std::fprintf(stderr,"WardWorld: %d failed placements, 4 lost components/roles and 8 occupied sites recovered\n",Failed);
}

static void Run(int Hz,bool Hit,std::ofstream& Report)
{
    APosadkaMode M;
    auto& W=M.Scene;
    auto& V=M.WardRun;
    const auto Frame=[&](){M.StepRiverWorld();W.Time+=1./Hz;};
    Park(M,18);
    M.Car->Location=Point(Cot,80.1,-25.);
    Frame();
    Missing(M);
    Park(M,18);
    Frame();
    auto* Old=M.ClinicCart;
    CheckActor(Old,Cot,{47,112,53},1);
    assert(!M.WardBase && !M.WardPatient && !V.Ready);
    M.Chapters.Book.Page=21;
    Frame();
    assert(!IsValid(Old) && Old!=M.ClinicCart && W.Spawns==2 && W.Traces==8);
    Assembled(M);
    auto* Hero=M.WardPatient;
    auto* Bed=M.WardBase;
    assert(V.Ready && !V.Ground && !V.AtGrip && Hero->Takes==1 && !Hero->Last.Open());
    Walk(M);
    for (int I=0;I<Hz;++I) Frame();
    assert(V.Ready && V.Ground && V.AtGrip && Close(V.HandleM,0.) && Hero->Takes==1);
    const auto Invalid=[&](){Frame();assert(!V.AtGrip && V.Ready);};
    M.User.Pawn=M.Car;Invalid();Walk(M);
    M.Player.Hero=false;Invalid();M.Player.Hero=true;
    M.Player.Grounded=false;Invalid();M.Player.Grounded=true;
    M.Player.Location.Z+=200.;Invalid();Walk(M);
    M.Player.Velocity.Y=10.;Invalid();M.Player.Velocity.Y=0.;
    M.User.View.Yaw+=180.;Invalid();Walk(M);
    Frame();
    assert(V.AtGrip && Hero->Takes==1);
    // Прерывание после удара. Одна поза покоя и никакой работы на следующих кадрах.
    V.Begin();
    V.T=3.55;
    M.User.View.Yaw+=180.;
    Frame();
    assert(M.bWardAnimated && V.AtGrip && Hero->Takes==2 && Bed->At.Y>67. && Bed->Angle.Roll>0.);
    V.Reset();
    Walk(M,24.);
    Frame();
    assert(!V.AtGrip && !Bed->At.Y && !Bed->Angle.Roll && Hero->Takes==2);
    Walk(M);
    for (int I=0;I<Hz;++I) Frame();
    assert(!M.bWardAnimated && V.AtGrip && !Hero->Last.Open() && Hero->Takes==3);
    V.Begin();
    M.User.View.Yaw+=180.;
    int Outcomes=0;
    for (int I=0;I<7*Hz;++I)
    {
        Outcomes+=V.Advance(1./Hz,Hit && I==4*Hz,Hit && I>=4*Hz);
        Frame();
        Assembled(M);
        assert(M.WardPatient==Hero && M.WardBase==Bed && V.AtGrip && M.bWardAnimated);
        assert(Hero->Takes==I+4 && Hero->Last.T==V.T && Hero->Last.Caught==V.Caught);
        const auto* Parent=M.ClinicCart->Box.Parent;
        assert(Parent==Bed && Parent->At.Y==V.Travel() && !Parent->At.X && !Parent->At.Z);
        assert(Parent->Angle.Roll==V.Pitch() && !Parent->Angle.Pitch && !Parent->Angle.Yaw);
        assert(W.Traces==8 && W.Spawns==2 && W.Meshes==2);
        if (Report.is_open() && (I+1)%(Hz/10)==0)
            Report<<Hz<<','<<Hit<<','<<I+1<<','<<Hero->Last.T<<','<<V.AtGrip<<','<<Hero->Last.Caught
                  <<','<<Bed->At.Y<<','<<Parent->At.Y<<','<<Bed->Angle.Roll<<','<<Hero->Takes<<'\n';
    }
    assert(Outcomes==1 && V.Review() && V.Caught==Hit && Close(Bed->At.Y,225.));
    M.Chapters.Book.Page=22;
    V={};
    Frame();
    assert(!V.AtGrip && Bed->At.Y==225. && !Bed->Angle.Roll && Hero->Takes==7*Hz+3);
    M.Car->Location=Point(Cot,112.,-25.);
    Frame(); // Пешеход у двери удерживает сцену.
    Assembled(M);
    Walk(M,111.);
    Frame();
    Missing(M);
    assert(!IsValid(Hero) && !IsValid(Bed));
    Park(M);
    Frame();
    Assembled(M);
    assert(!M.WardBase->At.Y && !M.WardPatient->Last.Open());
    Park(M,18);
    Frame();
    assert(!M.WardBase && !M.WardPatient && !V.Ready);
    CheckActor(M.ClinicCart,Cot,{47,112,53},1);
    Clear(M);
    Missing(M);
}
}

static void CheckWardWorld(const char* Path)
{
    std::ofstream Report;
    if (Path)
    {
        Report.open(Path);
        assert(Report);
        Report<<"hz,held,frame,patient_s,at_grip,caught,bed_cm,box_parent_cm,roll_deg,pose_updates\n";
    }
    WardChecks::Failures();
    for (int Hz:{30,60,120}) for (bool Hit:{false,true}) WardChecks::Run(Hz,Hit,Report);
    if (Path) {Report.close();assert(Report);}
    std::fprintf(stderr,"WardWorld: 6 runs, 2940 frames, 225 cm bed and box travel, cancellation and restart OK\n");
}
