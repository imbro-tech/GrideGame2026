#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "GameHUDWidget.generated.h"

UCLASS()
class GRIDEGAME2026_API UGameHUDWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // Aggiorna il testo per mostrare di chi è il turno (Giocatore o AI)
    UFUNCTION(BlueprintCallable, Category = "UI")
    void UpdateTurn(bool bIsPlayerTurn);

    // Aggiunge un nuovo messaggio alla lista delle azioni di battaglia
    UFUNCTION(BlueprintCallable, Category = "UI")
    void AddLogMessage(const FString& Message);

    // Aggiorna il punteggio delle torri controllate sullo schermo
    UFUNCTION(BlueprintCallable, Category = "UI")
    void UpdateStats(int32 PlayerTowers, int32 AITowers);

    // Aggiorna la vita delle unità sullo schermo (questo evento viene gestito visivamente nei Blueprint)
    UFUNCTION(BlueprintImplementableEvent, Category = "UI")
    void UpdateHealthStats(int32 PlayerSniperHP, int32 PlayerBrawlerHP, int32 AISniperHP, int32 AIBrawlerHP);

    // Cancella tutti i messaggi scritti nello schermo
    UFUNCTION(BlueprintCallable, Category = "HUD")
    void ClearLog();

protected:
    // Queste sono le caselle di testo collegate direttamente alla grafica dell'interfaccia
    UPROPERTY(meta = (BindWidget))
    class UTextBlock* TurnText;

    UPROPERTY(meta = (BindWidget))
    class UTextBlock* LogText;

    UPROPERTY(meta = (BindWidget))
    class UTextBlock* StatsText;

private:
    // Una lista che serve a ricordare tutti i vecchi messaggi prima di stamparli
    TArray<FString> LogMessages;
};