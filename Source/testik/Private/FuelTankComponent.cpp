// Fill out your copyright notice in the Description page of Project Settings.


#include "FuelTankComponent.h"

// Sets default values for this component's properties
UFuelTankComponent::UFuelTankComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = false;

	// ...
}


// Called when the game starts
void UFuelTankComponent::BeginPlay()
{
	Super::BeginPlay();

	CurrentFuel = FMath::IsFinite(InitialFuel)
		? FMath::Max(0.0f, InitialFuel)
		: 0.0f;
	
}


// Called every frame
void UFuelTankComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

float UFuelTankComponent::ConsumeFuel(float RequestedAmount)
{
	if (!FMath::IsFinite(RequestedAmount) || RequestedAmount <= 0.0f)
	{
		return 0.0f;
	}

	const double ConsumedAmount = FMath::Min(static_cast<double>(RequestedAmount), CurrentFuel);
	CurrentFuel = FMath::Max(0.0, CurrentFuel - ConsumedAmount);
	if (ConsumedAmount > 0.0f)
	{
		OnFuelChanged.Broadcast(CurrentFuel);
	}

	return ConsumedAmount;
}
