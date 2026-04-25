// Fill out your copyright notice in the Description page of Project Settings.

#include "Brawler.h"

// Imposta le statistiche di partenza del Brawler (Assaltatore)
ABrawler::ABrawler()
{
    SetActorEnableCollision(false);

    // Inizializza i valori esatti richiesti dal documento del prof
    Health = 40;
    MovementRange = 6;
    AttackRange = 1;
    MinDamage = 1;
    MaxDamage = 6;
    bIsRanged = false; // Falso, perché combatte corpo a corpo, non a distanza

    // Carica la forma 3D (la sfera) e ne aumenta la grandezza (scala a 1.2) per farla sembrare più massiccia
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("StaticMesh'/Engine/BasicShapes/Sphere.Sphere'"));
    if (SphereAsset.Succeeded() && UnitMesh != nullptr)
    {
        UnitMesh->SetStaticMesh(SphereAsset.Object);

        // ---> ECCO LA MODIFICA: Da 0.7 a 1.2 <---
        UnitMesh->SetRelativeScale3D(FVector(1.2f, 1.2f, 1.2f));

        UnitMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
}