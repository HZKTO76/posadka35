#include <string_view>
#include "Idle.inl"
#include "Gaze.inl"
int main()
{
    using PosadkaStory::Phase;
    CheckIdle();
    for (int Page:{16,17,18,19,20,21})
    {
        APosadkaMode M;
        M.bChapters=true;
        M.Chapters.Book.Page=Page;
        M.Level.Hidden=true;
        for (int I=0;I<90*30;++I) M.TickReunion(1.f/30,false);
        M.B.Here.X=232;
        M.Level.Hidden=false;
        M.Pass();
        assert(!M.Reunion.Now().Active() && !M.Downtime.LastAction().Playing());
    }
    // No earlier idle action. The successful switch supplies the location.
    for (int Hz:{30,60,120}) for (bool Garage:{false,true})
    {
        APosadkaMode M;
        M.Weather.Lamps=1;
        M.Downtime.Town.Points[2].Valid=Garage;
        M.B.Follow=true;
        M.Level.Hidden=true;
        for (int I=0;I<90*Hz;++I) M.TickReunion(1.f/Hz,false);
        assert(M.Downtime.LastAction().Beat<0);
        M.B.Here.X=232;
        M.Level.Hidden=false;
        M.Pass();
        const auto& Shot=M.Reunion.Now();
        assert(Shot.Pair && Shot.SpeakerUtug() && Shot.Beat==2);
        assert((std::string_view(Shot.Words()).find("уронили")!=std::string_view::npos)==Garage);
        for (int I=0;I<3*Hz;++I)
        {
            M.TickReunion(1.f/Hz,false);
            if (Garage)
            {
                const auto& Lead=M.B.Hero->Pose->Line;
                const auto& Friend=M.A.Hero->Pose->Line;
                assert(!Lead.Smile && !Friend.Smile && !Friend.Jaw);
                if (I+1==Hz) assert(Lead.Brow>.6f && Friend.Brow<-.3f);
                if (I+1==5*Hz/2) assert(Lead.Brow<-.3f && Friend.Tension>.4f);
            }
        }
        assert(Shot.Active() && !Shot.SpeakerUtug());
        assert((std::string_view(Shot.Words()).find("Ниже")!=std::string_view::npos)==Garage);
        assert(Shot.DroppedCar==Garage);
        if (Garage)
        {
            for (int I=0;I<3*Hz;++I)
            {
                M.TickReunion(1.f/Hz,false);
                const auto& Lead=M.B.Hero->Pose->Line;
                const auto& Friend=M.A.Hero->Pose->Line;
                assert(!Lead.Jaw);
                if (I+1==Hz) assert(!Lead.Smile && Friend.Smile>.2f);
                if (I+1==2*Hz) assert(Lead.Smile>.7f && Friend.Smile>.45f);
                if (I+1==3*Hz) assert(Lead==PosadkaFace::Cue{} && Friend==PosadkaFace::Cue{});
            }
        }
    }
    CheckGaze();
    int Cases=0;
    for (int Hz:{30,60,120}) for (bool Free:{false,true}) for (bool Reverse:{false,true})
    {
        for (int Reason=0;Reason<18;++Reason)
        {
            APosadkaMode M;
            M.bFreeDuo=Free;
            M.bStory=!Free;
            if (Reverse) M.Story.Lead=M.Story.Partner();
            const float Dt=1.f/Hz;
            M.Level.Hidden=Reason!=0;
            if (Reason==1) {M.Level.Hidden=false;M.A.Facing.X=-1;}
            for (int I=0;I<90*Hz;++I) M.TickReunion(Dt,false);
            assert(!M.Reunion.Now().Active());
            M.B.Here.X=232;
            M.Level.Hidden=Reason==2;
            const auto Pending=M.Downtime.LastAction();
            M.Pass();
            const auto& Shot=M.Reunion.Now();
            ++Cases;
            if (!Reason) {assert(!Shot.Active());continue;}
            assert(Shot.Active() && Shot.Pair==(Reason!=2) && Shot.Utug!=Reverse);
            assert(M.B.Hero->Pose->bFirst && Pending.Beat>=0 && M.B.Hero->ActiveBeat()==Shot.Beat && !M.A.Hero->Pose->bFirst);
            assert((Shot.Beat==Pending.Beat)==Pending.Playing());
            assert(Shot.Entry==(Pending.Playing() ? Pending.Elapsed:0.));
            assert(M.B.Hero->Pose->MomentTime==float(Shot.Entry));
            FMinimalViewInfo Camera;
            assert(M.B.MomentCamera(Camera) && Camera.Location.Y>0 && Camera.FOV==66 && M.B.Hero->Seen);
            M.Level.Obstacle=1;
            assert(M.B.MomentCamera(Camera) && Camera.Location.Y<0);
            M.Level.Obstacle=2;
            assert(!M.B.MomentCamera(Camera));
            M.Level.Obstacle=0;
            if (Reason==1 || Reason==2)
            {
                for (int I=0,Count=int(std::ceil((Reason==2 ? Shot.Duration():3.)*Hz));I<Count;++I) M.TickReunion(Dt,false);
                if (Reason==1)
                {
                    assert(Shot.Reply() && M.B.MomentCamera(Camera) &&
                        FVector::DotProduct(Camera.Location-M.A.Here,M.A.GetActorRightVector())<0. && Camera.Location.X<0.);
                    for (int I=0;I<3*Hz;++I) M.TickReunion(Dt,false);
                }
            }
            else
            {
                if (Reason==3)
                {
                    int Talk[2]{};
                    for (int I=0;I<4*Hz;++I)
                    {
                        M.TickReunion(Dt,false);
                        const auto& Opening=M.B.Model.Current.Line;
                        const auto& Answer=M.A.Model.Current.Line;
                        assert((Shot.Reply() ? Opening:Answer).Jaw==0.f);
                        if ((Shot.Reply() ? Answer:Opening).Jaw>0.f) ++Talk[Shot.Reply()];
                    }
                    assert(Talk[0]>Hz/4 && Talk[1]>Hz/6);
                }
                const int Looks=M.A.Model.Looks;
                assert(Looks==(Reason==3 ? 4*Hz+1:1) && M.B.Model.Looks==Looks);
                switch (Reason)
                {
                    case 3: M.User.Key=EKeys::W; break;
                    case 4: M.User.Key=EKeys::BackSpace; break;
                    case 5: M.User.X=8; break;
                    case 6: M.Pursuit.Stars=1; break;
                    case 7: M.User.Wheel=1; break;
                    case 8: M.Story.Mode=Phase::Brake; break;
                    case 9: M.Kros=M.Car; break;
                    case 10: M.bMap=true; break;
                    case 11: M.B.Motion.Y=10; break;
                    case 12: M.A.Alive=false; break;
                    case 13: M.Car->Overturned=true; break;
                    case 14: M.Story.Mode=Phase::Scene; break;
                    case 15: M.Level.Hidden=true; break;
                    case 16: M.User.Key=EKeys::F; break;
                    case 17: M.Pass(); break;
                }
                M.TickReunion(Dt,false);
                assert(M.A.Model.Looks==Looks && M.B.Model.Looks==Looks);
            }
            assert(M.A.Model.Current.Line==PosadkaFace::Cue{} && M.B.Model.Current.Line==PosadkaFace::Cue{});
            assert(!Shot.Active() && !M.B.MomentCamera(Camera) && M.B.Hero->ActiveBeat()<0);
            assert(M.B.Hero->Seen==(Reason==17) && M.User.Pawn==M.Walker);
            assert(M.A.Here.X==0 && M.B.Here.X==232);
            if (Reason==3) CheckRelease(M,Hz);
        }
    }
    std::printf("%d adapter runs: sight, both camera sides, cancellation and restoration OK\n",Cases);
}
