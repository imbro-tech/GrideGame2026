// Fill out your copyright notice in the Description page of Project Settings.

#include "Tower.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"

ATower::ATower()
{
    // 1. Impostazioni di base
    PrimaryActorTick.bCanEverTick = false;
    TowerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TowerMesh"));
    RootComponent = TowerMesh;

    // Allarghiamo la base per farla grande quasi quanto la casella della griglia
    // Impostiamo l'altezza standard (100 unità di Unreal)
    TowerMesh->SetWorldScale3D(FVector(1.0f, 1.0f, 1.0f));

    // 3. VISIBILITA' (Forza la torre a farsi vedere sullo schermo)
    this->SetActorHiddenInGame(false);
    TowerMesh->SetHiddenInGame(false);
    TowerMesh->SetVisibility(true);

    // 4. FISICA E COLLISIONI (MOLTO IMPORTANTE!)
    // Disattiviamo le collisioni fisiche così la torre non "impazzisce" o salta in aria 
    // quando viene creata esattamente sopra o dentro una montagna (casella arancione/rossa).
    TowerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TowerMesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
    TowerMesh->SetGenerateOverlapEvents(false);

    // 5. CARICAMENTO DELLA FORMA (Cubo)
    static ConstructorHelpers::FObjectFinder<UStaticMesh> MeshAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (MeshAsset.Succeeded())
    {
        TowerMesh->SetStaticMesh(MeshAsset.Object);

        // Usa un colore base grigio/bianco per quando viene creata
        static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialAsset(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        if (MaterialAsset.Succeeded())
        {
            TowerMesh->SetMaterial(0, MaterialAsset.Object);
        }
    }
}

void ATower::ChangeColor(int32 State)
{
    // Controlla se la forma della torre esiste nel gioco
    if (TowerMesh != nullptr)
    {
        // Crea una copia del colore che possiamo modificare mentre giochiamo
        UMaterialInstanceDynamic* DynMaterial = TowerMesh->CreateAndSetMaterialInstanceDynamic(0);

        if (DynMaterial != nullptr)
        {
            // Imposta il colore di base su grigio (Torre neutrale)
            FLinearColor NewColor = FLinearColor(0.8f, 0.8f, 0.8f);

            // Cambia il colore in base a chi controlla la torre
            if (State == 1) NewColor = FLinearColor(1.0f, 0.0f, 1.0f);       // Colore del giocatore umano (Magenta)
            else if (State == 2) NewColor = FLinearColor(0.0f, 1.0f, 1.0f);  // Colore del nemico IA (Azzurro)
            else if (State == 3) NewColor = FLinearColor(0.0f, 0.0f, 0.0f);  // Colore della torre contesa (Nero)

            // Applica effettivamente il nuovo colore alla torre
            DynMaterial->SetVectorParameterValue(FName("Color"), NewColor);
        }
    }
}