// Fill out your copyright notice in the Description page of Project Settings.
#include "GameHUDWidget.h"
#include "Components/TextBlock.h"

void UGameHUDWidget::UpdateTurn(bool bIsPlayerTurn)
{
    if (TurnText != nullptr)
    {
        FString TurnString = bIsPlayerTurn ? TEXT("TURN: HUMAN PLAYER") : TEXT("TURN: AI");
        TurnText->SetText(FText::FromString(TurnString));
    }
}

void UGameHUDWidget::AddLogMessage(const FString& Message)
{
    // Aggiunge un nuovo messaggio alla lista
    LogMessages.Add(Message);

    // Rimuove il messaggio più vecchio se ce ne sono più di 8 (così lo schermo non si riempie troppo)
    if (LogMessages.Num() > 8)
    {
        LogMessages.RemoveAt(0);
    }

    // Crea il testo finale andando a capo per ogni messaggio
    FString FinalText = TEXT("--- BATTLE LOG ---\n");
    for (const FString& Log : LogMessages)
    {
        FinalText += Log + TEXT("\n");
    }

    // Aggiorna il testo che si vede sullo schermo
    if (LogText)
    {
        LogText->SetText(FText::FromString(FinalText));
    }
}

void UGameHUDWidget::UpdateStats(int32 PlayerTowers, int32 AITowers)
{
    if (StatsText)
    {
        // Crea la scritta con il punteggio delle torri controllate
        FString StatsString = FString::Printf(TEXT("TOWERS CONTROLLED\nPlayer: %d\nAI: %d"), PlayerTowers, AITowers);
        StatsText->SetText(FText::FromString(StatsString));
    }
}

void UGameHUDWidget::ClearLog()
{
    // 1. Svuota la lista interna dei messaggi
    LogMessages.Empty();

    // 2. Cancella il testo visibile sullo schermo
    if (LogText)
    {
        LogText->SetText(FText::GetEmpty());
    }
}