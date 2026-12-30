// №29. Прогон StarletWorld.cpp по тем же меткам, что у экспорта поз.
// Проверяем центральный луч через реальную статичную геометрию. В низком
// ракурсе ног на пятом шаге камера не должна уходить за прутки ограждения.
namespace StepsWorld
{
using PosadkaStory::Handset::Point;
using PosadkaStory::FirstDeck::Detail::Cross;
using PosadkaStory::FirstDeck::Detail::Minus;
using PosadkaSteps::Phase;

struct Sight
{
    struct Triangle { Point A,U,V; };
    std::vector<Triangle> Low;
    std::size_t Triangles;
    double Top=0.;
    Sight()
    {
        const auto Mesh=PosadkaSteps::Set::Balcony();
        Triangles=Mesh.Indices.size()/3;
        const auto Read=[&](std::size_t I)
        {
            const auto [X,Y,Z]=Mesh.Vertices[Mesh.Indices[I]].Position;
            return Point{X,Y,Z};
        };
        // Отсекаем пол, задник и боковые ограждения по границам камеры.
        for (std::size_t I=0;I<Mesh.Indices.size();I+=3)
        {
            const auto A=Read(I),B=Read(I+1),C=Read(I+2);
            if (std::max({A.X,B.X,C.X})< -140. || std::max({A.Z,B.Z,C.Z})<10. ||
                std::min({A.Y,B.Y,C.Y})>165. || std::max({A.Y,B.Y,C.Y})< -165.) continue;
            Top=std::max({Top,A.Z,B.Z,C.Z});
            Low.push_back({A,Minus(B,A),Minus(C,A)});
        }
        assert(!Low.empty());
    }
    void Check(const APosadkaMode& M) const
    {
        const auto Eye=M.StarletEye->GetActorLocation()-M.StarletRoom->GetActorLocation();
        const auto Axis=M.StarletEye->Axis;
        for (const auto P:{Eye,Eye+Axis}) assert(P.X>=-140. && std::abs(P.Y)<=165. && P.Z>=10.);
        assert(Axis.SizeSquared()>100.);
        if (std::min(Eye.Z,Eye.Z+Axis.Z)>Top) return;
        const Point From{Eye.X,Eye.Y,Eye.Z},Ray{Axis.X,Axis.Y,Axis.Z};
        const auto Dot=[](Point A,Point B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;};
        for (const auto& F:Low)
        {
            const auto P=Cross(Ray,F.V);
            const double Det=Dot(F.U,P);
            if (std::abs(Det)<1.e-8) continue;
            const auto T=Minus(From,F.A);
            const double U=Dot(T,P)/Det;
            if (U<0. || U>1.) continue;
            const auto Q=Cross(T,F.U);
            const double V=Dot(Ray,Q)/Det;
            if (V<0. || U+V>1.) continue;
            const double D=Dot(F.V,Q)/Det;
            if (D<0. || D>1.) continue;
            std::fprintf(stderr,"Shot %d blocked at %.3f %.3f %.3f\n",M.StarletCut,Eye.X+D*Ray.X,Eye.Y+D*Ray.Y,Eye.Z+D*Ray.Z);
            assert(false);
        }
    }
};

// После поворота вокруг Y верх микрофонов идёт к +X, экран к +Z.
// Ни одна вершина не выступает за настил центрального кронштейна.
static void CheckRecorder(const UProceduralMeshComponent* Component)
{
    static const auto Recorder=Story::Find::Recorder();
    assert(Component->Rotation.Pitch==-90. && Component->Rotation.Yaw==0. && Component->Rotation.Roll==0.);
    assert(Component->Triangles==Recorder.Indices.size()/3);
    const auto P=Component->Location;
    double Bottom=1.e6;
    for (const auto& V:Recorder.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(std::abs(P.X+Z-132.)<=11. && std::abs(P.Y+Y)<=11.);
        Bottom=std::min(Bottom,P.Z-X);
    }
    assert(Bottom>=104. && Bottom<=104.1);
}

static void Run(int Hz,int Mix,bool Foot,const Sight& View)
{
    APosadkaMode M(Foot);
    const bool Ticking=M.Car->Ticking=!Foot;
    auto& N=M.Motel;
    N=StepsReview::Start();
    auto& V=N.Steps;
    assert(V.Active() && V.Echo && M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    const auto* Writer=M.StarletPatient;
    const auto* Partner=M.StarletFriend;
    assert(Parts.Num()==2 && Lights.Num()==7 && M.StarletRoom->Cast.size()==2);
    assert(M.bStarletPaused==Ticking && M.User.Cuts==1);
    assert(M.StarletReturn.Get()==M.User.Pawn && M.StarletCar.Get()==M.Car);
    assert(Parts[0]->Triangles==View.Triangles && Near(Parts[0]->Location,{}));
    CheckRecorder(Parts[1]);
    double LastX=-106.,Peak=0.;
    unsigned long long Shots=0;
    int Frames=0;
    for (int I=0;;I+=120/Hz)
    {
        Shots|=Verify(M);
        View.Check(M);
        assert(Parts==M.StarletParts && Lights==M.StarletLights && M.StarletEye==Eye);
        assert(Parts[0]->Visible && Parts[1]->Visible && Writer->Visible && Partner->Visible);
        assert(M.StarletPatient==Writer && M.StarletFriend==Partner);
        assert(N.Clock==V.Clock && Near(Partner->Location,Writer->Location+FVector{0.,52.,0.}));
        assert(Writer->Location.Y==-26. && Writer->Location.Z==0.);
        const double X=Writer->Location.X;
        assert(X>=LastX && X<=86. && X<=LastX+64.001/Hz);
        Peak=std::max(Peak,(X-LastX)*Hz);
        LastX=X;
        for (const auto* L:Lights) assert(L->Registered && L->Visible && L->Power>0.f && L->Range>0.f);
        if (I==StepsReview::Ticks) break;
        const int Cut=M.StarletCut,Cuts=M.User.Cuts;
        StepsReview::Next(N,I,Hz,Mix);
        assert(M.UpdateStarlet() && M.User.Cuts==Cuts+int(Cut!=M.StarletCut));
        ++Frames;
    }
    assert(V.Done==6 && V.Hits==6 && !V.Misses && !V.Help && V.Saved() && V.Mix==Mix);
    assert(LastX==86. && Peak>63. && V.Together()==(Mix!=2));
    assert(Shots==((0x7fffull<<33)^(1ull<<38)));
    assert(M.Stage.Rooms.size()==1 && M.Stage.Cameras.size()==1);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%012llx,%.2f,%.3f,%zu,%zu\n",
        Hz,Foot,Mix,V.Done,V.Hits,Frames,M.User.Cuts,Shots,LastX,Peak,Parts[0]->Triangles,Parts[1]->Triangles);

    N=StepsReview::Start();
    assert(M.UpdateStarlet() && Verify(M)==(1ull<<33) && !V.Saved() && !V.Done && !V.Hits && !V.Mix);
    assert(M.StarletParts==Parts && M.StarletLights==Lights && M.StarletEye==Eye);
    assert(Writer->Location.X==-106. && Partner->Location.X==-106. && Writer->Stamp==0. && Partner->Stamp==0.);
    const int Cuts=M.User.Cuts;
    M.StopStarlet();
    assert(M.User.View==M.User.Pawn && M.User.Cuts==Cuts+1);
    Restored(M,Ticking);
    assert(M.StepsStops==1 && !M.DawnStops);
}

static void Slip(int Hz,const Sight& View)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    N=StepsReview::Start();
    assert(M.StartStarlet());
    auto& V=N.Steps;
    unsigned Support=0,SlipShot=0;
    for (int I=0;I<Hz*30 && V.Done<6;++I)
    {
        V.Advance(1./Hz,StepsReview::Catch(V));
        N.T=V.T;N.Clock=V.Clock;
        assert(M.UpdateStarlet());
        const bool Close=Verify(M)==(1ull<<38);
        View.Check(M);
        if (V.Now==Phase::Slip || V.Now==Phase::Support)
        {
            assert(Close);
            const double X=-106.+V.Done*32.;
            assert(M.StarletPatient->Location.X==X && M.StarletFriend->Location.X==X);
            (V.Now==Phase::Slip ? SlipShot:Support)|=1u<<V.Done;
        }
    }
    assert(Support==63 && SlipShot==63 && V.Done==6 && V.Help==6 && V.Misses==6 && !V.Hits);
    M.StopStarlet();
    assert(M.User.View==M.Car);
    Restored(M,true);
}
}

static int StepsCases()
{
    Failures(false,true);
    APosadkaMode M(false);
    M.Motel=StepsReview::Start();
    M.Motel.Steps={};
    assert(!M.StartStarlet() && M.Stage.Rooms.empty());
    M.StopStarlet();
    Restored(M,true);
    M.Stage.FailAt=0;
    M.Motel=StepsReview::Start();
    assert(!M.StartStarlet());
    M.StopStarlet();
    Restored(M,true);
    M.Stage.FailAt=-1;
    M.Motel=StepsReview::Start();
    assert(M.StartStarlet());
    M.StarletLights.pop_back();
    assert(!M.UpdateStarlet());
    M.StopStarlet();
    Restored(M,true);
    const StepsWorld::Sight View;
    std::puts("hz,foot,mix,steps,hits,frames,cuts,shot_mask_hex,end_x_cm,peak_cm_s,balcony_triangles,recorder_triangles");
    for (int Hz:{30,60,120})
    {
        StepsWorld::Slip(Hz,View);
        for (bool Foot:{false,true}) for (int Mix:{1,2,3}) StepsWorld::Run(Hz,Mix,Foot,View);
    }
    return 0;
}
