// №92. Вход в разговор, смена планов, утрата отдельного актёра,
// возврат камеры и выгрузка всех объектов. Реальные методы на макетах UE.
static int TermsCases()
{
    namespace T=PosadkaTerms;
    using S=T::Scene;
    using namespace ClashWorld;
    std::puts("hz,pick,frames,cuts,flash");
    for (int Hz:{30,60,120}) for (int Pick:{1,2}) for (int Fail=0;Fail<=6;++Fail)
    {
        APosadkaMode M(false);Begin(M,Pick);
        auto& V=M.Motel.Clash;
        auto& Q=M.Motel.Terms;
        const auto& G=V.Game;
        assert(M.StartClashWorld() && !M.StartTermsWorld());
        assert(M.TermsCaptain->HasCaptain() && !M.TermsCaptain->Visible);
        auto* Officer=M.TermsCaptain;
        assert(M.TermsProps.Num()==1 && M.TermsProps[0]->Visible);
        while (G.Now!=P::Done || V.T<1.8)
        {
            assert(V.Clock<24.);
            V.Advance(1./Hz,G.Window());
            if (V.Transfer()) V.Switch(!G.FirstUtug);
        }
        auto B=DeskReview::Book(Pick);
        assert(B.Record(DeskReview::Path(Pick).Pick,true));
        Q.Begin(V,B);
        if (Fail==1) M.StarletRoom->FailAt=M.StarletRoom->Attempts;
        assert(M.StartTermsWorld()==(Fail!=1));
        if (Fail!=1)
        {
            assert(!M.StartTermsWorld() && !M.TermsProps[1]->Visible);
            assert(Officer==M.TermsCaptain && Officer->HasCaptain() && Officer->Visible);
            if (Fail==2) M.TermsCaptain->Alive=false;
            if (Fail==3) M.TermsProps[0]->Registered=false;
            if (Fail==4) M.TermsProps[1]->Alive=false;
            if (Fail==5) M.TermsCaptain->Captain=false;
            if (Fail==6) M.TermsCaptain->Registered=false;
            if (Fail) assert(!M.UpdateClashWorld());
            else
            {
                int Frames=0,Cuts=0,Flash=0;
                while (Q.Now!=S::End)
                {
                    const int Last=M.StarletCut;
                    Q.Advance(1./Hz,Q.Asked ? Pick:3,true);
                    M.Motel.Clock=V.Clock+Q.Clock;
                    assert(M.UpdateClashWorld() && ++Frames<48*Hz);
                    Cuts+=Last!=M.StarletCut;
                    assert(M.StarletCut==T::Camera(Q).Cut);
                    assert(M.TermsProps[1]->Visible==(Q.Clock>=4.74));
                    Flash+=T::Lights(Q)[0].Power==1450.f;
                    for (int I=0;I<3;++I)
                    {
                        auto* A=I==2 ? M.TermsCaptain:I ? M.StarletFriend:M.StarletPatient;
                        const auto Mark=T::Where(Q,I);
                        const auto AtWorld=M.StarletRoom->GetActorTransform().TransformPosition({Mark.X,Mark.Y,Mark.Z});
                        assert(A->Visible && A->Stamp==M.Motel.Clock && Near(A->Location,AtWorld));
                        assert(A->Rotation.Yaw==C::Road::Yaw+Mark.Yaw);
                    }
                }
                assert(Cuts>=9 && ((Pick==2)==(Flash>0)));
                std::printf("%d,%d,%d,%d,%d\n",Hz,Pick,Frames,Cuts,Flash);
            }
        }
        Stop(M,true);
        assert(!M.TermsProps.Num() && !M.TermsCaptain);
    }
    return 0;
}
