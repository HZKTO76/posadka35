// №45. Кадры реальной постановки через StartStarlet и UpdateStarlet.
// Подменены объекты движка и загрузка uasset. Двор, Читырка и герои общие для всех планов.
namespace SpareWorld
{
namespace X=PosadkaSpare;
using P=X::Phase;

static void Setup(APosadkaMode& M,int Plan)
{
    Missing=-1;Loaded.clear();
    M.Motel=SpareReview::Start(Plan);
}

static void Reject()
{
    for (int I=0;I<X::CarParts;++I)
    {
        APosadkaMode M(false);
        Setup(M,1);Missing=I;
        assert(!M.StartStarlet() && M.SpotCars.Num()==I);
        M.StopStarlet();Restored(M,true);
        assert(M.SpareStops==1 && !M.SpotStops && M.User.View==M.User.Pawn);
        for (const auto& Room:M.Stage.Rooms) for (const auto& Part:Room.Cars) assert(!Part.Alive);
    }
    for (int Fail=0;Fail<20;++Fail)
    {
        APosadkaMode M(Fail==0);
        Setup(M,2);
        if (Fail==1) M.Motel.Change={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Blue;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail<6) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==6) M.User.View=&M.Other;
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Change={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::Coin]->Alive=false;
            if (Fail==14) M.StarletParts[X::Glove]->Alive=false;
            if (Fail==15) M.StarletLights[5]->Alive=false;
            if (Fail==16) M.SpotCars[0]->Model=nullptr;
            if (Fail==17) M.SpotCars[4]->Alive=false;
            if (Fail==18) M.SpotCars[8]->Registered=false;
            if (Fail==19) M.SpotCars.pop_back();
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.SpareStops==1 && !M.SpotStops && !M.LatchStops);
        if (Fail==6) assert(M.User.View==&M.Other);
        for (const auto& Room:M.Stage.Rooms) for (const auto& Part:Room.Cars) assert(!Part.Alive);
    }
}

// Местный кузов не получает вторые тормоза и сохраняет собственные ступицы.
static void Imported()
{
    APosadkaMode M(false);
    Setup(M,2);M.LocalCars(1);
    assert(M.StartStarlet() && M.SpotCars.Num()==X::CarParts && Loaded.size()==6);
    const auto Cars=M.SpotCars;
    assert(Cars[0]->Model->Path.ends_with(".SM_drive_torp") && Cars[0]->Location.Z==0.);
    assert(Cars[5]->Model->Path.ends_with(".SM_saray_steering"));
    assert(!Cars[6] && !Cars[7] && !Cars[8]);
    for (int K=0;K<4;++K)
    {
        const auto* Wheel=Cars[1+K];
        assert(Wheel->Model->Path.ends_with(".SM_local_wheel"));
        assert(Wheel->Location.X==(K<2 ? 271.:32.) && Wheel->Location.Y==(K%2 ? -162.:-304.));
        assert(std::abs(Wheel->Location.Z-(30.+K*.2))<1.e-5);
    }
    M.Motel=SpareReview::At(2,28.);
    assert(M.UpdateStarlet() && M.SpotCars==Cars && Loaded.size()==6);
    assert(M.StarletParts[X::Glove]->Visible);Verify(M);
    M.StopStarlet();Restored(M,true);
    for (const auto* Part:Cars) if (Part) assert(!Part->Alive);
}

static unsigned long long Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    Setup(M,Plan);
    auto& N=M.Motel;
    const auto Start=N;
    auto& V=N.Change;
    const bool Ticking=M.Car->Ticking=Plan!=2;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Cars=M.SpotCars;
    const auto Props=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Props.Num()==X::Total && Lights.Num()==6 && M.Stage.Guests.empty());
    assert(Cars.Num()==9 && Cars[0]->Model->Path.ends_with(".SM_spot_torp"));
    for (int J=0;J<Cars.Num();++J)
    {
        const auto* Mesh=Cars[J];
        const auto Key=PosadkaSpot::Asset(N.Spot,J<5 ? J:J+5);
        assert(IsValid(Mesh) && Mesh->Registered && Mesh->Moving && Mesh->Visible);
        assert(!Mesh->Solid && !Mesh->Overlap && !Mesh->Nav);
        assert(Mesh->Parent==&M.StarletRoom->Home && Mesh->Owner==M.StarletRoom);
        assert(Mesh->Model->Path=="/Game/Posadka/Meshes/SM_"+Key+".SM_"+Key);
    }
    int Roll=0,Listen=0,Hand=0,Inside=0,Spin=0,Ring=0;
    double Last=44.;
    auto Previous=X::Camera(V);
    unsigned long long Seen=Verify(M);
    for (int Frame=0;Frame<38*Hz;++Frame)
    {
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Props);
        assert(M.SpotCars==Cars && Loaded.size()==9);
        for (const auto* Part:Cars) assert(Part->Placements==1);
        assert(M.StarletPatient->Visible && !M.StarletPatient->Utug && M.StarletPatient->Location.Y==-37.);
        assert(M.StarletFriend->Visible && M.StarletFriend->Utug && M.StarletFriend->Location.Y==37.);
        for (int I=0;I<Lights.Num();++I)
            assert(Lights[I]->Visible && Lights[I]->Power>0.f && Lights[I]->Shadows==(I<2));
        for (int J=0;J<Cars.Num();++J)
        {
            const auto Pose=X::Car(J);
            assert(Near(Cars[J]->Location,{Pose.X,Pose.Y,Pose.Z}) && !Cars[J]->Rotation.Yaw);
            if (J) assert(Cars[J]->Location.Z==28.48f);
            if (J>=5) assert(Near(Cars[J]->Location,Cars[J-4]->Location));
        }
        const auto Shot=X::Camera(V);
        if (Shot.Cut==Previous.Cut)
            assert(std::hypot(Shot.Eye.X-Previous.Eye.X,Shot.Eye.Y-Previous.Eye.Y,Shot.Eye.Z-Previous.Eye.Z)<2.);
        Previous=Shot;
        const auto* Keys=Props[X::Ring];
        const auto* Blue=Props[X::Blue];
        const auto* Coin=Props[X::Coin];
        assert(Props[X::Glove]->Visible==(Shot.Cut==234 || Shot.Cut==235));
        assert(Keys->Visible==(Frame<31*Hz/2));
        if (Keys->Visible)
        {
            const auto AtKey=Keys->Location;
            assert(AtKey.X>=Last && AtKey.X<=68. && AtKey.Y==37. && AtKey.Z==X::Top);
            assert((AtKey.X-Last)*Hz<=37.);
            Last=AtKey.X;++Ring;
        }
        if (Props[X::Glove]->Visible)
        {
            assert(Plan==2 && Blue->Visible && Blue->Location.X>=1195. && Blue->Location.X<=1200.);
            if (V.T+1.e-6>=1.6) assert(Near(Blue->Location,{1200.,0.,0.}));
            ++Inside;
        }
        else if (Blue->Visible)
        {
            assert(Blue->Location.X<60.);
            const auto A=Blue->Location,B=Coin->Location;
            // У ключа головка шириной 4,46, бирка и зубья тянутся на 8,51 см от центра.
            assert(std::abs(A.Y-B.Y)>10. || std::abs(A.X-B.X)>4.1);
        }
        assert(Coin->Visible && Coin->Location.Z>=X::Top-1.e-6);
        if (V.Now==P::Roll)
        {
            ++Roll;
            if (Coin->Rotation.Pitch>1.e-6) ++Spin;
            if (V.T<.8) assert(Coin->Location.Z>X::Top+12.);
            if (V.T>=2.81) assert(Near(Coin->Location,{44.,0.,X::Top}) && !Coin->Rotation.Pitch);
        }
        Listen+=V.Now==P::Listen;
        Hand+=V.Now==P::Hand;
        const int Cut=M.StarletCut,Count=M.User.Cuts;
        SpareReview::Next(N,Plan,Frame*(120/Hz),Hz);
        assert(M.UpdateStarlet() && M.User.Cuts==Count+int(M.StarletCut!=Cut));
        Seen|=Verify(M);
    }
    assert(V.Ready() && V.Pick==(Plan==4 ? 1:Plan) && V.Recorded()==(Plan!=4));
    assert(Hand==6*Hz && Roll==Listen && Roll==(Plan==4 ? 0:4*Hz));
    assert(Spin==(Plan==4 ? 0:28*Hz/10) && Ring==31*Hz/2 && Last>67.);
    assert(Inside==(Plan==2 ? 34*Hz/10-(65*Hz+99)/100:0));
    const auto* Blue=Props[X::Blue];
    assert(Blue->Visible==(Plan!=2));
    if (Blue->Visible) assert(Blue->Location.Y==(Plan==3 ? 69.:-37.));
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%04llx\n",Hz,Plan,38*Hz,M.User.Cuts,
        Cars.Num(),Ring,Roll,Spin,Listen,Hand,Inside,Seen);
    N=Start;
    assert(M.UpdateStarlet() && !V.Pick && !V.Recorded() && M.SpotCars==Cars && Loaded.size()==9);
    assert(Props[X::Ring]->Visible && Props[X::Ring]->Location.X==44. && !Props[X::Glove]->Visible);
    assert(Blue->Visible && Near(Blue->Location,{44.,16.,X::Top}));
    Verify(M);M.StopStarlet();Restored(M,Ticking);
    assert(M.User.View==M.User.Pawn && M.SpareStops==1 && !M.SpotStops && !M.LatchStops);
    for (const auto* Part:Props) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    for (const auto* Part:Cars) assert(!Part->Alive);
    return Seen;
}
}
static int SpareCases()
{
    SpareWorld::Reject();
    SpareWorld::Imported();
    std::puts("hz,plan,frames,cuts,car_parts,ring_frames,roll_frames,spin_frames,listen_frames,hand_frames,glove_frames,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3,4}) Seen|=SpareWorld::Run(Plan,Hz);
        assert(Seen==0x3fff);
    }
    return 0;
}
