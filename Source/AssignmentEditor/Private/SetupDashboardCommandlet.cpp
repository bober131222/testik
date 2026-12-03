#include "SetupDashboardCommandlet.h"
#include "VerifyAssignment.h"
#include "EngineComponent.h"
#include "FuelTankComponent.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "EdGraph/EdGraph.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Level.h"
#include "Engine/LevelScriptBlueprint.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/KismetStringLibrary.h"
#include "Kismet/KismetTextLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "KismetCompiler.h"
#include "K2Node_AddDelegate.h"
#include "K2Node_RemoveDelegate.h"
#include "K2Node_CreateDelegate.h"
#include "K2Node_CallFunction.h"
#include "K2Node_CustomEvent.h"
#include "K2Node_Event.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_VariableGet.h"
#include "K2Node_VariableSet.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_GetArrayItem.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"
#include "WidgetBlueprint.h"

namespace
{
bool Failed = false;
const UEdGraphSchema_K2* Schema() { return GetDefault<UEdGraphSchema_K2>(); }
UEdGraphPin* Pin(UEdGraphNode* N, FName Name)
{
    UEdGraphPin* P = N ? N->FindPin(Name) : nullptr;
    if (!P) { UE_LOG(LogTemp, Error, TEXT("Missing pin %s on %s"), *Name.ToString(), *GetNameSafe(N)); Failed = true; }
    return P;
}
void Link(UEdGraphPin* A, UEdGraphPin* B)
{
    if (!A || !B || !Schema()->TryCreateConnection(A, B))
    { UE_LOG(LogTemp, Error, TEXT("Cannot link %s.%s -> %s.%s"), A ? *A->GetOwningNode()->GetName() : TEXT("null"), A ? *A->PinName.ToString() : TEXT("null"), B ? *B->GetOwningNode()->GetName() : TEXT("null"), B ? *B->PinName.ToString() : TEXT("null")); Failed = true; }
}
void Value(UEdGraphPin* P, const FString& S) { if (P) Schema()->TrySetDefaultValue(*P, S); }
template<class T> T* NewNode(UEdGraph* G, int X, int Y)
{
    T* N = NewObject<T>(G); G->AddNode(N, false, false); N->CreateNewGuid(); N->NodePosX=X; N->NodePosY=Y; return N;
}
struct Graph
{
    UBlueprint* BP; UEdGraph* G; int X=0, Y=0;
    Graph(UBlueprint* InBP, UEdGraph* InG) : BP(InBP), G(InG) {}
    UK2Node_CallFunction* Call(UClass* C, FName Name)
    {
        auto* N=NewNode<UK2Node_CallFunction>(G, X, Y); X+=280;
        UFunction* F=C ? C->FindFunctionByName(Name) : nullptr;
        if (!F) { UE_LOG(LogTemp, Error, TEXT("Missing function %s.%s"), *GetNameSafe(C), *Name.ToString()); Failed=true; return N; }
        N->SetFromFunction(F); N->AllocateDefaultPins(); return N;
    }
    UK2Node_CallFunction* Self(FName Name) { return Call(BP->SkeletonGeneratedClass, Name); }
    UEdGraphPin* Get(FName Name)
    {
        auto* N=NewNode<UK2Node_VariableGet>(G,X,Y+220); N->VariableReference.SetSelfMember(Name); N->AllocateDefaultPins(); return Pin(N,Name);
    }
    UK2Node_VariableSet* Set(FName Name, UEdGraphPin* Data)
    {
        auto* N=NewNode<UK2Node_VariableSet>(G,X,Y); X+=260; N->VariableReference.SetSelfMember(Name); N->AllocateDefaultPins(); Link(Data,Pin(N,Name)); return N;
    }
    UEdGraphPin* Pure(UClass* C,FName Method, UEdGraphPin* Target=nullptr)
    {
        auto* N=Call(C,Method); if(Target) Link(Target,Pin(N,UEdGraphSchema_K2::PN_Self)); return Pin(N,UEdGraphSchema_K2::PN_ReturnValue);
    }
    UEdGraphPin* Valid(UEdGraphPin* Object)
    {
        auto* N=Call(UKismetSystemLibrary::StaticClass(),TEXT("IsValid")); Link(Object,Pin(N,TEXT("Object"))); return Pin(N,UEdGraphSchema_K2::PN_ReturnValue);
    }
    UK2Node_IfThenElse* Branch(UEdGraphPin* Exec, UEdGraphPin* Bool)
    {
        auto* N=NewNode<UK2Node_IfThenElse>(G,X,Y); X+=260; N->AllocateDefaultPins(); Link(Exec,N->GetExecPin()); Link(Bool,N->GetConditionPin()); return N;
    }
    UEdGraphPin* Next(UEdGraphPin* Exec, UK2Node* Node)
    { Link(Exec,Pin(Node,UEdGraphSchema_K2::PN_Execute)); return Pin(Node,UEdGraphSchema_K2::PN_Then); }
    UEdGraphPin* Text(UEdGraphPin* Exec,FName Widget,UEdGraphPin* String)
    {
        auto* Convert=Call(UKismetTextLibrary::StaticClass(),TEXT("Conv_StringToText")); Link(String,Pin(Convert,TEXT("InString")));
        auto* SetText=Call(UTextBlock::StaticClass(),TEXT("SetText")); Link(Get(Widget),Pin(SetText,UEdGraphSchema_K2::PN_Self)); Link(Pin(Convert,UEdGraphSchema_K2::PN_ReturnValue),Pin(SetText,TEXT("InText"))); return Next(Exec,SetText);
    }
    UEdGraphPin* LiteralText(UEdGraphPin* Exec,FName Widget,const FString& TextValue)
    {
        auto* N=Call(UTextBlock::StaticClass(),TEXT("SetText")); Link(Get(Widget),Pin(N,UEdGraphSchema_K2::PN_Self));
        if(auto* P=Pin(N,TEXT("InText"))) Schema()->TrySetDefaultText(*P,FText::FromString(TextValue)); return Next(Exec,N);
    }
    UEdGraphPin* NumberText(UEdGraphPin* Exec,FName Widget,UEdGraphPin* Number,const FString& Prefix,const FString& Suffix)
    {
        auto* Format=Call(UKismetTextLibrary::StaticClass(),TEXT("Conv_DoubleToText")); Link(Number,Pin(Format,TEXT("Value"))); Value(Pin(Format,TEXT("MinimumFractionalDigits")),TEXT("1")); Value(Pin(Format,TEXT("MaximumFractionalDigits")),TEXT("2")); Value(Pin(Format,TEXT("bUseGrouping")),TEXT("false"));
        auto* String=Call(UKismetTextLibrary::StaticClass(),TEXT("Conv_TextToString")); Link(Pin(Format,UEdGraphSchema_K2::PN_ReturnValue),Pin(String,TEXT("InText")));
        auto* Left=Call(UKismetStringLibrary::StaticClass(),TEXT("Concat_StrStr")); Value(Pin(Left,TEXT("A")),Prefix); Link(Pin(String,UEdGraphSchema_K2::PN_ReturnValue),Pin(Left,TEXT("B")));
        auto* Right=Call(UKismetStringLibrary::StaticClass(),TEXT("Concat_StrStr")); Link(Pin(Left,UEdGraphSchema_K2::PN_ReturnValue),Pin(Right,TEXT("A"))); Value(Pin(Right,TEXT("B")),Suffix); return Text(Exec,Widget,Pin(Right,UEdGraphSchema_K2::PN_ReturnValue));
    }
    UEdGraphPin* Select(UEdGraphPin* Bool,const FString& Yes,const FString& No)
    {
        auto* N=Call(UKismetMathLibrary::StaticClass(),TEXT("SelectString")); Link(Bool,Pin(N,TEXT("bPickA"))); Value(Pin(N,TEXT("A")),Yes); Value(Pin(N,TEXT("B")),No); return Pin(N,UEdGraphSchema_K2::PN_ReturnValue);
    }
    UEdGraphPin* Math(FName Method,UEdGraphPin* A,const FString& B)
    {
        auto* N=Call(UKismetMathLibrary::StaticClass(),Method); Link(A,Pin(N,TEXT("A"))); Value(Pin(N,TEXT("B")),B); return Pin(N,UEdGraphSchema_K2::PN_ReturnValue);
    }
    UEdGraphPin* Enabled(UEdGraphPin* Exec,FName Widget,bool Enable)
    {
        auto* N=Call(UWidget::StaticClass(),TEXT("SetIsEnabled")); Link(Get(Widget),Pin(N,UEdGraphSchema_K2::PN_Self)); Value(Pin(N,TEXT("bInIsEnabled")),Enable?TEXT("true"):TEXT("false")); return Next(Exec,N);
    }
    UEdGraphPin* Delegate(UEdGraphPin* Exec,UClass* Owner,FName Property,FName Handler,UEdGraphPin* Target,bool Remove=false)
    {
        UK2Node_BaseMCDelegate* N=Remove ? static_cast<UK2Node_BaseMCDelegate*>(NewNode<UK2Node_RemoveDelegate>(G,X,Y)) : static_cast<UK2Node_BaseMCDelegate*>(NewNode<UK2Node_AddDelegate>(G,X,Y)); X+=280;
        auto* P=FindFProperty<FMulticastDelegateProperty>(Owner,Property);
        if(!P){Failed=true; UE_LOG(LogTemp,Error,TEXT("Missing delegate %s"),*Property.ToString()); return Exec;}
        N->SetFromProperty(P,false,Owner); N->AllocateDefaultPins(); Link(Target,Pin(N,UEdGraphSchema_K2::PN_Self));
        auto* D=NewNode<UK2Node_CreateDelegate>(G,X,Y+220); D->AllocateDefaultPins(); D->SetFunction(Handler); Link(D->GetDelegateOutPin(),N->GetDelegatePin());
        return Next(Exec,N);
    }
};
UEdGraph* Function(UBlueprint* BP,FName Name,FName Parameter=NAME_None,FName Category=NAME_None)
{
    UEdGraph* G=FBlueprintEditorUtils::CreateNewGraph(BP,Name,UEdGraph::StaticClass(),UEdGraphSchema_K2::StaticClass());
    FBlueprintEditorUtils::AddFunctionGraph<UFunction>(BP,G,true,nullptr);
    if(!Parameter.IsNone()) for(UEdGraphNode* N:G->Nodes) if(auto* E=Cast<UK2Node_FunctionEntry>(N))
    { FEdGraphPinType T; T.PinCategory=Category; E->CreateUserDefinedPin(Parameter,T,EGPD_Output); }
    return G;
}
UK2Node_FunctionEntry* Entry(UEdGraph* G) { for(UEdGraphNode* N:G->Nodes) if(auto* E=Cast<UK2Node_FunctionEntry>(N)) return E; return nullptr; }
UK2Node_CustomEvent* Handler(UBlueprint* BP,UEdGraph* G,UClass* Owner,FName Property,const FString& Name,int Y)
{
    auto* P=FindFProperty<FMulticastDelegateProperty>(Owner,Property); if(!P){ Failed=true; return nullptr; }
    return UK2Node_CustomEvent::CreateFromFunction(FVector2D(0,Y),G,Name,P->SignatureFunction,false);
}
UK2Node_Event* Override(UEdGraph* G,UClass* C,FName Name,int Y)
{
    auto* E=NewNode<UK2Node_Event>(G,0,Y); E->EventReference.SetExternalMember(Name,C); E->bOverrideFunction=true; E->AllocateDefaultPins(); return E;
}
bool Compile(UBlueprint* BP)
{
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP); FCompilerResultsLog Log;
    FKismetEditorUtilities::CompileBlueprint(BP,EBlueprintCompileOptions::None,&Log);
    UE_LOG(LogTemp,Display,TEXT("Compiled %s: %d errors, %d warnings"),*BP->GetName(),Log.NumErrors,Log.NumWarnings);
    return Log.NumErrors==0 && BP->Status!=BS_Error;
}
bool Save(UObject* Object)
{
    UPackage* P=Object->GetOutermost(); FSavePackageArgs A; A.TopLevelFlags=RF_Public|RF_Standalone; A.SaveFlags=SAVE_NoError;
    const FString Extension=Object->IsA<UWorld>()?FPackageName::GetMapPackageExtension():FPackageName::GetAssetPackageExtension();
    return UPackage::SavePackage(P,Object,*FPackageName::LongPackageNameToFilename(P->GetName(),Extension),A);
}
}

USetupDashboardCommandlet::USetupDashboardCommandlet() { IsClient=false; IsServer=false; IsEditor=true; LogToConsole=true; }
int32 USetupDashboardCommandlet::Main(const FString& Params)
{
    if(Params.Contains(TEXT("Verify"))) return VerifyAssignment();
    auto* BP=LoadObject<UWidgetBlueprint>(nullptr,TEXT("/Game/WBP_EngineDashboard.WBP_EngineDashboard"));
    auto* World=LoadObject<UWorld>(nullptr,TEXT("/Game/NewMap.NewMap"));
    if(!BP||!World||!World->PersistentLevel) return 1;
    // Only this dashboard's authored functions/graph are regenerated; keep its Designer tree.
    for(UEdGraph* G:TArray<TObjectPtr<UEdGraph>>(BP->FunctionGraphs)) FBlueprintEditorUtils::RemoveGraph(BP,G);
    UEdGraph* Events=FBlueprintEditorUtils::FindEventGraph(BP);
    for(UEdGraphNode* N:TArray<TObjectPtr<UEdGraphNode>>(Events->Nodes)) FBlueprintEditorUtils::RemoveNode(BP,N,true);
    for(auto Pair : { TPair<FName,UClass*>(TEXT("SelectedEngine"),UEngineComponent::StaticClass()), TPair<FName,UClass*>(TEXT("SelectedTank"),UFuelTankComponent::StaticClass()) })
    { FEdGraphPinType T; T.PinCategory=UEdGraphSchema_K2::PC_Object; T.PinSubCategoryObject=Pair.Value; if(FBlueprintEditorUtils::FindNewVariableIndex(BP,Pair.Key)==INDEX_NONE) FBlueprintEditorUtils::AddMemberVariable(BP,Pair.Key,T); }
    UEdGraph* Cleanup=Function(BP,TEXT("UnsubscribeSelected"));
    UEdGraph* Refresh=Function(BP,TEXT("RefreshDashboard"));
    UEdGraph* Pick=Function(BP,TEXT("PickVehicle"),TEXT("VehicleTag"),UEdGraphSchema_K2::PC_Name);
    auto* State=Handler(BP,Events,UEngineComponent::StaticClass(),TEXT("OnStateChanged"),TEXT("HandleEngineState"),1000);
    auto* Load=Handler(BP,Events,UEngineComponent::StaticClass(),TEXT("OnLoadChanged"),TEXT("HandleEngineLoad"),1500);
    auto* Temp=Handler(BP,Events,UEngineComponent::StaticClass(),TEXT("OnTemperatureChanged"),TEXT("HandleEngineTemperature"),2000);
    auto* Fuel=Handler(BP,Events,UFuelTankComponent::StaticClass(),TEXT("OnFuelChanged"),TEXT("HandleFuel"),2500);
    auto* A=Handler(BP,Events,UButton::StaticClass(),TEXT("OnClicked"),TEXT("ChooseA"),3000);
    auto* B=Handler(BP,Events,UButton::StaticClass(),TEXT("OnClicked"),TEXT("ChooseB"),3500);
    auto* Start=Handler(BP,Events,UButton::StaticClass(),TEXT("OnClicked"),TEXT("CommandStart"),4000);
    auto* Stop=Handler(BP,Events,UButton::StaticClass(),TEXT("OnClicked"),TEXT("CommandStop"),4500);
    auto* Slider=Handler(BP,Events,USlider::StaticClass(),TEXT("OnValueChanged"),TEXT("CommandLoad"),5000);
    BP->WidgetTree->ForEachWidget([BP](UWidget* W){ if(!BP->WidgetVariableNameToGuidMap.Contains(W->GetFName())) BP->WidgetVariableNameToGuidMap.Add(W->GetFName(),FGuid::NewGuid()); });
    if(Failed||!Compile(BP)) return 2;
    // Remove exactly this panel's delegates, preserving any other observers.
    {
        Graph G(BP,Cleanup); auto* Engine=G.Get(TEXT("SelectedEngine")); auto* Tank=G.Get(TEXT("SelectedTank"));
        auto* EngineGate=G.Branch(Pin(Entry(Cleanup),UEdGraphSchema_K2::PN_Then),G.Valid(Engine)); auto* E=EngineGate->GetThenPin();
        E=G.Delegate(E,UEngineComponent::StaticClass(),TEXT("OnStateChanged"),TEXT("HandleEngineState"),Engine,true);
        E=G.Delegate(E,UEngineComponent::StaticClass(),TEXT("OnLoadChanged"),TEXT("HandleEngineLoad"),Engine,true);
        E=G.Delegate(E,UEngineComponent::StaticClass(),TEXT("OnTemperatureChanged"),TEXT("HandleEngineTemperature"),Engine,true);
        auto* TankGate=G.Branch(E,G.Valid(Tank)); Link(EngineGate->GetElsePin(),TankGate->GetExecPin());
        G.Delegate(TankGate->GetThenPin(),UFuelTankComponent::StaticClass(),TEXT("OnFuelChanged"),TEXT("HandleFuel"),Tank,true);
    }
    // Snapshot once when selected, then only in response to component events.
    {
        Graph G(BP,Refresh); auto* Engine=G.Get(TEXT("SelectedEngine")); auto* Tank=G.Get(TEXT("SelectedTank"));
        auto* Gate=G.Branch(Pin(Entry(Refresh),UEdGraphSchema_K2::PN_Then),G.Valid(Engine)); auto* E=Gate->GetThenPin();
        E=G.Text(E,TEXT("StateText"),G.Select(G.Pure(UEngineComponent::StaticClass(),TEXT("IsRunning"),Engine),TEXT("Engine: running"),TEXT("Engine: stopped")));
        E=G.NumberText(E,TEXT("TemperatureText"),G.Pure(UEngineComponent::StaticClass(),TEXT("GetTemperature"),Engine),TEXT("Temperature: "),TEXT(" C"));
        auto* Percent=G.Math(TEXT("Multiply_DoubleDouble"),G.Pure(UEngineComponent::StaticClass(),TEXT("GetLoad"),Engine),TEXT("10"));
        E=G.NumberText(E,TEXT("LoadText"),Percent,TEXT("Load: "),TEXT("%"));
        auto* SliderValue=G.Call(USlider::StaticClass(),TEXT("SetValue")); Link(G.Get(TEXT("LoadSlider")),Pin(SliderValue,UEdGraphSchema_K2::PN_Self)); Link(Percent,Pin(SliderValue,TEXT("InValue"))); E=G.Next(E,SliderValue);
        auto* TankGate=G.Branch(E,G.Valid(Tank)); auto* Amount=G.Pure(UFuelTankComponent::StaticClass(),TEXT("GetCurrentFuel"),Tank);
        E=G.NumberText(TankGate->GetThenPin(),TEXT("FuelText"),Amount,TEXT("Fuel: "),TEXT(" L"));
        auto* Empty=G.Math(TEXT("LessEqual_DoubleDouble"),Amount,TEXT("0"));
        auto* Hot=G.Pure(UEngineComponent::StaticClass(),TEXT("IsOverheated"),Engine);
        auto* Join=G.Call(UKismetStringLibrary::StaticClass(),TEXT("Concat_StrStr"));
        Link(G.Select(Empty,TEXT("No fuel. "),TEXT("")),Pin(Join,TEXT("A"))); Link(G.Select(Hot,TEXT("Overheated. "),TEXT("")),Pin(Join,TEXT("B")));
        G.Text(E,TEXT("WarningText"),Pin(Join,UEdGraphSchema_K2::PN_ReturnValue));
        auto* Missing=G.LiteralText(TankGate->GetElsePin(),TEXT("FuelText"),TEXT("Fuel: unavailable"));
        auto* MissingJoin=G.Call(UKismetStringLibrary::StaticClass(),TEXT("Concat_StrStr")); Value(Pin(MissingJoin,TEXT("A")),TEXT("No fuel tank. ")); Link(G.Select(Hot,TEXT("Overheated."),TEXT("")),Pin(MissingJoin,TEXT("B")));
        G.Text(Missing,TEXT("WarningText"),Pin(MissingJoin,UEdGraphSchema_K2::PN_ReturnValue));
        auto* NoEngine=G.LiteralText(Gate->GetElsePin(),TEXT("StateText"),TEXT("Engine unavailable")); G.LiteralText(NoEngine,TEXT("WarningText"),TEXT("No engine selected"));
    }
    // Switch actor: detach old observers, resolve the new actor's own components,
    // attach once, and immediately refresh. Neither engine is stopped here.
    {
        Graph G(BP,Pick); auto* E=G.Next(Pin(Entry(Pick),UEdGraphSchema_K2::PN_Then),G.Self(TEXT("UnsubscribeSelected")));
        auto* Actors=G.Call(UGameplayStatics::StaticClass(),TEXT("GetAllActorsWithTag")); Link(Pin(Entry(Pick),TEXT("VehicleTag")),Pin(Actors,TEXT("Tag"))); E=G.Next(E,Actors);
        auto* Item=NewNode<UK2Node_GetArrayItem>(Pick,G.X,G.Y+200); Item->AllocateDefaultPins(); Link(Pin(Actors,TEXT("OutActors")),Item->GetTargetArrayPin());
        auto* ActorGate=G.Branch(E,G.Valid(Item->GetResultPin())); E=ActorGate->GetThenPin();
        auto Component=[&](UClass* C){ auto* N=G.Call(AActor::StaticClass(),TEXT("GetComponentByClass")); Link(Item->GetResultPin(),Pin(N,UEdGraphSchema_K2::PN_Self)); auto* CP=Pin(N,TEXT("ComponentClass")); if(CP){CP->DefaultObject=C; N->PinDefaultValueChanged(CP);} return Pin(N,UEdGraphSchema_K2::PN_ReturnValue); };
        E=G.Next(E,G.Set(TEXT("SelectedEngine"),Component(UEngineComponent::StaticClass())));
        E=G.Next(E,G.Set(TEXT("SelectedTank"),Component(UFuelTankComponent::StaticClass())));
        auto* NameString=G.Call(UKismetStringLibrary::StaticClass(),TEXT("Conv_NameToString")); Link(Pin(Entry(Pick),TEXT("VehicleTag")),Pin(NameString,TEXT("InName"))); E=G.Text(E,TEXT("ActiveText"),Pin(NameString,UEdGraphSchema_K2::PN_ReturnValue));
        auto* Engine=G.Get(TEXT("SelectedEngine")); auto* Tank=G.Get(TEXT("SelectedTank")); auto* EngineGate=G.Branch(E,G.Valid(Engine)); E=EngineGate->GetThenPin();
        E=G.Delegate(E,UEngineComponent::StaticClass(),TEXT("OnStateChanged"),TEXT("HandleEngineState"),Engine);
        E=G.Delegate(E,UEngineComponent::StaticClass(),TEXT("OnLoadChanged"),TEXT("HandleEngineLoad"),Engine);
        E=G.Delegate(E,UEngineComponent::StaticClass(),TEXT("OnTemperatureChanged"),TEXT("HandleEngineTemperature"),Engine);
        auto* TankGate=G.Branch(E,G.Valid(Tank)); Link(EngineGate->GetElsePin(),TankGate->GetExecPin()); E=G.Delegate(TankGate->GetThenPin(),UFuelTankComponent::StaticClass(),TEXT("OnFuelChanged"),TEXT("HandleFuel"),Tank);
        auto* Snapshot=G.Self(TEXT("RefreshDashboard")); G.Next(E,Snapshot); Link(TankGate->GetElsePin(),Pin(Snapshot,UEdGraphSchema_K2::PN_Execute));
    }
    // Component event handlers only ask the dashboard to display actual state.
    for(auto* Event : {State,Load,Temp,Fuel})
    { Graph G(BP,Events); G.X=350; G.Y=Event->NodePosY; G.Next(Pin(Event,UEdGraphSchema_K2::PN_Then),G.Self(TEXT("RefreshDashboard"))); }
    for(auto Pair : {TPair<UK2Node_CustomEvent*,FString>(A,TEXT("Vehicle_A")),TPair<UK2Node_CustomEvent*,FString>(B,TEXT("Vehicle_B"))})
    { Graph G(BP,Events); G.X=350; G.Y=Pair.Key->NodePosY; auto* N=G.Self(TEXT("PickVehicle")); Value(Pin(N,TEXT("VehicleTag")),Pair.Value); G.Next(Pin(Pair.Key,UEdGraphSchema_K2::PN_Then),N); }
    for(auto Pair : {TPair<UK2Node_CustomEvent*,FName>(Start,TEXT("StartEngine")),TPair<UK2Node_CustomEvent*,FName>(Stop,TEXT("StopEngine"))})
    { Graph G(BP,Events); G.X=350; G.Y=Pair.Key->NodePosY; auto* Engine=G.Get(TEXT("SelectedEngine")); auto* Gate=G.Branch(Pin(Pair.Key,UEdGraphSchema_K2::PN_Then),G.Valid(Engine)); auto* N=G.Call(UEngineComponent::StaticClass(),Pair.Value); Link(Engine,Pin(N,UEdGraphSchema_K2::PN_Self)); G.Next(Gate->GetThenPin(),N); }
    {
        Graph G(BP,Events); G.X=350; G.Y=5000; auto* Engine=G.Get(TEXT("SelectedEngine")); auto* Gate=G.Branch(Pin(Slider,UEdGraphSchema_K2::PN_Then),G.Valid(Engine)); auto* N=G.Call(UEngineComponent::StaticClass(),TEXT("SetLoad")); Link(Engine,Pin(N,UEdGraphSchema_K2::PN_Self)); Link(G.Math(TEXT("Divide_DoubleDouble"),Pin(Slider,TEXT("Value")),TEXT("10")),Pin(N,TEXT("InLoad"))); G.Next(Gate->GetThenPin(),N);
    }
    {
        Graph G(BP,Events); auto* Construct=Override(Events,UUserWidget::StaticClass(),TEXT("Construct"),0); G.X=350;
        auto* E=Pin(Construct,UEdGraphSchema_K2::PN_Then);
        E=G.Delegate(E,UButton::StaticClass(),TEXT("OnClicked"),TEXT("ChooseA"),G.Get(TEXT("SelectAButton")));
        E=G.Delegate(E,UButton::StaticClass(),TEXT("OnClicked"),TEXT("ChooseB"),G.Get(TEXT("SelectBButton")));
        E=G.Delegate(E,UButton::StaticClass(),TEXT("OnClicked"),TEXT("CommandStart"),G.Get(TEXT("StartButton")));
        E=G.Delegate(E,UButton::StaticClass(),TEXT("OnClicked"),TEXT("CommandStop"),G.Get(TEXT("StopButton")));
        E=G.Delegate(E,USlider::StaticClass(),TEXT("OnValueChanged"),TEXT("CommandLoad"),G.Get(TEXT("LoadSlider")));
        auto* Choose=G.Self(TEXT("PickVehicle")); Value(Pin(Choose,TEXT("VehicleTag")),TEXT("Vehicle_A")); G.Next(E,Choose);
        auto* Destruct=Override(Events,UUserWidget::StaticClass(),TEXT("Destruct"),6000); G.Y=6000; G.X=350; G.Next(Pin(Destruct,UEdGraphSchema_K2::PN_Then),G.Self(TEXT("UnsubscribeSelected")));
    }
    if(Failed||!Compile(BP)) return 3;
    // Keep the Designer panel compact rather than stretching buttons across the screen.
    if(!BP->WidgetTree->RootWidget->IsA<UCanvasPanel>())
    {
        UWidget* Panel=BP->WidgetTree->RootWidget; auto* Canvas=BP->WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(),TEXT("DashboardCanvas"));
        BP->WidgetVariableNameToGuidMap.Add(Canvas->GetFName(),FGuid::NewGuid()); BP->WidgetTree->RootWidget=Canvas; auto* Slot=Canvas->AddChildToCanvas(Panel); Slot->SetPosition(FVector2D(24,24)); Slot->SetSize(FVector2D(450,520));
    }
    if(auto* LoadControl=Cast<USlider>(BP->WidgetTree->FindWidget(TEXT("LoadSlider"))))
    { FSliderStyle Style=LoadControl->GetWidgetStyle(); Style.BarThickness=12; Style.NormalThumbImage.ImageSize=FVector2D(20,32); Style.HoveredThumbImage.ImageSize=FVector2D(20,32); LoadControl->SetWidgetStyle(Style); }
    if(!Compile(BP)) return 4;
    CastChecked<UUserWidget>(BP->GeneratedClass->GetDefaultObject())->SetIsFocusable(true);
    if(!Save(BP)) return 4;
    for(AActor* Actor:World->PersistentLevel->Actors) if(Actor && (Actor->GetActorLabel()==TEXT("Vehicle_A")||Actor->GetActorLabel()==TEXT("Vehicle_B"))) Actor->Tags.AddUnique(FName(Actor->GetActorLabel()));
    auto* LevelBP=World->PersistentLevel->GetLevelScriptBlueprint(); auto* LevelGraph=FBlueprintEditorUtils::FindEventGraph(LevelBP);
    // The old manually disconnected fuel test remains available elsewhere in this graph.
    for(UEdGraphNode* N:TArray<TObjectPtr<UEdGraphNode>>(LevelGraph->Nodes)) if(auto* E=Cast<UK2Node_Event>(N)) if(E->EventReference.GetMemberName()==TEXT("ReceiveBeginPlay")) FBlueprintEditorUtils::RemoveNode(LevelBP,E,true);
    {
        Graph G(LevelBP,LevelGraph); auto* Begin=Override(LevelGraph,AActor::StaticClass(),TEXT("ReceiveBeginPlay"),-800); G.Y=-800; G.X=350;
        auto* PC=G.Call(UGameplayStatics::StaticClass(),TEXT("GetPlayerController"));
        auto* Create=G.Call(UWidgetBlueprintLibrary::StaticClass(),TEXT("Create")); auto* ClassPin=Pin(Create,TEXT("WidgetType")); ClassPin->DefaultObject=BP->GeneratedClass; Create->PinDefaultValueChanged(ClassPin);
        Link(Pin(PC,UEdGraphSchema_K2::PN_ReturnValue),Pin(Create,TEXT("OwningPlayer"))); auto* E=G.Next(Pin(Begin,UEdGraphSchema_K2::PN_Then),Create);
        auto* Add=G.Call(UUserWidget::StaticClass(),TEXT("AddToViewport")); Link(Pin(Create,UEdGraphSchema_K2::PN_ReturnValue),Pin(Add,UEdGraphSchema_K2::PN_Self)); E=G.Next(E,Add);
        auto* Input=G.Call(UWidgetBlueprintLibrary::StaticClass(),TEXT("SetInputMode_UIOnlyEx")); Link(Pin(PC,UEdGraphSchema_K2::PN_ReturnValue),Pin(Input,TEXT("PlayerController"))); Link(Pin(Create,UEdGraphSchema_K2::PN_ReturnValue),Pin(Input,TEXT("InWidgetToFocus"))); E=G.Next(E,Input);
        auto* Cursor=NewNode<UK2Node_VariableSet>(LevelGraph,G.X,G.Y); Cursor->VariableReference.SetExternalMember(TEXT("bShowMouseCursor"),APlayerController::StaticClass()); Cursor->AllocateDefaultPins(); Link(Pin(PC,UEdGraphSchema_K2::PN_ReturnValue),Pin(Cursor,UEdGraphSchema_K2::PN_Self)); Value(Pin(Cursor,TEXT("bShowMouseCursor")),TEXT("true")); G.Next(E,Cursor);
    }
    if(Failed||!Compile(LevelBP)||!Save(World)) return 5;
    UE_LOG(LogTemp,Display,TEXT("DASHBOARD_SETUP_SUCCESS: Blueprint UI and level saved. PIE verification still required."));
    return 0;
}
