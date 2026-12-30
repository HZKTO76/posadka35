// bash Tests/GateStage.sh /tmp/gate-stage
// Реальны геометрия, монтаж, этапы съёмки, QTE и остановка. Вместо UE
// записываем команды компонентам, без оценки фактической яркости или рига.
#include "PosadkaGate.h"
#include "PosadkaGatePose.h"
#include "PosadkaGateYard.h"
#include "PosadkaRowPose.h"
#include "PosadkaRowSet.h"
#include "GateStage.inl"

static void Geometry(const Mesh& M)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(std::isfinite(X+Y+Z));
        const auto [A,B,C]=V.Normal;
        assert(std::abs(A*A+B*B+C*C-1)<1.e-4);
        for (float F:V.UV) assert(F>=-13.f && F<=-12.f);
        // Свободный коридор между площадкой актёров и камерой.
        assert(Z<=0 || X<=-165 || X>=165 || Y<=-104);
    }
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        auto Point=[&](int J)
        {
            const auto [X,Y,Z]=M.Vertices.at(M.Indices[I+J]).Position;
            return PosadkaStory::Handset::Point{X,Y,Z};
        };
        using namespace PosadkaStory::FirstDeck::Detail;
        const auto N=Cross(Minus(Point(1),Point(0)),Minus(Point(2),Point(0)));
        assert(N.X*N.X+N.Y*N.Y+N.Z*N.Z>1.e-12);
    }
}

static void Cleanup(APosadkaMode& S,bool Tick=true)
{
    S.StopGate();
    S.StopGate();
    assert(!S.Gate.Scene.Open && !S.FirstRoom && !S.FirstEye && !S.FirstDeck);
    assert(!S.FirstAuthor && !S.FirstFriend && !S.bFirstPaused && S.Player.Tick==Tick);
    assert(!S.ChapterSignal.Playing && !S.GateEcho.Playing && S.FirstCut==-1 && S.FirstClock==-1);
}

static void Interrupt()
{
    APosadkaMode Empty;
    assert(!Empty.StartGate() && !Empty.UpdateGate());
    Empty.Gate.Scene.Open=true;
    Empty.User.Owned=&Empty.External;
    assert(!Empty.StartGate() && !Empty.FirstRoom);
    for (auto F:{Fault::Room,Fault::Prop,Fault::Friend,Fault::Author,Fault::Camera,Fault::View})
    {
        APosadkaMode S(F);
        S.Gate.Scene.Open=true;
        assert(!S.StartGate());
        Cleanup(S);
        assert(!S.Lights && !S.Audio && !S.Stops && S.User.View==S.Car && !S.User.Cuts);
    }
    APosadkaMode S;
    S.Player.Tick=false;
    S.Gate.Scene.Open=true;
    assert(S.StartGate());
    S.GateEcho.Playing=true;
    S.User.View=&S.External;
    assert(!S.UpdateGate());
    Cleanup(S,false);
    assert(S.User.View==&S.External && S.ChapterSignal.Calls==1 && S.GateEcho.Calls==1);
    S.User.View=S.Car;
    S.Gate.Scene.Open=true;
    assert(S.StartGate());
    S.Gate.Scene.T=1.;
    assert(S.UpdateGate());
    const auto Before=S.User.Cuts;
    S.Gate.Scene.T=.2;
    assert(S.UpdateGate() && S.User.Cuts==Before+1);
    S.FirstAuthor->Alive=false;
    assert(!S.UpdateGate());
    Cleanup(S,false);
    assert(S.User.View==S.Car && S.ChapterSignal.Calls==2);

    APosadkaMode Changed;
    Changed.Gate.Scene.Open=true;
    assert(Changed.StartGate());
    Changed.User.Owned=&Changed.External;
    assert(!Changed.UpdateGate());
    Cleanup(Changed);
    assert(Changed.User.View==&Changed.External);
}

static void Run(int Hz,int Flags,std::size_t Triangles)
{
    APosadkaMode S;
    auto& Take=S.Gate.Scene;
    Take.Open=true;
    Take.Late=Flags&1;
    Take.Lie=Flags&2;
    const bool Hit=Flags&4;
    S.User.Screen=Hit ? 2560:1920;
    assert(S.StartGate() && !S.StartGate());
    assert(S.User.View==S.FirstEye && !S.Player.Tick && !S.SpareKey);
    assert(S.FirstDeck->Visible && S.FirstDeck->Indices==3*Triangles);
    assert(S.FirstFriend->HasRole(true) && S.FirstAuthor->HasRole(false));
    assert(S.FirstFriend->At.X>0 && S.FirstAuthor->At.X<0);
    assert(S.Room.LampCount==std::size(PosadkaGate::Light));
    int Shadows=0;
    for (const auto& L:S.Room.Lamps)
    {
        assert(L.Active && L.Movable && L.Lumens && L.Root==S.Room.GetRootComponent());
        assert(L.Power>0 && L.Width>0 && L.Height>0 && (L.Aim-L.At).Size()<L.Range);
        Shadows+=L.Shadows;
    }
    assert(Shadows==2 && S.Lights==1 && S.Audio==1);
    for (int I=0;I<10*Hz;++I)
    {
        const bool End=Take.Advance(1./Hz,Hit && I==3*Hz+Hz/2);
        assert(End==(I==10*Hz-1) && S.UpdateGate());
        if (Take.Hit) S.GateEcho.Playing=true;
        for (const auto* Actor:{S.FirstAuthor,S.FirstFriend})
            assert(Actor->Clock==float(Take.T) && bool(Actor->KeyHold)==Take.Hit);
        const auto Frame=PosadkaGate::Camera(Take);
        const auto& Eye=S.Device;
        assert(S.FirstCut==Frame.Cut && S.FirstClock==Take.T && Eye.At.Y>0);
        assert(Eye.At.Z<-17500 && std::abs(Eye.PostProcessSettings.DepthOfFieldFocalDistance-Eye.Aim.Size())<1.e-3);
        assert(std::abs(Eye.Fov-PosadkaFirst::Gate(S.User.Screen,1080).Fov(Frame.Fov))<1.e-4);
    }
    assert(Take.Hit==Hit && S.FirstDeck->Updates==0 && S.User.Cuts==6);
    const int Cuts=S.User.Cuts;
    S.Gate.Handoff=Take.Hit ? 3:2;
    Cleanup(S);
    assert(S.Gate.Handoff==(Hit ? 3:2));
    assert(S.ChapterSignal.Calls==1 && S.Stops==1 && S.Lights==2 && S.Audio==1 && S.User.View==S.Car);
    assert(S.GateEcho.Calls==int(Hit));
    std::printf("%d,%d,%d,%d,%d,%zu,%zu,%d\n",Hz,Flags,Hit,10*Hz,Cuts,Triangles,S.Room.LampCount,Shadows);
}

int main()
{
    const auto Yard=PosadkaGate::Yard({});
    Geometry(Yard);
    Interrupt();
    std::puts("hz,flags,hit,frames,cuts,triangles,lights,shadows");
    for (int Hz:{30,60,120}) for (int Flags=0;Flags<8;++Flags) Run(Hz,Flags,Yard.Indices.size()/3);
}
