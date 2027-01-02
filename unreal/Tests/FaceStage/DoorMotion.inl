// The real DoorMotion, Advance, IK, foot placement and skin upload run
// together. Ground.inl puts the origin 2 cm above a level floor.
void AtDoor(const TSharedPtr<FHeroData>& Data,bool Partner,int Hz)
{
    float Worst=0.f;
    double Other=0.;
    for (int Side:{-1,1})
    {
        UPosadkaHero Actor;
        Actor.Pose=MakeShared<FPosadkaHeroPose>();
        auto& S=*Actor.Pose;
        S.Data=Data;
        assert(Actor.RebuildAvatar(Partner));
        const auto& Rest=S.Avatar->Parts[PosadkaRig::Body].Rest;
        const auto& Points=Actor.Main.Parts[PosadkaRig::Body].P;
        const auto Mark=Actor.Transform.TransformPosition({-8.3,-Side*66.34,77.5});
        const float Dt=1.f/Hz;
        const auto Tick=[&](float T)
        {
            const auto Dip=Actor.DoorMotion(T,Mark,true,Dt,{double(Side),0.,0.});
            Actor.Advance(Dt,0.f,false,{},2.f,-1.f,false);
            return Dip;
        };
        for (int I=0;I<Hz/3;++I) assert(Tick(0.f)==0.f);
        const auto Reach=[&]()
        {
            double Far=0.;
            for (size_t I=0;I<Rest.size();++I)
            {
                const int J=Rest[I].Joint[0];
                if (J==(Side>0 ? 7:11) || J==(Side>0 ? 8:12) || J==(Side>0 ? 21:22))
                    Far=std::max(Far,-Side*Points[I].Y);
            }
            return Far;
        };
        const auto Start=Reach();
        for (int I=1;I<=3*Hz/5;++I) Tick(float(I)/(3*Hz/5));
        assert(S.AtDoor.Side==Side && S.AtDoor.Bend()>.999f && S.AtDoor.AtPanel);
        const auto End=Reach();
        assert(End-Start>24 && End>65 && End<66.35);
        if (Side<0) Other=End;
        else assert(std::abs(Other-End)<.01);
        Worst=std::max(Worst,float(End));
        for (int I=0;I<Hz/5;++I) Tick(0.f);
        assert(S.AtDoor.Gain==0 && S.AtDoor.Side==0 && Reach()<Start+6.);
    }
    std::fprintf(stderr,"door_motion utug=%d hz=%d reached_cm=%.4f both_sides=1\n",Partner,Hz,Worst);
}
