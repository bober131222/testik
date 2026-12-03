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
	SetRunningState(!bOverheated && Temperature < OverheatTemperature && IsValid(FuelTank)
		&& FuelTank->GetCurrentFuel() > 0.0f
		&& FMath::IsFinite(FuelConsumptionPerSecond)
		&& FuelConsumptionPerSecond >= 0.0f);
}

void UEngineComponent::StopEngine()
{
	SetRunningState(false);
}

void UEngineComponent::SetRunningState(bool bRunning)
{
	if (bIsRunning != bRunning)
	{
		bIsRunning = bRunning;
		OnStateChanged.Broadcast(bIsRunning, bOverheated);
	}
}

void UEngineComponent::SetOverheatedState(bool bNewOverheated)
{
	const bool bMustStop = bNewOverheated && bIsRunning;
	if (bOverheated != bNewOverheated || bMustStop)
	{
		bOverheated = bNewOverheated;
		if (bMustStop)
		{
			bIsRunning = false;
		}
		OnStateChanged.Broadcast(bIsRunning, bOverheated);
	}
}

void UEngineComponent::SetLoad(float InLoad)
{
	if (FMath::IsFinite(InLoad))
	{
		const float NewLoad = FMath::Clamp(InLoad, 0.0f, 10.0f);
		if (Load != NewLoad)
		{
			Load = NewLoad;
			OnLoadChanged.Broadcast(Load);
		}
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

UEngineComponent::UEngineComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UEngineComponent::BeginPlay()
{
	Super::BeginPlay();

	MinTemperature = FMath::IsFinite(MinTemperature) ? MinTemperature : 20.0f;
	Temperature = FMath::IsFinite(InitialTemperature) ? FMath::Max(MinTemperature, InitialTemperature) : MinTemperature;
	OverheatTemperature = FMath::IsFinite(OverheatTemperature) && OverheatTemperature > MinTemperature
		? OverheatTemperature : FMath::Max(100.0f, MinTemperature + 1.0f);
	RestartTemperature = FMath::IsFinite(RestartTemperature)
		? FMath::Clamp(RestartTemperature, MinTemperature, OverheatTemperature) : MinTemperature;
	if (RestartTemperature >= OverheatTemperature)
	{
		RestartTemperature = MinTemperature;
	}
	bOverheated = Temperature >= OverheatTemperature;
	SetLoad(FMath::IsFinite(InitialLoad) ? InitialLoad : 0.0f);
}

void UEngineComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!FMath::IsFinite(DeltaTime) || DeltaTime <= 0.0f)
	{
		return;
	}

	if (!bIsRunning)
	{
		UpdateTemperature(0.0f, DeltaTime);
		return;
	}

	const float FuelConsumptionPerSecond = GetFuelConsumptionPerSecond();
	if (!IsValid(FuelTank) || FuelTank->GetCurrentFuel() <= 0.0f
		|| !FMath::IsFinite(FuelConsumptionPerSecond) || FuelConsumptionPerSecond < 0.0f)
	{
		StopEngine();
		UpdateTemperature(0.0f, DeltaTime);
		return;
	}

	const float Heating = FMath::IsFinite(MaxHeatingRate) ? FMath::Max(0.0f, MaxHeatingRate) : 10.0f;
	const float HeatingPerSecond = Heating * (Load / 10.0f);
	const double TimeToOverheat = Temperature >= OverheatTemperature ? 0.0f
		: (HeatingPerSecond > 0.0f ? (OverheatTemperature - Temperature) / HeatingPerSecond : MAX_flt);
	const bool bConsumesFuel = FuelConsumptionPerSecond > 0.0f;
	const double TimeToEmpty = bConsumesFuel
		? static_cast<double>(FuelTank->GetCurrentFuel()) / FuelConsumptionPerSecond
		: TNumericLimits<double>::Max();
	const double PlannedRunningTime = FMath::Min(static_cast<double>(DeltaTime), FMath::Min(TimeToOverheat, TimeToEmpty));
	constexpr double ThresholdTimeTolerance = 1.e-5;
<<<<<<< HEAD
	const bool bEmptiesThisFrame = TimeToEmpty <= DeltaTime + ThresholdTimeTolerance
		&& TimeToEmpty <= TimeToOverheat + ThresholdTimeTolerance;
	// ConsumeFuel still clamps to the actual stock; drain rounding residue only
	// when the calculated empty threshold belongs to this frame.
	const float RequestedFuel = bEmptiesThisFrame ? MAX_flt : FuelConsumptionPerSecond * PlannedRunningTime;
	const float ConsumedFuel = FuelTank->ConsumeFuel(RequestedFuel);
	const double RunningTime = FMath::Clamp(static_cast<double>(ConsumedFuel) / FuelConsumptionPerSecond, 0.0, PlannedRunningTime);
=======
	const bool bEmptiesThisFrame = bConsumesFuel && TimeToEmpty <= DeltaTime + ThresholdTimeTolerance
		&& TimeToEmpty <= TimeToOverheat + ThresholdTimeTolerance;
	// Drain rounding residue only when the empty threshold belongs to this frame.
	const float RequestedFuel = bEmptiesThisFrame ? MAX_flt
		: static_cast<float>(FuelConsumptionPerSecond * PlannedRunningTime);
	const float ConsumedFuel = bConsumesFuel ? FuelTank->ConsumeFuel(RequestedFuel) : 0.0f;
	const double RunningTime = bConsumesFuel
		? FMath::Clamp(static_cast<double>(ConsumedFuel) / FuelConsumptionPerSecond, 0.0, PlannedRunningTime)
		: PlannedRunningTime;
>>>>>>> fix/assignment-compliance
	// A tiny time tolerance handles float API conversions at coincident thresholds.
	if (TimeToOverheat <= DeltaTime + ThresholdTimeTolerance && TimeToOverheat <= TimeToEmpty + ThresholdTimeTolerance)
	{
		// Reach the threshold before notifying listeners about the stop.
		UpdateTemperature(RunningTime, 0.0f);
		Temperature = FMath::Max(Temperature, static_cast<double>(OverheatTemperature));
<<<<<<< HEAD
		SetOverheatedState(true);
=======
	    SetOverheatedState(true);
>>>>>>> fix/assignment-compliance
		UpdateTemperature(0.0f, DeltaTime - RunningTime);
	}
	else
	{
		UpdateTemperature(RunningTime, DeltaTime - RunningTime);
	}
	if (TimeToEmpty <= DeltaTime + ThresholdTimeTolerance || ConsumedFuel < RequestedFuel || FuelTank->GetCurrentFuel() <= 0.0f)
	{
		StopEngine();
	}
}

void UEngineComponent::UpdateTemperature(double RunningTime, double CoolingTime)
{
	const double PreviousTemperature = Temperature;
	const float Heating = FMath::IsFinite(MaxHeatingRate) ? FMath::Max(0.0f, MaxHeatingRate) : 10.0f;
	const float Cooling = FMath::IsFinite(CoolingRate) ? FMath::Max(0.0f, CoolingRate) : 5.0f;
	Temperature = FMath::Max(static_cast<double>(MinTemperature),
		Temperature + Heating * (Load / 10.0f) * RunningTime - Cooling * CoolingTime);
	if (bOverheated && Temperature <= RestartTemperature)
	{
		SetOverheatedState(false);
	}
	if (Temperature != PreviousTemperature)
	{
		OnTemperatureChanged.Broadcast(Temperature);
	}
}
