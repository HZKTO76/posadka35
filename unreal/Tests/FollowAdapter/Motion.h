#pragma once
struct Capsule
{
    float GetScaledCapsuleRadius() const {return 33.f;}
    float GetScaledCapsuleHalfHeight() const {return 89.f;}
};
enum {MOVE_None, MOVE_Walking};
struct Movement
{
    int MovementMode=MOVE_None;
    void SetDefaultMovementMode() {MovementMode=MOVE_Walking;}
    bool Grounded=true,Falling=false,bRunPhysicsWithNoController=false;
    float MaxWalkSpeed=200.f;
    bool IsMovingOnGround() const {return Grounded;}
    bool IsFalling() const {return Falling;}
    void StopMovementImmediately(){}
};
struct ACharacter : APawn
{
    bool bUseControllerRotationYaw=true;
    mutable UWorld World;
    mutable Movement Move;
    Capsule Shape;
    FVector Pending;
    int Commands=0;
    Movement* GetCharacterMovement() const {return &Move;}
    const Capsule* GetCapsuleComponent() const {return &Shape;}
    UWorld* GetWorld() const {return &World;}
    void StopJumping(){}
    void ConsumeMovementInputVector(){Pending={};}
    void AddMovementInput(FVector direction,float scale,bool force)
    {
        assert(!Controller && Move.bRunPhysicsWithNoController && !Move.Falling);
        assert(force && scale==1.f && direction.Z==0. && std::abs(direction.SizeSquared()-1.)<1.e-6);
        assert(Move.MaxWalkSpeed>0.f && Move.MaxWalkSpeed<=490.f);
        Pending=Pending+direction*scale;
        ++Commands;
    }
};
