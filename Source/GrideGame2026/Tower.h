// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Tower.generated.h"

UCLASS()
class GRIDEGAME2026_API ATower : public AActor
{
    GENERATED_BODY()

public:
    // Imposta i valori di partenza per questa torre
    ATower();

    // Il corpo 3D della torre che si vede nel gioco
    UPROPERTY(VisibleAnywhere)
    class UStaticMeshComponent* TowerMesh;

    // Cambia il colore della torre in base a chi la controlla (neutrale, giocatore o nemico)
    void ChangeColor(int32 State);
};