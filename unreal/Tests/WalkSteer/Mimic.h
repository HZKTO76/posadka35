// The UE-facing sinks record the arguments from SetParked. The physics and
// steering feed use the production State, Feed and lineup for all 24 variants.
#pragma once
#include "PosadkaLineup.h"
#include "PosadkaSteeringFeed.h"
#include <cassert>
#include <cstdio>

using int32=int;
struct Driver
{
    bool Utug=false,Visible=true,HasFrame=false;
    float Input=0.f;
    PosadkaTransfer::Frame Grip;
    int Calls=0;
    bool HasRole(bool Role) const {return Utug==Role;}
    void SetVisibility(bool V,bool Recurse) {assert(Recurse); Visible=V;}
    void Drive(float Dt,float Value,const void* Face=nullptr,const PosadkaTransfer::Frame* Hands=nullptr)
    {
        assert(Visible && Dt==0.f && !Face);
        ++Calls;
        Input=Value;
        HasFrame=Hands!=nullptr;
        Grip=Hands ? *Hands:PosadkaTransfer::Frame(3.2f*.62f*Input,Utug);
    }
};

struct APosadkaCar
{
    int Variant=PosadkaLineup::Torp;
    bool bParked=false,bSlowImpact=false,bGrounded=true,bInitialized=true;
    PosadkaDrive::State Drive;
    PosadkaTransfer::Feed WheelHands;
    Driver Hero,*Pilot=&Hero;
    double Wheel=0,SlideLiftCM=0,Accumulator=.005,Toe[4]{},FreeTime[4]{};
    bool ContactPatch[4]{},TornWheel[4]{};
    void TurnWheel(double Angle){Wheel=Angle;}
    void SetLeverAngle(float Lift){assert(!Lift);}
    void SetTornContact(int,bool){}
    int RoadFace=0,ImpactContacts=0,Arches=0;
    struct Service
    {
        bool bEnableCameraLag=true,bEnableCameraRotationLag=true;
        void Stop(){}
        void SetSound(void*){}
        void Reset(){}
        void Reset(const PosadkaTyres::Damage&){}
        void Clear(){}
        Service& Panels(){return *this;}
        void ClearBodySparks(){}
        void Pause(){}
    } Mixer,ImpactAudio,ContactSlide,Bodies,MirrorRig,TyreAudio,Camera,*CameraArm=&Camera,*MotorAudio=nullptr;
    void* MotorWave=nullptr;
    // The script appends the parking API from PosadkaCar.h and closes the class.
