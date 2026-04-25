// Fill out your copyright notice in the Description page of Project Settings.
#include "GridManager.h"
#include "Components/SceneComponent.h"
#include "GridTile.h"
#include "Math/UnrealMathUtility.h" 
#include "Materials/MaterialInstanceDynamic.h"
#include "Tower.h"
#include "Sniper.h"
#include "Brawler.h"
#include "BaseUnit.h"
#include "EngineUtils.h"
#include "DrawDebugHelpers.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Algo/Reverse.h" 

AGridManager::AGridManager()
{
    PrimaryActorTick.bCanEverTick = false;
    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = Root;
    bIsPlacementPhase = true;
    SelectedUnitTile = nullptr;
    PrimaryActorTick.bCanEverTick = true;
    bIsAnimatingMovement = false;
    bIsPlayerTurn = true;
}

void AGridManager::BeginPlay()
{
    Super::BeginPlay();

    APawn* PlayerPawn = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr;
    if (PlayerPawn)
    {
        // 1. POSIZIONAMENTO TELECAMERA: La spostiamo esattamente al centro della griglia (1300, 1300)
        // e molto in alto nel cielo (Z=2000) per evitare che sbatta contro le montagne rosse.
        PlayerPawn->SetActorLocation(FVector(1300.f, 1300.f, 2000.f));

        UCameraComponent* Camera = PlayerPawn->FindComponentByClass<UCameraComponent>();
        if (Camera)
        {
            Camera->ProjectionMode = ECameraProjectionMode::Orthographic;

            // 2. ZOOM DELLA TELECAMERA: Impostiamo la larghezza a 3200 per assicurarci di vedere tutta la mappa 25x25
            Camera->OrthoWidth = 3200.0f;

            // 3. PIANI DI TAGLIO (CLIP PLANES): Decidono cosa vede la telecamera.
            // Near = 0 significa che vede tutto da dove si trova in giù.
            // Far = 10000 significa che la sua vista arriva fino a 100 metri verso il basso.
            Camera->OrthoNearClipPlane = 0.0f;
            Camera->OrthoFarClipPlane = 10000.0f;

            // Disabilitiamo il calcolo automatico delle proporzioni dello schermo (dava problemi)
            Camera->bConstrainAspectRatio = false;
        }
    }

    // Recupera il giocatore (PlayerController)
    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    if (PC != nullptr)
    {
        // Forza il gioco ad aprirsi a schermo intero o in finestra 1920x1080
        PC->ConsoleCommand(TEXT("r.setres 1920x1080w"), true);

        // Mostra il cursore del mouse e abilita i clic
        PC->bShowMouseCursor = true;
        PC->bEnableClickEvents = true;
        PC->bEnableMouseOverEvents = true;

        // Imposta come il mouse si comporta con lo schermo
        FInputModeGameAndUI InputMode;

        // Non nascondere il mouse quando clicchiamo e non bloccarlo dentro la finestra
        InputMode.SetHideCursorDuringCapture(false);
        InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

        // Applica i cambiamenti
        PC->SetInputMode(InputMode);
    }

    // Crea e mostra l'interfaccia grafica (HUD) sullo schermo
    if (HUDWidgetClass != nullptr)
    {
        GameHUD = Cast<UGameHUDWidget>(CreateWidget(GetWorld(), HUDWidgetClass));
        if (GameHUD != nullptr)
        {
            GameHUD->AddToViewport();

            // Imposta i testi di partenza dell'interfaccia
            GameHUD->UpdateTurn(true);
            GameHUD->AddLogMessage(TEXT("Game started. Good luck!"));

            // Imposta il punteggio iniziale delle torri a 0
            GameHUD->UpdateStats(0, 0);
        }
    }

    // Evidenzia le ultime righe dove l'IA piazzerà le unità
    HighlightAISpawnArea();
}

void AGridManager::GeneraMappa(int32 MapSeed)
{
    // --- 1. SETUP DELL'INTERFACCIA E DEL MOUSE ---
    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    if (PC) {
        PC->bShowMouseCursor = true;
        FInputModeGameAndUI InputMode;
        PC->SetInputMode(InputMode);
    }
    if (GameHUD) GameHUD->ClearLog();

    // --- 2. PREPARAZIONE DEL PERLIN NOISE ---
    float NoiseScale = 0.15f;
    float SeedOffset = (float)MapSeed * 100.0f;
    float MinNoise = 9999.0f;
    float MaxNoise = -9999.0f;

    // --- 3. PRIMA SCANSIONE: Trova i valori più alti e più bassi per bilanciare la mappa ---
    for (int32 X = 0; X < 25; X++) {
        for (int32 Y = 0; Y < 25; Y++) {
            float V = FMath::PerlinNoise2D(FVector2D((X + SeedOffset) * NoiseScale, (Y + SeedOffset) * NoiseScale));
            if (V < MinNoise) MinNoise = V;
            if (V > MaxNoise) MaxNoise = V;
        }
    }
    if (MaxNoise == MinNoise) MaxNoise = MinNoise + 0.1f;

    // --- 4. CREAZIONE FISICA DELLE CASELLE ---
    GridArray.Empty();
    for (int32 X = 0; X < 25; X++) {
        for (int32 Y = 0; Y < 25; Y++) {
            // Calcola l'altezza con il Perlin Noise
            float V = FMath::PerlinNoise2D(FVector2D((X + SeedOffset) * NoiseScale, (Y + SeedOffset) * NoiseScale));
            // Trasforma il valore in una percentuale da 0 a 1
            float Normalized = (V - MinNoise) / (MaxNoise - MinNoise);

            // Assegna il livello di altezza in base alla percentuale
            int32 Level = 0;
            if (Normalized <= 0.25f)      Level = 0; // Acqua (Blu)
            else if (Normalized <= 0.50f) Level = 1; // Pianura (Verde)
            else if (Normalized <= 0.70f) Level = 2; // Collina (Gialla)
            else if (Normalized <= 0.85f) Level = 3; // Montagna Bassa (Arancione)
            else                          Level = 4; // Montagna Alta (Rossa)

            // Posiziona la casella nel mondo 3D
            FVector Pos = GetActorLocation() + FVector(X * 105.0f, Y * 105.0f, Level * 25.0f);
            AGridTile* NewTile = GetWorld()->SpawnActor<AGridTile>(AGridTile::StaticClass(), Pos, FRotator::ZeroRotator);

            if (NewTile) {
                // Salva tutte le informazioni dentro la casella
                NewTile->GridZ = Level;
                NewTile->SetTileType(Level);
                NewTile->TileX = X;
                NewTile->TileY = Y;
                NewTile->Manager = this;

                // IMPORTANTE: Salva la casella nella lista globale così le torri possono trovarla!
                GridArray.Add(NewTile);
            }
        }
    }

    // --- 5. PIAZZAMENTO DELLE TORRI (OBIETTIVI) ---
    // Coordinate ideali richieste dal professore: Centro, Sinistra, Destra
    int32 TorreCoords[3][2] = { {12, 12}, {5, 12}, {19, 12} };
    for (int i = 0; i < 3; i++) {
        bool bTowerPlaced = false;

        // Cerca a spirale la casella valida più vicina alle coordinate ideali
        for (int32 Radius = 0; Radius < 50 && !bTowerPlaced; Radius++) {
            for (int32 dx = -Radius; dx <= Radius && !bTowerPlaced; dx++) {
                for (int32 dy = -Radius; dy <= Radius && !bTowerPlaced; dy++) {
                    if (FMath::Abs(dx) == Radius || FMath::Abs(dy) == Radius) {

                        AGridTile* T = GetTileAt(TorreCoords[i][0] + dx, TorreCoords[i][1] + dy);

                        // Controlla che la casella esista, non abbia già una torre e NON sia acqua (GridZ > 0)
                        if (T != nullptr && !T->bIsTower && T->GridZ > 0)
                        {
                            FVector TileLocation = T->GetActorLocation();

                            // Alza un po' la torre così si appoggia perfettamente sopra la casella
                            FVector TPos = TileLocation;
                            TPos.Z += 120.0f;

                            FActorSpawnParameters SpawnParams;
                            SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

                            // Crea fisicamente la torre nel gioco
                            ATower* NT = GetWorld()->SpawnActor<ATower>(ATower::StaticClass(), TPos, FRotator::ZeroRotator, SpawnParams);

                            if (NT)
                            {
                                PhysicalTowers.Add(NT);
                                TowerTiles.Add(T);
                                TowerCaptureCounters.Add(0);
                                T->bIsTower = true;
                                bTowerPlaced = true; // Segnala che abbiamo finito con questa torre
                            }
                        }
                    }
                }
            }
        }
    }

    // Una volta creata la mappa, lancia la moneta per vedere chi inizia
    ExecuteCoinFlip();
}

void AGridManager::ExecuteCoinFlip()
{
    // Lancia la moneta (50% probabilità)
    FMath::RandInit(FDateTime::Now().GetTicks());
    int32 CoinResult = FMath::RandRange(0, 1);

    // Pulisce la lavagna dei messaggi prima di iniziare
    if (GameHUD) GameHUD->ClearLog();

    if (CoinResult == 0)
    {
        // HA VINTO IL GIOCATORE
        bIsPlayerTurn = true;
        CurrentTurn = 0;
        if (GameHUD) {
            GameHUD->AddLogMessage(TEXT("Coin flip... PLAYER WINS!"));
            GameHUD->UpdateTurn(true);
        }
    }
    else
    {
        // HA VINTO IL NEMICO (IA)
        bIsPlayerTurn = false;
        CurrentTurn = 1;
        if (GameHUD) {
            GameHUD->AddLogMessage(TEXT("Coin flip... AI WINS!"));
            GameHUD->UpdateTurn(false);
        }
        // Fa partire l'IA immediatamente e blocca l'input del giocatore
        ExecuteAITurn();
    }
}

void AGridManager::AttemptPlacement(int32 TileX, int32 TileY)
{
    // Controlla se tocca effettivamente al giocatore piazzare l'unità
    if (CurrentTurn != 0 || !bIsPlacementPhase) return;

    // Il giocatore umano può piazzare solo nelle primissime 3 righe (Y = 0, 1, 2)
    if (TileY > 2) return;

    AGridTile* ClickedTile = GetTileAt(TileX, TileY);
    if (ClickedTile == nullptr || ClickedTile->bHasPlayerUnit || !ClickedTile->bIsWalkable) return;

    // --- FASE 1: CONTA LE UNITA' GIA' PIAZZATE ---
    int32 PlayerUnitsOnBoard = 0;
    int32 AIUnitsOnBoard = 0;

    // IMPORTANTE: Usa la lista globale GridArray per contare, è molto più veloce e sicuro
    for (AGridTile* Tile : GridArray)
    {
        if (Tile && Tile->bHasPlayerUnit)
        {
            if (Tile->bIsEnemyUnit) AIUnitsOnBoard++;
            else PlayerUnitsOnBoard++;
        }
    }

    // Decide cosa piazzare: se è la prima unità, piazza il Cecchino (0), se è la seconda, l'Assaltatore (1)
    int32 UnitToSpawn = (PlayerUnitsOnBoard == 0) ? 0 : 1;

    if (PlayerUnitsOnBoard < 2)
    {
        FVector SpawnPos = ClickedTile->GetActorLocation() + FVector(0.0f, 0.0f, 100.0f);
        ABaseUnit* SpawnedUnit = nullptr;

        if (UnitToSpawn == 0) {
            SpawnedUnit = GetWorld()->SpawnActor<ASniper>(ASniper::StaticClass(), SpawnPos, FRotator::ZeroRotator);
            if (GameHUD) GameHUD->AddLogMessage(TEXT("Player placed SNIPER"));
        }
        else {
            SpawnedUnit = GetWorld()->SpawnActor<ABrawler>(ABrawler::StaticClass(), SpawnPos, FRotator::ZeroRotator);
            if (GameHUD) GameHUD->AddLogMessage(TEXT("Player placed BRAWLER"));
        }

        if (SpawnedUnit != nullptr)
        {
            // Salva tutte le statistiche e la vita dell'unità appena piazzata
            SpawnedUnit->AssignTeam(false);
            ClickedTile->bHasPlayerUnit = true;
            ClickedTile->bIsEnemyUnit = false;
            ClickedTile->UnitTypeOnTile = UnitToSpawn;
            ClickedTile->UnitActorOnTile = SpawnedUnit;
            ClickedTile->CurrentHealth = (UnitToSpawn == 0) ? 20 : 40;

            // ---> FIX: REGISTRIAMO LE COORDINATE DI CASA DEL GIOCATORE <---
            ClickedTile->OriginalStartX = TileX;
            ClickedTile->OriginalStartY = TileY;

            PlayerUnitsOnBoard++;
        }

        // --- FASE 2: GESTIONE DEI TURNI ---
        // Se entrambi hanno piazzato le loro 2 unità, inizia la vera battaglia
        if (PlayerUnitsOnBoard >= 2 && AIUnitsOnBoard >= 2)
        {
            bIsPlacementPhase = false;

            // Se l'IA ha iniziato per prima a piazzare, ora tocca al Giocatore MUOVERE.
            // Se il Giocatore ha iniziato per primo a piazzare, ora tocca all'IA MUOVERE.
            bIsPlayerTurn = !bIsPlayerTurn;
            CurrentTurn = bIsPlayerTurn ? 0 : 1;

            if (GameHUD) {
                GameHUD->AddLogMessage(TEXT("BATTLE START!"));
                GameHUD->UpdateTurn(bIsPlayerTurn);
            }

            if (!bIsPlayerTurn) ExecuteAITurn();
        }
        else
        {
            // Siamo ancora nella fase di piazzamento, passiamo il turno all'IA per piazzare
            CurrentTurn = 1;
            bIsPlayerTurn = false;
            if (GameHUD) GameHUD->UpdateTurn(false);
            ExecuteAITurn();
        }
    }
}
void AGridManager::ExecuteAITurn()
{
    // SE LA PARTITA E' APPENA INIZIATA: L'IA piazza le sue unità
    if (bIsPlacementPhase)
    {
        if (CurrentTurn != 1) return;

        // Conta le unità dell'IA sulla mappa
        int32 AIUnitsOnBoard = 0;
        for (TActorIterator<AGridTile> It(GetWorld()); It; ++It)
        {
            if (It->bHasPlayerUnit && It->bIsEnemyUnit)
            {
                AIUnitsOnBoard++;
            }
        }

        // Se l'IA ha già piazzato 2 unità, fermati e rida il turno al giocatore
        if (AIUnitsOnBoard >= 2)
        {
            CurrentTurn = 0;
            bIsPlayerTurn = true;
            if (GameHUD)
            {
                GameHUD->UpdateTurn(bIsPlayerTurn);
                GameHUD->AddLogMessage(TEXT("--- PLAYER TURN ---"));
            }
            return;
        }

        // Trova una casella a caso nelle ultime 3 righe della mappa (Y = 22, 23, 24)
        int32 RandomX = FMath::RandRange(0, 24);
        int32 RandomY = FMath::RandRange(22, 24);
        AGridTile* AITile = GetTileAt(RandomX, RandomY);

        // Continua a cercare finché non trovi una casella vuota, camminabile e che NON sia acqua
        while (AITile == nullptr || AITile->bHasPlayerUnit || !AITile->bIsWalkable || AITile->GridZ == 0)
        {
            RandomX = FMath::RandRange(0, 24);
            RandomY = FMath::RandRange(22, 24);
            AITile = GetTileAt(RandomX, RandomY);
        }

        // Sceglie se piazzare il Cecchino o l'Assaltatore
        int32 AIType = (AIUnitsOnBoard == 0) ? 0 : 1;
        FVector SpawnPos = GetActorLocation() + FVector(RandomX * 105.0f, RandomY * 105.0f, 100.0f);
        ABaseUnit* SpawnedUnit = nullptr;

        // Crea l'unità fisica
        if (AIType == 0)
        {
            SpawnedUnit = GetWorld()->SpawnActor<ASniper>(ASniper::StaticClass(), SpawnPos, FRotator::ZeroRotator);
        }
        else
        {
            SpawnedUnit = GetWorld()->SpawnActor<ABrawler>(ABrawler::StaticClass(), SpawnPos, FRotator::ZeroRotator);
        }

        // Salva le statistiche dell'unità dell'IA
        if (SpawnedUnit != nullptr)
        {
            SpawnedUnit->AssignTeam(true);
            AITile->bHasPlayerUnit = true;
            AITile->bIsEnemyUnit = true;
            AITile->UnitTypeOnTile = AIType;
            AITile->UnitActorOnTile = SpawnedUnit;
            AITile->CurrentHealth = (AIType == 0) ? 20 : 40;
            AITile->OriginalStartX = RandomX;
            AITile->OriginalStartY = RandomY;
        }

        CurrentTurn = 0;
        bIsPlayerTurn = true;
        if (GameHUD)
        {
            GameHUD->UpdateTurn(true);
        }

        // Conta tutte le unità per vedere se il piazzamento è finito
        int32 FinalPlayerUnits = 0;
        int32 FinalAIUnits = 0;
        for (TActorIterator<AGridTile> It(GetWorld()); It; ++It)
        {
            if (It->bHasPlayerUnit)
            {
                if (It->bIsEnemyUnit) FinalAIUnits++;
                else FinalPlayerUnits++;
            }
        }

        // Se entrambi hanno piazzato tutto, inizia la VERA BATTAGLIA
        if (FinalPlayerUnits >= 2 && FinalAIUnits >= 2)
        {
            bIsPlacementPhase = false;
            RefreshHealthUI();
            if (GameHUD)
            {
                GameHUD->AddLogMessage(TEXT("--- BATTLE START! ---"));
            }
        }
    }
    // SE LA BATTAGLIA E' INIZIATA: L'IA si muove e attacca
    else
    {
        AGridTile* ChosenAIUnit = nullptr;

        // Cerca una sua unità che non si sia ancora mossa o non abbia ancora attaccato in questo turno
        for (TActorIterator<AGridTile> It(GetWorld()); It; ++It)
        {
            if (It->bHasPlayerUnit && It->bIsEnemyUnit)
            {
                ABaseUnit* AIUnit = Cast<ABaseUnit>(It->UnitActorOnTile);
                if (AIUnit != nullptr && !MovedAIUnits.Contains(AIUnit) && !AttackedAIUnits.Contains(AIUnit))
                {
                    ChosenAIUnit = *It;
                    break;
                }
            }
        }

        // Se ha trovato un'unità pronta ad agire...
        if (ChosenAIUnit != nullptr)
        {
            AGridTile* TargetToAttack = nullptr;
            int32 AtkRange = (ChosenAIUnit->UnitTypeOnTile == 0) ? 10 : 1;
            int32 MovRange = (ChosenAIUnit->UnitTypeOnTile == 0) ? 4 : 6;

            // ...cerca se c'è un nemico (il giocatore umano) abbastanza vicino per attaccare
            for (TActorIterator<AGridTile> It(GetWorld()); It; ++It)
            {
                AGridTile* Tile = *It;
                if (Tile && Tile->bHasPlayerUnit && !Tile->bIsEnemyUnit && Tile->GridZ <= ChosenAIUnit->GridZ)
                {
                    int32 Distance = FMath::Abs(Tile->TileX - ChosenAIUnit->TileX) + FMath::Abs(Tile->TileY - ChosenAIUnit->TileY);
                    if (Distance <= AtkRange)
                    {
                        TargetToAttack = Tile;
                        break;
                    }
                }
            }

            // SE TROVA UN BERSAGLIO: Attacca immediatamente
            if (TargetToAttack != nullptr)
            {
                ABaseUnit* ActingUnit = Cast<ABaseUnit>(ChosenAIUnit->UnitActorOnTile);
                if (ActingUnit != nullptr) AttackedAIUnits.Add(ActingUnit);

                PerformAttack(ChosenAIUnit, TargetToAttack);
            }
            // SE NON TROVA NESSUNO DA ATTACCARE: Cerca di muoversi verso una torre o un nemico
            else
            {
                // Calcola dove può arrivare con i suoi punti movimento
                HighlightReachableTiles(ChosenAIUnit, MovRange);

                TArray<AGridTile*> ValidMoves;
                for (AGridTile* Tile : HighlightedTiles)
                {
                    if (Tile != ChosenAIUnit && !Tile->bHasPlayerUnit) ValidMoves.Add(Tile);
                }

                if (ValidMoves.Num() > 0)
                {
                    // IL CERVELLO DELL'IA: Calcola un "punteggio" per ogni casella. 
                    // Il punteggio più basso vince (vuol dire che è più vicina alla torre o al nemico)
                    AGridTile* BestMove = nullptr;
                    int32 BestScore = 999999;

                    for (AGridTile* MoveTile : ValidMoves)
                    {
                        int32 TileScore = 999999;

                        // 1. Priorità massima: Conquistare le torri libere
                        for (int32 i = 0; i < TowerTiles.Num(); i++)
                        {
                            if (TowerCaptureCounters[i] != 2) // Se la torre NON è già dell'IA
                            {
                                int32 DistToTower = FMath::Abs(MoveTile->TileX - TowerTiles[i]->TileX) + FMath::Abs(MoveTile->TileY - TowerTiles[i]->TileY);
                                int32 TowerScore = DistToTower - 5; // Diamo un "bonus" sottraendo 5 per renderla più appetibile
                                if (TowerScore < TileScore) TileScore = TowerScore;
                            }
                        }

                        // 2. Priorità secondaria: Inseguire il giocatore
                        for (TActorIterator<AGridTile> PIt(GetWorld()); PIt; ++PIt)
                        {
                            if (PIt->bHasPlayerUnit && !PIt->bIsEnemyUnit)
                            {
                                int32 DistToPlayer = FMath::Abs(MoveTile->TileX - PIt->TileX) + FMath::Abs(MoveTile->TileY - PIt->TileY);
                                if (DistToPlayer < TileScore) TileScore = DistToPlayer;
                            }
                        }

                        if (TileScore < BestScore)
                        {
                            BestScore = TileScore;
                            BestMove = MoveTile;
                        }
                    }

                    AGridTile* TargetTile = (BestMove != nullptr) ? BestMove : ValidMoves[0];

                    // --- CALCOLA IL PERCORSO MIGLIORE CON L'A* ---
                    TArray<AGridTile*> PathToWalk;
                    if (bUseGreedyAlgorithm) PathToWalk = FindPathGreedy(ChosenAIUnit, TargetTile);
                    else PathToWalk = FindPath(ChosenAIUnit, TargetTile);

                    // Evita che l'IA "bari" muovendosi più del consentito
                    if (PathToWalk.Num() > MovRange)
                    {
                        PathToWalk.SetNum(MovRange);
                        TargetTile = PathToWalk.Last(); // Aggiorna la destinazione effettiva
                    }

                    // Se è bloccata e non può muoversi
                    if (PathToWalk.Num() == 0)
                    {
                        ABaseUnit* ActingUnit = Cast<ABaseUnit>(ChosenAIUnit->UnitActorOnTile);
                        if (ActingUnit != nullptr) MovedAIUnits.Add(ActingUnit);
                        ClearHighlights();
                        ExecuteAITurn();
                        return;
                    }

                    // Fai partire l'animazione di camminata
                    MovingUnit = ChosenAIUnit->UnitActorOnTile;
                    CurrentPath = PathToWalk;
                    PathIndex = 0;
                    bIsAnimatingMovement = true;
                    AnimationStartTile = ChosenAIUnit;

                    // Sposta fisicamente i dati dell'unità sulla nuova casella
                    TargetTile->bHasPlayerUnit = true;
                    TargetTile->bIsEnemyUnit = true;
                    TargetTile->UnitTypeOnTile = ChosenAIUnit->UnitTypeOnTile;
                    TargetTile->UnitActorOnTile = MovingUnit;

                    // ---> FIX: TRASFERIAMO LO ZAINO SULLA NUOVA CASELLA PER L'IA <---
                    TargetTile->CurrentHealth = ChosenAIUnit->CurrentHealth; // Copia la vita
                    TargetTile->OriginalStartX = ChosenAIUnit->OriginalStartX; // Copia la casa X
                    TargetTile->OriginalStartY = ChosenAIUnit->OriginalStartY; // Copia la casa Y

                    // Svuota la casella vecchia
                    ChosenAIUnit->bHasPlayerUnit = false;
                    ChosenAIUnit->bIsEnemyUnit = false;
                    ChosenAIUnit->UnitActorOnTile = nullptr;

                    // ---> FIX: SVUOTIAMO LO ZAINO DALLA VECCHIA CASELLA <---
                    ChosenAIUnit->CurrentHealth = 0;
                    ChosenAIUnit->OriginalStartX = 0;
                    ChosenAIUnit->OriginalStartY = 0;
                }
                else
                {
                    // L'unità è circondata e non può muoversi: salta il turno
                    ABaseUnit* ActingUnit = Cast<ABaseUnit>(ChosenAIUnit->UnitActorOnTile);
                    if (ActingUnit != nullptr) MovedAIUnits.Add(ActingUnit);
                    ClearHighlights();
                    ExecuteAITurn();
                }
            }
        }
        // Se TUTTE le unità dell'IA hanno agito...
        else
        {
            // ...termina il turno dell'IA e passa la palla al giocatore umano
            MovedAIUnits.Empty();
            AttackedAIUnits.Empty();
            bIsPlayerTurn = true;

            // Fai i calcoli di fine turno (controllo torri e vittoria)
            CheckTowerCapture();
            CheckWinCondition();

            // Aggiorna le scritte sullo schermo
            if (GameHUD)
            {
                GameHUD->UpdateTurn(true);
                GameHUD->AddLogMessage(TEXT("--- YOUR TURN ---"));
            }
        }
    }
}

void AGridManager::ChooseUnitType(int32 UnitChoice)
{
    SelectedUnitType = UnitChoice;
    UE_LOG(LogTemp, Warning, TEXT("Selected Unit: %d"), SelectedUnitType);
}

int32 AGridManager::GetMovementCost(AGridTile* FromTile, AGridTile* ToTile)
{
    // Controllo di sicurezza
    if (FromTile == nullptr || ToTile == nullptr) return 999;

    // REGOLA 1: Non si può camminare sull'acqua (Livello 0)
    if (ToTile->GridZ == 0)
    {
        return 999;
    }

    // Calcola la differenza di altezza tra le due caselle
    int32 HeightDifference = ToTile->GridZ - FromTile->GridZ;

    // REGOLA 2: Camminare in salita costa 2 punti movimento
    if (HeightDifference > 0)
    {
        return 2;
    }

    // REGOLA 3: Camminare in piano o in discesa costa 1 punto
    return 1;
}

AGridTile* AGridManager::GetTileAt(int32 X, int32 Y)
{
    // CORREZIONE IMPORTANTE: Evita che il gioco cerchi coordinate fuori dalla mappa (es. X=26)
    if (X < 0 || X >= 25 || Y < 0 || Y >= 25)
    {
        return nullptr;
    }

    int32 Index = X * 25 + Y;
    if (GridArray.IsValidIndex(Index))
    {
        return GridArray[Index];
    }
    return nullptr;
}

void AGridManager::ClearHighlights()
{
    for (AGridTile* Tile : GridArray)
    {
        if (Tile)
        {
            Tile->ResetHighlight();
        }
    }
    HighlightedTiles.Empty();
}

void AGridManager::HighlightReachableTiles(AGridTile* StartTile, int32 MaxMovement)
{
    ClearHighlights();

    if (StartTile == nullptr) return;

    // Una lista speciale che ricorda quanto costa arrivare in ogni casella (Algoritmo di Dijkstra)
    TMap<AGridTile*, int32> TileCosts;
    TileCosts.Add(StartTile, 0);

    // Lista delle caselle che dobbiamo ancora analizzare
    TArray<AGridTile*> TilesToCheck;
    TilesToCheck.Add(StartTile);

    while (TilesToCheck.Num() > 0)
    {
        // Prendi la prima casella dalla lista
        AGridTile* CurrentTile = TilesToCheck[0];
        TilesToCheck.RemoveAt(0);

        int32 CurrentCost = TileCosts[CurrentTile];

        // Trova le caselle vicine (sopra, sotto, destra, sinistra)
        TArray<AGridTile*> Neighbors = GetNeighbors(CurrentTile);

        for (AGridTile* Neighbor : Neighbors)
        {
            // Salta gli ostacoli (Acqua, Torri o caselle già occupate)
            if (Neighbor->GridZ == 0 || Neighbor->bIsTower || Neighbor->bHasPlayerUnit)
            {
                continue;
            }

            // Calcola il costo considerando l'altitudine (2 in salita, 1 in piano/discesa)
            int32 MoveCost = (Neighbor->GridZ > CurrentTile->GridZ) ? 2 : 1;
            int32 TotalCost = CurrentCost + MoveCost;

            // Controlla se abbiamo abbastanza punti movimento per arrivarci
            if (TotalCost <= MaxMovement)
            {
                // Se è una strada nuova o migliore, aggiungila alle caselle valide
                if (!TileCosts.Contains(Neighbor) || TotalCost < TileCosts[Neighbor])
                {
                    TileCosts.Add(Neighbor, TotalCost);
                    TilesToCheck.Add(Neighbor);

                    // Ricordala per poterle spegnere il colore più tardi
                    HighlightedTiles.Add(Neighbor);

                    // Accendi il colore della casella sullo schermo
                    Neighbor->EnableHighlight();
                }
            }
        }
    }
}

TArray<AGridTile*> AGridManager::GeneratePath(AGridTile* Destination)
{
    // Controllo di sicurezza: assicurati che ci sia un'unità selezionata e una destinazione
    if (SelectedUnitTile == nullptr || Destination == nullptr)
    {
        return TArray<AGridTile*>();
    }

    // Genera il percorso usando l'algoritmo A*
    return FindPath(SelectedUnitTile, Destination);
}

void AGridManager::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    for (ATower* Tower : PhysicalTowers)
    {
        if (Tower)
        {
            // Queste righe servivano per disegnare linee di debug, ora sono disattivate
            //FVector TPos = Tower->GetActorLocation();
            //DrawDebugLine(GetWorld(), TPos + FVector(0, 0, 5000), TPos, FColor::Green, false, -1.0f, 0, 20.0f);
            //DrawDebugBox(GetWorld(), TPos, FVector(100, 100, 1000), FColor::Magenta, false, -1.0f, 0, 10.0f);
        }
    }

    // Se c'è un'animazione in corso e abbiamo un percorso valido da seguire
    if (bIsAnimatingMovement && MovingUnit != nullptr && CurrentPath.Num() > 0)
    {
        AGridTile* TargetTile = CurrentPath[PathIndex];

        // Prendi la posizione della casella e alza un po' l'unità (Z+80) così non sprofonda nel terreno
        FVector TargetLocation = TargetTile->GetActorLocation();
        TargetLocation.Z += 80.0f;

        FVector CurrentLocation = MovingUnit->GetActorLocation();

        // Sposta l'unità fluidamente verso il bersaglio
        float MovementSpeed = 400.0f;
        FVector NewLocation = FMath::VInterpConstantTo(CurrentLocation, TargetLocation, DeltaTime, MovementSpeed);
        MovingUnit->SetActorLocation(NewLocation);

        // Controlla se siamo arrivati abbastanza vicini alla casella
        if (FVector::Dist(CurrentLocation, TargetLocation) < 5.0f)
        {
            PathIndex++;

            // Se abbiamo raggiunto la destinazione finale
            if (PathIndex >= CurrentPath.Num())
            {
                // Scrivi la mossa nel diario della battaglia (Log)
                LogMovement(TargetTile->UnitTypeOnTile, AnimationStartTile, TargetTile);

                // Ricorda che questa unità si è già mossa in questo turno
                ABaseUnit* UnitThatMoved = Cast<ABaseUnit>(MovingUnit);

                bIsAnimatingMovement = false;
                MovingUnit = nullptr;
                CurrentPath.Empty();

                // --- RESET FORZATO DELLE CASELLE ---
                // Per sicurezza, riporta TUTTE le caselle della mappa alla loro altezza/colore normale
                for (AGridTile* Tile : GridArray)
                {
                    if (Tile)
                    {
                        FVector Loc = Tile->GetActorLocation();
                        Loc.Z = Tile->GridZ * 25.0f; // Riporta la casella all'altezza originale
                        Tile->SetActorLocation(Loc);
                        Tile->bIsHighlighted = false;
                        Tile->SetTileType(Tile->GridZ); // Ripristina il colore originale
                    }
                }

                // Passa il turno e verifica le azioni
                if (bIsPlayerTurn)
                {
                    if (UnitThatMoved != nullptr) MovedUnits.Add(UnitThatMoved);
                    SelectedUnitTile = TargetTile;
                    CheckAndEndPlayerTurn(); // Controlla se il giocatore ha finito
                }
                else
                {
                    // Ricorda che l'unità dell'IA si è appena mossa
                    if (UnitThatMoved != nullptr) MovedAIUnits.Add(UnitThatMoved);

                    // Fai partire la prossima azione dell'IA
                    ExecuteAITurn();
                }
            }
        }
    }
}

FString AGridManager::GetTileName(int32 X, int32 Y)
{
    // Trasforma il numero X in una lettera (0 diventa A, 1 diventa B, ecc.)
    TCHAR Letter = TCHAR('A' + X);

    // Unisce la lettera e il numero Y (es. crea la stringa "A5")
    return FString::Printf(TEXT("%c%d"), Letter, Y);
}

void AGridManager::LogMovement(int32 UnitType, AGridTile* StartTile, AGridTile* EndTile)
{
    if (StartTile == nullptr || EndTile == nullptr) return;

    // 1. Capisce chi sta giocando (Giocatore Umano o IA)
    FString PlayerID = bIsPlayerTurn ? TEXT("HP") : TEXT("AI");

    // 2. Capisce che unità si muove (S = Cecchino, B = Assaltatore)
    FString UnitChar = (UnitType == 0) ? TEXT("S") : TEXT("B");

    // 3. Prende le coordinate formattate bene (es. B4, D6)
    FString StartStr = GetTileName(StartTile->TileX, StartTile->TileY);
    FString EndStr = GetTileName(EndTile->TileX, EndTile->TileY);

    // 4. Costruisce la frase finale esattamente come chiesto dal prof (es. "HP: S B4 -> D6")
    FString LogString = FString::Printf(TEXT("%s: %s %s -> %s"), *PlayerID, *UnitChar, *StartStr, *EndStr);

    // Salva la frase nello storico delle mosse
    MoveHistory.Add(LogString);

    // Avvisa l'interfaccia grafica di aggiornarsi
    OnHistoryUpdated.Broadcast();

    // Manda il testo allo schermo visibile durante il gioco
    if (GameHUD)
    {
        GameHUD->AddLogMessage(LogString);
    }
}

void AGridManager::LogAttack(int32 AttackerType, AGridTile* TargetTile, int32 Damage)
{
    if (TargetTile == nullptr) return;

    // 1. Capisce chi sta giocando
    FString PlayerID = bIsPlayerTurn ? TEXT("HP") : TEXT("AI");

    // 2. Capisce chi attacca (S o B)
    FString UnitID = (AttackerType == 0) ? TEXT("S") : TEXT("B");

    // 3. Prende le coordinate del bersaglio
    FString TargetCell = GetTileName(TargetTile->TileX, TargetTile->TileY);

    // 4. Costruisce la frase finale (es. "HP: S G8 7")
    FString LogString = FString::Printf(TEXT("%s: %s %s %d"),
        *PlayerID,
        *UnitID,
        *TargetCell,
        Damage);

    // Salva nello storico
    MoveHistory.Add(LogString);

    // Avvisa l'interfaccia grafica
    OnHistoryUpdated.Broadcast();

    // Manda il testo allo schermo
    if (GameHUD)
    {
        GameHUD->AddLogMessage(LogString);
    }
}

void AGridManager::PerformAttack(AGridTile* AttackerTile, AGridTile* TargetTile)
{
    if (AttackerTile == nullptr || TargetTile == nullptr)
    {
        // Passa il turno all'IA in caso di errore (evita blocchi del gioco)
        if (!bIsPlayerTurn) ExecuteAITurn();
        return;
    }

    // 1. Controlla la distanza (Range dell'attacco)
    int32 AtkRange = (AttackerTile->UnitTypeOnTile == 0) ? 10 : 1;
    int32 Dist = FMath::Abs(AttackerTile->TileX - TargetTile->TileX) + FMath::Abs(AttackerTile->TileY - TargetTile->TileY);

    if (Dist > AtkRange)
    {
        if (GameHUD) GameHUD->AddLogMessage(TEXT("ATTACK FAILED: Target too far!"));
        if (!bIsPlayerTurn) ExecuteAITurn(); // Se l'IA fallisce, passa oltre
        return;
    }

    // 2. Controlla la differenza di altezza (Non si può attaccare in salita!)
    if (TargetTile->GridZ > AttackerTile->GridZ)
    {
        if (GameHUD) GameHUD->AddLogMessage(TEXT("ATTACK FAILED: Cannot attack uphill!"));
        if (!bIsPlayerTurn) ExecuteAITurn();
        return;
    }

    // Calcola il danno casuale in base all'unità
    int32 Damage = 0;
    if (AttackerTile->UnitTypeOnTile == 0) Damage = FMath::RandRange(4, 8); // Danno Cecchino
    else Damage = FMath::RandRange(1, 6); // Danno Assaltatore

    // Scrivi l'attacco nel diario
    LogAttack(AttackerTile->UnitTypeOnTile, TargetTile, Damage);

    // --- REGOLA DEL CONTRATTACCO DEL CECCHINO ---
    bool bIsAttackerSniper = (AttackerTile->UnitTypeOnTile == 0);
    bool bIsTargetSniper = (TargetTile->UnitTypeOnTile == 0);
    bool bIsTargetBrawler = (TargetTile->UnitTypeOnTile == 1);

    // Se un Cecchino attacca un altro Cecchino, o un Assaltatore a distanza 1, subisce un contrattacco
    if (bIsAttackerSniper)
    {
        if (bIsTargetSniper || (bIsTargetBrawler && Dist == 1))
        {
            int32 CounterDamage = FMath::RandRange(1, 3);
            LogAttack(TargetTile->UnitTypeOnTile, AttackerTile, CounterDamage);
            AttackerTile->CurrentHealth -= CounterDamage;

            if (GameHUD) GameHUD->AddLogMessage(FString::Printf(TEXT("COUNTERATTACK! You take %d damage."), CounterDamage));

            // Se l'attaccante muore per il contrattacco, rinasce
            if (AttackerTile->CurrentHealth <= 0) HandleUnitDeath(AttackerTile);
        }
    }

    // --- APPLICA IL DANNO AL BERSAGLIO ---
    if (TargetTile->CurrentHealth > 0)
    {
        TargetTile->CurrentHealth -= Damage;
        if (GameHUD) GameHUD->AddLogMessage(FString::Printf(TEXT("HIT! %d Damage dealt."), Damage));

        // Se il bersaglio perde tutta la vita, viene eliminato e rinasce
        if (TargetTile->CurrentHealth <= 0) HandleUnitDeath(TargetTile);
    }

    // --- GESTIONE DELLA FINE DEL TURNO ---
    if (bIsPlayerTurn)
    {
        ABaseUnit* MyAttacker = Cast<ABaseUnit>(AttackerTile->UnitActorOnTile);
        if (MyAttacker != nullptr) AttackedUnits.Add(MyAttacker);

        EndPlayerTurn(); // Fine del turno del giocatore
    }
    else
    {
        ExecuteAITurn(); // Prossima azione dell'IA
    }

    RefreshHealthUI(); // Aggiorna la barra della vita sullo schermo
}

void AGridManager::CheckTowerCapture()
{
    int32 CurrentPlayerTowers = 0;
    int32 CurrentAITowers = 0;

    for (int32 i = 0; i < TowerTiles.Num(); i++)
    {
        AGridTile* Tower = TowerTiles[i];
        bool bPlayerInZone = false;
        bool bAIInZone = false;

        // Cerca tutte le unità attorno alla torre
        for (TActorIterator<AGridTile> It(GetWorld()); It; ++It)
        {
            AGridTile* Tile = *It;
            if (Tile && Tile->bHasPlayerUnit)
            {
                // Calcola la distanza dalla torre (Raggio di cattura = 2)
                int32 Dist = FMath::Abs(Tile->TileX - Tower->TileX) + FMath::Abs(Tile->TileY - Tower->TileY);
                if (Dist <= 2)
                {
                    if (Tile->bIsEnemyUnit) bAIInZone = true;
                    else bPlayerInZone = true;
                }
            }
        }

        int32 CurrentState = TowerCaptureCounters[i];

        // Se ci sono SIA il giocatore SIA l'IA nella zona, la torre è CONTESA
        if (bPlayerInZone && bAIInZone)
        {
            CurrentState = 3;
            if (GameHUD) GameHUD->AddLogMessage(FString::Printf(TEXT("Tower %d is CONTESTED!"), i));
        }
        // Se c'è solo il Giocatore, la torre è SUA
        else if (bPlayerInZone && !bAIInZone)
        {
            CurrentState = 1;
            if (GameHUD) GameHUD->AddLogMessage(FString::Printf(TEXT("Tower %d controlled by PLAYER!"), i));
        }
        // Se c'è solo l'IA, la torre è SUA
        else if (bAIInZone && !bPlayerInZone)
        {
            CurrentState = 2;
            if (GameHUD) GameHUD->AddLogMessage(FString::Printf(TEXT("Tower %d controlled by AI!"), i));
        }

        // Salva lo stato della torre
        TowerCaptureCounters[i] = CurrentState;
        Tower->TowerOwner = CurrentState;

        // Cambia fisicamente il colore della torre 3D sulla mappa
        if (PhysicalTowers.IsValidIndex(i) && PhysicalTowers[i] != nullptr)
        {
            PhysicalTowers[i]->ChangeColor(CurrentState);
        }

        // Conta le torri totali per vedere se qualcuno ha vinto
        if (CurrentState == 1) CurrentPlayerTowers++;
        if (CurrentState == 2) CurrentAITowers++;
    }

    PlayerTowerCount = CurrentPlayerTowers;
    AITowerCount = CurrentAITowers;

    // Aggiorna il punteggio sullo schermo
    if (GameHUD)
    {
        GameHUD->UpdateStats(PlayerTowerCount, AITowerCount);
    }
}

void AGridManager::CheckWinCondition()
{
    int32 PlayerTowers = 0;
    int32 AITowers = 0;

    // Conta le torri attualmente controllate
    for (AGridTile* Tower : TowerTiles)
    {
        if (Tower->TowerOwner == 1) PlayerTowers++;
        else if (Tower->TowerOwner == 2) AITowers++;
    }

    if (GameHUD) GameHUD->UpdateStats(PlayerTowers, AITowers);

    // Se il giocatore controlla almeno 2 torri...
    if (PlayerTowers >= 2)
    {
        PlayerWinTurnCount++; // ...aumenta il contatore dei turni consecutivi
        if (GameHUD) GameHUD->AddLogMessage(FString::Printf(TEXT("PLAYER controls the map! (Turn %d/2)"), PlayerWinTurnCount));
    }
    else
    {
        PlayerWinTurnCount = 0; // Azzera se ne perde una
    }

    // Stessa cosa per l'IA
    if (AITowers >= 2)
    {
        AIWinTurnCount++;
        if (GameHUD) GameHUD->AddLogMessage(FString::Printf(TEXT("AI controls the map! (Turn %d/2)"), AIWinTurnCount));
    }
    else
    {
        AIWinTurnCount = 0;
    }

    // VITTORIA: Se controlli 2 torri per 2 turni di fila, hai vinto!
    if (PlayerWinTurnCount >= 2)
    {
        if (GameHUD) GameHUD->AddLogMessage(TEXT(">>>> VICTORY! HUMAN WINS! <<<<"));
        bIsPlayerTurn = false;
        EndGame(true);
    }
    else if (AIWinTurnCount >= 2)
    {
        if (GameHUD) GameHUD->AddLogMessage(TEXT(">>>> DEFEAT! AI WINS! <<<<"));
        bIsPlayerTurn = false;
        EndGame(false);
    }
}

void AGridManager::EndPlayerTurn()
{
    // Svuota la memoria: nel prossimo turno queste unità potranno muoversi di nuovo
    MovedUnits.Empty();
    AttackedUnits.Empty();

    // Fai i controlli di fine turno (Torri e Vittoria)
    CheckTowerCapture();
    CheckWinCondition();

    // Se la partita è finita, ferma tutto
    if (!bIsPlayerTurn && (PlayerWinTurnCount >= 2 || AIWinTurnCount >= 2))
    {
        return;
    }

    // 1. Passa ufficialmente il turno all'IA
    bIsPlayerTurn = false;

    // 2. Aggiorna lo schermo
    if (GameHUD)
    {
        GameHUD->UpdateTurn(bIsPlayerTurn);
        GameHUD->AddLogMessage(TEXT("--- ENEMY TURN ---"));
    }

    // Pulisci le caselle colorate
    ClearHighlights();
    SelectedUnitTile = nullptr;

    // Fai partire il cervello dell'IA
    ExecuteAITurn();
}

void AGridManager::HandleTileClick(AGridTile* ClickedTile)
{
    if (ClickedTile == nullptr) return;

    // --- FASE 1: PIAZZAMENTO DELLE UNITA' INIZIALI ---
    if (bIsPlacementPhase)
    {
        if (bIsPlayerTurn)
        {
            // Il giocatore umano può piazzare solo nelle primissime 3 righe (Y = 0, 1, 2)
            if (ClickedTile->TileY <= 2)
            {
                AttemptPlacement(ClickedTile->TileX, ClickedTile->TileY);
            }
            else
            {
                // Avviso se si clicca troppo lontano
                if (GameHUD) GameHUD->AddLogMessage(TEXT("INVALID DEPLOYMENT! Use rows Y=0, 1 or 2."));
            }
        }
    }
    // --- FASE 2: GIOCO VERO E PROPRIO (BATTTAGLIA) ---
    else
    {
        if (!bIsPlayerTurn)
        {
            return; // Blocca i clic se sta pensando l'IA
        }

        // 1. Clicchi su una tua unità -> Mostra fin dove può camminare
        if (ClickedTile->bHasPlayerUnit && !ClickedTile->bIsEnemyUnit)
        {
            ABaseUnit* ClickedUnit = Cast<ABaseUnit>(ClickedTile->UnitActorOnTile);

            // Se ha già attaccato, non può fare nient'altro
            if (AttackedUnits.Contains(ClickedUnit))
            {
                return;
            }

            SelectedUnitTile = ClickedTile;

            // Se si è già mossa in questo turno, cliccandoci la deselezioni
            if (MovedUnits.Contains(ClickedUnit))
            {
                ClearHighlights();
            }
            // Altrimenti, colora le caselle valide
            else
            {
                int32 MaxRange = (ClickedTile->UnitTypeOnTile == 0) ? 4 : 6; // 4 per Sniper, 6 per Brawler
                HighlightReachableTiles(ClickedTile, MaxRange);
            }
        }
        // 2. Clicchi su una casella colorata (vuota) -> L'unità ci cammina sopra
        else if (SelectedUnitTile != nullptr && ClickedTile->bIsHighlighted && !bIsAnimatingMovement && !ClickedTile->bHasPlayerUnit)
        {
            // Calcola il percorso esatto
            TArray<AGridTile*> PathToWalk = GeneratePath(ClickedTile);

            // Fai partire l'animazione di movimento
            MovingUnit = SelectedUnitTile->UnitActorOnTile;
            CurrentPath = PathToWalk;
            PathIndex = 0;
            bIsAnimatingMovement = true;
            AnimationStartTile = SelectedUnitTile;

            // Sposta i dati sulla nuova casella
            ClickedTile->bHasPlayerUnit = true;
            ClickedTile->bIsEnemyUnit = false;
            ClickedTile->UnitTypeOnTile = SelectedUnitTile->UnitTypeOnTile;
            ClickedTile->UnitActorOnTile = MovingUnit;

            // ---> FIX: TRASFERIAMO LO "ZAINO" SULLA NUOVA CASELLA <---
            ClickedTile->CurrentHealth = SelectedUnitTile->CurrentHealth; // Copia la vita
            ClickedTile->OriginalStartX = SelectedUnitTile->OriginalStartX; // Copia la casa X
            ClickedTile->OriginalStartY = SelectedUnitTile->OriginalStartY; // Copia la casa Y

            // Svuota la casella di partenza
            SelectedUnitTile->bHasPlayerUnit = false;
            SelectedUnitTile->UnitActorOnTile = nullptr;

            // ---> FIX: SVUOTIAMO LO ZAINO DALLA VECCHIA CASELLA <---
            SelectedUnitTile->CurrentHealth = 0;
            SelectedUnitTile->OriginalStartX = 0;
            SelectedUnitTile->OriginalStartY = 0;

            ClearHighlights();
            SelectedUnitTile = nullptr;
        }
        // 3. Clicchi su un nemico e hai un'unità selezionata -> ATTACCO!
        else if (SelectedUnitTile != nullptr && ClickedTile->bHasPlayerUnit && ClickedTile->bIsEnemyUnit)
        {
            PerformAttack(SelectedUnitTile, ClickedTile);
            ClearHighlights();
            SelectedUnitTile = nullptr;
        }
        // 4. Clicchi su una casella non valida (es. fuori raggio) -> Deseleziona tutto
        else
        {
            ClearHighlights();
            SelectedUnitTile = nullptr;
        }
    }
}

void AGridManager::EndGame(bool bPlayerWon)
{
    // Mette in pausa il gioco e mostra il menu di vittoria o sconfitta
    FString VictoryMessage = bPlayerWon ? TEXT("HUMAN VICTORY") : TEXT("AI VICTORY!");
    FColor MessageColor = bPlayerWon ? FColor::Green : FColor::Red;

    if (EndGameWidgetClass != nullptr)
    {
        UUserWidget* EndMenu = CreateWidget(GetWorld(), EndGameWidgetClass);
        if (EndMenu != nullptr)
        {
            EndMenu->AddToViewport();

            APlayerController* PC = GetWorld()->GetFirstPlayerController();
            if (PC != nullptr)
            {
                PC->SetPause(true); // Ferma il tempo del gioco
                PC->bShowMouseCursor = true;
            }
        }
    }
}

void AGridManager::HandleUnitDeath(AGridTile* DeadUnitTile)
{
    if (DeadUnitTile == nullptr) return;

    if (GameHUD)
    {
        GameHUD->AddLogMessage(TEXT("Unit destroyed! Respawning at base..."));
    }

    // Distrugge il modello 3D dell'unità morta
    if (DeadUnitTile->UnitActorOnTile)
    {
        DeadUnitTile->UnitActorOnTile->Destroy();
    }

    // Cerca la casella esatta dove l'unità è stata creata all'inizio della partita
    AGridTile* RespawnTile = nullptr;
    for (TActorIterator<AGridTile> It(GetWorld()); It; ++It)
    {
        AGridTile* Tile = *It;
        if (Tile && Tile->TileX == DeadUnitTile->OriginalStartX && Tile->TileY == DeadUnitTile->OriginalStartY)
        {
            RespawnTile = Tile;
            break;
        }
    }

    // Se la casella di partenza è libera, falla rinascere lì!
    if (RespawnTile != nullptr && !RespawnTile->bHasPlayerUnit)
    {
        RespawnTile->bHasPlayerUnit = true;
        RespawnTile->bIsEnemyUnit = DeadUnitTile->bIsEnemyUnit;
        RespawnTile->UnitTypeOnTile = DeadUnitTile->UnitTypeOnTile;

        // Riporta la vita al massimo
        RespawnTile->CurrentHealth = (RespawnTile->UnitTypeOnTile == 0) ? 20 : 40;
        RespawnTile->OriginalStartX = DeadUnitTile->OriginalStartX;
        RespawnTile->OriginalStartY = DeadUnitTile->OriginalStartY;

        // Ricrea il modello 3D
        FVector SpawnPos = RespawnTile->GetActorLocation() + FVector(0.0f, 0.0f, 100.0f);
        ABaseUnit* SpawnedUnit = nullptr;

        if (RespawnTile->UnitTypeOnTile == 0)
        {
            SpawnedUnit = GetWorld()->SpawnActor<ASniper>(ASniper::StaticClass(), SpawnPos, FRotator::ZeroRotator);
        }
        else
        {
            SpawnedUnit = GetWorld()->SpawnActor<ABrawler>(ABrawler::StaticClass(), SpawnPos, FRotator::ZeroRotator);
        }

        if (SpawnedUnit != nullptr)
        {
            SpawnedUnit->AssignTeam(RespawnTile->bIsEnemyUnit);
            RespawnTile->UnitActorOnTile = SpawnedUnit;
        }
    }

    // Libera la casella dove l'unità è appena morta
    DeadUnitTile->bHasPlayerUnit = false;
    DeadUnitTile->bIsEnemyUnit = false;
    DeadUnitTile->UnitActorOnTile = nullptr;
    RefreshHealthUI();
}

void AGridManager::CheckAndEndPlayerTurn()
{
    // Controlla se il giocatore ha mosso/attaccato con tutte le sue unità
    int32 PlayerUnitsAlive = 0;
    int32 PlayerUnitsDone = 0;

    for (TActorIterator<AGridTile> It(GetWorld()); It; ++It)
    {
        if (It->bHasPlayerUnit && !It->bIsEnemyUnit)
        {
            PlayerUnitsAlive++;

            ABaseUnit* U = Cast<ABaseUnit>(It->UnitActorOnTile);
            if (U != nullptr)
            {
                // Se l'unità è in una di queste due liste, ha finito le sue azioni
                if (AttackedUnits.Contains(U) || MovedUnits.Contains(U))
                {
                    PlayerUnitsDone++;
                }
            }
        }
    }

    // Se tutte le unità vive hanno agito, chiudi in automatico il turno
    if (PlayerUnitsAlive > 0 && PlayerUnitsDone >= PlayerUnitsAlive)
    {
        EndPlayerTurn();
    }
}

// 1. Calcola la Distanza di Manhattan (Linea d'aria su griglia quadrettata)
int32 AGridManager::GetManhattanDistance(AGridTile* TileA, AGridTile* TileB)
{
    return FMath::Abs(TileA->TileX - TileB->TileX) + FMath::Abs(TileA->TileY - TileB->TileY);
}

// 2. Trova le caselle vicine (Sopra, Sotto, Destra, Sinistra. NIENTE DIAGONALI come da regole)
TArray<AGridTile*> AGridManager::GetNeighbors(AGridTile* Tile)
{
    TArray<AGridTile*> Neighbors;
    if (!Tile) return Neighbors;

    AGridTile* N = GetTileAt(Tile->TileX, Tile->TileY + 1);
    if (N) Neighbors.Add(N);

    AGridTile* S = GetTileAt(Tile->TileX, Tile->TileY - 1);
    if (S) Neighbors.Add(S);

    AGridTile* E = GetTileAt(Tile->TileX + 1, Tile->TileY);
    if (E) Neighbors.Add(E);

    AGridTile* W = GetTileAt(Tile->TileX - 1, Tile->TileY);
    if (W) Neighbors.Add(W);

    return Neighbors;
}

// 3. Ricostruisce il percorso al contrario
TArray<AGridTile*> AGridManager::RetracePath(AGridTile* StartTile, AGridTile* EndTile)
{
    TArray<AGridTile*> Path;
    AGridTile* CurrentTile = EndTile;

    while (CurrentTile != StartTile && CurrentTile != nullptr)
    {
        Path.Add(CurrentTile);
        CurrentTile = CurrentTile->ParentTile;
    }

    // Rigira l'elenco per metterlo nel verso giusto (Dalla partenza all'arrivo)
    Algo::Reverse(Path);
    return Path;
}

// 4. L'ALGORITMO A* (Trova sempre la via migliore aggirando le montagne)
TArray<AGridTile*> AGridManager::FindPath(AGridTile* StartTile, AGridTile* TargetTile)
{
    TArray<AGridTile*> EmptyPath;
    if (!StartTile || !TargetTile) return EmptyPath;

    TArray<AGridTile*> OpenSet;   // Caselle scoperte ma non ancora analizzate
    TSet<AGridTile*> ClosedSet;   // Caselle già analizzate a fondo

    OpenSet.Add(StartTile);

    while (OpenSet.Num() > 0)
    {
        // Cerca la casella con il "costo totale" più basso
        AGridTile* CurrentTile = OpenSet[0];
        for (int i = 1; i < OpenSet.Num(); i++)
        {
            if (OpenSet[i]->GetFCost() < CurrentTile->GetFCost() ||
                (OpenSet[i]->GetFCost() == CurrentTile->GetFCost() && OpenSet[i]->HCost < CurrentTile->HCost))
            {
                CurrentTile = OpenSet[i];
            }
        }

        OpenSet.Remove(CurrentTile);
        ClosedSet.Add(CurrentTile);

        // Se abbiamo raggiunto il bersaglio, il percorso è finito!
        if (CurrentTile == TargetTile)
        {
            return RetracePath(StartTile, TargetTile);
        }

        // Altrimenti, controlliamo i vicini
        for (AGridTile* Neighbor : GetNeighbors(CurrentTile))
        {
            // Salta gli ostacoli duri: Acqua, Torri o caselle occupate da altre unità
            if (ClosedSet.Contains(Neighbor) || Neighbor->GridZ == 0 || Neighbor->bIsTower || Neighbor->bHasPlayerUnit)
            {
                continue;
            }

            // Calcola il costo della salita (Montagne = 2)
            int32 MoveCost = (Neighbor->GridZ > CurrentTile->GridZ) ? 2 : 1;
            int32 NewCostToNeighbor = CurrentTile->GCost + MoveCost;

            // Se abbiamo trovato una via più breve per arrivare a questo vicino, aggiorniamolo
            if (NewCostToNeighbor < Neighbor->GCost || !OpenSet.Contains(Neighbor))
            {
                Neighbor->GCost = NewCostToNeighbor;
                Neighbor->HCost = GetManhattanDistance(Neighbor, TargetTile);
                Neighbor->ParentTile = CurrentTile; // Ricorda da dove siamo venuti

                if (!OpenSet.Contains(Neighbor))
                {
                    OpenSet.Add(Neighbor);
                }
            }
        }
    }

    // Se non c'è una strada possibile, restituisce una lista vuota
    return EmptyPath;
}

// 5. L'ALGORITMO ALTERNATIVO (Greedy Search) richiesto dal punto 10.
// È più veloce perché non controlla il costo del terreno (montagne), punta dritto al bersaglio!
TArray<AGridTile*> AGridManager::FindPathGreedy(AGridTile* StartNode, AGridTile* TargetNode)
{
    TArray<AGridTile*> Path;
    if (StartNode == nullptr || TargetNode == nullptr) return Path;

    TArray<AGridTile*> OpenList;
    TSet<AGridTile*> ClosedList;

    TMap<AGridTile*, AGridTile*> GreedyCameFrom;

    OpenList.Add(StartNode);

    while (OpenList.Num() > 0)
    {
        AGridTile* CurrentNode = OpenList[0];
        int32 LowestH = 999999;
        int32 BestIndex = 0;

        // IGNORA IL COSTO DELLA MONTAGNA (GCost). Guarda solo la distanza in linea d'aria (HCost).
        for (int32 i = 0; i < OpenList.Num(); i++)
        {
            int32 H = FMath::Abs(OpenList[i]->TileX - TargetNode->TileX) + FMath::Abs(OpenList[i]->TileY - TargetNode->TileY);
            if (H < LowestH)
            {
                LowestH = H;
                CurrentNode = OpenList[i];
                BestIndex = i;
            }
        }

        OpenList.RemoveAt(BestIndex);
        ClosedList.Add(CurrentNode);

        if (CurrentNode == TargetNode)
        {
            AGridTile* Trace = TargetNode;
            while (Trace != StartNode)
            {
                Path.Insert(Trace, 0);
                Trace = GreedyCameFrom[Trace];
            }
            return Path;
        }

        TArray<AGridTile*> Neighbors = GetNeighbors(CurrentNode);

        for (AGridTile* Neighbor : Neighbors)
        {
            // Salta gli ostacoli. Nota: Anche se non calcola le montagne, salta l'acqua e le torri.
            if (ClosedList.Contains(Neighbor) || Neighbor->GridZ == 0 || Neighbor->bIsTower || (Neighbor->bHasPlayerUnit && Neighbor != TargetNode))
            {
                continue;
            }

            if (!OpenList.Contains(Neighbor))
            {
                GreedyCameFrom.Add(Neighbor, CurrentNode);
                OpenList.Add(Neighbor);
            }
        }
    }

    return Path;
}

void AGridManager::RefreshHealthUI()
{
    if (GameHUD == nullptr) return;

    int32 P_SniperHP = 0;
    int32 P_BrawlerHP = 0;
    int32 AI_SniperHP = 0;
    int32 AI_BrawlerHP = 0;

    // Cerca tutte le unità e copia la loro vita per mandarla allo schermo (HUD)
    for (TActorIterator<AGridTile> It(GetWorld()); It; ++It)
    {
        if (It->bHasPlayerUnit)
        {
            // Se la vita è 0 all'inizio, impostala in base al tipo
            if (It->CurrentHealth <= 0)
            {
                It->CurrentHealth = (It->UnitTypeOnTile == 0) ? 20 : 40;
            }

            if (!It->bIsEnemyUnit) // Unità del Giocatore Umano
            {
                if (It->UnitTypeOnTile == 0) P_SniperHP = It->CurrentHealth;
                else P_BrawlerHP = It->CurrentHealth;
            }
            else // Unità del Nemico (IA)
            {
                if (It->UnitTypeOnTile == 0) AI_SniperHP = It->CurrentHealth;
                else AI_BrawlerHP = It->CurrentHealth;
            }
        }
    }

    // Aggiorna fisicamente il testo sullo schermo
    GameHUD->UpdateHealthStats(P_SniperHP, P_BrawlerHP, AI_SniperHP, AI_BrawlerHP);
}

void AGridManager::HighlightAISpawnArea()
{
    // Colora di rosso le caselle della colonna 8 e successive (per mostrare dove l'IA può spawnare)
    for (TActorIterator<AGridTile> It(GetWorld()); It; ++It)
    {
        if (It->TileX >= 8)
        {
            if (It->TileMesh && It->TileMaterialRed)
            {
                It->TileMesh->SetMaterial(0, It->TileMaterialRed);
            }
        }
    }
}