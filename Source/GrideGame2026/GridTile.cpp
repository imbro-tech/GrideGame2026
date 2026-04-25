// Fill out your copyright notice in the Description page of Project Settings.

#include "GridTile.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/Material.h"
#include "GridManager.h"

AGridTile::AGridTile()
{
    PrimaryActorTick.bCanEverTick = false;

    TileMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TileMesh"));
    RootComponent = TileMesh;

    // Carica la forma di base (un cubo)
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CuboBase(TEXT("StaticMesh'/Engine/BasicShapes/Cube.Cube'"));
    if (CuboBase.Succeeded()) { TileMesh->SetStaticMesh(CuboBase.Object); }

    // Carica i colori per le diverse altezze della mappa
    static ConstructorHelpers::FObjectFinder<UMaterial> M_Blue(TEXT("/Game/M_TileBlue.M_TileBlue"));
    if (M_Blue.Succeeded()) { TileMaterialBlue = M_Blue.Object; }

    static ConstructorHelpers::FObjectFinder<UMaterial> M_Green(TEXT("/Game/M_TileGreen.M_TileGreen"));
    if (M_Green.Succeeded()) { TileMaterialGreen = M_Green.Object; }

    static ConstructorHelpers::FObjectFinder<UMaterial> M_Yellow(TEXT("/Game/M_TileYellow.M_TileYellow"));
    if (M_Yellow.Succeeded()) { TileMaterialYellow = M_Yellow.Object; }

    static ConstructorHelpers::FObjectFinder<UMaterial> M_Orange(TEXT("/Game/M_TileOrange.M_TileOrange"));
    if (M_Orange.Succeeded()) { TileMaterialOrange = M_Orange.Object; }

    static ConstructorHelpers::FObjectFinder<UMaterial> M_Red(TEXT("/Game/M_TileRed.M_TileRed"));
    if (M_Red.Succeeded()) { TileMaterialRed = M_Red.Object; }

    // Carica il colore per evidenziare la casella quando ci si può camminare
    static ConstructorHelpers::FObjectFinder<UMaterial> M_Highlight(TEXT("/Game/M_TileHighlight.M_TileHighlight"));
    if (M_Highlight.Succeeded()) { MatHighlight = M_Highlight.Object; }

    bIsHighlighted = false;
}

void AGridTile::AlClick(AActor* TouchedActor, FKey ButtonPressed)
{
    // Azione di prova: distrugge la casella se ci clicchi (usata solo per fare i primissimi test)
    Destroy();
}

void AGridTile::SetTileType(int32 Type)
{
    // Imposta l'altezza della casella (GridZ)
    GridZ = Type;

    if (!TileMesh) return;

    // Sceglie il colore giusto e lo applica in base all'altezza (0=Acqua, 1=Pianura, 2,3,4=Montagna)
    if (GridZ == 0 && TileMaterialBlue)
    {
        TileMesh->SetMaterial(0, TileMaterialBlue);
    }
    else if (GridZ == 1 && TileMaterialGreen)
    {
        TileMesh->SetMaterial(0, TileMaterialGreen);
    }
    else if (GridZ == 2 && TileMaterialYellow)
    {
        TileMesh->SetMaterial(0, TileMaterialYellow);
    }
    else if (GridZ == 3 && TileMaterialOrange)
    {
        TileMesh->SetMaterial(0, TileMaterialOrange);
    }
    else if (GridZ >= 4 && TileMaterialRed)
    {
        TileMesh->SetMaterial(0, TileMaterialRed);
    }
}

void AGridTile::NotifyActorOnClicked(FKey ButtonPressed)
{
    Super::NotifyActorOnClicked(ButtonPressed);

    if (Manager != nullptr)
    {
        // Avvisa il gestore principale della mappa (GridManager) che abbiamo cliccato questa casella
        Manager->HandleTileClick(this);
    }
}

void AGridTile::EnableHighlight()
{
    bIsHighlighted = true;
    if (TileMesh != nullptr)
    {
        // Cambia le dimensioni per far sembrare la casella più alta e stretta quando è selezionata
        TileMesh->SetRelativeScale3D(FVector(0.8f, 0.8f, 1.5f));
    }
}

// --- In GridTile.cpp ---
void AGridTile::ResetHighlight()
{
    bIsHighlighted = false;

    if (TileMesh != nullptr)
    {
        // Riporta la casella alla sua grandezza e larghezza normale (Scala 1.0)
        TileMesh->SetRelativeScale3D(FVector(1.0f, 1.0f, 1.0f));
    }

    // Assicurati che l'altezza fisica nel mondo 3D torni corretta
    FVector NewLocation = GetActorLocation();
    NewLocation.Z = GridZ * 25.0f;
    SetActorLocation(NewLocation);

    // Rimette il colore originale della casella
    SetTileType(GridZ);
}