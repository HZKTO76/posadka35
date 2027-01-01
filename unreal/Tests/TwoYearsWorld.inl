// Включается в SummitWorld. Пройти переход «река → ворота» на том же
// наборе компонентов и вернуть все компоненты на исходные места при R.
static void Years(int Hz,bool Imported)
{
    Missing=-1;Loaded.clear();
    APosadkaMode M(false);
    Begin(M,2);
    if (Imported) M.LocalCars(1);
    auto& N=M.Motel;
    auto& V=N.Summit;
    auto Book=DeskReview::Book(1);
    Book.Choice[26]=1;Book.Choice[59]=1;
    assert(Book.Record(DeskReview::Choice(1),true) && Book.Record(2,false));
    V.Begin(Book);
    assert(V.CanMeet() && V.CanLegacy() && X::LegacyBase(V)==X::Total && V.Arrive());
    M.Story.Lead=Hero::Utyug;
    const bool Ticking=M.Car->Ticking;
    assert(M.StartStarlet());
    const auto Cars=M.SpotCars;
    assert(Cars.Num()==9 && Loaded.size()==(Imported ? 6:9));
    assert(M.StarletParts.Num()==X::Total+int(PosadkaLegacy::Count));
    assert(Cars[0]->Model->Path.ends_with(Imported ? ".SM_drive_torp":".SM_spot_torp"));
    const auto* Eye=M.StarletEye;
    const auto* Writer=M.StarletPatient;
    const auto* Partner=M.StarletFriend;
    int Frames=0,YearsFrames=0,Flashes=0;
    double Slide=0.;
    bool Lit=false;
    for (;;)
    {
        assert(++Frames<42*Hz);
        N.T=V.T;N.Clock=V.Clock;
        assert(M.UpdateStarlet());Verify(M);
        assert(Eye==M.StarletEye && Writer==M.StarletPatient && Partner==M.StarletFriend);
        assert(V.WantsFriend() && M.SpotCars==Cars && !M.TermsCaptain);
        for (int J=0;J<9;++J)
        {
            const auto* Item=Cars[J];
            if (Imported && J>=6) {assert(!Item);continue;}
            assert(Item && Item->Visible==V.AtYears() && Item->Placements==1 && Item->Rotation.Yaw==-90.);
            if (J==0) assert(Item->Location.X==640. && Item->Location.Y==-70.);
            if (Imported && J>0 && J<=4)
                assert(Item->Location.Y==(J<=2 ? -191.:48.) && Item->Location.X==(J%2 ? 569.:711.));
            if (!Imported && J>=5) assert(Near(Item->Location,Cars[J-4]->Location));
        }
        for (int I=X::Yard;I<X::Total;++I) assert(M.StarletParts[I]->Visible==V.AtYears());
        for (int I=X::Total;I<M.StarletParts.Num();++I) assert(!M.StarletParts[I]->Visible);
        if (V.AtYears())
        {
            ++YearsFrames;
            for (int I=0;I<X::Yard;++I) assert(!M.StarletParts[I]->Visible);
            int Shadows=0;
            for (int I=0;I<M.StarletLights.Num();++I)
            {
                const auto* L=M.StarletLights[I];
                if (I<X::DawnLight) assert(L->Power==0.f);
                Shadows+=L->Shadows && L->Power>0.f;
            }
            assert(Shadows==2);
            const auto* Lamp=M.StarletLights[X::DawnLight+5];
            assert(Lamp->Power==M.StarletLights[X::DawnLight+6]->Power);
            Flashes+=Lamp->Power>0.f && !Lit;
            Lit=Lamp->Power>0.f;
            const auto Y=M.StarletParts[X::Shutter]->Location.Y;
            assert(Y>=Slide && Y<=230.001);
            Slide=Y;
            if (V.T>=2.) assert(Slide==230.);
        }
        if (V.Now==P::LastFrame) break;
        if (V.Now==P::Select) {assert(V.Decide(2,false,false));continue;}
        if (V.CanAgree()) {assert(V.Decide(0,true,false));continue;}
        V.Advance(1./Hz,0,false,false);
    }
    assert(YearsFrames==Hz*12+1 && Flashes==2 && V.AtYears());
    V.Begin(Book);
    assert(V.Arrive() && M.UpdateStarlet());
    for (auto* Item:Cars) if (Item) assert(!Item->Visible);
    assert(!M.StarletParts[X::Yard]->Visible && !M.StarletParts[X::Shutter]->Visible);
    for (int I=X::DawnLight;I<M.StarletLights.Num();++I) assert(M.StarletLights[I]->Power==0.f);
    Release(M,Ticking);
    for (auto* Item:Cars) if (Item) assert(!Item->Alive);
}
