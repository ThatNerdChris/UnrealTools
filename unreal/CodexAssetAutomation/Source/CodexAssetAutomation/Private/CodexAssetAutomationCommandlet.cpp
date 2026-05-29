#include "CodexAssetAutomationCommandlet.h"
#include "CodexAssetAutomationCommandlet.Internal.h"

DEFINE_LOG_CATEGORY(LogCodexAssetAutomationCommandlet);

using namespace CodexAssetAutomation::CommandletPrivate;

UCodexAssetAutomationCommandlet::UCodexAssetAutomationCommandlet()
{
    IsClient = false;
    IsEditor = true;
    LogToConsole = true;
    ShowErrorCount = true;
}

int32 UCodexAssetAutomationCommandlet::Main(const FString& Params)
{
    FString Mode;
    FString RequestPath;
    FString OutPath;

    FParse::Value(*Params, TEXT("Mode="), Mode);
    FParse::Value(*Params, TEXT("Request="), RequestPath);
    FParse::Value(*Params, TEXT("Out="), OutPath);

    if (Mode.IsEmpty())
    {
        UE_LOG(LogCodexAssetAutomationCommandlet, Error, TEXT("Missing -Mode=<Capability|Validate|PlanExport|ExecuteExport|Observe|ImportAssets|AuthorAssets|RepairAssets>"));
        return 1;
    }
    if (OutPath.IsEmpty())
    {
        UE_LOG(LogCodexAssetAutomationCommandlet, Error, TEXT("Missing -Out=<report.json>"));
        return 1;
    }

    TSharedRef<FJsonObject> Output = MakeShared<FJsonObject>();
    if (Mode.Equals(TEXT("Capability"), ESearchCase::IgnoreCase))
    {
        Output = BuildCapabilityObject();
    }
    else
    {
        TSharedPtr<FJsonObject> Request;
        FString Error;
        if (RequestPath.IsEmpty() || !ReadJsonFile(RequestPath, Request, Error))
        {
            UE_LOG(LogCodexAssetAutomationCommandlet, Error, TEXT("%s"), *Error);
            return 1;
        }

        if (Mode.Equals(TEXT("Validate"), ESearchCase::IgnoreCase))
        {
            Output = BuildValidationReport(Request);
        }
        else if (Mode.Equals(TEXT("PlanExport"), ESearchCase::IgnoreCase))
        {
            Output = BuildPlanReport(Request);
        }
        else if (Mode.Equals(TEXT("ExecuteExport"), ESearchCase::IgnoreCase))
        {
            Output = ExecuteExport(Request);
        }
        else if (Mode.Equals(TEXT("Observe"), ESearchCase::IgnoreCase))
        {
            Output = BuildObservationBundle(Request);
        }
        else if (Mode.Equals(TEXT("ImportAssets"), ESearchCase::IgnoreCase))
        {
            Output = ImportAssetsIntoSandbox(Request);
        }
        else if (Mode.Equals(TEXT("AuthorAssets"), ESearchCase::IgnoreCase))
        {
            Output = AuthorAssets(Request);
        }
        else if (Mode.Equals(TEXT("RepairAssets"), ESearchCase::IgnoreCase))
        {
            Output = AuthorAssets(Request, TEXT("repair_assets"));
        }
        else
        {
            UE_LOG(LogCodexAssetAutomationCommandlet, Error, TEXT("Unknown mode: %s"), *Mode);
            return 1;
        }
    }

    if (!WriteJsonFile(OutPath, Output))
    {
        UE_LOG(LogCodexAssetAutomationCommandlet, Error, TEXT("Failed to write output JSON: %s"), *OutPath);
        return 1;
    }

    UE_LOG(LogCodexAssetAutomationCommandlet, Display, TEXT("Wrote %s"), *OutPath);
    return 0;
}
