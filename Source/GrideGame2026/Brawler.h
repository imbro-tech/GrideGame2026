// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseUnit.h"
#include "Brawler.generated.h"

// Classe che rappresenta l'unità Brawler (Assaltatore)
UCLASS()
class GRIDEGAME2026_API ABrawler : public ABaseUnit
{
	GENERATED_BODY()
public:
	// Imposta i valori di partenza per il Brawler
	ABrawler();
};