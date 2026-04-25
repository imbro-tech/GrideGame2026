// Fill out your copyright notice in the Description page of Project Settings.

#include "BaseUnit.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/Material.h"

// Imposta i valori di base per questa unità quando viene creata
ABaseUnit::ABaseUnit()
{
    // Permette a questa unità di aggiornarsi continuamente durante il gioco
    PrimaryActorTick.bCanEverTick = true;

    // Crea il corpo visibile (il modello 3D) dell'unità
    UnitMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("UnitMesh"));
    RootComponent = UnitMesh;

    // Ignora i clic del mouse sull'unità (così il clic passa alla griglia sotto)
    UnitMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);

    // Carica la forma di una sfera per il modello 3D
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("StaticMesh'/Engine/BasicShapes/Sphere.Sphere'"));
    if (SphereAsset.Succeeded())
    {
        UnitMesh->SetStaticMesh(SphereAsset.Object);
    }

    // Carica il colore (materiale) per il giocatore umano
    static ConstructorHelpers::FObjectFinder<UMaterial> MatPlayer(TEXT("Material'/Game/M_Player.M_Player'"));
    if (MatPlayer.Succeeded())
    {
        PlayerMaterial = MatPlayer.Object;
    }

    // Carica il colore (materiale) per l'intelligenza artificiale (nemico)
    static ConstructorHelpers::FObjectFinder<UMaterial> MatAI(TEXT("Material'/Game/M_AI.M_AI'"));
    if (MatAI.Succeeded())
    {
        AIMaterial = MatAI.Object;
    }
}

// Funzione chiamata appena inizia il gioco o quando l'unità appare sulla mappa
void ABaseUnit::BeginPlay()
{
    Super::BeginPlay();
}

// Funzione chiamata continuamente ad ogni singolo fotogramma
void ABaseUnit::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void ABaseUnit::PerformAttack()
{
    // Logica di base per l'attacco (le vere regole sono dentro Sniper e Brawler)
}

void ABaseUnit::MoveToPosition()
{
    // Logica di base per muoversi
}

void ABaseUnit::AssignTeam(bool bIsAI)
{
    if (UnitMesh != nullptr)
    {
        if (bIsAI == true && AIMaterial != nullptr)
        {
            UnitMesh->SetMaterial(0, AIMaterial); // Applica il colore del nemico
        }
        else if (bIsAI == false && PlayerMaterial != nullptr)
        {
            UnitMesh->SetMaterial(0, PlayerMaterial); // Applica il colore del giocatore umano
        }
    }
}