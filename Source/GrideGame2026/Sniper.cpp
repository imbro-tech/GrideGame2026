// Fill out your copyright notice in the Description page of Project Settings.

#include "Sniper.h"

// Imposta le statistiche di partenza del Cecchino (Sniper)
ASniper::ASniper()
{
    SetActorEnableCollision(false);

    // Carica la forma 3D (il cono) e la adatta per farla stare bene sulla casella
    static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeAsset(TEXT("StaticMesh'/Engine/BasicShapes/Cone.Cone'"));

    if (ConeAsset.Succeeded() && UnitMesh != nullptr)
    {
        UnitMesh->SetStaticMesh(ConeAsset.Object);

        // ---> ECCO LA MODIFICA: Da 0.8 a 1.1 <---
        UnitMesh->SetRelativeScale3D(FVector(1.3f, 1.3f, 1.3f)); // Ingrandisce il cono per renderlo più visibile

        UnitMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 50.0f)); // Lo alza leggermente per non farlo sprofondare
        UnitMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); // Disattiva le collisioni fisiche
    }

    // Inizializza i valori esatti richiesti dal documento del prof
    Health = 20;
    MovementRange = 4;
    AttackRange = 10;
    MinDamage = 4;
    MaxDamage = 8;
    bIsRanged = true; // Vero, perché questo attacca da lontano!
}