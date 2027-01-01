// На обоих исходах у воды используем тот же слот декораций.
// Вариант с причалом не должен подгружать автомобиль и утренний свет.
static void Shore(int Hz,bool Answered,bool Knock)
{
    Missing=-1;Loaded.clear();
    APosadkaMode M(false);
    Begin(M,2);
    const int Plan=Answered ? 5:1;
    auto B=DeskReview::Book(Plan);
    B.Choice[26]=1;B.Choice[59]=2;
    assert(B.Record(DeskReview::Choice(Plan),true));
    B.Answered=Answered;
    assert(B.Record(2,false));
    PosadkaChapters::Reading R;
    assert(R.Decode(B.Encode()) && R.Answered==Answered);
    auto& N=M.Motel;
    auto& V=N.Summit;
    V.Begin(R);
    assert(V.CanReach() && !V.CanMeet() && V.Arrive());
    M.Story.Lead=Hero::Utyug;
    const bool Ticking=M.Car->Ticking;
    assert(M.StartStarlet() && M.SpotCars.Num()==0);
    assert(M.StarletParts.Num()==X::Yard+1 && M.StarletLights.Num()==X::DawnLight);
    const auto* Pier=M.StarletParts[X::Yard];
    const auto* Blue=M.StarletLights[X::FinalLight+11];
    const auto* Amber=M.StarletLights[X::FinalLight+12];
    const auto OldBlue=Blue->Location,OldAmber=Amber->Location;
    int Frames=0;
    for (int Limit=0;;++Limit)
    {
        assert(Limit<36*Hz);
        N.T=V.T;N.Clock=V.Clock;
        assert(M.UpdateStarlet() && V.Answered==Answered && V.Pass);
        assert(Pier->Visible==V.AtShore());
        if (V.AtShore())
        {
            ++Frames;
            assert(Blue->Location.Y==5620. && Amber->Location.Y==6080.);
            assert(Blue->Power>0.f && Amber->Power>0.f && M.StarletLights[X::FlareLight]->Power==0.f);
            assert(M.StarletParts[X::Outside+1]->Visible);
            for (int I=X::Splash;I<X::Yard;++I)
                assert(M.StarletParts[I]->Visible==((I-X::Splash)%PosadkaWave::Layers==PosadkaWave::Trail));
        }
        if (V.Now==P::LastFrame) break;
        if (V.Now==P::Select) {assert(V.Decide(2,false,false));continue;}
        if (V.CanAgree()) {assert(V.Decide(0,true,false));continue;}
        V.Advance(1./Hz,0,Knock && V.CanKnock(),false);
    }
    assert(V.Knocked==Knock && Frames==6*Hz+1);
    V.Begin(R);
    assert(V.Arrive() && M.UpdateStarlet() && !V.Knocked && !Pier->Visible);
    assert(Near(Blue->Location,OldBlue) && Near(Amber->Location,OldAmber));
    Release(M,Ticking);
}
