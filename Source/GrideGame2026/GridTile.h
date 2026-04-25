// Fill out your copyright notice in the Description page of Project Settings.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GridTile.generated.h"

UCLASS()
class GRIDEGAME2026_API AGridTile : public AActor
{
    GENERATED_BODY()

public:
    AGridTile();
    void SetTileType(int32 Type);

    // Coordinate della casella sulla griglia (es. X=0, Y=0)
    int32 TileX;
    int32 TileY;
    int32 GridZ;

    // Riferimento al gestore principale della griglia (GridManager)
    class AGridManager* Manager;

    // Colori (materiali) per i 5 livelli di altezza della mappa (dal blu dell'acqua al rosso della montagna)
    class UMaterial* TileMaterialBlue;
    class UMaterial* TileMaterialGreen;
    class UMaterial* TileMaterialYellow;
    class UMaterial* TileMaterialOrange;
    class UMaterial* TileMaterialRed;

    // Colore usato per mostrare che l'unità può camminare su questa casella
    UPROPERTY()
    class UMaterial* MatHighlight;

    // Vero se la casella è colorata/evidenziata in questo momento
    bool bIsHighlighted;

    // Funzioni per accendere e spegnere il colore della casella
    void EnableHighlight();
    void ResetHighlight();

    // Il corpo 3D della casella che si vede nel gioco
    UPROPERTY(VisibleAnywhere)
    class UStaticMeshComponent* TileMesh;

    // Funzione chiamata quando clicchiamo fisicamente questa casella
    UFUNCTION()
    void AlClick(AActor* TouchedActor, FKey ButtonPressed);

    // Funzione standard di Unreal per i clic del mouse
    virtual void NotifyActorOnClicked(FKey ButtonPressed) override;

    // Vero se c'è un'unità posizionata sopra questa casella
    UPROPERTY(BlueprintReadWrite, Category = "Game")
    bool bHasPlayerUnit;

    // Vero se l'unità su questa casella appartiene al nemico (IA)
    UPROPERTY(BlueprintReadWrite, Category = "Game")
    bool bIsEnemyUnit;

    // Che tipo di unità c'è? 0 per Cecchino (Sniper), 1 per Assaltatore (Brawler)
    UPROPERTY(BlueprintReadWrite, Category = "Game")
    int32 UnitTypeOnTile;

    // Riferimento diretto al modello 3D dell'unità che sta su questa casella
    UPROPERTY(BlueprintReadWrite, Category = "Game")
    class AActor* UnitActorOnTile;

    // Vero se questa casella è occupata da una Torre
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Game|Tower")
    bool bIsTower;

    // Vero se si può camminare su questa casella (falso per acqua e torri)
    UPROPERTY(BlueprintReadWrite, Category = "Tile State")
    bool bIsWalkable = true;

    // Chi controlla la torre? 0 = Neutrale, 1 = Giocatore, 2 = Nemico (IA)
    UPROPERTY(BlueprintReadWrite, Category = "Game|Tower")
    int32 TowerOwner;

    // --- STATISTICHE DELL'UNITA' ---

    // Punti vita attuali dell'unità che sta su questa casella
    UPROPERTY(BlueprintReadWrite, Category = "Game|Stats")
    int32 CurrentHealth;

    // Ricorda le coordinate iniziali per far rinascere l'unità qui se viene sconfitta
    UPROPERTY(BlueprintReadWrite, Category = "Game|Stats")
    int32 OriginalStartX;

    UPROPERTY(BlueprintReadWrite, Category = "Game|Stats")
    int32 OriginalStartY;

    // Colore normale della casella (quando non è selezionata)
    UPROPERTY(EditAnywhere, Category = "Tile Appearance")
    class UMaterialInterface* DefaultMaterial;

    // Colore da usare quando la casella è selezionata per muoversi
    UPROPERTY(EditAnywhere, Category = "Tile Appearance")
    class UMaterialInterface* HighlightMaterial;

    // --- VARIABILI PER L'ALGORITMO A* (PATHFINDING) ---

    // Costo del percorso dal punto di partenza fino a qui
    int32 GCost;

    // Distanza stimata (in linea d'aria) da questa casella fino al bersaglio
    int32 HCost;

    // Costo totale (Somma di GCost e HCost). L'A* cerca sempre il costo più basso!
    int32 GetFCost() const { return GCost + HCost; }

    // Casella precedente nel percorso (serve all'algoritmo per tracciare la strada all'indietro)
    class AGridTile* ParentTile;
};