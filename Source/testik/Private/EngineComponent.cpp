// Fill out your copyright notice in the Description page of Project Settings.


#include "EngineComponent.h"
#include "FuelTankComponent.h"

void UEngineComponent::SetFuelTank(UFuelTankComponent* InFuelTank)
{
	FuelTank = InFuelTank;
	if (!IsValid(FuelTank) || FuelTank->GetCurrentFuel() <= 0.0f)
	{
		StopEngine();
	}
}

void UEngineComponent::StartEngine()
{
	const float FuelConsumptionPerSecond = GetFuelConsumptionPerSecond();
	bIsRunning = IsValid(FuelTank)
		&& FuelTank->GetCurrentFuel() > 0.0f
		&& FMath::IsFinite(FuelConsumptionPerSecond)
		&& FuelConsumptionPerSecond > 0.0f;
}

void UEngineComponent::StopEngine()
{
	bIsRunning = false;
}

void UEngineComponent::SetLoad(float InLoad)
{
	if (FMath::IsFinite(InLoad))
	{
		Load = FMath::Clamp(InLoad, 0.0f, 10.0f);
	}
}

float UEngineComponent::GetFuelConsumptionPerSecond() const
{
	const float MinRate = FMath::IsFinite(MinFuelConsumptionPerSecond)
		? FMath::Max(0.0f, MinFuelConsumptionPerSecond) : 0.2f;
	const float MaxRate = FMath::IsFinite(MaxFuelConsumptionPerSecond)
		? FMath::Max(MinRate, MaxFuelConsumptionPerSecond) : FMath::Max(MinRate, 1.0f);
	return FMath::Lerp(MinRate, MaxRate, Load / 10.0f);
}

// Sets default values for this component's properties
UEngineComponent::UEngineComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UEngineComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}


// Called every frame
void UEngineComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bIsRunning)
	{
		return;
	}

	const float FuelConsumptionPerSecond = GetFuelConsumptionPerSecond();
	if (!IsValid(FuelTank) || !FMath::IsFinite(FuelConsumptionPerSecond) || FuelConsumptionPerSecond <= 0.0f)
	{
		bIsRunning = false;
		return;
	}

	if (!FMath::IsFinite(DeltaTime) || DeltaTime <= 0.0f)
	{
		return;
	}

	const float RequestedFuel = FuelConsumptionPerSecond * DeltaTime;
	const float ConsumedFuel = FuelTank->ConsumeFuel(RequestedFuel);
	if (ConsumedFuel < RequestedFuel || FuelTank->GetCurrentFuel() <= 0.0f)
	{
		StopEngine();
	}
}

