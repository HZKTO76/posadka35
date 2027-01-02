// bash Tests/BulletinWorld.sh Saved/BulletinWorld
// Исполняем код сцены с реальной геометрией кафе и ФАПа. Движок, загрузку кадров
// и звук заменяют заглушки. Игровые решения проверяются отдельно.
#include "PosadkaBulletinStage.h"
#include "PosadkaWarmRun.h" // Общий актёр из StarletWorld.cpp
#include "PosadkaBulletinCafe.h"
#include "PosadkaShiftStage.h"
#include "PosadkaShiftProps.h"
#include "PosadkaBillStage.h"
#include "PosadkaBillRoom.h"
#include "PosadkaBillCart.h"
#include "PosadkaBillGate.h"
#include <string_view>
#include <cassert>
#include <cstdio>
#include <deque>
#include <type_traits>

namespace Story=PosadkaBulletin;
namespace Shift=PosadkaShift;
namespace Bill=PosadkaBill;
#include "BulletinActors.inl"

struct APosadkaMode
{
    World Stage;
    AActor Parked,Other;
    Pedestrian Foot;
    Controller User;
    AActor* Car=&Parked;
    Controller* Driver=&User;
    Pedestrian* Walker=&Foot;
    bool bChapters=true,bMap=false,bGarage=false,Suitable=true;
    struct {int Stars=0;} Pursuit;
    Story::Take Broadcast;
    Shift::Take Duty;
    Bill::Take BillRun;
    bool BillPlaying=false;
    AActor* BulletinRoom=nullptr;
    ACameraActor* BulletinEye=nullptr;
    ReturnActor BulletinReturn,BulletinCar;
    UPosadkaHero* BulletinFriend=nullptr;
    TArray<UProceduralMeshComponent*> BulletinParts;
    TArray<UPointLightComponent*> BulletinLights;
    TArray<int> BulletinFrames;
    bool bBulletinPaused=false,Playing=false,ShiftPlaying=false;
    int BulletinCut=-1,Loads=0;
    bool MissingImages=false;
    explicit APosadkaMode(bool OnFoot=true)
    {
        if (!OnFoot) Walker=nullptr;
        Parked.Parked=OnFoot;
        User.Pawn=User.View=OnFoot ? Walker:Car;
        PosadkaChapters::Reading Book;
        Book.Page=25;
        Broadcast.Begin(Book);
    }
    static PosadkaChapters::Reading ShiftBook(int Selected)
    {
        PosadkaChapters::Reading Book;
        while (Book.Page<26)
        {
            const int I=Book.Page;
            int Pick=1;
            if (I==4 || I==5) Pick=3;
            if (I==23 || (I==21 && Selected==2)) Pick=2;
            if (I==25) Pick=Selected==0 ? 1:Selected==1 ? 3:2;
            assert(Book.Record(Pick,true));
        }
        return Book;
    }
    void BeginShift(int Selected=0)
    {
        Broadcast={};
        Duty.Begin(ShiftBook(Selected));
        ShiftPlaying=true;
    }
    void BeginBill(bool Trusted=false)
    {
        Broadcast={};
        auto Book=ShiftBook(Trusted ? 2:0);
        assert(Book.Record(1,true));
        Book.ShiftHelp=Trusted;
        BillRun.Begin(Book);
        BillPlaying=true;
    }
    void StopBillSound(){BillPlaying=false;}
    void StopShiftSound(){ShiftPlaying=false;}
    bool CanPassKey() const{return Suitable;}
    World* GetWorld(){return &Stage;}
    void LoadBulletinFrames()
    {
        assert(!Car->Ticking);
        ++Loads;
        if (!MissingImages) {BulletinFrames.Add(0);BulletinFrames.Add(1);}
        Playing=true;
    }
    void StopBulletinSound(){Playing=false;}
    bool CanEnterBulletin() const;
    bool StartBulletin();
    bool UpdateBulletin();
    void StopBulletin(bool bResume=true);
};
#include "BulletinWorld.inl"

static unsigned Verify(APosadkaMode& M)
{
    const bool Serving=M.Duty.Active(),Clinic=M.BillRun.Active();
    assert(int(Serving)+int(Clinic)+int(M.Broadcast.Active())==1);
    const auto View=Clinic ? Bill::Camera(M.BillRun):Serving ? Shift::Camera(M.Duty):Story::Camera(M.Broadcast);
    assert(M.BulletinCut==View.Cut && M.User.View==M.BulletinEye && !M.Car->Ticking);
    assert(M.BulletinFrames.Num()==(M.Broadcast.Active() ? 2:0) && M.Playing==M.Broadcast.Active());
    assert(M.ShiftPlaying==Serving && M.BillPlaying==Clinic);
    assert(M.BulletinParts.Num()==(Clinic ? 6:Serving ? 5:2) && M.BulletinLights.size()==std::size(Story::Lamps));
    const auto* LensData=M.BulletinEye->GetCameraComponent();
    assert(LensData->Horizontal && LensData->bConstrainAspectRatio && LensData->Ratio==2.39f);
    assert(LensData->Fov==float(View.Fov));
    assert(Near(M.BulletinEye->GetActorLocation(),M.BulletinRoom->GetActorLocation()+At(View.Eye)));
    assert(Near(M.BulletinEye->Axis,At(View.Target)-At(View.Eye)));
    for (const auto* Part:M.BulletinParts) assert(Part->Triangles && Part->Registered);
    assert(M.BulletinParts[0]->Visible && Near(M.BulletinParts[0]->Location,{}));
    if (Clinic)
    {
        for (int I=0;I<5;++I)
        {
            const auto* Part=M.BulletinParts[I+1];
            assert(Part->Visible && Near(Part->Location,At(Bill::Prop(M.BillRun,I))));
            assert(Part->Rotation.Yaw==0. && Part->Rotation.Pitch==0. && Part->Rotation.Roll==0.);
        }
    }
    else if (!Serving)
        assert(M.Loads==1 && M.BulletinParts[1]->Visible && Near(M.BulletinParts[1]->Location,At(Story::Pad)));
    else for (int I=0;I<4;++I)
    {
        const auto* Part=M.BulletinParts[1+I];
        const auto Where=Shift::Placement(M.Duty,I);
        assert(Part->Visible==Where.Visible && Near(Part->Location,At(Where.P)));
        assert(Part->Rotation.Yaw==Where.Yaw && Part->Rotation.Pitch==Where.Pitch && Part->Rotation.Roll==0.);
    }
    int Shadows=0;
    for (int I=0;I<M.BulletinLights.Num();++I)
    {
        const auto* L=M.BulletinLights[I];
        const auto& Spec=Clinic ? Bill::Lamps[I]:Story::Lamps[I];
        assert(L->Visible && Near(L->Location,At(Spec.P)) && L->Range==Spec.Range);
        assert(L->Color.R==Spec.R && L->Color.G==Spec.G && L->Color.B==Spec.B);
        assert(L->Power==float(Clinic ? Bill::Output(M.BillRun,I):Serving ? Shift::Output(M.Duty,I):Story::Output(M.Broadcast,I)));
        Shadows+=L->Shadows;
    }
    assert(Shadows>=1 && Shadows<=2);
    const auto* Friend=M.BulletinFriend;
    assert(M.BulletinRoom->Cast.size()==1 && Friend->HasRole(true) && Friend->Visible && Friend->Stamp==(Clinic ? M.BillRun.Clock:Serving ? M.Duty.Clock:M.Broadcast.Clock));
    const auto P=Clinic ? Bill::Actor(M.BillRun):Serving ? Shift::Partner:Story::Partner;
    assert(Near(Friend->Location,{P.X,P.Y,P.Z}) && Friend->Rotation.Yaw==P.Yaw);
    assert(View.Cut>=0 && View.Cut<31);
    return 1u<<View.Cut;
}
static void Restored(APosadkaMode& M,bool Ticking)
{
    assert(!M.BillRun.Active() && !M.BillPlaying);
    assert(!M.Duty.Active() && !M.ShiftPlaying);
    assert(!M.Broadcast.Active() && !M.BulletinRoom && !M.BulletinEye && !M.BulletinFriend);
    assert(!M.bBulletinPaused && !M.BulletinReturn.IsValid() && !M.BulletinCar.IsValid());
    assert(M.BulletinCut==-1 && M.Parked.Ticking==Ticking && !M.Playing && M.BulletinFrames.empty());
    assert(M.BulletinLights.empty() && M.BulletinParts.empty());
    for (const auto& Room:M.Stage.Rooms) assert(!Room.Alive);
    for (const auto& Camera:M.Stage.Cameras) assert(!Camera.Alive);
    const int Cuts=M.User.Cuts;
    M.StopBulletin();
    assert(Cuts==M.User.Cuts && M.Parked.Ticking==Ticking);
}

// В кадрах выпуска камера движется по нормали экрана. Конус обзора
// от самой дальней точки содержит конусы всех более близких позиций.
// Прямоугольник проверяем по сетке и мгновенному горизонтальному FOV.
static double ScreenMargin(int Hz)
{
    constexpr double HalfY=52.,HalfZ=29.25;
    const auto Screen=Story::Screen;
    const auto Room=Story::Cafe::Room();
    unsigned Corners=0;
    for (const auto& V:Room.Vertices)
    {
        const auto* P=V.Position;
        if (P[0]==Screen.X && std::abs(P[1]-Screen.Y)==HalfY && std::abs(P[2]-Screen.Z)==HalfZ && V.Normal[0]==-1.f)
            Corners|=1u<<((P[1]>Screen.Y)+2*(P[2]>Screen.Z));
    }
    assert(Corners==15);
    APosadkaMode M;
    auto& N=M.Broadcast;
    double Far=0.,Margin=1.e6;
    int Frames=0;
    while (Story::OnAir(N))
    {
        const auto View=Story::Camera(N);
        assert(Near(At(View.Target),At(Screen)) && View.Eye.Y==Screen.Y && View.Eye.Z==Screen.Z);
        const double D=Screen.X-View.Eye.X;
        const double HalfWidth=D*std::tan(std::numbers::pi*View.Fov/360.);
        assert(HalfWidth>HalfY && HalfWidth/2.39>HalfZ);
        Margin=std::min(Margin,640.*(1./2.39-HalfZ/HalfWidth));
        Far=std::max(Far,D);
        ++Frames;
        N.Advance(1./Hz,{});
    }
    assert(Frames==Hz*54/10 && Margin>15.);
    // Грани отделены границами конуса или самой рамки телевизора.
    // Если разделяющая плоскость не найдена, кадр нужно перепроверить.
    const auto Planes=[&](size_t Index)
    {
        const auto* P=Room.Vertices[Room.Indices[Index]].Position;
        const double W=1.-(Screen.X-P[0])/Far,Y=P[1]-Screen.Y,Z=P[2]-Screen.Z;
        return std::array{W,1.-W,W*HalfY-Y,W*HalfY+Y,W*HalfZ-Z,W*HalfZ+Z,HalfY-Y,HalfY+Y,HalfZ-Z,HalfZ+Z};
    };
    for (size_t I=0;I<Room.Indices.size();I+=3)
    {
        const auto A=Planes(I),B=Planes(I+1),C=Planes(I+2);
        bool Outside=false;
        for (size_t J=0;J<A.size();++J)
            if (std::max({A[J],B[J],C[J]})<=0.) {Outside=true;break;}
        assert(Outside);
    }
    return Margin;
}

static unsigned Run(int Hz,bool Foot,double Margin)
{
    using Story::Phase;
    APosadkaMode M(Foot);
    const bool Ticking=M.Car->Ticking=Foot;
    assert(M.CanEnterBulletin() && M.StartBulletin() && !M.StartBulletin());
    auto& N=M.Broadcast;
    unsigned Seen=Verify(M);
    int Frames=0;
    // Последовательность включает две фазы одного плана без монтажа,
    // затем повтор до подтверждения. События ввода сюда не подмешиваем.
    for (auto Step:{Phase::Lead,Phase::Faces,Phase::Reaction,Phase::Replay,Phase::Desk,
                    Phase::Align,Phase::Reject,Phase::Proof,Phase::Answer,Phase::Review,Phase::Lead})
    {
        N.Cut(Step);
        if (Step==Phase::Answer) N.Choice=1;
        for (int I=0;I<Hz;++I)
        {
            N.T=double(I)/Hz;
            N.Clock=double(Frames++)/Hz;
            const int Last=M.BulletinCut,Cuts=M.User.Cuts;
            assert(M.UpdateBulletin());
            Seen|=Verify(M);
            assert(M.User.Cuts==Cuts+int(Last!=M.BulletinCut));
        }
    }
    assert(M.Stage.Rooms.size()==1 && M.Stage.Cameras.size()==1);
    std::printf("%d,%d,%d,%d,%04x,%zu,%zu,%.3f\n",Hz,Foot,Frames,M.User.Cuts,Seen,
                M.BulletinParts[0]->Triangles,M.BulletinParts[1]->Triangles,Margin);
    M.StopBulletin();
    assert(M.User.View==M.User.Pawn);
    Restored(M,Ticking);
    return Seen;
}

static void Failures(int Page=25)
{
    for (int Hz:{30,60,120})
    {
        APosadkaMode M;
        if (Page==26) M.BeginShift();
        if (Page==27) M.BeginBill();
        assert(M.StartBulletin());
        const auto Origin=M.BulletinEye->GetActorLocation();
        const int Cuts=M.User.Cuts;
        double& Time=Page==27 ? M.BillRun.T:Page==26 ? M.Duty.T:M.Broadcast.T;
        for (int I=1;I<=Hz/2;++I)
        {
            Time=double(I)/Hz;
            assert(M.UpdateBulletin() && M.User.Cuts==Cuts);
        }
        assert(!Near(Origin,M.BulletinEye->GetActorLocation()));
        Time=0.;
        assert(M.UpdateBulletin() && M.User.Cuts==Cuts+1);
        assert(M.UpdateBulletin() && M.User.Cuts==Cuts+1);
        assert(Near(Origin,M.BulletinEye->GetActorLocation()));
        M.StopBulletin();
        Restored(M,true);
    }
    for (int Fail=0;Fail<24;++Fail)
    {
        APosadkaMode M;
        if (Page==26) M.BeginShift();
        if (Page==27) M.BeginBill();
        if (Fail==0) M.Stage.FailRoom=true;
        if (Fail==1) M.Stage.FailEye=true;
        if (Fail==2) M.Stage.FailAt=0;
        if (Fail==3) M.Stage.FailAt=1;
        if (Fail==4) M.User.Refuse=true;
        if (Fail==5) M.Stage.MissingLens=true;
        if (Fail<6) assert(!M.StartBulletin());
        else
        {
            assert(M.StartBulletin());
            if (Fail==6) M.BulletinFriend->Utug=false;
            if (Fail==7) M.BulletinLights[0]->Alive=false;
            if (Fail==8) M.BulletinParts[1]->Alive=false;
            if (Fail==9) M.User.View=&M.Other;
            if (Fail==10) M.User.View=M.User.Pawn=&M.Other;
            if (Fail==11) M.BulletinEye->Destroy();
            if (Fail==12) M.BulletinRoom->Destroy();
            if (Fail==13) M.BulletinParts.pop_back();
            if (Fail==14) M.User.Pawn=&M.Other;
            if (Fail==15) {M.Other.Ticking=false;M.Car=&M.Other;}
            if (Fail==16) M.BulletinEye->Camera.Alive=false;
            if (Fail==17) {M.Broadcast={};M.Duty={};M.BillRun={};}
            if (Fail==18) M.BulletinEye->MissingLens=true;
            if (Fail==19) M.BulletinEye->Camera.Registered=false;
            if (Fail==20) M.BulletinFriend->Registered=false;
            if (Fail==21) M.BulletinParts[1]->Registered=false;
            if (Fail==22) M.BulletinLights[0]->Registered=false;
            if (Fail==23) M.BulletinRoom->Home.Registered=false;
            assert(!M.UpdateBulletin());
        }
        M.StopBulletin();
        assert(M.User.View==((Fail==9 || Fail==10 || Fail==14) ? &M.Other:&M.Foot));
        if (Fail==15) assert(!M.Other.Ticking);
        Restored(M,true);
        if (Fail==5 || Fail==16 || Fail>=18)
        {
            M.Stage.MissingLens=false;
            if (Page==26) M.BeginShift();
            else if (Page==27) M.BeginBill();
            else
            {
                PosadkaChapters::Reading Book;
                Book.Page=25;
                M.Broadcast.Begin(Book);
            }
            assert(M.StartBulletin() && M.UpdateBulletin());
            M.StopBulletin();
            assert(M.User.View==M.User.Pawn);
            Restored(M,true);
        }
    }
    std::fprintf(stderr,"#%d: 24 scene failure paths, 8 component recovery runs OK\n",Page);
}
#include "BillWorld.inl"
static int ShiftCases();
int main(int argc,char** argv)
{
    if (argc==2 && std::string_view(argv[1])=="--shift") return ShiftCases();
    if (argc==2 && std::string_view(argv[1])=="--bill") return BillCases();
    if (argc!=1) return 2;
    APosadkaMode M;
    assert(M.CanEnterBulletin());
    for (auto* Flag:{&M.bMap,&M.bGarage}){*Flag=true;assert(!M.CanEnterBulletin());*Flag=false;}
    for (auto* Flag:{&M.bChapters,&M.Foot.Hero,&M.Foot.Ground,&M.Parked.Parked,&M.User.Alive})
    {
        *Flag=false;assert(!M.CanEnterBulletin());*Flag=true;
    }
    M.Pursuit.Stars=1;assert(!M.CanEnterBulletin());M.Pursuit.Stars=0;
    M.Parked.Overturned=true;assert(!M.CanEnterBulletin());M.Parked.Overturned=false;
    M.Foot.Velocity.X=10.;assert(!M.CanEnterBulletin());
    M.Foot.Velocity.X=9.99;assert(M.CanEnterBulletin());
    M.User.View=&M.Other;assert(!M.CanEnterBulletin());
    M.Walker=nullptr;M.Suitable=false;assert(!M.CanEnterBulletin());
    Failures();
    // Потеря фотографий не лишает игрока управления или решений.
    APosadkaMode NoFrames(false);
    NoFrames.MissingImages=true;
    assert(NoFrames.StartBulletin() && NoFrames.BulletinFrames.empty());
    NoFrames.Broadcast.Cut(Story::Phase::Faces);
    assert(NoFrames.UpdateBulletin() && NoFrames.User.View==NoFrames.BulletinEye);
    NoFrames.StopBulletin();
    assert(NoFrames.User.View==NoFrames.Car);
    Restored(NoFrames,true);
    APosadkaMode Leaving;
    assert(Leaving.StartBulletin());
    const int Before=Leaving.User.Cuts;
    Leaving.StopBulletin(false);
    assert(Before==Leaving.User.Cuts);
    Restored(Leaving,false);
    std::puts("hz,foot,frames,cuts,mask_hex,room_triangles,remote_triangles,tv_margin_px_1280");
    for (int Hz:{30,60,120})
    {
        const double Margin=ScreenMargin(Hz);
        for (bool Foot:{false,true}) assert(Run(Hz,Foot,Margin)==0x1ffu);
    }
}

// Проходим сцену вводом. На одном заказе сначала ошибаемся столом,
// на другом не ловим стакан. Осторожность нужна и при ушибленной кисти.
static unsigned RunShift(int Hz,bool Foot,int Selected)
{
    using Shift::Phase;
    APosadkaMode M(Foot);
    M.BeginShift(Selected);
    assert(M.StartBulletin() && !M.StartBulletin() && M.Loads==0);
    auto& N=M.Duty;
    assert(N.Target==Selected);
    unsigned Seen=Verify(M),Shown=0;
    const auto Props=M.BulletinParts;
    for (int I=0;I<3;++I) assert(Props[1+I]->Triangles==Shift::Props::Ticket(34+I).Indices.size()/3);
    assert(Props[4]->Triangles==Shift::Props::Glass().Indices.size()/3);
    const int Frames=25*Hz;
    for (int I=0;I<Frames;++I)
    {
        Shift::Input Key;
        if (N.Now==Phase::Search && N.T>=.29)
        {
            if (N.Selected==Selected || (Selected==1 && !N.Wrong)) Key.Act=true;
            else Key.Step=1;
        }
        if (N.Now==Phase::Slide && N.T>=.83 && Selected!=0 && !N.Pressed) Key.Act=true;
        if (N.Now==Phase::Decide) Key.Pick=Selected+1;
        N.Advance(1./Hz,Key);
        const int Last=M.BulletinCut,Cuts=M.User.Cuts;
        assert(M.UpdateBulletin());
        Seen|=Verify(M);
        assert(M.User.Cuts==Cuts+int(Last!=M.BulletinCut));
        assert(M.BulletinParts==Props && M.Loads==0);
        for (int J=0;J<4;++J) if (Props[1+J]->Visible) Shown|=1u<<J;
    }
    assert(N.Ready() && N.Selected==Selected && N.Choice==Selected+1);
    assert(N.Caught==(Selected!=0) && N.Wrong==(Selected==1));
    assert(M.Stage.Rooms.size()==1 && M.Stage.Cameras.size()==1 && Shown==15);
    std::printf("%d,%d,%d,%d,%d,%04x,%zu,%zu,%zu\n",Hz,Foot,34+Selected,Frames,M.User.Cuts,Seen,
        Props[0]->Triangles,Props[1]->Triangles+Props[2]->Triangles+Props[3]->Triangles,Props[4]->Triangles);
    M.StopBulletin();
    assert(M.User.View==M.User.Pawn);
    Restored(M,true);
    return Seen;
}

#include "ShiftWorld.inl"

static int ShiftCases()
{
    CheckShiftFraming();
    Failures(26);
    for (int I=2;I<=4;++I)
    {
        APosadkaMode M;
        M.BeginShift();
        M.Stage.FailAt=I;
        assert(!M.StartBulletin());
        M.StopBulletin();
        Restored(M,true);
        M.BeginShift();
        M.Stage.FailAt=-1;
        assert(M.StartBulletin());
        M.BulletinParts[I]->Alive=false;
        assert(!M.UpdateBulletin());
        M.StopBulletin();
        Restored(M,true);
    }
    // Обе сцены взаимоисключающие. При переходе через Stop не оставлять
    // фотографии выпуска, пульт, предметы смены или чужую камеру.
    APosadkaMode M(false);
    const auto Original=M.Broadcast;
    M.BeginShift();
    M.Broadcast=Original;
    assert(!M.StartBulletin() && M.Stage.Rooms.empty());
    M.StopBulletin();
    M.Broadcast=Original;
    assert(M.StartBulletin());
    Verify(M);
    M.StopBulletin();
    M.BeginShift();
    assert(M.StartBulletin());
    Verify(M);
    assert(M.Loads==1);
    M.Broadcast=Original;
    assert(!M.UpdateBulletin());
    M.StopBulletin();
    Restored(M,true);
    M.BeginShift();
    assert(M.StartBulletin());
    M.StopBulletin(false);
    Restored(M,false);
    std::puts("hz,foot,ticket,frames,cuts,mask_hex,room_triangles,ticket_triangles,glass_triangles");
    unsigned Reference[3]={};
    for (int Hz:{30,60,120}) for (bool Foot:{false,true}) for (int Selected=0;Selected<3;++Selected)
    {
        const unsigned Seen=RunShift(Hz,Foot,Selected);
        if (!Reference[Selected]) Reference[Selected]=Seen;
        assert(Seen==Reference[Selected] && (Seen&(Seen-1)));
    }
    return 0;
}
