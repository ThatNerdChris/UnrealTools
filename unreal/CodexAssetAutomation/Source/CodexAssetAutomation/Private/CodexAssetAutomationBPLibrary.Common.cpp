#include "CodexAssetAutomationBPLibrary.Internal.h"

namespace CodexAssetAutomation::BPLibraryPrivate
{

FString WriteJson(const TSharedRef<FJsonObject>& Object)
{
    FString Output;
    TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Output);
    FJsonSerializer::Serialize(Object, Writer);
    return Output;
}

TSharedPtr<FJsonValue> StringValue(const FString& Value)
{
    return MakeShared<FJsonValueString>(Value);
}

TSharedPtr<FJsonValue> NumberValue(const double Value)
{
    return MakeShared<FJsonValueNumber>(Value);
}

TSharedPtr<FJsonValue> ObjectValue(const TSharedRef<FJsonObject>& Object)
{
    return MakeShared<FJsonValueObject>(Object);
}

bool IsTruthySetting(const FString& Value)
{
    const FString Normalized = Value.TrimStartAndEnd();
    return Normalized == TEXT("1")
        || Normalized.Equals(TEXT("true"), ESearchCase::IgnoreCase)
        || Normalized.Equals(TEXT("yes"), ESearchCase::IgnoreCase)
        || Normalized.Equals(TEXT("on"), ESearchCase::IgnoreCase);
}

TArray<TSharedPtr<FJsonValue>> StringArray(const TArray<FString>& Values)
{
    TArray<TSharedPtr<FJsonValue>> Output;
    Output.Reserve(Values.Num());
    for (const FString& Value : Values)
    {
        Output.Add(StringValue(Value));
    }
    return Output;
}

TArray<TSharedPtr<FJsonValue>> SingleStringArray(const FString& Value)
{
    TArray<TSharedPtr<FJsonValue>> Output;
    Output.Add(StringValue(Value));
    return Output;
}

FString ShaderPlatformToString(const EShaderPlatform Value)
{
    return FString::Printf(TEXT("%d"), static_cast<int32>(Value));
}

FString CollisionTraceFlagToString(const ECollisionTraceFlag Value)
{
    switch (Value)
    {
    case CTF_UseDefault:
        return TEXT("CTF_UseDefault");
    case CTF_UseSimpleAndComplex:
        return TEXT("CTF_UseSimpleAndComplex");
    case CTF_UseSimpleAsComplex:
        return TEXT("CTF_UseSimpleAsComplex");
    case CTF_UseComplexAsSimple:
        return TEXT("CTF_UseComplexAsSimple");
    default:
        return FString::Printf(TEXT("%d"), static_cast<int32>(Value));
    }
}

FString AssetPath(const UObject* Asset)
{
    return IsValid(Asset) ? Asset->GetPathName() : FString();
}

TSharedRef<FJsonObject> ErrorObject(const FString& Domain, const FString& AssetPathText, const FString& Reason)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), Domain);
    Object->SetStringField(TEXT("asset_path"), AssetPathText);
    Object->SetStringField(TEXT("status"), TEXT("unknown"));
    Object->SetBoolField(TEXT("ready"), false);
    Object->SetArrayField(TEXT("errors"), SingleStringArray(Reason));
    return Object;
}

bool IsPowerOfTwo(const int32 Value)
{
    return Value > 0 && (Value & (Value - 1)) == 0;
}

bool IsFiniteVector(const FVector3f& Value)
{
    return FMath::IsFinite(Value.X) && FMath::IsFinite(Value.Y) && FMath::IsFinite(Value.Z);
}

bool IsFiniteVectorD(const FVector& Value)
{
    return FMath::IsFinite(Value.X) && FMath::IsFinite(Value.Y) && FMath::IsFinite(Value.Z);
}

bool IsFiniteVector2(const FVector2f& Value)
{
    return FMath::IsFinite(Value.X) && FMath::IsFinite(Value.Y);
}

TArray<TSharedPtr<FJsonValue>> VectorArray(const FVector& Value)
{
    TArray<TSharedPtr<FJsonValue>> Output;
    Output.Reserve(3);
    Output.Add(NumberValue(Value.X));
    Output.Add(NumberValue(Value.Y));
    Output.Add(NumberValue(Value.Z));
    return Output;
}

TArray<TSharedPtr<FJsonValue>> QuatArray(const FQuat& Value)
{
    TArray<TSharedPtr<FJsonValue>> Output;
    Output.Reserve(4);
    Output.Add(NumberValue(Value.X));
    Output.Add(NumberValue(Value.Y));
    Output.Add(NumberValue(Value.Z));
    Output.Add(NumberValue(Value.W));
    return Output;
}

TArray<TSharedPtr<FJsonValue>> LinearColorArray(const FLinearColor& Value)
{
    TArray<TSharedPtr<FJsonValue>> Output;
    Output.Reserve(4);
    Output.Add(NumberValue(Value.R));
    Output.Add(NumberValue(Value.G));
    Output.Add(NumberValue(Value.B));
    Output.Add(NumberValue(Value.A));
    return Output;
}

TSharedRef<FJsonObject> TransformObject(const FTransform& Transform)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetArrayField(TEXT("translation"), VectorArray(Transform.GetLocation()));
    Object->SetArrayField(TEXT("rotation_quat"), QuatArray(Transform.GetRotation()));
    Object->SetArrayField(TEXT("scale"), VectorArray(Transform.GetScale3D()));
    Object->SetBoolField(TEXT("contains_nan"), Transform.ContainsNaN());
    Object->SetBoolField(TEXT("is_valid"), Transform.IsValid());
    return Object;
}

} // namespace CodexAssetAutomation::BPLibraryPrivate
