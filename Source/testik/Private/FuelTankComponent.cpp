#include "FuelTankComponent.h"
<<<<<<< HEAD
=======

>>>>>>> fix/assignment-compliance
UFuelTankComponent::UFuelTankComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UFuelTankComponent::BeginPlay()
{
	Super::BeginPlay();

	CurrentFuel = FMath::IsFinite(InitialFuel)
		? FMath::Max(0.0f, InitialFuel)
		: 0.0f;
<<<<<<< HEAD
}

void UFuelTankComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
=======
>>>>>>> fix/assignment-compliance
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
