#include "VerifyAssignment.h"
#include <limits>
#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "EngineComponent.h"
#include "FuelTankComponent.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "UObject/UnrealType.h"

namespace {
int Errors=0;
void Check(bool Good,const FString& What) { if(Good) { UE_LOG(LogTemp,Display,TEXT("PASS %s"),*What); } else {++Errors; UE_LOG(LogTemp,Error,TEXT("FAIL %s"),*What);} }
void Near(float Actual,float Expected,const FString& What,float Tolerance=.003f) { Check(FMath::IsNearlyEqual(Actual,Expected,Tolerance),FString::Printf(TEXT("%s actual=%.6f expected=%.6f"),*What,Actual,Expected)); }
void Config(UObject* O,FName Name,float V) { FindFProperty<FFloatProperty>(O->GetClass(),Name)->SetPropertyValue_InContainer(O,V); }
struct Rig {
 UWorld* World; AActor* A; AActor* B; UEngineComponent* EA; UEngineComponent* EB; UFuelTankComponent* TA; UFuelTankComponent* TB; UUserWidget* UI;
 Rig(float Fuel=10,bool Missing=false,float InitialTemp=20,float MinTemp=20,float MinRate=.2f,float MaxRate=1) {
  World=UWorld::CreateWorld(EWorldType::Game,false); GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World); World->InitializeActorsForPlay(FURL());
  UClass* Vehicle=LoadClass<AActor>(nullptr,TEXT("/Game/BP_Vehicle.BP_Vehicle_C"));
  A=World->SpawnActor<AActor>(Vehicle); B=World->SpawnActor<AActor>(Vehicle); A->Tags.Add(TEXT("Vehicle_A")); B->Tags.Add(TEXT("Vehicle_B"));
  EA=A->FindComponentByClass<UEngineComponent>(); EB=B->FindComponentByClass<UEngineComponent>(); TA=A->FindComponentByClass<UFuelTankComponent>(); TB=B->FindComponentByClass<UFuelTankComponent>();
  Config(TA,TEXT("InitialFuel"),Fuel); if(Missing){TA->DestroyComponent();TA=nullptr;}
  Config(EA,TEXT("InitialTemperature"),InitialTemp);
  Config(EA,TEXT("MinTemperature"),MinTemp);
  Config(EA,TEXT("MinFuelConsumptionPerSecond"),MinRate);
  Config(EA,TEXT("MaxFuelConsumptionPerSecond"),MaxRate);
  A->DispatchBeginPlay(); B->DispatchBeginPlay();
  UClass* Dashboard=LoadClass<UUserWidget>(nullptr,TEXT("/Game/WBP_EngineDashboard.WBP_EngineDashboard_C")); UI=NewObject<UUserWidget>(World,Dashboard); UI->Initialize(); Call(TEXT("Construct"));
 }
 ~Rig(){Call(TEXT("Destruct")); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);}
 void Call(FName Name) { UFunction* F=UI->FindFunction(Name); check(F); UI->ProcessEvent(F,nullptr); }
 void Click(FName Name) { CastChecked<UButton>(UI->WidgetTree->FindWidget(Name))->OnClicked.Broadcast(); }
 void Load(float Percent){ CastChecked<USlider>(UI->WidgetTree->FindWidget(TEXT("LoadSlider")))->OnValueChanged.Broadcast(Percent); }
 FString Text(FName Name){return CastChecked<UTextBlock>(UI->WidgetTree->FindWidget(Name))->GetText().ToString();}
 UEngineComponent* Selected(){return Cast<UEngineComponent>(FindFProperty<FObjectPropertyBase>(UI->GetClass(),TEXT("SelectedEngine"))->GetObjectPropertyValue_InContainer(UI));}
 void Step(float Seconds,float Dt=1.f/60.f){int N=FMath::RoundToInt(Seconds/Dt); for(int I=0;I<N;++I){EA->TickComponent(Dt,LEVELTICK_All,nullptr);EB->TickComponent(Dt,LEVELTICK_All,nullptr);}}
};
}
int32 VerifyAssignment(){
 Errors=0;
 {Rig R(10,false,15,10); Near(R.EA->GetTemperature(),15,TEXT("custom initial temperature below 20")); R.Step(3); Near(R.EA->GetTemperature(),10,TEXT("cooling stops at custom minimum")); Near(R.EB->GetTemperature(),20,TEXT("custom minimum does not affect B"));}
 {Rig R(10,false,-5,-10); Near(R.EA->GetTemperature(),-5,TEXT("negative initial Celsius temperature accepted")); R.Step(3); Near(R.EA->GetTemperature(),-10,TEXT("negative minimum Celsius temperature accepted"));}
 {Rig R(10,false,5,10); Near(R.EA->GetTemperature(),10,TEXT("initial temperature clamped to configured minimum"));}
 {Rig R(10,false,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::quiet_NaN()); Near(R.EA->GetTemperature(),20,TEXT("invalid temperatures fall back to default"));}
 {Rig R; R.Step(3); Check(!R.EA->IsRunning()&&!R.EB->IsRunning(),TEXT("1 both off")); Near(R.TA->GetCurrentFuel(),10,TEXT("1 A fuel")); Near(R.TB->GetCurrentFuel(),10,TEXT("1 B fuel")); Near(R.EA->GetTemperature(),20,TEXT("1 A temperature")); Near(R.EB->GetTemperature(),20,TEXT("1 B temperature")); Check(R.Selected()==R.EA,TEXT("1 construct selects A"));}
 {Rig R; R.Load(50); R.Click(TEXT("StartButton")); R.Step(3); Near(R.TA->GetCurrentFuel(),8.2f,TEXT("2 fuel")); Near(R.EA->GetTemperature(),35,TEXT("2 heat")); R.Click(TEXT("StopButton")); R.Step(3); Near(R.TA->GetCurrentFuel(),8.2f,TEXT("2 stopped fuel")); Near(R.EA->GetTemperature(),20,TEXT("2 cooled"));}
 {Rig R; R.Load(100); R.Click(TEXT("StartButton")); R.Step(8); Check(!R.EA->IsRunning()&&R.EA->IsOverheated(),TEXT("3 overheat stops")); Near(R.TA->GetCurrentFuel(),2,TEXT("3 fuel")); R.Click(TEXT("StartButton")); Check(!R.EA->IsRunning(),TEXT("3 immediate restart blocked")); R.Step(4.02f); R.Click(TEXT("StartButton")); Check(R.EA->IsRunning(),TEXT("3 cooled restart"));}
 {Rig R(1); R.Click(TEXT("StartButton")); R.Step(5.02f); Near(R.TA->GetCurrentFuel(),0,TEXT("4 depleted")); Check(!R.EA->IsRunning(),TEXT("4 stopped")); R.Click(TEXT("StartButton")); Check(!R.EA->IsRunning(),TEXT("4 restart blocked"));}
 {Rig R(8); R.Load(100); R.Click(TEXT("StartButton")); R.Step(8); Check(!R.EA->IsRunning()&&R.EA->IsOverheated(),TEXT("5 simultaneous stop and hot")); Near(R.TA->GetCurrentFuel(),0,TEXT("5 fuel zero")); Check(R.Text(TEXT("WarningText")).Contains(TEXT("No fuel"))&&R.Text(TEXT("WarningText")).Contains(TEXT("Overheated")),TEXT("5 both UI warnings"));}
 {Rig R; R.Click(TEXT("StartButton")); R.Step(1); Near(R.TA->GetCurrentFuel(),9.8f,TEXT("6 zero load consumption")); R.Load(100); R.Step(1); Near(R.TA->GetCurrentFuel(),8.8f,TEXT("6 full load consumption")); Near(R.EA->GetTemperature(),30,TEXT("6 full load heating")); Check(R.Text(TEXT("LoadText")).Contains(TEXT("100")),TEXT("6 percent UI"));}
 {Rig R; R.Load(50); R.Click(TEXT("StartButton")); R.Click(TEXT("SelectBButton")); R.Step(3); Check(R.Selected()==R.EB&&!R.EB->IsRunning(),TEXT("7 B selected and off")); Near(R.TB->GetCurrentFuel(),10,TEXT("7 B unchanged")); R.Click(TEXT("SelectAButton")); Near(R.TA->GetCurrentFuel(),8.2f,TEXT("7 A continues")); Check(R.Selected()==R.EA&&R.Text(TEXT("StateText")).Contains(TEXT("running")),TEXT("7 snapshot on return"));}
 {Rig R; R.Load(30); R.Click(TEXT("StartButton")); R.Click(TEXT("SelectBButton")); R.Load(40); R.Click(TEXT("StartButton")); for(int I=0;I<5;++I){R.Click(TEXT("SelectAButton")); R.Click(TEXT("SelectBButton"));} R.Step(1); R.Click(TEXT("StopButton")); Check(R.EA->IsRunning()&&!R.EB->IsRunning(),TEXT("8 stop only B")); Check(!R.EA->OnStateChanged.IsBound()&&R.EB->OnStateChanged.GetAllObjects().Num()==1,TEXT("8 exactly one selected state subscription")); Check(!R.EA->OnLoadChanged.IsBound() && !R.EA->OnTemperatureChanged.IsBound() && !R.TA->OnFuelChanged.IsBound(),TEXT("8 old component subscriptions removed")); Check(R.EB->OnLoadChanged.GetAllObjects().Num()==1 && R.EB->OnTemperatureChanged.GetAllObjects().Num()==1 && R.TB->OnFuelChanged.GetAllObjects().Num()==1,TEXT("8 selected component subscriptions present")); float BF=R.TB->GetCurrentFuel(); const FString BFuelText=R.Text(TEXT("FuelText")); R.Step(1); Near(R.TB->GetCurrentFuel(),BF,TEXT("8 B fuel remains")); Check(R.Text(TEXT("FuelText"))==BFuelText,TEXT("8 A updates do not alter B dashboard")); Check(R.TA->GetCurrentFuel()<9.2f,TEXT("8 A keeps burning"));}
 {Rig R(10,true); R.Click(TEXT("SelectBButton")); R.Click(TEXT("StartButton")); R.Click(TEXT("SelectAButton")); R.Click(TEXT("StartButton")); R.Step(1); Check(!R.EA->IsRunning()&&R.EB->IsRunning(),TEXT("9 missing tank safe and independent")); Check(R.Text(TEXT("WarningText")).Contains(TEXT("No fuel tank")),TEXT("9 missing tank UI"));}
 for(float Dt : {1.f/30.f,1.f/144.f,1.f,3.f}) {
  Rig R(8); R.Load(100); R.Click(TEXT("StartButton")); double Left=8; while(Left>1.e-8){float Step=static_cast<float>(FMath::Min(Left,static_cast<double>(Dt))); R.EA->TickComponent(Step,LEVELTICK_All,nullptr); Left-=Step;}
  Check(!R.EA->IsRunning()&&R.EA->IsOverheated(),FString::Printf(TEXT("frame independence dt=%.7f simultaneous flags"),Dt)); Near(R.TA->GetCurrentFuel(),0,TEXT("frame independence empty")); Near(R.EA->GetTemperature(),100,TEXT("frame independence threshold"));
 }
 {Rig R; R.EA->StartEngine(); R.EA->StartEngine(); R.EA->StopEngine(); R.EA->StopEngine(); R.EA->StartEngine(); Check(R.EA->IsRunning(),TEXT("repeated start stop remains usable")); Near(R.TA->ConsumeFuel(-1),0,TEXT("negative fuel request rejected")); Near(R.TA->ConsumeFuel(std::numeric_limits<float>::quiet_NaN()),0,TEXT("NaN fuel request rejected")); Near(R.TA->GetCurrentFuel(),10,TEXT("invalid requests leave stock")); R.EA->SetLoad(100); Near(R.EA->GetLoad(),10,TEXT("load upper clamp")); R.EA->SetLoad(-2); Near(R.EA->GetLoad(),0,TEXT("load lower clamp")); }
 // Regression: configured temperatures below the default are respected.
 {
  Rig R(10, false, 15, 10);
  Near(R.EA->GetTemperature(), 15, TEXT("custom initial temperature"));
  R.Step(2);
  Near(R.EA->GetTemperature(), 10, TEXT("custom minimum temperature"));
  R.Load(50);
  R.Click(TEXT("StartButton"));
  R.Step(2);
  Near(R.EA->GetTemperature(), 20, TEXT("heating from custom minimum"));
  R.Click(TEXT("StopButton"));
  R.Step(3);
  Near(R.EA->GetTemperature(), 10, TEXT("cooling to custom minimum"));
 }
 // Regression: zero consumption is valid; changing load resumes consumption.
 {
  Rig R(10, false, 20, 20, 0, 1);
  R.Click(TEXT("StartButton"));
  R.Step(3);
  Check(R.EA->IsRunning(), TEXT("zero consumption stays running"));
  Near(R.TA->GetCurrentFuel(), 10, TEXT("zero consumption keeps fuel"));
  R.Load(50);
  R.Step(2);
  Near(R.TA->GetCurrentFuel(), 9, TEXT("consumption resumes with load"));
  Near(R.EA->GetTemperature(), 30, TEXT("heating after zero consumption"));
 }
 {
  Rig R(10, false, 20, 20, 0, 0);
  R.Load(100);
  R.Click(TEXT("StartButton"));
  R.Step(8);
  Check(!R.EA->IsRunning() && R.EA->IsOverheated(), TEXT("zero consumption still overheats"));
  Near(R.TA->GetCurrentFuel(), 10, TEXT("zero consumption overheat keeps fuel"));
 }
 {
  Rig R(0, false, 20, 20, 0, 0);
  R.Click(TEXT("StartButton"));
  Check(!R.EA->IsRunning(), TEXT("empty tank blocks zero consumption start"));
 }
 UE_LOG(LogTemp,Display,TEXT("ASSIGNMENT_VERIFICATION_FINISHED errors=%d (real components + compiled Blueprint events, deterministic ticks; visual PIE separate)"),Errors); return Errors?1:0;
}
