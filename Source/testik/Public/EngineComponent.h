// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EngineComponent.generated.h"
class UFuelTankComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FEngineStateChanged, bool, bRunning, bool, bOverheated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEngineValueChanged, float, Value);


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class TESTIK_API UEngineComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UEngineComponent();

	UPROPERTY(BlueprintAssignable, Category = "Engine|Events")
	FEngineStateChanged OnStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Engine|Events")
	FEngineValueChanged OnLoadChanged;

	UPROPERTY(BlueprintAssignable, Category = "Engine|Events")
	FEngineValueChanged OnTemperatureChanged;

	UFUNCTION(BlueprintPure, Category = "Engine")
	bool IsRunning() const { return bIsRunning; }

	UFUNCTION(BlueprintCallable, Category = "Engine")
	void SetFuelTank(UFuelTankComponent* InFuelTank);

	UFUNCTION(BlueprintCallable, Category = "Engine")
	void StartEngine();

	UFUNCTION(BlueprintCallable, Category = "Engine")
	void StopEngine();

	UFUNCTION(BlueprintCallable, Category = "Engine")
	void SetLoad(float InLoad);

	UFUNCTION(BlueprintPure, Category = "Engine")
	float GetLoad() const { return Load; }

	UFUNCTION(BlueprintPure, Category = "Engine")
	float GetFuelConsumptionPerSecond() const;

	UFUNCTION(BlueprintPure, Category = "Engine")
	float GetTemperature() const { return Temperature; }

	UFUNCTION(BlueprintPure, Category = "Engine")
	bool IsOverheated() const { return bOverheated; }

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void SetRunningState(bool bRunning);
	void SetOverheatedState(bool bNewOverheated);
	void UpdateTemperature(double RunningTime, double CoolingTime);

	UPROPERTY(EditAnywhere, Category = "Engine|Temperature")
	float OverheatTemperature = 100.0f;

	UPROPERTY(EditAnywhere, Category = "Engine|Temperature")
	float RestartTemperature = 80.0f;

	UPROPERTY(VisibleInstanceOnly, Category = "Engine|Temperature")
	bool bOverheated = false;

	UPROPERTY(EditAnywhere, Category = "Engine|Temperature", meta = (ClampMin = "20.0"))
	float InitialTemperature = 20.0f;

	UPROPERTY(EditAnywhere, Category = "Engine|Temperature", meta = (ClampMin = "20.0"))
	float MinTemperature = 20.0f;

	UPROPERTY(EditAnywhere, Category = "Engine|Temperature", meta = (ClampMin = "0.0"))
	float MaxHeatingRate = 10.0f;

	UPROPERTY(EditAnywhere, Category = "Engine|Temperature", meta = (ClampMin = "0.0"))
	float CoolingRate = 5.0f;

	UPROPERTY(VisibleInstanceOnly, Category = "Engine|Temperature")
	double Temperature = 20.0;

	UPROPERTY(EditAnywhere, Category = "Engine", meta = (ClampMin = "0.0", ClampMax = "10.0", UIMin = "0.0", UIMax = "10.0"))
	float InitialLoad = 0.0f;

	UPROPERTY(VisibleInstanceOnly, Category = "Engine", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float Load = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Engine", meta = (ClampMin = "0.0", ToolTip = "Fuel consumption in liters per second at zero load."))
	float MinFuelConsumptionPerSecond = 0.2f;

	UPROPERTY(EditAnywhere, Category = "Engine", meta = (ClampMin = "0.0", ToolTip = "Fuel consumption in liters per second at maximum load."))
	float MaxFuelConsumptionPerSecond = 1.0f;

	UPROPERTY(VisibleInstanceOnly, Category = "Engine")
	bool bIsRunning = false;

	UPROPERTY()
	TObjectPtr<UFuelTankComponent> FuelTank = nullptr;
};
