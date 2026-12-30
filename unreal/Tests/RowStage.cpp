// Из unreal/ после bash Tests/GateStage.sh "$out/stage", см. Tests/GateStage.cpp.
// Реальные StartGate/UpdateGate/StopGate, оба меша, камера и QTE №13.
// UE, анимацию кисти и звуковые компоненты заменяют общие заглушки.
#include "PosadkaGate.h"
#include "PosadkaGatePose.h"
#include "PosadkaGateYard.h"
#include "PosadkaRowPose.h"
#include "PosadkaRowSet.h"
#include "GateStage.inl"

static std::size_t Geometry(const Mesh& M,bool Mic)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        const auto [A,B,C]=V.Normal;
        assert(std::isfinite(X+Y+Z) && std::abs(A*A+B*B+C*C-1)<1.e-4);
        for (float F:V.UV) assert(F>=-13.f && F<=-12.f);
        if (Mic) assert(X>=-8.1f && X<14.f && std::hypot(Y,Z)<2.8f);
        else assert(Z<.1f || X<-40.f || std::abs(Y)>95.f);
    }
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto Point=[&](int J)
        {
            const auto [X,Y,Z]=M.Vertices.at(M.Indices[I+J]).Position;
            return PosadkaStory::Handset::Point{X,Y,Z};
        };
        using namespace PosadkaStory::FirstDeck::Detail;
        const auto N=Cross(Minus(Point(1),Point(0)),Minus(Point(2),Point(0)));
        assert(N.X*N.X+N.Y*N.Y+N.Z*N.Z>1.e-12);
    }
    return M.Indices.size()/3;
}

static void Close(APosadkaMode& S,bool Tick=true)
{
    S.StopGate();
    S.StopGate();
    assert(!S.FirstRoom && !S.FirstEye && !S.FirstDeck && !S.SpareKey);
    assert(!S.FirstAuthor && !S.FirstFriend && !S.bFirstPaused && S.Player.Tick==Tick);
    assert(!S.ChapterSignal.Playing && !S.GateEcho.Playing && S.FirstCut==-1 && S.FirstClock==-1);
}

static void Interrupt()
{
    APosadkaMode Busy;
    Busy.RowScene.Start(true,1,false,false);
    assert(!Busy.StartGate());
    Busy.RowScene.Start(false,1,false,false);
    Busy.Gate.Scene.Open=true;
    assert(!Busy.StartGate());
    Busy.Gate.Scene.Open=false;
    Busy.bGarage=true;
    assert(!Busy.StartGate());
    Busy.bGarage=false;
    Busy.User.Owned=&Busy.External;
    assert(!Busy.StartGate() && !Busy.FirstRoom);
    for (auto F:{Fault::Room,Fault::Prop,Fault::Key,Fault::Friend,Fault::Author,Fault::Camera,Fault::View})
    {
        APosadkaMode S(F);
        S.RowScene.Start(false,1,false,false);
        assert(!S.StartGate());
        Close(S);
        assert(!S.Lights && !S.Audio && !S.Stops && S.User.View==S.Car && !S.User.Cuts);
    }
    for (int FaultId=0;FaultId<6;++FaultId)
    {
        APosadkaMode S;
        S.RowScene.Start(false,2,false,true);
        S.Player.Tick=false;
        assert(S.StartGate());
        S.GateEcho.Playing=true;
        switch (FaultId)
        {
        case 0: S.User.Owned=&S.External; break;
        case 1: S.User.View=&S.External; break;
        case 2: S.SpareKey->Alive=false; break;
        case 3: S.FirstDeck->Alive=false; break;
        case 4: S.FirstAuthor->Alive=false; break;
        case 5: S.FirstFriend->Alive=false; break;
        }
        assert(!S.UpdateGate());
        Close(S,false);
        assert(S.User.View==(FaultId<2 ? &S.External:S.Car));
        assert(S.ChapterSignal.Calls==1 && S.GateEcho.Calls==1 && S.Lights==2 && S.Stops==1);
    }
}

static void CheckFrame(const APosadkaMode& S)
{
    const auto& Scene=S.RowScene.Scene;
    for (const auto* A:{S.FirstAuthor,S.FirstFriend})
    {
        const bool Friend=A==S.FirstFriend;
        const auto Mark=PosadkaRow::Stage(Friend);
        assert(A->HasRole(Friend) && A->Slot==PosadkaFirst::Costume(Friend) && A->Visible);
        assert(A->Clock==float(Scene.T) && A->KeyHold==float(Scene.Hit));
        assert(A->At.X==Mark.X && A->At.Y==Mark.Y && A->At.Z==Mark.Z && A->Yaw==Mark.Yaw);
    }
    const auto Grip=PosadkaRow::Mic(Scene);
    const auto& P=*S.SpareKey;
    assert(P.Visible && P.Root==S.FirstDeck->Root && !P.Updates && !S.FirstDeck->Updates);
    const auto Axis=[](PosadkaRig::Vec V){return FVector{V.X,V.Y,V.Z};};
    assert((P.At-Axis(Grip.At)).Size()<1.e-5 && (P.Basis.X-Axis(Grip.X)).Size()<1.e-5);
    assert((P.Basis.Y-Axis(Grip.Y)).Size()<1.e-5 && std::abs(Grip.X.Dot(Grip.Y))<1.e-5f);
    assert(std::abs(P.Basis.X.Size()-1.)<1.e-5 && std::abs(P.Basis.Y.Size()-1.)<1.e-5);
    const auto Shot=PosadkaRow::ShotAt(Scene);
    const auto& Eye=S.Device;
    const auto World=[&](PosadkaFirst::Point V){return S.Room.Root.At+FVector{V.X,V.Y,V.Z};};
    assert(S.FirstCut==Shot.Cut && S.FirstClock==Scene.T && S.User.View==S.FirstEye);
    assert((Eye.At-World(Shot.Eye)).Size()<1.e-5 && (Eye.At+Eye.Aim-World(Shot.Target)).Size()<1.e-5);
    assert(std::abs(Eye.PostProcessSettings.DepthOfFieldFocalDistance-Eye.Aim.Size())<1.e-3);
    assert(std::abs(Eye.Fov-PosadkaFirst::Gate(S.User.Screen,1080).Fov(Shot.Fov))<1.e-4);
}

static void Run(int Hz,int Pick,bool Published,bool Friend,bool Press,std::size_t Platform,std::size_t Mic)
{
    APosadkaMode S;
    auto& V=S.RowScene;
    auto& T=V.Scene;
    V.Start(false,Pick,Published,Friend);
    S.User.Screen=Friend ? 2560:1920;
    assert(S.StartGate() && !S.StartGate() && !S.Player.Tick && S.Audio==1 && S.Lights==1);
    assert(S.FirstDeck->Visible && S.FirstDeck->Indices==3*Platform && S.SpareKey->Indices==3*Mic);
    assert(S.Room.LampCount==std::size(PosadkaRow::Lights));
    int Shadows=0;
    for (const auto& L:S.Room.Lamps)
    {
        assert(L.Active && L.Movable && L.Lumens && L.Root==S.Room.GetRootComponent());
        assert(L.Power>0 && L.Width>0 && L.Height>0 && (L.Aim-L.At).Size()<L.Range);
        Shadows+=L.Shadows;
    }
    assert(Shadows==2);
    CheckFrame(S);
    // Первый дубль до ответа. R сбрасывает часы, не заменяет актёров и микрофон.
    auto* Original=S.SpareKey;
    for (int I=0;I<9*Hz;++I)
    {
        T.Advance(1./Hz,I==6*Hz);
        assert(S.UpdateGate());
    }
    assert(T.Hit==!T.Refusal && S.User.Cuts==4);
    const int Before=S.User.Cuts;
    T.T=0.;
    T.Hit=false;
    S.RowSound(false);
    int Echo=0;
    double Peak=0.;
    FVector Previous{};
    for (int I=0;I<12*Hz;++I)
    {
        const bool Reply=T.Advance(1./Hz,Press && I==6*Hz);
        if (Reply) {++Echo; S.GateEcho.Playing=true;}
        assert(S.UpdateGate() && S.SpareKey==Original);
        CheckFrame(S);
        assert(S.FirstCut==S.User.Cuts-Before-1);
        const auto At=S.SpareKey->At;
        if (I) Peak=std::max(Peak,(At-Previous).Size()*Hz);
        if (I==7*Hz) assert(std::abs(At.Y)<.1);
        if (I==9*Hz) assert((At.Y<0.)==(Pick==1 && T.Hit));
        Previous=At;
    }
    const bool Hit=Press && !T.Refusal;
    const int Cuts=S.User.Cuts-Before;
    assert(T.T==12. && T.Hit==Hit && Echo==int(Hit) && Cuts==5 && Peak>40. && Peak<180.);
    Close(S);
    V.Now=PosadkaRow::Part::Review;
    const int Result=V.Outcome(false);
    assert(Result==(Hit || T.Refusal ? Pick:2) && V.Scene.Friend==Friend);
    assert(S.User.View==S.Car && S.ChapterSignal.Calls==1 && S.GateEcho.Calls==Echo);
    assert(S.Lights==2 && S.Stops==1 && S.Audio==2);
    V.Start(false,Pick,Published,Friend);
    assert(S.StartGate());
    CheckFrame(S);
    Close(S);
    assert(S.Lights==4 && S.Stops==2 && S.Audio==3);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%zu,%zu,%d,%.3f\n",
        Hz,Pick,Published,Friend,Press,Hit,Result,Cuts,Platform,Mic,Echo,Peak);
}

int main()
{
    const auto Platform=Geometry(PosadkaRow::Platform(),false);
    const auto Mic=Geometry(PosadkaRow::Microphone(),true);
    Interrupt();
    std::puts("hz,pick,published,utug,press,hit,result,shots,stage_tri,mic_tri,echo,max_mic_cm_s");
    for (int Hz:{30,60,120}) for (int Pick:{1,2,3}) for (int Flags=0;Flags<8;++Flags)
        Run(Hz,Pick,Flags&1,Flags&2,Flags&4,Platform,Mic);
}
