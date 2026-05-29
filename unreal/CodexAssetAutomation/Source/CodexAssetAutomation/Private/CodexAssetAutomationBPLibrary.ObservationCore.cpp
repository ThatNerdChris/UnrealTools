#include "CodexAssetAutomationBPLibrary.Internal.h"

namespace CodexAssetAutomation::BPLibraryPrivate
{

FString CodexSanitizeObservationFileName(const FString& Value)
{
    FString Safe;
    Safe.Reserve(Value.Len());
    for (const TCHAR Character : Value)
    {
        Safe.AppendChar(FChar::IsAlnum(Character) ? Character : TEXT('_'));
    }
    return Safe.IsEmpty() ? TEXT("asset") : Safe;
}

TSharedRef<FJsonObject> CodexBuildImageRecord(const FString& Kind, const FString& AssetPath, const FString& ViewName)
{
    TSharedRef<FJsonObject> Image = MakeShared<FJsonObject>();
    Image->SetStringField(TEXT("kind"), Kind);
    Image->SetStringField(TEXT("asset"), AssetPath);
    if (!ViewName.IsEmpty())
    {
        Image->SetStringField(TEXT("view"), ViewName);
    }
    return Image;
}

bool CodexSaveImagePng(const FImageView& Image, const FString& PngPath, int64& OutBytes, FString& OutError)
{
    TArray64<uint8> PngData;
    if (!FImageUtils::CompressImage(PngData, TEXT("png"), Image) || PngData.Num() == 0)
    {
        OutError = TEXT("Failed to encode PNG");
        return false;
    }

    IFileManager::Get().MakeDirectory(*FPaths::GetPath(PngPath), true);
    if (!FFileHelper::SaveArrayToFile(PngData, *PngPath))
    {
        OutError = FString::Printf(TEXT("Failed to write PNG: %s"), *PngPath);
        return false;
    }

    OutBytes = PngData.Num();
    return true;
}

void CodexDrawPoint(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const int32 X, const int32 Y, const FColor& Color, const int32 Radius)
{
    for (int32 OffsetY = -Radius; OffsetY <= Radius; ++OffsetY)
    {
        for (int32 OffsetX = -Radius; OffsetX <= Radius; ++OffsetX)
        {
            const int32 PixelX = X + OffsetX;
            const int32 PixelY = Y + OffsetY;
            if (PixelX >= 0 && PixelX < Width && PixelY >= 0 && PixelY < Height)
            {
                Pixels[PixelY * Width + PixelX] = Color;
            }
        }
    }
}

void CodexDrawLine(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, FIntPoint A, FIntPoint B, const FColor& Color, const int32 Radius )
{
    const int32 Dx = FMath::Abs(B.X - A.X);
    const int32 Sx = A.X < B.X ? 1 : -1;
    const int32 Dy = -FMath::Abs(B.Y - A.Y);
    const int32 Sy = A.Y < B.Y ? 1 : -1;
    int32 Error = Dx + Dy;

    for (;;)
    {
        CodexDrawPoint(Pixels, Width, Height, A.X, A.Y, Color, Radius);
        if (A == B)
        {
            break;
        }
        const int32 TwiceError = 2 * Error;
        if (TwiceError >= Dy)
        {
            Error += Dy;
            A.X += Sx;
        }
        if (TwiceError <= Dx)
        {
            Error += Dx;
            A.Y += Sy;
        }
    }
}

void CodexDrawFilledRect(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const FIntPoint Min, const FIntPoint Max, const FColor& Color)
{
    const int32 X0 = FMath::Clamp(FMath::Min(Min.X, Max.X), 0, Width - 1);
    const int32 X1 = FMath::Clamp(FMath::Max(Min.X, Max.X), 0, Width - 1);
    const int32 Y0 = FMath::Clamp(FMath::Min(Min.Y, Max.Y), 0, Height - 1);
    const int32 Y1 = FMath::Clamp(FMath::Max(Min.Y, Max.Y), 0, Height - 1);
    for (int32 Y = Y0; Y <= Y1; ++Y)
    {
        for (int32 X = X0; X <= X1; ++X)
        {
            Pixels[Y * Width + X] = Color;
        }
    }
}

void CodexDrawRectOutline(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const FIntPoint Min, const FIntPoint Max, const FColor& Color, const int32 Radius )
{
    CodexDrawLine(Pixels, Width, Height, FIntPoint(Min.X, Min.Y), FIntPoint(Max.X, Min.Y), Color, Radius);
    CodexDrawLine(Pixels, Width, Height, FIntPoint(Max.X, Min.Y), FIntPoint(Max.X, Max.Y), Color, Radius);
    CodexDrawLine(Pixels, Width, Height, FIntPoint(Max.X, Max.Y), FIntPoint(Min.X, Max.Y), Color, Radius);
    CodexDrawLine(Pixels, Width, Height, FIntPoint(Min.X, Max.Y), FIntPoint(Min.X, Min.Y), Color, Radius);
}

FColor CodexStableObservationColor(const FString& Value)
{
    const uint32 Hash = GetTypeHash(Value);
    return FColor(
        static_cast<uint8>(72 + (Hash & 0x7Fu)),
        static_cast<uint8>(72 + ((Hash >> 8) & 0x7Fu)),
        static_cast<uint8>(72 + ((Hash >> 16) & 0x7Fu)),
        255);
}

bool CodexHasVisibleAlphaPixels(const FImageView& Image)
{
    if (Image.RawData == nullptr || Image.GetNumPixels() <= 0)
    {
        return false;
    }

    FImage Converted;
    FImageView BgraView = Image;
    if (Image.Format != ERawImageFormat::BGRA8)
    {
        Image.CopyTo(Converted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        BgraView = Converted;
    }

    int32 VisiblePixels = 0;
    for (const FColor& Pixel : BgraView.AsBGRA8())
    {
        if (Pixel.A > 8)
        {
            ++VisiblePixels;
            if (VisiblePixels >= 16)
            {
                return true;
            }
        }
    }
    return false;
}

FCodexImageColorStats CodexMeasureImageColorStats(const FImageView& Image)
{
    FCodexImageColorStats Stats;
    if (Image.RawData == nullptr || Image.GetNumPixels() <= 0)
    {
        return Stats;
    }

    FImage Converted;
    FImageView BgraView = Image;
    if (Image.Format != ERawImageFormat::BGRA8)
    {
        Image.CopyTo(Converted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        BgraView = Converted;
    }

    double SumR = 0.0;
    double SumG = 0.0;
    double SumB = 0.0;
    double SumA = 0.0;
    double SumLuma = 0.0;
    double SumLumaSq = 0.0;
    for (const FColor& Pixel : BgraView.AsBGRA8())
    {
        ++Stats.PixelCount;
        SumA += Pixel.A;
        if (Pixel.A <= 8)
        {
            continue;
        }

        ++Stats.VisiblePixelCount;
        SumR += Pixel.R;
        SumG += Pixel.G;
        SumB += Pixel.B;
        const double Luma = (static_cast<double>(Pixel.R) + Pixel.G + Pixel.B) / 3.0;
        SumLuma += Luma;
        SumLumaSq += Luma * Luma;
        Stats.MaxLuma = FMath::Max(Stats.MaxLuma, Luma);
    }

    if (Stats.PixelCount > 0)
    {
        Stats.AverageA = SumA / static_cast<double>(Stats.PixelCount);
        Stats.VisiblePixelFraction = static_cast<double>(Stats.VisiblePixelCount) / static_cast<double>(Stats.PixelCount);
    }
    if (Stats.VisiblePixelCount > 0)
    {
        const double VisibleCount = static_cast<double>(Stats.VisiblePixelCount);
        Stats.AverageR = SumR / VisibleCount;
        Stats.AverageG = SumG / VisibleCount;
        Stats.AverageB = SumB / VisibleCount;
        const double MeanLuma = SumLuma / VisibleCount;
        const double Variance = FMath::Max(0.0, (SumLumaSq / VisibleCount) - (MeanLuma * MeanLuma));
        Stats.LumaStdDev = FMath::Sqrt(Variance);
    }
    return Stats;
}

void CodexWriteImageColorStats(const TSharedRef<FJsonObject>& Image, const FCodexImageColorStats& Stats)
{
    Image->SetNumberField(TEXT("pixel_count"), static_cast<double>(Stats.PixelCount));
    Image->SetNumberField(TEXT("visible_pixel_count"), static_cast<double>(Stats.VisiblePixelCount));
    Image->SetNumberField(TEXT("visible_pixel_fraction"), Stats.VisiblePixelFraction);
    Image->SetNumberField(TEXT("average_red"), Stats.AverageR);
    Image->SetNumberField(TEXT("average_green"), Stats.AverageG);
    Image->SetNumberField(TEXT("average_blue"), Stats.AverageB);
    Image->SetNumberField(TEXT("average_alpha"), Stats.AverageA);
    Image->SetNumberField(TEXT("max_luma"), Stats.MaxLuma);
    Image->SetNumberField(TEXT("luma_std_dev"), Stats.LumaStdDev);
}

FCodexImageBrightStats CodexMeasureImageBrightStats(const FImageView& Image, const double LumaThreshold)
{
    FCodexImageBrightStats Stats;
    if (Image.RawData == nullptr || Image.GetNumPixels() <= 0)
    {
        return Stats;
    }

    FImage Converted;
    FImageView BgraView = Image;
    if (Image.Format != ERawImageFormat::BGRA8)
    {
        Image.CopyTo(Converted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        BgraView = Converted;
    }

    for (const FColor& Pixel : BgraView.AsBGRA8())
    {
        ++Stats.PixelCount;
        const double Luma = (static_cast<double>(Pixel.R) + Pixel.G + Pixel.B) / 3.0;
        if (Pixel.A > 8 && Luma >= LumaThreshold)
        {
            ++Stats.BrightPixelCount;
        }
    }

    if (Stats.PixelCount > 0)
    {
        Stats.BrightPixelFraction = static_cast<double>(Stats.BrightPixelCount) / static_cast<double>(Stats.PixelCount);
    }
    return Stats;
}

FCodexImageMagentaStats CodexMeasureImageMagentaStats(const FImageView& Image, const double MinimumLuma)
{
    FCodexImageMagentaStats Stats;
    if (Image.RawData == nullptr || Image.GetNumPixels() <= 0)
    {
        return Stats;
    }

    FImage Converted;
    FImageView BgraView = Image;
    if (Image.Format != ERawImageFormat::BGRA8)
    {
        Image.CopyTo(Converted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        BgraView = Converted;
    }

    for (const FColor& Pixel : BgraView.AsBGRA8())
    {
        ++Stats.PixelCount;
        if (Pixel.A <= 8)
        {
            continue;
        }

        const double R = static_cast<double>(Pixel.R);
        const double G = static_cast<double>(Pixel.G);
        const double B = static_cast<double>(Pixel.B);
        const double Luma = (R + G + B) / 3.0;
        if (Luma < MinimumLuma)
        {
            continue;
        }

        ++Stats.BrightCandidatePixelCount;
        const bool bMagentaDominant = R >= 70.0
            && B >= 60.0
            && R >= G * 1.25
            && B >= G * 1.10
            && FMath::Abs(R - B) <= 110.0;
        if (bMagentaDominant)
        {
            ++Stats.MagentaPixelCount;
        }
    }

    if (Stats.PixelCount > 0)
    {
        Stats.MagentaPixelFraction = static_cast<double>(Stats.MagentaPixelCount) / static_cast<double>(Stats.PixelCount);
    }
    if (Stats.BrightCandidatePixelCount > 0)
    {
        Stats.MagentaBrightPixelFraction = static_cast<double>(Stats.MagentaPixelCount) / static_cast<double>(Stats.BrightCandidatePixelCount);
    }
    return Stats;
}

void CodexWriteImageMagentaStats(const TSharedRef<FJsonObject>& Image, const FCodexImageMagentaStats& Stats)
{
    Image->SetNumberField(TEXT("magenta_pixel_count"), static_cast<double>(Stats.MagentaPixelCount));
    Image->SetNumberField(TEXT("magenta_pixel_fraction"), Stats.MagentaPixelFraction);
    Image->SetNumberField(TEXT("magenta_bright_candidate_pixel_count"), static_cast<double>(Stats.BrightCandidatePixelCount));
    Image->SetNumberField(TEXT("magenta_bright_pixel_fraction"), Stats.MagentaBrightPixelFraction);
}

FCodexImageDeltaStats CodexMeasureImageDeltaStats(const FImageView& PreviousImage, const FImageView& CurrentImage, const double ChangedLumaThreshold)
{
    FCodexImageDeltaStats Stats;
    if (PreviousImage.RawData == nullptr || CurrentImage.RawData == nullptr || PreviousImage.GetNumPixels() <= 0 || CurrentImage.GetNumPixels() <= 0)
    {
        return Stats;
    }

    FImage PreviousConverted;
    FImage CurrentConverted;
    FImageView PreviousBgra = PreviousImage;
    FImageView CurrentBgra = CurrentImage;
    if (PreviousImage.Format != ERawImageFormat::BGRA8)
    {
        PreviousImage.CopyTo(PreviousConverted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        PreviousBgra = PreviousConverted;
    }
    if (CurrentImage.Format != ERawImageFormat::BGRA8)
    {
        CurrentImage.CopyTo(CurrentConverted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        CurrentBgra = CurrentConverted;
    }

    const TArrayView64<const FColor> PreviousPixels = PreviousBgra.AsBGRA8();
    const TArrayView64<const FColor> CurrentPixels = CurrentBgra.AsBGRA8();
    const int64 PixelCount = FMath::Min<int64>(PreviousPixels.Num(), CurrentPixels.Num());
    double SumAbsLumaDelta = 0.0;
    for (int64 Index = 0; Index < PixelCount; ++Index)
    {
        const FColor& A = PreviousPixels[Index];
        const FColor& B = CurrentPixels[Index];
        const double LumaA = (static_cast<double>(A.R) + A.G + A.B) / 3.0;
        const double LumaB = (static_cast<double>(B.R) + B.G + B.B) / 3.0;
        const double AbsDelta = FMath::Abs(LumaB - LumaA);
        SumAbsLumaDelta += AbsDelta;
        Stats.MaxAbsLumaDelta = FMath::Max(Stats.MaxAbsLumaDelta, AbsDelta);
        if (AbsDelta >= ChangedLumaThreshold)
        {
            ++Stats.ChangedPixelCount;
        }
    }

    Stats.ComparedPixelCount = PixelCount;
    if (PixelCount > 0)
    {
        Stats.ChangedPixelFraction = static_cast<double>(Stats.ChangedPixelCount) / static_cast<double>(PixelCount);
        Stats.MeanAbsLumaDelta = SumAbsLumaDelta / static_cast<double>(PixelCount);
    }
    return Stats;
}

FString CodexAudioPlayStateToString(const EAudioComponentPlayState PlayState)
{
    switch (PlayState)
    {
    case EAudioComponentPlayState::Playing:
        return TEXT("Playing");
    case EAudioComponentPlayState::Stopped:
        return TEXT("Stopped");
    case EAudioComponentPlayState::Paused:
        return TEXT("Paused");
    case EAudioComponentPlayState::FadingIn:
        return TEXT("FadingIn");
    case EAudioComponentPlayState::FadingOut:
        return TEXT("FadingOut");
    default:
        return TEXT("Unknown");
    }
}

TSharedRef<FJsonObject> CodexRunSoundWavePlaybackProbe(USoundWave* SoundWave)
{
    TSharedRef<FJsonObject> Probe = MakeShared<FJsonObject>();
    Probe->SetStringField(TEXT("method"), TEXT("UGameplayStatics::CreateSound2D + UAudioComponent::Play/IsPlaying/GetPlayState in live UnrealEditor.exe"));
    Probe->SetStringField(TEXT("runtime"), IsRunningCommandlet() ? TEXT("unreal_commandlet_cpp") : TEXT("live_unreal_editor_cpp_bridge"));
    Probe->SetStringField(TEXT("asset_path"), IsValid(SoundWave) ? SoundWave->GetPathName() : FString());
    Probe->SetBoolField(TEXT("is_running_commandlet"), IsRunningCommandlet());
    Probe->SetBoolField(TEXT("gengine_available"), GEngine != nullptr);
    Probe->SetBoolField(TEXT("engine_uses_sound"), GEngine != nullptr && GEngine->UseSound());
    Probe->SetNumberField(TEXT("probe_wait_seconds"), 0.10);

    auto Fail = [&Probe](const FString& Reason) -> TSharedRef<FJsonObject>
    {
        Probe->SetStringField(TEXT("status"), TEXT("failed"));
        Probe->SetStringField(TEXT("reason"), Reason);
        return Probe;
    };

    if (IsRunningCommandlet())
    {
        return Fail(TEXT("Audio playback probing requires live UnrealEditor.exe runtime, not commandlet runtime"));
    }
    if (!IsValid(SoundWave))
    {
        return Fail(TEXT("SoundWave could not be loaded"));
    }

    Probe->SetBoolField(TEXT("sound_is_playable"), SoundWave->IsPlayable());
    if (!SoundWave->IsPlayable())
    {
        return Fail(TEXT("USoundWave::IsPlayable returned false"));
    }
    if (GEngine == nullptr || !GEngine->UseSound())
    {
        return Fail(TEXT("Unreal sound is disabled in this editor process; rerun live observation with --enable-audio-playback so the host does not pass -NoSound"));
    }

    UWorld* EditorWorld = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
    Probe->SetBoolField(TEXT("editor_world_available"), EditorWorld != nullptr);
    if (EditorWorld == nullptr)
    {
        return Fail(TEXT("Editor world was unavailable for live audio playback probing"));
    }

    const bool bOriginalAllowAudioPlayback = EditorWorld->bAllowAudioPlayback;
    bool bForcedAudioPlayback = false;
    Probe->SetBoolField(TEXT("world_allowed_audio_playback_before_probe"), bOriginalAllowAudioPlayback);
    if (!EditorWorld->bAllowAudioPlayback)
    {
        EditorWorld->bAllowAudioPlayback = true;
        bForcedAudioPlayback = true;
    }
    Probe->SetBoolField(TEXT("world_audio_forced_enabled"), bForcedAudioPlayback);
    ON_SCOPE_EXIT
    {
        if (EditorWorld)
        {
            EditorWorld->bAllowAudioPlayback = bOriginalAllowAudioPlayback;
        }
    };

    UAudioComponent* AudioComponent = UGameplayStatics::CreateSound2D(EditorWorld, SoundWave, 0.25f, 1.0f, 0.0f, nullptr, false, false);
    Probe->SetBoolField(TEXT("audio_component_created"), AudioComponent != nullptr);
    if (AudioComponent == nullptr)
    {
        return Fail(TEXT("UGameplayStatics::CreateSound2D returned null"));
    }

    ON_SCOPE_EXIT
    {
        if (AudioComponent)
        {
            AudioComponent->Stop();
            AudioComponent->DestroyComponent();
        }
    };

    Probe->SetStringField(TEXT("initial_play_state"), CodexAudioPlayStateToString(AudioComponent->GetPlayState()));
    Probe->SetBoolField(TEXT("initial_is_playing"), AudioComponent->IsPlaying());

    AudioComponent->Play(0.0f);
    const bool bImmediateIsPlaying = AudioComponent->IsPlaying();
    const EAudioComponentPlayState StateAfterPlay = AudioComponent->GetPlayState();
    Probe->SetBoolField(TEXT("play_called"), true);
    Probe->SetBoolField(TEXT("immediate_is_playing"), bImmediateIsPlaying);
    Probe->SetStringField(TEXT("play_state_after_play"), CodexAudioPlayStateToString(StateAfterPlay));

    FPlatformProcess::Sleep(0.10);
    const bool bPostWaitIsPlaying = AudioComponent->IsPlaying();
    const EAudioComponentPlayState StateAfterWait = AudioComponent->GetPlayState();
    Probe->SetBoolField(TEXT("post_wait_is_playing"), bPostWaitIsPlaying);
    Probe->SetStringField(TEXT("play_state_after_wait"), CodexAudioPlayStateToString(StateAfterWait));

    AudioComponent->Stop();
    const bool bStoppedAfterStop = !AudioComponent->IsPlaying();
    const EAudioComponentPlayState StateAfterStop = AudioComponent->GetPlayState();
    Probe->SetBoolField(TEXT("stop_called"), true);
    Probe->SetBoolField(TEXT("stopped_after_stop"), bStoppedAfterStop);
    Probe->SetStringField(TEXT("play_state_after_stop"), CodexAudioPlayStateToString(StateAfterStop));

    if ((bImmediateIsPlaying || bPostWaitIsPlaying) && bStoppedAfterStop)
    {
        Probe->SetStringField(TEXT("status"), TEXT("checked"));
        Probe->SetStringField(TEXT("coverage_note"), TEXT("This proves live editor runtime playback state transitions for the imported SoundWave through UAudioComponent. It does not capture audible output or judge subjective mix quality."));
    }
    else
    {
        Probe->SetStringField(TEXT("status"), TEXT("failed"));
        Probe->SetStringField(TEXT("reason"), TEXT("UAudioComponent did not report a playing state after Play followed by a stopped state after Stop"));
    }
    return Probe;
}

TSharedRef<FJsonObject> CodexRenderSoundLivePlaybackProbeImage(
    USoundWave* SoundWave,
    const FString& OutputDir,
    TSharedPtr<FJsonObject>& OutPlaybackProbe)
{
    const FString AssetPathText = IsValid(SoundWave) ? SoundWave->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("sound_live_playback_probe"), AssetPathText, TEXT("live_editor_audio_component"));
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("renderer"), TEXT("UAudioComponent playback probe + imported PCM waveform raster"));

    OutPlaybackProbe = CodexRunSoundWavePlaybackProbe(SoundWave);
    Image->SetObjectField(TEXT("playback_probe"), OutPlaybackProbe.ToSharedRef());

    FString ProbeStatus;
    if (!OutPlaybackProbe->TryGetStringField(TEXT("status"), ProbeStatus) || ProbeStatus != TEXT("checked"))
    {
        FString Reason;
        OutPlaybackProbe->TryGetStringField(TEXT("reason"), Reason);
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Reason.IsEmpty() ? TEXT("Live audio playback probe did not pass") : Reason);
        return Image;
    }
    if (!IsValid(SoundWave))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("SoundWave could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    TArray<uint8> RawPcmData;
    uint32 SampleRate = 0;
    uint16 NumChannels = 0;
    if (!SoundWave->GetImportedSoundWaveData(RawPcmData, SampleRate, NumChannels) || RawPcmData.Num() <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("USoundWave.GetImportedSoundWaveData did not expose imported PCM data for the playback probe raster"));
        return Image;
    }
    if (SampleRate == 0 || NumChannels == 0 || RawPcmData.Num() < static_cast<int32>(sizeof(int16)))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Imported PCM metadata is invalid"));
        return Image;
    }

    const int32 TotalSamples = RawPcmData.Num() / static_cast<int32>(sizeof(int16));
    const int32 FrameCount = TotalSamples / static_cast<int32>(NumChannels);
    if (FrameCount <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Imported PCM data contains no complete frames"));
        return Image;
    }

    const int16* Samples = reinterpret_cast<const int16*>(RawPcmData.GetData());
    int32 ClippedSampleCount = 0;
    int32 PeakAbsSample = 0;
    double SumSquares = 0.0;
    for (int32 SampleIndex = 0; SampleIndex < TotalSamples; ++SampleIndex)
    {
        const int32 Value = static_cast<int32>(Samples[SampleIndex]);
        const int32 AbsValue = FMath::Abs(Value);
        PeakAbsSample = FMath::Max(PeakAbsSample, AbsValue);
        if (AbsValue >= 32767)
        {
            ++ClippedSampleCount;
        }
        const double Normalized = static_cast<double>(Value) / 32768.0;
        SumSquares += Normalized * Normalized;
    }

    constexpr int32 Width = 1024;
    constexpr int32 HeaderHeight = 30;
    const int32 DrawnChannelCount = FMath::Clamp(static_cast<int32>(NumChannels), 1, 8);
    const int32 LaneHeight = 86;
    const int32 Height = HeaderHeight + DrawnChannelCount * LaneHeight;
    constexpr int32 MarginX = 20;
    FImage Raster(Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(246, 247, 243, 255);
    }

    CodexDrawFilledRect(Pixels, Width, Height, FIntPoint(0, 0), FIntPoint(Width - 1, HeaderHeight - 1), FColor(42, 135, 83, 255));
    const FColor CenterColor(186, 188, 183, 255);
    const FColor WaveColor(32, 88, 146, 255);
    const FColor PeakColor(30, 130, 80, 255);
    for (int32 ChannelIndex = 0; ChannelIndex < DrawnChannelCount; ++ChannelIndex)
    {
        const int32 LaneTop = HeaderHeight + ChannelIndex * LaneHeight;
        const int32 CenterY = LaneTop + LaneHeight / 2;
        const int32 AmplitudePixels = FMath::Max(1, LaneHeight / 2 - 10);
        CodexDrawLine(Pixels, Width, Height, FIntPoint(MarginX, CenterY), FIntPoint(Width - MarginX - 1, CenterY), CenterColor, 1);

        for (int32 X = MarginX; X < Width - MarginX; ++X)
        {
            const double StartRatio = static_cast<double>(X - MarginX) / static_cast<double>(Width - MarginX * 2);
            const double EndRatio = static_cast<double>(X - MarginX + 1) / static_cast<double>(Width - MarginX * 2);
            const int32 StartFrame = FMath::Clamp(FMath::FloorToInt(StartRatio * FrameCount), 0, FrameCount - 1);
            const int32 EndFrame = FMath::Clamp(FMath::Max(StartFrame + 1, FMath::CeilToInt(EndRatio * FrameCount)), 1, FrameCount);
            int32 MinValue = 0;
            int32 MaxValue = 0;
            for (int32 FrameIndex = StartFrame; FrameIndex < EndFrame; ++FrameIndex)
            {
                const int32 SampleIndex = FrameIndex * static_cast<int32>(NumChannels) + ChannelIndex;
                if (SampleIndex >= TotalSamples)
                {
                    continue;
                }
                const int32 Value = static_cast<int32>(Samples[SampleIndex]);
                MinValue = FMath::Min(MinValue, Value);
                MaxValue = FMath::Max(MaxValue, Value);
            }

            const int32 Y0 = CenterY - FMath::RoundToInt((static_cast<double>(MaxValue) / 32768.0) * AmplitudePixels);
            const int32 Y1 = CenterY - FMath::RoundToInt((static_cast<double>(MinValue) / 32768.0) * AmplitudePixels);
            CodexDrawLine(Pixels, Width, Height, FIntPoint(X, Y0), FIntPoint(X, Y1), WaveColor, 1);
        }
        const int32 PeakY = CenterY - FMath::RoundToInt((static_cast<double>(PeakAbsSample) / 32768.0) * AmplitudePixels);
        CodexDrawLine(Pixels, Width, Height, FIntPoint(MarginX, PeakY), FIntPoint(Width - MarginX - 1, PeakY), PeakColor, 1);
    }

    FString PackageName = SoundWave->GetOutermost() ? SoundWave->GetOutermost()->GetName() : SoundWave->GetPathName();
    int32 ObjectDelimiterIndex = INDEX_NONE;
    if (PackageName.FindChar(TEXT('.'), ObjectDelimiterIndex))
    {
        PackageName = PackageName.Left(ObjectDelimiterIndex);
    }
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_live_audio_playback_probe")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    const double DurationSeconds = static_cast<double>(FrameCount) / static_cast<double>(SampleRate);
    const double PeakLevel = static_cast<double>(PeakAbsSample) / 32768.0;
    const double RmsLevel = FMath::Sqrt(SumSquares / static_cast<double>(TotalSamples));
    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Width);
    Image->SetNumberField(TEXT("height"), Height);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("sample_rate"), SampleRate);
    Image->SetNumberField(TEXT("num_channels"), NumChannels);
    Image->SetNumberField(TEXT("drawn_channels"), DrawnChannelCount);
    Image->SetNumberField(TEXT("frame_count"), FrameCount);
    Image->SetNumberField(TEXT("duration_seconds"), DurationSeconds);
    Image->SetNumberField(TEXT("raw_pcm_bytes"), RawPcmData.Num());
    Image->SetNumberField(TEXT("peak_abs_sample"), PeakAbsSample);
    Image->SetNumberField(TEXT("peak_level"), PeakLevel);
    Image->SetNumberField(TEXT("rms_level"), RmsLevel);
    Image->SetNumberField(TEXT("clipped_sample_count"), ClippedSampleCount);
    Image->SetStringField(TEXT("source"), TEXT("Live UAudioComponent playback state plus USoundWave.GetImportedSoundWaveData imported PCM"));
    CodexWriteImageColorStats(Image, CodexMeasureImageColorStats(Raster));
    return Image;
}

bool CodexIsBlankPreviewImage(const FImageView& Image)
{
    const FCodexImageColorStats Stats = CodexMeasureImageColorStats(Image);
    return Stats.VisiblePixelCount < 16;
}

} // namespace CodexAssetAutomation::BPLibraryPrivate
