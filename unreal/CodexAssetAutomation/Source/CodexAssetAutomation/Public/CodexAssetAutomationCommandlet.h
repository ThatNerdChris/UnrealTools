#pragma once

#include "Commandlets/Commandlet.h"
#include "CodexAssetAutomationCommandlet.generated.h"

UCLASS()
class CODEXASSETAUTOMATION_API UCodexAssetAutomationCommandlet : public UCommandlet
{
    GENERATED_BODY()

public:
    UCodexAssetAutomationCommandlet();

    virtual int32 Main(const FString& Params) override;
};
