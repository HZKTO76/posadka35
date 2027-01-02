static double length(FVector v){return std::sqrt(FVector::DotProduct(v,v));}
static void run(int hz,int mode)
{
    APosadkaCar car;
    APlayerController pc;
    pc.target=pc.pawn=&car;
    AActor other;
    APosadkaKros actor;
    world={};loads=0;
    car.tick=pc.hud.bShowHUD=mode!=4;
    fail=mode==4?Fault::FirstSpot:Fault::None;
    assert(actor.Start(&car,&pc));
    assert(!actor.CheckPackagedCast());
    assert(pc.target==&actor&&pc.hud.bShowHUD&&!car.tick&&!actor.hidden);
    assert(world.floor==(mode==4?2:1)&&world.feet>16&&world.sweep>20);
    auto* witness=dynamic_cast<UProceduralMeshComponent*>(actor.components[1].get());
    auto* friendMesh=dynamic_cast<UProceduralMeshComponent*>(actor.components[2].get());
    auto* lens=dynamic_cast<UCameraComponent*>(actor.components[3].get());
    assert(witness&&friendMesh&&lens&&friendMesh->parent==witness);
    assert(lens->parent==actor.GetRootComponent()&&witness->created==6&&friendMesh->created==6);
    assert(loads==4);
    assert(friendMesh->vertices[0].size()>1134);
    int n=0;
    double maxDrift=0;
    for(;;)
    {
        const auto time=float(n*(double)(1.f/hz));
        const auto motion=PosadkaCarry::At(time);
        assert(length(lens->rel.pos-KrosVector(PosadkaCarry::WalkingCamera(time).Eye))<.001);
        assert(friendMesh->bodyUpdates==0);
        for(int i=0;i<3;++i)
        {
            FVector v=friendMesh->vertices[0][i*567];
            PosadkaRig::Vec x{float(v.X),float(v.Y),float(v.Z)};
            auto expected=motion.World(PosadkaCarry::Place(x,true),true);
            maxDrift=std::max(maxDrift,length(friendMesh->worldPoint(v)-KrosVector(expected)));
        }
        if(n<5*hz)
        {
            const auto& body=witness->vertices[0];
            assert(!body.empty());
            double bottom=100.;
            for(const auto& v:body)bottom=std::min(bottom,witness->worldPoint(v).Z);
            assert(bottom>-.25&&bottom<.25);
            // Every quarter second the box tested before start must contain
            // both actors horizontally, including the outermost moving limbs.
            if((4*n)%hz<4)
                for(auto* mesh:{witness,friendMesh})
                    for(const auto& section:mesh->vertices)
                        for(const auto& point:section)
                        {
                            const auto p=mesh->worldPoint(point);
                            assert(std::abs(p.X)<=world.box.X&&std::abs(p.Y)<=world.box.Y);
                            assert(p.Z>=-.25&&p.Z<=100.+world.box.Z);
                        }
        }
        assert(loads==4&&witness->bodyUpdates<=int(PosadkaCarry::WalkEnd*hz)+1);
        ++n;
        if(mode>0&&mode<4&&n==hz*2)
        {
            if(mode==2){pc.SetViewTarget(&other);assert(!actor.Advance(.1f,.1f));}
            if(mode==3)actor.EndPlay(EEndPlayReason::Destroyed);
            break;
        }
        const float next=float(n*double(1.f/hz));
        if(!actor.Advance(next,next))break;
        assert(n<13*hz);
    }
    if(mode==0||mode==4)
    {
        assert(n==12*hz);
        assert(witness->bodyUpdates==int(PosadkaCarry::WalkEnd*hz));
    }
    assert(maxDrift<.001);
    actor.Stop();
    actor.EndPlay(EEndPlayReason::Destroyed);
    assert(pc.target==(mode==2?&other:&car)&&pc.pawn==&car&&pc.hud.bShowHUD==(mode!=4)&&car.tick==(mode!=4)&&actor.hidden);
    std::cout<<hz<<","<<mode<<","<<n<<","<<witness->bodyUpdates<<","<<loads<<","<<maxDrift<<","<<world.feet<<","<<world.sweep<<std::endl;
}
int main(int argc,char** argv)
{
    assert(argc==2||argc==3);
    carry=argv[1];
    if(argc==3)
    {
        content=argv[2];
        for(Fault issue:{Fault::None,Fault::ShortTake,Fault::CorruptTake,Fault::Material})
        {
            fail=issue;world={};loads=0;
            FString error;
            const bool ok=PosadkaMountedStory::Check(&world,error);
            assert(ok==(issue==Fault::None)&&error.empty()==ok);
            const bool voiceFailure=issue==Fault::ShortTake||issue==Fault::CorruptTake;
            assert((error.find("60/m60_knock.pcm")!=std::string::npos)==voiceFailure);
            assert(bool(world.spawned)==!voiceFailure&&loads==(voiceFailure?0:4));
            assert(world.floor==0&&world.sweep==0);
        }
    }
    for(Fault issue:{Fault::None,Fault::NoRoad,Fault::Seated,Fault::Tsarev,Fault::Material})
    {
        fail=issue;world={};loads=0;
        APosadkaKros probe;
        const bool ok=issue==Fault::None||issue==Fault::NoRoad;
        assert(probe.CheckPackagedCast()==ok);
        assert(probe.hidden&&world.floor==0&&world.sweep==0);
        assert(loads==(issue==Fault::Tsarev?1:4));
        probe.EndPlay(EEndPlayReason::Destroyed);
    }
    for(Fault issue:{Fault::Seated,Fault::Tsarev,Fault::Material,Fault::NoRoad,Fault::Kerb,
                     Fault::Gap,Fault::Tilt,Fault::Obstruction,Fault::Arc,Fault::Sight,Fault::ViewTarget})
    {
        fail=issue;world={};loads=0;
        APosadkaCar car;
        APlayerController pc;
        pc.target=pc.pawn=&car;
        APosadkaKros actor;
        assert(!actor.Start(&car,&pc));
        assert(pc.target==&car&&pc.hud.bShowHUD&&car.tick&&actor.hidden);
        if(fail>=Fault::NoRoad&&fail<=Fault::Sight)assert(world.floor==3&&loads==0);
    }
    testRoute();
    std::cout<<"hz,mode,ticks,body_updates,loads,max_kasper_error_cm,foot_traces,sweeps"<<std::endl;
    for(int hz:{30,60,120})for(int mode=0;mode<5;++mode)run(hz,mode);
}
