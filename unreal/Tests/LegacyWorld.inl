// №93. Один комплект Читырки на весь дубль, в том числе после повтора.
// Три возможных соседа мастерской в списке деталей — ворота, причал или только река.
static void Legacy(int Hz,bool Imported,int Pick)
{
    namespace L=PosadkaLegacy;
    Missing=-1;Loaded.clear();
    APosadkaMode M(false);
    Begin(M,2);
    if (Imported) M.LocalCars(1);
    auto& N=M.Motel;
    auto& V=N.Summit;
    auto Book=DeskReview::Book(1);
    const bool Partners=Pick==1 && Hz==60;
    if (Partners) for (int Page:{4,12,22,24}) Book.Choice[Page]=2;
    Book.Choice[26]=Pick==2 ? 2:1;
    Book.Choice[59]=1;
    assert(Book.Record(DeskReview::Choice(1),true) && Book.Record(2,false));
    V.Begin(Book);
    assert(V.CanLegacy() && V.NeedsCar() && V.Arrive() && !V.MoneyForCar);
    assert(V.CanMeet()==(Pick==1 && !Partners) && V.CanReach()==Partners);
    const int Base=Pick==2 ? X::Yard:Partners ? X::Yard+1:X::Total;
    assert(X::LegacyBase(V)==Base && X::Pieces(V)==Base+int(L::Count));
    M.Story.Lead=Hero::Utyug;
    const bool Ticking=M.Car->Ticking;
    assert(M.StartStarlet());
    const auto Cars=M.SpotCars;
    const auto Parts=M.StarletParts;
    const auto Lamps=M.StarletLights;
    const auto* Eye=M.StarletEye;
    const auto* Writer=M.StarletPatient;
    const auto* Friend=M.StarletFriend;
    assert(Parts.Num()==Base+5 && Lamps.Num()==X::DawnLight+7 && Cars.Num()==9);
    std::array<FVector,9> Rest{};
    for (int J=0;J<Cars.Num();++J)
    {
        const auto* Item=Cars[J];
        if (Imported && J>=6) {assert(!Item);continue;}
        assert(IsValid(Item) && !Item->Visible && Item->Registered && Item->Moving);
        assert(!Item->Solid && !Item->Overlap && !Item->Nav && Item->Parent==&M.StarletRoom->Home);
        Rest[J]=Item->Location;
        if (!J) assert(Item->Model->Path.ends_with(Imported ? ".SM_drive_torp":".SM_spot_torp"));
        if (Imported && J>=1 && J<=4)
        {
            assert(Item->Model->Path.ends_with(".SM_local_wheel"));
            assert(Rest[J].X==(J%2 ? 569.:711.) && Rest[J].Y==(J<=2 ? -191.:48.));
            assert(std::abs(Rest[J].Z-(30.+.2*(J-1)))<1.e-5);
        }
    }
    const auto* Left=Lamps[X::DawnLight+5];
    const auto* Right=Lamps[X::DawnLight+6];
    int Wave=0,Seen=0,Cut=1133,Flashes=0;
    bool Lit=false,Retried=false;
    double Lift=0.;
    for (int Frame=0;;++Frame)
    {
        assert(Frame<70*Hz);
        N.T=V.T;N.Clock=V.Clock;
        assert(M.UpdateStarlet());Verify(M);
        assert(M.StarletEye==Eye && M.StarletPatient==Writer && M.StarletFriend==Friend);
        assert(M.StarletParts==Parts && M.StarletLights==Lamps && M.SpotCars==Cars && !M.TermsCaptain);
        assert(V.WantsFriend() && Loaded.size()==(Imported ? 6:9) && X::LegacyBase(V)==Base);
        const bool Show=V.AtLegacy();
        const double T=V.LegacyTime();
        for (int J=0;J<Cars.Num();++J)
        {
            const auto* Item=Cars[J];
            if (!Item) continue;
            assert(Item->Visible==Show && Item->Rotation.Yaw==-90.);
            const double Z=Show ? L::Offset(T,J,Imported):0.;
            assert(Near(Item->Location,Rest[J]+FVector{0.,0.,Z}));
            if (!Imported && J>=5) assert(Near(Item->Location,Cars[J-4]->Location));
            if (Imported && J==5) assert(std::abs(Item->Location.Z-Rest[J].Z-Cars[0]->Location.Z+Rest[0].Z)<1.e-5);
            if (Show && J>=1 && J<=4) assert((Item->Location.Z>Rest[J].Z+1.e-5)==(T<3.78-1.e-6));
        }
        for (int I=Base;I<Parts.Num();++I) assert(Parts[I]->Visible==Show);
        Wave+=V.AtWave();
        if (!Show)
        {
            for (int I=X::DawnLight;I<Lamps.Num();++I) assert(!Lamps[I]->Power);
        }
        else
        {
            assert(!V.AtWave() && Wave==12*Hz && V.WaveEnding==3+Pick && V.MoneyForCar);
            assert(!Writer->Visible && !Friend->Visible && !V.AtShore() && !V.AtYears());
            assert(std::abs(T-double(Seen)/Hz)<1.e-6);
            assert(M.StarletCut==Cut || M.StarletCut==Cut+1);
            Cut=M.StarletCut;
            assert(Cut>=1134 && Cut<=1136);
            for (int I=0;I<Base;++I) assert(!Parts[I]->Visible);
            for (int J=0;J<int(L::Count);++J)
            {
                const auto* Part=Parts[Base+J];
                assert(X::Moves(V,Base+J)==(J==L::Arms || J==L::First || J==L::Second));
                assert(Part->Rotation.Roll==Story::Position(N,Base+J).Roll);
                assert(Near(Part->Scale,{1.,1.,1.}));
            }
            Lift=std::max(Lift,Cars[0]->Location.Z-Rest[0].Z);
            for (int I=0;I<X::DawnLight;++I) assert(!Lamps[I]->Power);
            for (int I=0;I<5;++I) assert(Lamps[X::DawnLight+I]->Power>0.f);
            for (int I=0;I<7;++I)
            {
                const auto* Lamp=Lamps[X::DawnLight+I];
                assert(Lamp->Shadows==(I<2) && Near(Lamp->Location,At(L::Lamp(I))));
            }
            assert(Left->Power==Right->Power);
            if (Left->Power>0.f && !Lit)
            {
                assert(Flashes<2 && std::abs(T-(Flashes ? 5.04:4.72))<=1./Hz+1.e-6);
                assert(Left->Color.R>Left->Color.G && Left->Color.G>Left->Color.B);
                ++Flashes;
            }
            Lit=Left->Power>0.f;
            ++Seen;
            // Прервать на подъёмнике. Положение и свет должны сброситься
            // сразу при возврате на мост, без повторной загрузки машины.
            if (!Retried && T>=2.3)
            {
                assert(V.Arrive() && !V.MoneyForCar && !V.AtLegacy());
                Retried=true;Wave=Seen=0;Cut=1133;Lift=0.;
                continue;
            }
        }
        if (V.Now==P::LastFrame) break;
        if (V.Now==P::Select) {assert(V.Decide(Pick,false,false));continue;}
        if (V.CanAgree()) {assert(V.Decide(0,true,false));continue;}
        V.Advance(1./Hz,0,V.OnWaveBeat(),false);
    }
    assert(Retried && V.AtLegacy() && V.LegacyTime()==6. && Seen==6*Hz+1 && !V.Cue());
    assert(Cut==1136 && Flashes==2 && !Lit && std::abs(Lift-31.28)<1.e-4);
    for (int J=0;J<Cars.Num();++J) if (Cars[J]) assert(Near(Cars[J]->Location,Rest[J]));
    Release(M,Ticking);
    assert(!M.SpotCars.Num());
    for (auto* Item:Cars) if (Item) assert(!Item->Alive);
}
