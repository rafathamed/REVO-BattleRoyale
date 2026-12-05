#include "RevoLootSpawner.h"
void ARevoLootSpawner::BeginPlay() {
    Super::BeginPlay(); if (!HasAuthority() || LootPool.Num() == 0 || !PickupActorClass || FMath::FRand() > SpawnProbability) return;
    float Total = 0; for (const auto& E : LootPool) Total += FMath::Max(0.f, E.Weight);
    float Roll = FMath::FRandRange(0.f, Total);
    for (const auto& E : LootPool) {
        if ((Roll -= E.Weight) <= 0.f) { GetWorld()->SpawnActor<AActor>(PickupActorClass, GetActorLocation() + FVector(0,0,15), FRotator::ZeroRotator); break; }
    }
}
