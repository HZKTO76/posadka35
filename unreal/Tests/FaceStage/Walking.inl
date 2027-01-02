// Run through the component and inspect the uploaded P35H geometry.
void Walking(const TSharedPtr<FHeroData>& Data,bool Partner,int Hz)
{
    UPosadkaHero Actor;
    Actor.Pose=MakeShared<FPosadkaHeroPose>();
    auto& S=*Actor.Pose;
    S.Data=Data;
    assert(Actor.RebuildAvatar(Partner));
    auto& W=Actor.Probe;
    const auto Root=Actor.FootOrigin();
    assert(Root.X==344 && Root.Y==-209 && Root.Z==82 && Root.Yaw==90);
    S.FloorGapCm=2;
    W.Raised=true;
    const auto Upper=Actor.GroundAt(17,-10),Lower=Actor.GroundAt(17,10);
    assert(W.Calls==2 && W.Last[0].X==354 && W.Last[0].Y==-192 && W.Last[1].X==334);
    assert(Upper.Hit && Lower.Hit);
    assert(std::abs(Upper.Height-.08f)<1.e-6f && Lower.Height==0 && Lower.Normal.Y==1);
    assert(std::abs(Upper.Normal.X+1./std::sqrt(65.))<1.e-6 &&
           std::abs(Upper.Normal.Y-8./std::sqrt(65.))<1.e-6 && std::abs(Upper.Normal.Z)<1.e-6);
    for (auto* Flag:{&W.Miss,&W.Inside,&W.Steep})
    {
        *Flag=true;
        const auto Rejected=Actor.GroundAt(17,-10);
        assert(!Rejected.Hit && Rejected.Height==0 && Rejected.Normal.Y==1);
        *Flag=false;
    }
    W.Calls=0;
    const float Dt=1.f/Hz;
    const auto Tick=[&](int Expected,bool Air=false,float Latch=-1.f)
    {
        const int Before=W.Calls;
        Actor.Advance(Dt,Air ? 250.f:0.f,Air,{},2.f,Latch,false);
        assert(W.Calls==Before+Expected);
    };
    auto& Mesh=Actor.Main.Parts[PosadkaRig::Body];
    Tick(0); // First sample after placement.
    for (int I=0;I<Hz/2;++I) Tick(2);
    assert(W.Last[0].X>344 && W.Last[1].X<344);
    double Low[2]{999,999};
    const auto& Rest=S.Avatar->Parts[PosadkaRig::Body].Rest;
    for (size_t I=0;I<Rest.size();++I)
    {
        if (Rest[I].P.Y>.125f) continue;
        const int Side=Rest[I].P.X<0;
        Low[Side]=std::min(Low[Side],Mesh.P[I].Z+2.);
    }
    const double Rise=Low[0]-Low[1];
    std::fprintf(stderr,"sole actor=%s hz=%d raised_cm=%.3f flat_cm=%.3f\n",
        Partner ? "Utug":"Tsarev",Hz,Low[0],Low[1]);
    assert(Rise>5 && Rise<11 && std::abs(Low[1])<1.);
    W.Raised=false;
    for (int I=0;I<Hz/3;++I)
    {
        Actor.Transform.Location.Y+=100./Hz;
        Tick(2);
    }
    assert(S.Walk.Speed>99 && S.Walk.Speed<101);
    const auto Phase=S.Walk.Phase;
    const int OldUpdates=Mesh.Updates;
    Actor.Visible=false;
    for (int I=0;I<Hz/2;++I)
    {
        Actor.Transform.Location.Y+=100./Hz;
        Tick(0);
    }
    assert(S.Walk.Phase!=Phase && Mesh.Updates==OldUpdates);
    Actor.Visible=true;
    Actor.Transform.Location.Y+=100./Hz;
    Tick(2);
    assert(!S.Walk.Cut && std::abs(S.Walk.Distance-100.f/Hz)<.001f);
    const auto Revealed=Mesh.P;
    Actor.Transform.Location.Y+=100./Hz;
    Tick(2);
    double Peak=0;
    for (size_t I=0;I<Revealed.size();++I)
    {
        const auto Delta=Mesh.P[I]-Revealed[I];
        Peak=std::max(Peak,std::hypot(Delta.X,Delta.Y,Delta.Z)*Hz);
    }
    std::fprintf(stderr,"walk actor=%s hz=%d probes=%d reveal_peak_cm_s=%.2f\n",
        Partner ? "Utug":"Tsarev",Hz,W.Calls,Peak);
    assert(Peak<650);
    Tick(0,false,.42f); // Grip takes precedence over walking.
    Tick(2);
    const int TickCount=Mesh.Updates;
    const auto Before=W.Calls;
    Actor.TakeOutfit=0;
    Actor.SpotterTake({});
    assert(W.Calls==Before && Mesh.Updates==TickCount+1);
    for (int I=0;I<Hz/5;++I) Tick(0,true);
    assert(S.Walk.Current==PosadkaLocomotion::Mode::Flight);
}

// Поворот после отмены. На рёбрах ступени соседние вершины одной
// подошвы могут оказаться над разными уровнями земли (см. Ground.inl).
struct MomentTurn
{
    struct Sample
    {
        FVector Knee[2]{};
        int Count[2]{};
        double Sole[2]{999.,999.},Gap[2]{999.,999.};
        bool Contact[2]{};
    } Last;
    std::vector<FVector> Previous;
    double KneeSpeed=0.,FirstRise=0.,Slip=0.,Deep=0.,High=0.;
    int Loaded=0;

    void Read(const UPosadkaHero& Actor,int Step,int Hz)
    {
        const auto& Rest=Actor.Pose->Avatar->Parts[PosadkaRig::Body].Rest;
        const auto& Points=Actor.Main.Parts[PosadkaRig::Body].P;
        const auto Gap=[](FVector P){return P.Z-80.-(P.X>344. ? 8.+.125*(P.X-354.):0.);};
        Sample Now;
        if (!Step) Previous.resize(Rest.size());
        for (size_t I=0;I<Rest.size();++I)
        {
            const auto V=Rest[I].P;
            const int J=V.X<0;
            if (V.Y<.52f) assert(std::isfinite(Points[I].X+Points[I].Y+Points[I].Z));
            if (V.Y<=.125f)
            {
                const auto P=Actor.Transform.TransformPosition(Points[I]);
                Now.Sole[J]=std::min(Now.Sole[J],P.Z);
                Now.Gap[J]=std::min(Now.Gap[J],Gap(P));
                // Одна и та же вершина не дальше 8 мм от одной ступени
                // в соседних кадрах. Не путаем перекат и скольжение.
                const auto Before=Previous[I];
                if (Step && (P.X>344.)==(Before.X>344.) &&
                    std::abs(Gap(P))<=.8 && std::abs(Gap(Before))<=.8)
                {
                    Now.Contact[J]=true;
                    Slip=std::max(Slip,Hz*std::hypot(P.X-Before.X,P.Y-Before.Y));
                }
                Previous[I]=P;
            }
            // Центр полосы ткани в 2 см на высоте колена в исходной позе.
            else if (std::abs(V.Y-.50f)<.01f)
            {
                Now.Knee[J]=Now.Knee[J]+Actor.Transform.TransformPosition(Points[I]);
                ++Now.Count[J];
            }
        }
        for (int J:{0,1})
        {
            auto& K=Now.Knee[J];
            assert(Now.Count[J] && Now.Gap[J]<999.);
            K={K.X/Now.Count[J],K.Y/Now.Count[J],K.Z/Now.Count[J]};
            if (!Step) continue;
            const auto D=K-Last.Knee[J];
            KneeSpeed=std::max(KneeSpeed,std::hypot(D.X,D.Y,D.Z)*Hz);
            if (Step==1) FirstRise=std::max(FirstRise,std::abs(Now.Sole[J]-Last.Sole[J]));
            Loaded+=Now.Contact[J];
        }
        const double Low=std::min(Now.Gap[0],Now.Gap[1]);
        Deep=std::max(Deep,-Low);
        High=std::max(High,Low);
        Last=Now;
    }
};

// Отдельно измеряем вход в жест, отмену на месте и отмену с реверсом.
// Пробы земли и вершины читаем с той же границы компонента, что в Walking.
void MomentFeet(const TSharedPtr<FHeroData>& Data,bool Partner,int Hz,int Beat)
{
    UPosadkaHero Actor;
    Actor.Pose=MakeShared<FPosadkaHeroPose>();
    auto& S=*Actor.Pose;
    S.Data=Data;
    assert(Actor.RebuildAvatar(Partner));
    auto& W=Actor.Probe;
    W.Raised=true;
    const float Dt=1.f/Hz;
    const auto Tick=[&](){Actor.Advance(Dt,0.f,false,{},2.f,-1.f,false);};
    const auto& Rest=S.Avatar->Parts[PosadkaRig::Body].Rest;
    const auto& Points=Actor.Main.Parts[PosadkaRig::Body].P;
    double Penetration=0;
    const auto Rise=[&]()
    {
        double Low[2]{999,999};
        for (size_t I=0;I<Rest.size();++I)
        {
            if (Rest[I].P.Y>.125f) continue;
            const int Side=Rest[I].P.X<0;
            Low[Side]=std::min(Low[Side],Points[I].Z);
            // В стойке корпус повёрнут на 90°. Высота известна в каждой
            // вершине из аналитического рельефа, без новой трассировки.
            const double X=-Points[I].Y;
            const double Floor=X>0. ? 8.+.125*(X-10.):0.;
            Penetration=std::max(Penetration,Floor-(Points[I].Z+2.));
        }
        return Low[0]-Low[1];
    };
    for (int I=0;I<=Hz/3;++I) Tick();
    const double Start=Rise();
    assert(Start>5 && Start<11);
    Penetration=0;
    // Beat 4 — продолжаем ритм ожидавшего напарника после Tab.
    // Beat 2 — обмен жестами и резкая смена направления при отмене.
    const bool Reverse=Beat==2;
    MomentTurn Turn;
    PosadkaReunion::Situation Situation;
    Situation.Utug=Partner;
    Situation.Clear=true;
    Situation.Gap=215.;
    auto Shot=PosadkaReunion::Choose(Situation,Beat);
    Shot.Entry=Reverse ? 0.:1.;
    const int Probes=W.Calls;
    double Entry=0,Last=Start,Jump=0,Error=0;
    const int Frames=Hz/5;
    for (int I=0;I<Frames*2;++I)
    {
        if (I<Frames)
        {
            Shot.Seconds=I*Dt;
            Actor.PerformMoment(Beat,true,float(Shot.Entry+Shot.Seconds),&Shot);
            Actor.LookAtPartner(float(Shot.Seconds),.55f,.1f);
        }
        else
        {
            if (I==Frames) Actor.PerformMoment(-1,true,0,nullptr);
            if (Reverse)
            {
                Actor.Transform.Location.Y-=std::min(200.,1350.*(I-Frames+1)/Hz)/Hz;
                Actor.Transform.Yaw+=420./Hz;
            }
        }
        Tick();
        if (I==Frames) assert(!S.bActing && S.Weight>0);
        if (Reverse && I>=Frames-1)
        {
            assert(!S.Walk.Cut);
            Turn.Read(Actor,I-Frames+1,Hz);
#ifdef P35_CURB_VIEW
#include "CurbView.inl"
#endif
        }
        if (I>=Frames && Reverse) continue;
        const double Now=Rise();
        if (I==0)
        {
            Entry=Now;
            const auto* File=std::getenv("P35_MOMENT_MESH");
            if (File && !Partner && Hz==60 && Beat==4)
            {
                // Первый кадр жеста. Треугольники ниже колена, см вдоль
                // бордюра, над плоскостью земли и к контрольной камере.
                std::ofstream Out(File,std::ios::binary);
                const auto& Index=S.Avatar->Parts[PosadkaRig::Body].Index;
                for (size_t J=0;J<Index.size();J+=3)
                {
                    if (Points[Index[J]].Z>50.) continue;
                    for (int K=0;K<3;++K)
                    {
                        const auto V=Index[J+K];
                        const auto P=Points[V],N=S.Dynamic[0].N[V];
                        const float Values[]{float(-P.Y),float(P.Z+2.),float(P.X),
                                             float(-N.Y),float(N.Z),float(N.X)};
                        Out.write(reinterpret_cast<const char*>(Values),sizeof(Values));
                    }
                }
                assert(Out.good());
            }
        }
        Error=std::max(Error,std::abs(Now-Start));
        Jump=std::max(Jump,std::abs(Now-Last));
        Last=Now;
    }
    assert(!S.bActing && S.Weight==0);
    if (Reverse)
    {
        assert(S.Walk.Speed>190 && !S.Walk.Cut);
        std::fprintf(stderr,"moment-turn,%s,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f\n",
            Partner ? "Utug":"Tsarev",Hz,Turn.Loaded,Turn.Slip,Turn.KneeSpeed,Turn.FirstRise,Turn.Deep,Turn.High);
#ifndef P35_BEFORE_MOMENT
        // См и см/с. Контакты считаем по каждой ноге один раз за такт.
        // На кромке отдельные вершины могут зайти в ступеньку до 5,35 см
        // в исходной походке. Отдельно ограничиваем отрыв обеих подошв.
        assert(Turn.Loaded>=Frames/2 && Turn.Slip<420.);
        assert(Turn.KneeSpeed<470. && Turn.FirstRise*Hz<75.);
#ifdef P35_CURB_BASELINE
        assert(Turn.Deep>4. && Turn.Deep<6.);
#else
        assert(Turn.Deep<.10 && Turn.High<.75);
#endif
#endif
    }
    const int Calls=W.Calls-Probes;
    std::fprintf(stderr,"moment,%s,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f\n",
        Partner ? "Utug":"Tsarev",Hz,Beat,Frames*2,Calls,Start,Entry,Jump,Error,Penetration);
#if defined(P35_BEFORE_MOMENT)
    assert(Calls<Frames && Error>5. && Penetration>5.);
#else
    assert(Calls==4*Frames && Error<.5 && Jump<.25 && Penetration<.15);
#endif
}

#if !defined(P35_BEFORE_RELEASE) && !defined(P35_BEFORE_MOMENT) && !defined(P35_CURB_BASELINE)
// Во время встречи камера может открыть героя после скрытого Advance.
// Считываем ту же сетку в кадре открытия и в первые 400 мс управления.
void RevealCurb(const TSharedPtr<FHeroData>& Data,bool Partner,int Hz,bool Other)
{
    UPosadkaHero Actor;
    Actor.Pose=MakeShared<FPosadkaHeroPose>();
    auto& S=*Actor.Pose;
    S.Data=Data;
    assert(Actor.RebuildAvatar(Partner));
    Actor.Transform.Yaw=Other ? -90.:90.;
    Actor.Probe.Raised=true;
    const float Dt=1.f/Hz;
    const auto Tick=[&](){Actor.Advance(Dt,0.f,false,{},2.f,-1.f,false);};
    for(int I=0;I<=Hz/3;++I) Tick();
    PosadkaReunion::Situation Context;
    Context.Utug=Partner;
    Context.Clear=true;
    Context.Gap=215.;
    auto Shot=PosadkaReunion::Choose(Context,2);
    Actor.Visible=false;
    const auto& Mesh=Actor.Main.Parts[PosadkaRig::Body];
    const int Calls=Actor.Probe.Calls,Updates=Mesh.Updates;
    for(int I=0;I<Hz/5;++I)
    {
        Shot.Seconds=I*Dt;
        Actor.PerformMoment(2,true,I*Dt,&Shot);
        Actor.LookAtPartner(I*Dt,.55f,.1f);
        Tick();
    }
    assert(!S.Walk.Cut && Actor.Probe.Calls==Calls && Mesh.Updates==Updates);
    const float Time=S.Seconds,Phase=S.Walk.Phase;
    Actor.ShowForShot();
    Actor.ShowForShot();
    assert(Actor.Visible && Actor.Probe.Calls==Calls+2 && Mesh.Updates==Updates+1);
    assert(S.Seconds==Time && S.Walk.Phase==Phase && S.Previous==S.Line);
    MomentTurn Turn;
    Turn.Read(Actor,0,Hz);
#ifdef P35_REVEAL_VIEW
#define P35_REVEAL_FRAME
#include "CurbView.inl"
#undef P35_REVEAL_FRAME
#endif
    const double Open=Turn.Deep,Gap=std::max(Turn.Last.Gap[0],Turn.Last.Gap[1]);
    Actor.PerformMoment(-1,true,0.f,nullptr);
    for(int I=1;I<=Hz*2/5;++I)
    {
        Actor.Transform.Location.Y+=(Other ? 1.:-1.)*std::min(200.,1350.*I/Hz)/Hz;
        if (I<=Hz/5) Actor.Transform.Yaw+=420./Hz;
        Tick();
        assert(!S.Walk.Cut && Actor.Probe.Calls==Calls+2*(1+I));
        Turn.Read(Actor,I,Hz);
    }
    assert(S.Weight==0 && !S.bActing);
    std::fprintf(stderr,"reveal-curb,%s,%d,%d,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%d\n",
        Partner ? "Utug":"Tsarev",Hz,int(Other),Open,Gap,Turn.Deep,Turn.High,
        Turn.KneeSpeed,Turn.Slip,Turn.Loaded);
#ifndef P35_BEFORE_REVEAL
    // Каждый первый видимый кадр, затем оба шага отмены. См и см/с.
    assert(Open<.01 && Gap<.60);
    assert(Turn.Deep<(Other ? .05:.2) && Turn.High<.75);
    assert(Turn.KneeSpeed<520. && Turn.Slip<405. && Turn.Loaded>=Hz/5);
#endif
}
#endif
