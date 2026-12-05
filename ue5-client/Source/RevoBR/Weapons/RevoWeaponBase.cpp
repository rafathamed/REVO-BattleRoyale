#include "RevoWeaponBase.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"

ARevoWeaponBase::ARevoWeaponBase() { bReplicates = true; }
void ARevoWeaponBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const { Super::GetLifetimeReplicatedProps(Out); DOREPLIFETIME(ARevoWeaponBase, CurrentAmmo); }
void ARevoWeaponBase::RequestFire(FVector Muzzle, FVector Dir) { if (CurrentAmmo > 0) ServerFire(Muzzle, Dir.GetSafeNormal()); }
bool ARevoWeaponBase::ServerFire_Validate(FVector_NetQuantize, FVector_NetQuantizeNormal Dir) { return !Dir.IsZero(); }
void ARevoWeaponBase::ServerFire_Implementation(FVector_NetQuantize Muzzle, FVector_NetQuantizeNormal Dir) {
    const float Now = GetWorld()->GetTimeSeconds();
    if (Now - LastServerFireTime < FireRateInterval * 0.90f || CurrentAmmo <= 0) return;
    if (GetOwner() && FVector::Dist(Muzzle, GetOwner()->GetActorLocation()) > 250.0f) return;
    LastServerFireTime = Now; CurrentAmmo--;
    FHitResult Hit; FCollisionQueryParams P; P.AddIgnoredActor(this); P.AddIgnoredActor(GetOwner());
    const FVector End = Muzzle + Dir * MaxRangeCm;
    const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Muzzle, End, ECC_Visibility, P);
    if (bHit && Hit.GetActor()) {
        const float Dmg = Hit.BoneName == FName("head") ? BaseDamage * 2.3f : BaseDamage;
        UGameplayStatics::ApplyPointDamage(Hit.GetActor(), Dmg, Dir, Hit, GetInstigatorController(), this, UDamageType::StaticClass());
    }
    MulticastPlayFireFX(bHit ? Hit.ImpactPoint : End, bHit);
}
void ARevoWeaponBase::MulticastPlayFireFX_Implementation(FVector_NetQuantize, bool) {}
