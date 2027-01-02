// Реальная загрузка секций в UPosadkaHero. Вывод WALK читается CarryView.
PosadkaRig::Vec Local(FVector V){return {float(V.X),float(V.Y),float(V.Z)};}

// Опорные плоскости макушки из WaitingPose, но проверяем уже загруженную кисть
// в локальных осях компонента головы. Касание волос допустимо.
struct Crown
{
    using Vec=PosadkaRig::Vec;
    std::array<Vec,5> Normal{{{0,-1,0},{-1,0,0},{0,0,1},{-.78f,.4f,.46f},{-.615f,.788f,0}}};
    std::array<float,5> Limit;
    explicit Crown(const PosadkaRig::Model& Model)
    {
        Limit.fill(-2);
        for (auto& N:Normal) N=N.Unit();
        for (auto Part:{PosadkaRig::Face,PosadkaRig::Lashes,PosadkaRig::Hair})
            for (const auto& V:Model.Parts[Part].Rest)
                if (V.P.Y>1.525f)
                    for (size_t I=0;I<Normal.size();++I)
                        Limit[I]=std::max(Limit[I],V.P.Dot(Normal[I]));
    }

    float Clearance(const UPosadkaHero& Actor,const std::vector<size_t>& Hand) const
    {
        const auto X=Local(Actor.Top.Forward),Z=Local(Actor.Top.Up);
        const auto Y=PosadkaReunion::Gesture::Cross(Z,X);
        auto Gap=Limit;
        Gap.fill(2);
        for (auto K:Hand)
        {
            const auto P=Local(Actor.Main.Parts[0].P[K]-Actor.Top.Origin)*.01f;
            const Vec LocalPoint{-P.Dot(Y),P.Dot(Z),P.Dot(X)};
            for (size_t I=0;I<Normal.size();++I)
                Gap[I]=std::min(Gap[I],LocalPoint.Dot(Normal[I])-Limit[I]);
        }
        return *std::max_element(Gap.begin(),Gap.end());
    }
};

void ReleaseMesh(const UPosadkaHero& Actor)
{
    using namespace PosadkaRig;
    const auto& S=*Actor.Pose;
    const auto X=Local(Actor.Top.Forward),Z=Local(Actor.Top.Up);
    const auto Y=PosadkaReunion::Gesture::Cross(Z,X);
    const auto Rotate=[&](Vec V){return X*V.X+Y*V.Y+Z*V.Z;};
    assert(std::fwrite("WALK",1,4,stdout)==4);
    for (int L=0;L<LayerCount;++L)
    {
        const auto& Part=S.Avatar->Parts[L];
        std::vector<Vec> Frame;
        Frame.reserve(2*Part.Rest.size());
        Skin(Part,nullptr,0,[&](size_t I,Vec P,Vec N,Vec)
        {
            if (L<Hair || L==Teeth)
            {
                const auto& Stream=L==Teeth ? S.Teeth:S.Dynamic[L];
                P=Local(Stream.P[I]);
                N=Local(Stream.N[I]);
            }
            if (L==Hair) PosadkaFace::SeatBrow(*S.Avatar,Part.Rest[I],P,S.Previous.Brow,Actor.bPartner,0.f);
            if (L>=Lashes)
            {
                P=Rotate(P)+Local(Actor.Top.Origin);
                N=Rotate(N);
            }
            assert(P.Valid(280) && std::abs(N.Size2()-1)<.0001f);
            Frame.push_back({25+P.Y,138-P.X,P.Z});
            Frame.push_back({N.Y,-N.X,N.Z});
        });
        assert(std::fwrite(Frame.data(),sizeof(Vec),Frame.size(),stdout)==Frame.size());
    }
}

void Release(const TSharedPtr<FHeroData>& Data,bool U,int Hz,float T,int Beat,bool Mesh=false,
             bool First=true,bool Freed=true,bool Moving=false)
{
    UPosadkaHero Actor;
    Actor.Pose=MakeShared<FPosadkaHeroPose>();
    auto& S=*Actor.Pose;
    S.Data=Data;
    assert(Actor.RebuildAvatar(U));
    const float Dt=1.f/Hz;
    S.Seconds=T+1.2f-2*Dt;
    const auto Tick=[&](float Clock){Actor.Advance(Dt,0,false,{},2,Clock,Freed && Clock>2.55f);};
    Tick(-1);
    if (Beat>=0)
    {
        PosadkaReunion::Situation Context;
        Context.Utug=First ? U:!U;
        Context.Clear=true;
        Context.Gap=215.;
        auto Shot=PosadkaReunion::Choose(Context,Beat);
        Shot.Seconds=T;
        assert(Shot.Beat==Beat);
        Actor.PerformMoment(Beat,First,T,&Shot);
        Actor.LookAtPartner(T,.53f,.11f);
    }
    Tick(Beat<0 ? T:-1.f);
    const auto& Body=Actor.Main.Parts[PosadkaRig::Body].P;
    const auto& Rest=S.Avatar->Parts[PosadkaRig::Body].Rest;
    std::vector<size_t> Hands[2];
    for (size_t I=0;I<Rest.size();++I)
    {
        const auto& V=Rest[I];
        const auto J=V.Joint[std::max_element(V.Weight,V.Weight+4)-V.Weight];
        if (J==7 || J==8 || J==21 || J==23) Hands[0].push_back(I);
        if (J==11 || J==12 || J==22 || J==24) Hands[1].push_back(I);
    }
    assert(!Hands[0].empty() && !Hands[1].empty());
    std::optional<Crown> Hair;
    if (First && Beat==5) Hair.emplace(*S.Avatar);
    float Nearest=2;
    auto Last=Body;
    // Ещё один такт после конца затухания для сравнения скорости обычного шага.
    const int End=Hz*2/5+int(!Mesh);
    for (int I=0;I<=End;++I)
    {
        if (I)
        {
            if (I==1 && Beat>=0) Actor.PerformMoment(-1,true,0,nullptr);
            if (Moving)
            {
                Actor.Transform.Location.Y-=std::min(200.,1350.*I/Hz)/Hz;
                Actor.Transform.Yaw+=420./Hz;
            }
            Tick(-1);
            if (Moving) assert(!S.Walk.Cut && S.Walk.Speed>0);
            assert(S.Latch<0 && !S.bFreed && !S.bActing && S.Line==PosadkaFace::Cue{});
        }
        if (Mesh) {ReleaseMesh(Actor);continue;}
        float Peak[2]{};
        for (int J:{0,1})
            for (auto K:Hands[J])
            {
                const auto Delta=Local(Body[K]-Last[K]);
                assert(Delta.Valid(150));
                Peak[J]=std::max(Peak[J],std::sqrt(Delta.Size2()));
            }
        if (Hair) Nearest=std::min(Nearest,Hair->Clearance(Actor,Hands[1]));
        const auto& C=S.Previous;
        std::printf("%d,%d,%.2f,%d,%d,%d,%d,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n",
            int(U),Beat,T,int(First),int(Freed && Beat<0 && T>2.55f),int(Moving),Hz,I,Peak[0],Peak[1],C.Smile,C.Tension,C.Brow,C.Squint,C.Jaw,C.Round);
        Last=Body;
    }
    if (Hair)
    {
        std::fprintf(stderr,"crown,%d,%d,%d,%.4f mm\n",int(U),int(Moving),Hz,Nearest*1000);
        assert(Nearest>0.f);
    }
    assert(S.Previous==PosadkaFace::Cue{});
}

#if !defined(P35_BEFORE_RELEASE) && !defined(P35_BEFORE_MOMENT)
// Прервали жест у виска, скрыли героя от камеры на секунду. Показываем
// его после Advance и сравниваем с первым обычным тактом. Подъём руки
// измеряем по вершинам, попавшим в секцию, а не по целям IK.
void RevealAfterInterrupt(const TSharedPtr<FHeroData>& Data,bool U,int Hz)
{
    UPosadkaHero Actor;
    Actor.Pose=MakeShared<FPosadkaHeroPose>();
    auto& S=*Actor.Pose;
    S.Data=Data;
    assert(Actor.RebuildAvatar(U));
    const float Dt=1.f/Hz;
    const auto Tick=[&](){Actor.Advance(Dt,0,false,{},2,-1,false);};
    auto& Body=Actor.Main.Parts[PosadkaRig::Body];
    const auto& Rest=S.Avatar->Parts[PosadkaRig::Body].Rest;
    PosadkaReunion::Situation Context;
    Context.Utug=U;
    Context.Clear=true;
    Context.Rain=true;
    Context.Gap=215.;
    auto Shot=PosadkaReunion::Choose(Context,5);
    for(int I=0;I<=Hz*3/2;++I)
    {
        Shot.Seconds=double(I)/Hz;
        Actor.PerformMoment(5,true,float(Shot.Seconds),&Shot);
        Tick();
    }
    const auto Freeze=Body.P;
    const auto LastFace=S.Previous;
    const int Updates=Body.Updates;
    Actor.Visible=false;
    Actor.PerformMoment(-1,true,0,nullptr);
    for(int I=0;I<Hz;++I) Tick();
    assert(Body.Updates==Updates && S.Previous==LastFace && S.Weight==0.f);
    const float Clock=S.Seconds,Phase=S.Walk.Phase;
    const int Calls=Actor.Probe.Calls;
    Actor.ShowForShot();
    Actor.ShowForShot();
    assert(Actor.Visible && Body.Updates==Updates+1 && Actor.Probe.Calls==Calls+2);
    assert(S.Seconds==Clock && S.Walk.Phase==Phase && S.Previous==PosadkaFace::Cue{});
    const auto Updated=Body.P;
    Tick();
    const auto Drift=[&](const auto& From,const auto& To)
    {
        float Peak=0.f;
        for(size_t J=0;J<Rest.size();++J)
        {
            const auto& V=Rest[J];
            const auto K=V.Joint[std::max_element(V.Weight,V.Weight+4)-V.Weight];
            if (K==11 || K==12 || K==22 || K==24)
                Peak=std::max(Peak,Local(To[J]-From[J]).Size2());
        }
        return std::sqrt(Peak);
    };
    const float Stale=Drift(Freeze,Body.P),Live=Drift(Updated,Body.P);
    std::fprintf(stderr,"reveal-interrupt,%d,%d,%.4f,%.4f\n",int(U),Hz,Stale,Live);
    assert(Stale>50.f && Live<1.f);
}

void Reveal(const TSharedPtr<FHeroData>& Data,bool U,int Hz)
{
    RevealAfterInterrupt(Data,U,Hz);
    UPosadkaHero Actor;
    Actor.Pose=MakeShared<FPosadkaHeroPose>();
    auto& S=*Actor.Pose;
    S.Data=Data;
    assert(Actor.RebuildAvatar(U));
    const float Dt=1.f/Hz;
    const auto Tick=[&](float T=-1.f){Actor.Advance(Dt,0,false,{},2,T,false);};
    auto& Mesh=Actor.Main.Parts[PosadkaRig::Body];
    PosadkaReunion::Situation Context;
    Context.Utug=U;
    Context.Clear=true;
    Context.Gap=215.;
    auto Shot=PosadkaReunion::Choose(Context,4);
    Shot.Seconds=1.48;
    for (bool Door:{false,true})
    {
        if (Door && U) continue;
        Tick();
        Actor.Visible=false;
        const int Old=Mesh.Updates;
        if (!Door) Actor.PerformMoment(4,true,1.48f,&Shot);
        Tick(Door ? 1.90f:-1.f);
        assert(Mesh.Updates==Old);
        const float Time=S.Seconds,Phase=S.Walk.Phase;
        const auto Shown=Door ? PosadkaDitch::Face(false,1.90f):PosadkaFace::Exchange(Shot,true,U);
        Actor.ShowForShot();
        assert(Actor.Visible && S.Previous==Shown && Mesh.Updates==Old+1);
        Actor.ShowForShot();
        assert(S.Seconds==Time && S.Walk.Phase==Phase && Mesh.Updates==Old+1);
        if (!Door) Actor.PerformMoment(-1,true,0,nullptr);
        Tick();
        assert(S.Previous!=Shown && S.Previous!=PosadkaFace::Cue{});
        // Независимая реплика перебивает затухание, в паузу оно не возвращается.
        S.Line.Brow=.7f;
        Tick();
        assert(S.Previous==S.Line);
        S.Line={};
        Tick();
        assert(S.Previous==S.Line);
        // Повторный вход без переноса чужого голоса или позы.
        Actor.PerformMoment(4,true,1.48f,&Shot);
        Tick();
        assert(S.Previous==PosadkaFace::Exchange(Shot,true,U));
        Actor.PerformMoment(-1,true,0,nullptr);
        Actor.Transform.Location.Y+=500.;
        Tick();
        assert(S.Walk.Cut && S.Exit.Arms()==0 && S.Previous==PosadkaFace::Cue{});
    }
    Actor.PerformMoment(4,true,1.48f,&Shot);
    Tick();
    Actor.PerformMoment(-1,true,0,nullptr);
    Tick();
    assert(S.Exit.Arms()>0 && Actor.RebuildAvatar(!U));
    assert(S.Exit.Arms()==0 && S.Previous==PosadkaFace::Cue{});
}
#endif
