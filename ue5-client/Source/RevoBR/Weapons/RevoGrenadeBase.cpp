#include "RevoGrenadeBase.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"

ARevoGrenadeBase::ARevoGrenadeBase() {
    bReplicates = true; SetReplicateMovement(true);
    CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
    CollisionSphere->InitSphereRadius(10.0f); RootComponent = CollisionSphere;
    ProjectileMove = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Move"));
    ProjectileMove->InitialSpeed = 1650.0f; ProjectileMove->bShouldBounce = true; ProjectileMove->Bounciness = 0.42f;
}
void ARevoGrenadeBase::BeginPlay() { Super::BeginPlay(); if (HasAuthority()) GetWorldTimerManager().SetTimer(FuseTimer, this, &ARevoGrenadeBase::Detonate, FuseSeconds, false); }
void ARevoGrenadeBase::Detonate() {
    if (!HasAuthority()) return;
    if (GrenadeType == ERevoGrenadeType::Frag)
        UGameplayStatics::ApplyRadialDamageWithFalloff(GetWorld(), MaxDamage, 15.f, GetActorLocation(), 180.f, BlastRadiusCm, 1.f, UDamageType::StaticClass(), {}, this, GetInstigatorController());
    MulticastPlayDetonationFX(GetActorLocation(), GrenadeType);
    SetLifeSpan(GrenadeType == ERevoGrenadeType::Smoke ? 18.f : 1.f);
}
void ARevoGrenadeBase::MulticastPlayDetonationFX_Implementation(FVector_NetQuantize, ERevoGrenadeType) {}
