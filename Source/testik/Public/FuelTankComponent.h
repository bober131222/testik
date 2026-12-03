#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FuelTankComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FFuelChanged, float, CurrentFuel);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class TESTIK_API UFuelTankComponent : public UActorComponent
{
	GENERATED_BODY()

<<<<<<< HEAD
public:	
=======
public:
>>>>>>> fix/assignment-compliance
	UFuelTankComponent();

	UPROPERTY(BlueprintAssignable, Category = "Fuel|Events")
	FFuelChanged OnFuelChanged;
	UFUNCTION(BlueprintCallable, Category = "Fuel")
	float ConsumeFuel(float RequestedAmount);

	UFUNCTION(BlueprintPure, Category = "Fuel")
	float GetCurrentFuel() const { return CurrentFuel; }

protected:
	virtual void BeginPlay() override;

<<<<<<< HEAD
public:	
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;


=======

>>>>>>> fix/assignment-compliance
private:
	UPROPERTY(EditAnywhere, Category = "Fuel", meta = (ClampMin = "0.0"))
	float InitialFuel = 10.0f;

	UPROPERTY(VisibleInstanceOnly, Category = "Fuel")
	double CurrentFuel = 0.0;
};
