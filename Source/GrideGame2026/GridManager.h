// Fill out your copyright notice in the Description page of Project Settings.

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameHUDWidget.h"
#include "Blueprint/UserWidget.h"
#include "GridManager.generated.h"

// Crea un "messaggero" che avvisa l'interfaccia quando la storia delle mosse cambia
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHistoryUpdated);

UCLASS()
class GRIDEGAME2026_API AGridManager : public AActor
{
    GENERATED_BODY()
public:
    AGridManager();

    UPROPERTY(VisibleAnywhere)
    class USceneComponent* Root;

    // L'evento che scatta quando c'è una nuova mossa da scrivere nel log
    UPROPERTY(BlueprintAssignable, Category = "Game|History")
    FOnHistoryUpdated OnHistoryUpdated;

protected:
    virtual void BeginPlay() override;

    // Chi sta giocando in questo momento? 0 = Giocatore Umano, 1 = Nemico IA
    int32 CurrentTurn;

    // Quante unità (Cecchini/Assaltatori) ogni giocatore deve posizionare all'inizio
    int32 UnitsToPlace = 2;

    // Funzione che lancia la moneta per decidere chi posiziona l'unità per primo
    void ExecuteCoinFlip();

    // Il "cervello" del nemico. Decide dove muoversi e chi attaccare
    void ExecuteAITurn();

    // Scegliamo dal menu di Unreal (l'Editor) quale grafica usare per l'interfaccia
    UPROPERTY(EditAnywhere, Category = "UI")
    TSubclassOf<UUserWidget> HUDWidgetClass;

    // Il collegamento diretto all'interfaccia grafica creata sullo schermo
    UPROPERTY()
    UGameHUDWidget* GameHUD;
public:
    // Crea le caselle della griglia all'inizio del gioco
    void GenerateGrid();

    // Calcola quanto "costa" camminare da una casella all'altra (più alto se c'è salita)
    int32 GetMovementCost(class AGridTile* FromTile, class AGridTile* ToTile);

    // Una lista per ricordarsi quali caselle abbiamo colorato per mostrare dove possiamo camminare
    UPROPERTY()
    TArray<class AGridTile*> HighlightedTiles;

    // --- ALGORITMO DI RICERCA PERCORSO (A*) ---
    // Trova la strada migliore per arrivare a destinazione aggirando gli ostacoli
    TArray<AGridTile*> FindPath(AGridTile* StartTile, AGridTile* TargetTile);
    // Calcola la distanza in linea d'aria (senza guardare ostacoli)
    int32 GetManhattanDistance(AGridTile* TileA, AGridTile* TileB);
    // Trova tutte le caselle confinanti (sopra, sotto, destra, sinistra)
    TArray<AGridTile*> GetNeighbors(AGridTile* Tile);
    // Ricostruisce il percorso al contrario, dalla destinazione alla partenza
    TArray<AGridTile*> RetracePath(AGridTile* StartTile, AGridTile* EndTile);

    // La lista globale contenente assolutamente tutte le caselle del gioco
    UPROPERTY()
    TArray<class AGridTile*> GridArray;

    // Calcola e colora tutte le caselle dove l'unità può arrivare con i suoi punti movimento
    void HighlightReachableTiles(class AGridTile* StartTile, int32 MaxMovement);

    // Cancella tutti i colori dalle caselle
    void ClearHighlights();

    // Cerca e restituisce la casella che si trova a quelle coordinate esatte
    class AGridTile* GetTileAt(int32 X, int32 Y);

    // Genera la mappa basandosi sul numero (Seme/Seed) scelto dall'utente all'inizio
    UFUNCTION(BlueprintCallable, Category = "Map")
    void GeneraMappa(int32 MapSeed);

    // Prova a piazzare l'unità sulla mappa (controlla se la casella è valida)
    void AttemptPlacement(int32 TileX, int32 TileY);

    // Che unità stiamo piazzando? 0 = Cecchino (Sniper), 1 = Assaltatore (Brawler)
    UPROPERTY(BlueprintReadWrite, EditAnywhere)
    int32 SelectedUnitType;

    // Collegato al pulsante a schermo per scegliere l'unità
    UFUNCTION(BlueprintCallable)
    void ChooseUnitType(int32 UnitChoice);

    // Vero = Stiamo ancora piazzando le unità iniziali, Falso = La battaglia è iniziata
    UPROPERTY(BlueprintReadWrite, Category = "Game")
    bool bIsPlacementPhase;

    // La casella con sopra l'unità che abbiamo cliccato per farla camminare
    UPROPERTY()
    class AGridTile* SelectedUnitTile;

    // Gestisce tutto quello che succede quando clicchiamo su una casella
    void HandleTileClick(class AGridTile* ClickedTile);

    // Memoria per ricostruire la strada passo dopo passo
    TMap<class AGridTile*, class AGridTile*> CameFrom;

    // Crea la lista in ordine delle caselle su cui camminare
    TArray<class AGridTile*> GeneratePath(class AGridTile* Destination);

    // --- VARIABILI PER LE ANIMAZIONI ---
    // L'unità fisica che si sta spostando in questo momento
    UPROPERTY()
    class AActor* MovingUnit;

    // La strada che sta percorrendo
    UPROPERTY()
    TArray<class AGridTile*> CurrentPath;

    // A che punto del percorso si trova?
    int32 PathIndex;
    // Sta camminando?
    bool bIsAnimatingMovement;

    // --- DIARIO DELLE MOSSE ---
    // Lista di tutte le frasi scritte ("Il giocatore ha mosso da A a B")
    UPROPERTY(BlueprintReadWrite, Category = "Game|History")
    TArray<FString> MoveHistory;

    // Casella da cui è iniziata l'animazione di movimento
    UPROPERTY()
    class AGridTile* AnimationStartTile;

    // Trasforma le coordinate (X=0, Y=4) in un nome (es. "A4")
    FString GetTileName(int32 X, int32 Y);
    // Scrive nel diario che qualcuno si è mosso
    void LogMovement(int32 UnitType, class AGridTile* StartTile, class AGridTile* EndTile);

    // --- SISTEMA DI COMBATTIMENTO ---
    // Gestisce i danni, le distanze e i contrattacchi
    void PerformAttack(class AGridTile* AttackerTile, class AGridTile* TargetTile);

    // Cosa succede quando l'unità finisce i punti vita (Rinascita alla base)
    void HandleUnitDeath(class AGridTile* DeadUnitTile);
    // Scrive nel diario quanti danni ha fatto l'attacco
    void LogAttack(int32 AttackerType, class AGridTile* TargetTile, int32 Damage);

    // Aggiornamento continuo
    virtual void Tick(float DeltaTime) override;

    // --- SISTEMA DELLA VITTORIA E DELLE TORRI ---
    int32 PlayerVictoryTimer;
    // Per quanti turni di fila il Giocatore ha controllato 2 torri?
    int32 PlayerTurnsHoldingTowers = 0;
    // Per quanti turni di fila il Nemico ha controllato 2 torri?
    int32 AITurnsHoldingTowers = 0;

    // Controlla alla fine del turno di chi sono le torri
    void CheckTowerControl();

    // --- SISTEMA DEI TURNI E INTELLIGENZA ARTIFICIALE ---
    // Vero = Tocca al Giocatore, Falso = Tocca al Nemico (IA)
    UPROPERTY(BlueprintReadWrite, Category = "Game|Turn")
    bool bIsPlayerTurn;

    // Termina il turno del giocatore umano
    void EndPlayerTurn();

    // --- LOGICA DELLE TORRI ---
    // Le caselle che contengono le torri
    UPROPERTY()
    TArray<class AGridTile*> TowerTiles;

    TArray<int32> TowerCaptureCounters;

    // I modelli 3D fisici delle torri
    TArray<class ATower*> PhysicalTowers;

    // Quante torri ha conquistato il Giocatore?
    UPROPERTY(BlueprintReadWrite, Category = "Game|Stats")
    int32 PlayerTowerCount;

    // Quante torri ha conquistato il Nemico (IA)?
    UPROPERTY(BlueprintReadWrite, Category = "Game|Stats")
    int32 AITowerCount;

    // Controlla se qualcuno ha appena conquistato una torre
    void CheckTowerCapture();
    // Controlla se qualcuno ha i requisiti per vincere la partita
    void CheckWinCondition();
    // Chiude la partita e fa uscire la schermata di vittoria/sconfitta
    void EndGame(bool bPlayerWon);

    // Liste per ricordare chi si è già mosso o ha già attaccato questo turno
    TArray<class ABaseUnit*> MovedUnits;
    TArray<class ABaseUnit*> AttackedUnits;

    // Controlla se il giocatore ha finito le azioni per passargli il turno
    void CheckAndEndPlayerTurn();

    // Liste di memoria per le azioni del Nemico
    TArray<class ABaseUnit*> MovedAIUnits;
    TArray<class ABaseUnit*> AttackedAIUnits;

    // --- CONTATORI PER LA VITTORIA FINALE ---
    // Quanti turni di fila con le torri in pugno
    int32 PlayerWinTurnCount = 0;
    int32 AIWinTurnCount = 0;

    // --- ALGORITMO OPZIONALE (Requisito 10) ---
    // Trova il percorso usando un algoritmo diverso dall'A* (Greedy)
    UFUNCTION(BlueprintCallable, Category = "AI")
    TArray<AGridTile*> FindPathGreedy(AGridTile* StartNode, AGridTile* TargetNode);

    // Accende o spegne l'algoritmo alternativo
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
    bool bUseGreedyAlgorithm = true;

    // --- AGGIORNAMENTO DELLA GRAFICA DELLA VITA ---
    UFUNCTION(BlueprintCallable, Category = "UI")
    void RefreshHealthUI();

    // Colora la zona dove il nemico può piazzare le sue unità (Ultime 3 righe)
    UFUNCTION(BlueprintCallable, Category = "Grid")
    void HighlightAISpawnArea();

    // Sceglie la schermata di Fine Partita dall'editor di Unreal
    UPROPERTY(EditAnywhere, Category = "UI")
    TSubclassOf<UUserWidget> EndGameWidgetClass;
};