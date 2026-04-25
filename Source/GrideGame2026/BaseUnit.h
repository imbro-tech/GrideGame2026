// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BaseUnit.generated.h"

UCLASS()
class GRIDEGAME2026_API ABaseUnit : public AActor
{
	GENERATED_BODY()

public:
	// Imposta i valori di partenza per questa unità
	ABaseUnit();

protected:
	// Statistiche principali dell'unità
	UPROPERTY(EditAnywhere)
	int32 Health;
	UPROPERTY(EditAnywhere)
	int32 MovementRange; // Quante caselle può muoversi
	UPROPERTY(EditAnywhere)
	int32 MaxDamage;
	UPROPERTY(EditAnywhere)
	int32 MinDamage;
	UPROPERTY(EditAnywhere)
	int32 AttackRange;   // Distanza massima per poter attaccare
	bool bIsRanged;

	// Viene chiamata quando inizia il gioco o quando l'unità viene creata
	virtual void BeginPlay() override;

public:
	// Viene chiamata di continuo, ad ogni singolo fotogramma
	virtual void Tick(float DeltaTime) override;

	// Azioni dell'unità
	virtual void PerformAttack();
	virtual void MoveToPosition();

	// Il corpo 3D dell'unità che si vede nel gioco
	UPROPERTY(VisibleAnywhere)
	class UStaticMeshComponent* UnitMesh;

	// Colori per distinguere i giocatori
	class UMaterial* PlayerMaterial;
	class UMaterial* AIMaterial;

	// Assegna il colore giusto (umano o nemico)
	void AssignTeam(bool bIsAI);
};