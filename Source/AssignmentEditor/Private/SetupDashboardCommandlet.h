#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "SetupDashboardCommandlet.generated.h"

// Editor-only asset authoring tool. The resulting dashboard runs in Blueprint.
UCLASS()
class USetupDashboardCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    USetupDashboardCommandlet();
    virtual int32 Main(const FString& Params) override;
};
