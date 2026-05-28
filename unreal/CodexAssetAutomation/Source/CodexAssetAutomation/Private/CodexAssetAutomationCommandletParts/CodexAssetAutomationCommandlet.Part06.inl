    {
        for (const TSharedPtr<FJsonValue>& Image : *Images)
        {
            VisualImages.Add(Image);
        }
        return;
    }

    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("niagara_system_summary"), AssetPath, TEXT("emitters_renderers_spawn"));
    Image->SetStringField(TEXT("status"), TEXT("failed"));
    Image->SetStringField(TEXT("reason"), TEXT("CodexAssetAutomationBPLibrary.RenderNiagaraObservationImagesJson returned invalid JSON"));
    VisualImages.Add(JsonObjectValue(Image));
}

TSharedRef<FJsonObject> RenderTextureSourcePreview(UTexture2D* Texture, const FAssetData& AssetData, const FString& OutputDir)
{
    const FString AssetPath = IsValid(Texture) ? Texture->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("texture_source_preview"), AssetPath, TEXT("source"));
    if (!IsValid(Texture))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Texture could not be loaded"));
        return Image;
    }

    FImage SourceImage;
    if (!FImageUtils::GetTexture2DSourceImage(Texture, SourceImage) || SourceImage.GetNumPixels() <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Texture source image could not be extracted"));
        return Image;
    }

    FImage PreviewImage;
    constexpr int32 MaxPreviewSize = 512;
    if (SourceImage.SizeX > MaxPreviewSize || SourceImage.SizeY > MaxPreviewSize)
    {
        const double Scale = FMath::Min(static_cast<double>(MaxPreviewSize) / SourceImage.SizeX, static_cast<double>(MaxPreviewSize) / SourceImage.SizeY);
        const int32 Width = FMath::Max(1, FMath::RoundToInt(SourceImage.SizeX * Scale));
        const int32 Height = FMath::Max(1, FMath::RoundToInt(SourceImage.SizeY * Scale));
        FImageCore::ResizeImageAllocDest(SourceImage, PreviewImage, Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    }
    else
    {
        SourceImage.CopyTo(PreviewImage, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(Texture->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_source")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(PreviewImage, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), PreviewImage.SizeX);
    Image->SetNumberField(TEXT("height"), PreviewImage.SizeY);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("source_width"), SourceImage.SizeX);
    Image->SetNumberField(TEXT("source_height"), SourceImage.SizeY);
    return Image;
}

TSharedRef<FJsonObject> RenderSoundWaveformPreview(USoundWave* SoundWave, const FAssetData& AssetData, const FString& OutputDir)
{
    const FString AssetPath = IsValid(SoundWave) ? SoundWave->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("sound_waveform_preview"), AssetPath, TEXT("imported_pcm"));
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
        Image->SetStringField(TEXT("reason"), TEXT("USoundWave.GetImportedSoundWaveData did not expose imported PCM data"));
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
    const int32 DrawnChannelCount = FMath::Clamp(static_cast<int32>(NumChannels), 1, 8);
    const int32 LaneHeight = 96;
    const int32 Height = DrawnChannelCount * LaneHeight;
    constexpr int32 MarginX = 20;
    FImage Raster(Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(248, 248, 244, 255);
    }

    const FColor CenterColor(190, 190, 184, 255);
    const FColor WaveColor(34, 97, 150, 255);
    for (int32 ChannelIndex = 0; ChannelIndex < DrawnChannelCount; ++ChannelIndex)
    {
        const int32 LaneTop = ChannelIndex * LaneHeight;
        const int32 CenterY = LaneTop + LaneHeight / 2;
        const int32 AmplitudePixels = FMath::Max(1, LaneHeight / 2 - 10);
        DrawLine(Pixels, Width, Height, FIntPoint(MarginX, CenterY), FIntPoint(Width - MarginX - 1, CenterY), CenterColor, 1);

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
            DrawLine(Pixels, Width, Height, FIntPoint(X, Y0), FIntPoint(X, Y1), WaveColor, 1);
        }
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(SoundWave->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_waveform_imported_pcm")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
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
    Image->SetStringField(TEXT("source"), TEXT("USoundWave.GetImportedSoundWaveData imported PCM"));
    return Image;
}

TSharedRef<FJsonObject> RenderSoundSpectrogramPreview(USoundWave* SoundWave, const FAssetData& AssetData, const FString& OutputDir)
{
    const FString AssetPath = IsValid(SoundWave) ? SoundWave->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("sound_spectrogram_preview"), AssetPath, TEXT("imported_pcm_spectrogram"));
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
        Image->SetStringField(TEXT("reason"), TEXT("USoundWave.GetImportedSoundWaveData did not expose imported PCM data"));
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
    constexpr int32 Width = 384;
    constexpr int32 Height = 192;
    constexpr int32 FrequencyBins = 96;
    const int32 WindowSize = FMath::Clamp(FrameCount < 4096 ? 256 : 512, 64, FMath::Max(64, FrameCount));
    const int32 MaxDftBin = FMath::Max(1, WindowSize / 2);
    const double Nyquist = static_cast<double>(SampleRate) * 0.5;
    const double MaxDisplayFrequency = FMath::Min(Nyquist, 12000.0);

    TArray<double> Magnitudes;
    Magnitudes.SetNumZeroed(Width * FrequencyBins);
    double PeakMagnitude = 0.0;
    int32 PeakBin = 0;
    for (int32 X = 0; X < Width; ++X)
    {
        const double CenterRatio = Width <= 1 ? 0.0 : static_cast<double>(X) / static_cast<double>(Width - 1);
        const int32 CenterFrame = FMath::Clamp(FMath::RoundToInt(CenterRatio * static_cast<double>(FrameCount - 1)), 0, FrameCount - 1);
        const int32 StartFrame = CenterFrame - WindowSize / 2;
        for (int32 Bin = 0; Bin < FrequencyBins; ++Bin)
        {
            const double FrequencyRatio = static_cast<double>(Bin + 1) / static_cast<double>(FrequencyBins);
            const double FrequencyHz = FrequencyRatio * MaxDisplayFrequency;
            const int32 DftBin = FMath::Clamp(FMath::RoundToInt(FrequencyHz * static_cast<double>(WindowSize) / static_cast<double>(SampleRate)), 1, MaxDftBin);
            double Real = 0.0;
            double Imag = 0.0;
            double WindowTotal = 0.0;
            for (int32 N = 0; N < WindowSize; ++N)
            {
                const int32 FrameIndex = FMath::Clamp(StartFrame + N, 0, FrameCount - 1);
                double MixedSample = 0.0;
                for (int32 ChannelIndex = 0; ChannelIndex < static_cast<int32>(NumChannels); ++ChannelIndex)
                {
                    const int32 SampleIndex = FrameIndex * static_cast<int32>(NumChannels) + ChannelIndex;
                    if (SampleIndex < TotalSamples)
                    {
                        MixedSample += static_cast<double>(Samples[SampleIndex]) / 32768.0;
                    }
                }
                MixedSample /= static_cast<double>(NumChannels);
                const double Window = 0.5 - 0.5 * FMath::Cos((UE_DOUBLE_TWO_PI * static_cast<double>(N)) / static_cast<double>(FMath::Max(1, WindowSize - 1)));
                const double Phase = (UE_DOUBLE_TWO_PI * static_cast<double>(DftBin) * static_cast<double>(N)) / static_cast<double>(WindowSize);
                Real += MixedSample * Window * FMath::Cos(Phase);
                Imag -= MixedSample * Window * FMath::Sin(Phase);
                WindowTotal += Window;
            }

            const double Magnitude = FMath::Sqrt(Real * Real + Imag * Imag) / FMath::Max(WindowTotal, 1.0);
            Magnitudes[X * FrequencyBins + Bin] = Magnitude;
            if (Magnitude > PeakMagnitude)
            {
                PeakMagnitude = Magnitude;
                PeakBin = DftBin;
            }
        }
    }

    FImage Raster(Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(22, 25, 36, 255);
    }

    constexpr double DbFloor = -72.0;
    for (int32 X = 0; X < Width; ++X)
    {
        for (int32 Bin = 0; Bin < FrequencyBins; ++Bin)
        {
            const double Magnitude = Magnitudes[X * FrequencyBins + Bin];
            const double Db = 20.0 * FMath::LogX(10.0, FMath::Max(Magnitude, 1.0e-8));
            const double Normalized = FMath::Clamp((Db - DbFloor) / FMath::Abs(DbFloor), 0.0, 1.0);
            const int32 Y0 = Height - 1 - FMath::FloorToInt((static_cast<double>(Bin) / static_cast<double>(FrequencyBins)) * Height);
            const int32 Y1 = Height - 1 - FMath::FloorToInt((static_cast<double>(Bin + 1) / static_cast<double>(FrequencyBins)) * Height);
            const int32 MinY = FMath::Clamp(FMath::Min(Y0, Y1), 0, Height - 1);
            const int32 MaxY = FMath::Clamp(FMath::Max(Y0, Y1), 0, Height - 1);
            const FColor Color = SpectrogramColor(Normalized);
            for (int32 Y = MinY; Y <= MaxY; ++Y)
            {
                Pixels[static_cast<int64>(Y) * Width + X] = Color;
            }
        }
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(SoundWave->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_spectrogram_imported_pcm")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Width);
    Image->SetNumberField(TEXT("height"), Height);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("sample_rate"), SampleRate);
    Image->SetNumberField(TEXT("num_channels"), NumChannels);
    Image->SetNumberField(TEXT("frame_count"), FrameCount);
    Image->SetNumberField(TEXT("duration_seconds"), static_cast<double>(FrameCount) / static_cast<double>(SampleRate));
    Image->SetNumberField(TEXT("window_size_frames"), WindowSize);
    Image->SetNumberField(TEXT("frequency_bin_count"), FrequencyBins);
    Image->SetNumberField(TEXT("max_display_frequency_hz"), MaxDisplayFrequency);
    Image->SetNumberField(TEXT("peak_magnitude"), PeakMagnitude);
    Image->SetNumberField(TEXT("dominant_frequency_hz"), static_cast<double>(PeakBin) * static_cast<double>(SampleRate) / static_cast<double>(WindowSize));
    Image->SetStringField(TEXT("source"), TEXT("USoundWave.GetImportedSoundWaveData imported PCM deterministic short-time DFT"));
    return Image;
}

UWidgetTree* ResolveWidgetTreeForObservation(UObject* Asset, const UWidgetBlueprintGeneratedClass*& OutGeneratedClass)
{
    OutGeneratedClass = nullptr;
    if (!IsValid(Asset))
    {
        return nullptr;
    }

    if (UWidgetBlueprint* WidgetBlueprint = Cast<UWidgetBlueprint>(Asset))
    {
        OutGeneratedClass = Cast<UWidgetBlueprintGeneratedClass>(WidgetBlueprint->GeneratedClass);
        if (WidgetBlueprint->WidgetTree)
        {
            return WidgetBlueprint->WidgetTree;
        }
    }
    else
    {
        OutGeneratedClass = Cast<UWidgetBlueprintGeneratedClass>(Asset->GetClass());
    }

    return OutGeneratedClass ? OutGeneratedClass->GetWidgetTreeArchetype() : nullptr;
}

TSharedRef<FJsonObject> RenderWidgetPreview(UObject* Asset, const FAssetData& AssetData, const FString& OutputDir, const FIntPoint DrawSize, const FString& ViewName)
{
    const FString AssetPath = IsValid(Asset) ? Asset->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("widget_umg_render"), AssetPath, ViewName);
    Image->SetStringField(TEXT("renderer"), TEXT("FWidgetRenderer"));
    Image->SetNumberField(TEXT("width"), DrawSize.X);
    Image->SetNumberField(TEXT("height"), DrawSize.Y);

    if (!IsValid(Asset))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Widget asset could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }
    if (!FApp::CanEverRender())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Unreal commandlet rendering is not available; observe must run with -AllowCommandletRendering"));
        return Image;
    }
    if (!FSlateApplication::IsInitialized())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Slate application is not initialized in commandlet runtime; Widget Blueprint rendered previews require a live Unreal Editor runtime"));
        return Image;
    }

    const UWidgetBlueprintGeneratedClass* GeneratedClass = nullptr;
    UWidgetTree* WidgetTree = ResolveWidgetTreeForObservation(Asset, GeneratedClass);
    if (!WidgetTree || !WidgetTree->RootWidget)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Widget tree root was unavailable"));
        return Image;
    }

    const FVector2D RenderDrawSize(static_cast<double>(DrawSize.X), static_cast<double>(DrawSize.Y));
    TSharedRef<SWidget> SlateWidget = WidgetTree->RootWidget->TakeWidget();
    SlateWidget->SlatePrepass(1.0f);

    FWidgetRenderer WidgetRenderer(/*bUseGammaCorrection*/ true, /*bInClearTarget*/ true);
    UTextureRenderTarget2D* RenderTarget = FWidgetRenderer::CreateTargetFor(RenderDrawSize, TF_Bilinear, true);
    if (!RenderTarget)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("FWidgetRenderer did not create a render target"));
        return Image;
    }

    RenderTarget->AddToRoot();
    WidgetRenderer.DrawWidget(RenderTarget, SlateWidget, RenderDrawSize, 0.0f, false);
    FlushRenderingCommands();

    TArray<FColor> SurfacePixels;
    FTextureRenderTargetResource* Resource = RenderTarget->GameThread_GetRenderTargetResource();
    const bool bReadPixels = Resource && Resource->ReadPixels(SurfacePixels);
    RenderTarget->RemoveFromRoot();

    if (!bReadPixels || SurfacePixels.Num() != DrawSize.X * DrawSize.Y)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Rendered widget pixels could not be read back from the render target"));
        return Image;
    }

    FImage Raster(DrawSize.X, DrawSize.Y, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (int32 Index = 0; Index < SurfacePixels.Num(); ++Index)
    {
        Pixels[Index] = SurfacePixels[Index];
    }

    if (!HasVisibleAlphaPixels(Raster))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("FWidgetRenderer returned a fully transparent or empty image"));
        return Image;
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(Asset->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_") + ViewName) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetStringField(TEXT("widget_tree"), WidgetTree->GetPathName());
    Image->SetStringField(TEXT("root_widget"), WidgetTree->RootWidget->GetPathName());
    Image->SetStringField(TEXT("generated_class"), GeneratedClass ? GeneratedClass->GetPathName() : FString());
    return Image;
}

void AppendWidgetRenderedPreviewImages(UObject* Asset, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    VisualImages.Add(JsonObjectValue(RenderWidgetPreview(Asset, AssetData, OutputDir, FIntPoint(1280, 720), TEXT("render_1280x720"))));
    VisualImages.Add(JsonObjectValue(RenderWidgetPreview(Asset, AssetData, OutputDir, FIntPoint(1920, 1080), TEXT("render_1920x1080"))));
}

TSharedRef<FJsonObject> RenderObservationThumbnail(UObject* Asset, const FAssetData& AssetData, const FString& OutputDir)
{
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("editor_thumbnail"), IsValid(Asset) ? Asset->GetPathName() : AssetData.GetObjectPathString(), TEXT("thumbnail"));

    if (!IsValid(Asset))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Asset could not be loaded"));
        return Image;
    }

    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    if (!FApp::CanEverRender() || GEditor == nullptr)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Unreal commandlet rendering is not available; observe must run with -AllowCommandletRendering and an initialized editor renderer"));
        return Image;
    }

    constexpr uint32 ThumbnailSize = 512;
    FObjectThumbnail Thumbnail;
    ThumbnailTools::RenderThumbnail(
        Asset,
        ThumbnailSize,
        ThumbnailSize,
        ThumbnailTools::EThumbnailTextureFlushMode::AlwaysFlush,
        nullptr,
        &Thumbnail
    );

    FImageView ThumbnailImage = Thumbnail.GetImage();
    if (Thumbnail.IsEmpty() || ThumbnailImage.GetNumPixels() <= 0 || ThumbnailImage.RawData == nullptr)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("UE thumbnail renderer did not return image data for this asset class"));
        return Image;
    }

    if (IsNearlyBlackImage(ThumbnailImage))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("UE thumbnail renderer returned a blank black image"));
        return Image;
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(Asset->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_thumbnail")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(ThumbnailImage, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Thumbnail.GetImageWidth());
    Image->SetNumberField(TEXT("height"), Thumbnail.GetImageHeight());
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    return Image;
}

bool IsImageImportExtension(const FString& SourceFile)
{
    const FString Extension = FPaths::GetExtension(SourceFile).ToLower();
    return Extension == TEXT("png")
        || Extension == TEXT("jpg")
        || Extension == TEXT("jpeg")
        || Extension == TEXT("bmp")
        || Extension == TEXT("exr")
        || Extension == TEXT("hdr")
        || Extension == TEXT("tga");
}

FString NormalizeImportKind(FString ImportKind)
{
    ImportKind.TrimStartAndEndInline();
    ImportKind = ImportKind.ToLower();
    ImportKind.ReplaceInline(TEXT("-"), TEXT("_"));
    return ImportKind.IsEmpty() ? TEXT("auto") : ImportKind;
}

void AppendImportedAssetRecord(UObject* ImportedAsset, TArray<UPackage*>& PackagesToSave, TArray<TSharedPtr<FJsonValue>>& ImportedAssetObjects)
{
    if (!IsValid(ImportedAsset))
    {
        return;
    }

    UPackage* ImportedPackage = ImportedAsset->GetOutermost();
    if (ImportedPackage != nullptr)
    {
        PackagesToSave.AddUnique(ImportedPackage);
    }

    TSharedRef<FJsonObject> AssetObject = MakeShared<FJsonObject>();
    AssetObject->SetStringField(TEXT("object_path"), ImportedAsset->GetPathName());
    AssetObject->SetStringField(TEXT("package"), ImportedPackage != nullptr ? ImportedPackage->GetName() : FString());
    AssetObject->SetStringField(TEXT("asset_class"), ImportedAsset->GetClass() ? ImportedAsset->GetClass()->GetName() : FString());
    AssetObject->SetStringField(TEXT("domain"), DomainForAsset(ImportedAsset));
    AppendAssetImportDataFields(AssetObject, ImportedAsset);
    if (ImportedPackage != nullptr)
    {
        AssetObject->SetStringField(TEXT("package_file"), FPackageName::LongPackageNameToFilename(ImportedPackage->GetName(), FPackageName::GetAssetPackageExtension()));
    }
    ImportedAssetObjects.Add(JsonObjectValue(AssetObject));
}

bool ResolveAuthorAssetPath(const FString& InputAssetPath, FString& OutPackageName, FString& OutAssetName, FString& OutFailureReason)
{
    FString AssetPath = InputAssetPath;
    AssetPath.TrimStartAndEndInline();
    if (!AssetPath.StartsWith(TEXT("/Game/")))
    {
        OutFailureReason = TEXT("Authored asset path must start with /Game/");
        return false;
    }

    OutPackageName = NormalizePackageName(AssetPath);
    FText PackageNameReason;
    if (!FPackageName::IsValidLongPackageName(OutPackageName, false, &PackageNameReason))
    {
        OutFailureReason = FString::Printf(TEXT("Invalid authored package name: %s"), *PackageNameReason.ToString());
        return false;
    }

    OutAssetName = FPackageName::GetLongPackageAssetName(OutPackageName);
    if (OutAssetName.IsEmpty() || ObjectTools::SanitizeObjectName(OutAssetName) != OutAssetName)
    {
        OutFailureReason = FString::Printf(TEXT("Invalid authored asset name: %s"), *OutAssetName);
        return false;
    }
    return true;
}

bool PrepareAuthorPackage(
    const FString& AssetPath,
    const bool bReplaceExisting,
    const UClass* ExpectedClass,
    UPackage*& OutPackage,
    UObject*& OutExistingObject,
    FString& OutPackageName,
    FString& OutAssetName,
    FString& OutFailureReason)
{
    OutPackage = nullptr;
    OutExistingObject = nullptr;
    if (!ResolveAuthorAssetPath(AssetPath, OutPackageName, OutAssetName, OutFailureReason))
    {
        return false;
    }

    FString ExistingPackageFile;
    const bool bPackageExists = FPackageName::DoesPackageExist(OutPackageName, &ExistingPackageFile);
    if (bPackageExists && !bReplaceExisting)
    {
        OutFailureReason = FString::Printf(TEXT("Destination package already exists: %s"), *OutPackageName);
        return false;
    }

    if (bPackageExists && bReplaceExisting && FindPackage(nullptr, *OutPackageName) == nullptr)
    {
        if (!IFileManager::Get().Delete(*ExistingPackageFile, false, true, true))
        {
            OutFailureReason = FString::Printf(TEXT("Failed to delete existing package before replacement: %s"), *ExistingPackageFile);
            return false;
        }
        OutPackage = CreatePackage(*OutPackageName);
    }
    else
    {
        OutPackage = bPackageExists ? LoadPackage(nullptr, *OutPackageName, LOAD_EditorOnly) : CreatePackage(*OutPackageName);
    }
    if (OutPackage == nullptr)
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create or load package: %s"), *OutPackageName);
        return false;
    }
    OutPackage->FullyLoad();

    OutExistingObject = StaticFindObject(UObject::StaticClass(), OutPackage, *OutAssetName);
    if (OutExistingObject != nullptr)
    {
        if (!bReplaceExisting)
        {
            OutFailureReason = FString::Printf(TEXT("Destination object already exists: %s.%s"), *OutPackageName, *OutAssetName);
            return false;
        }
        if (!OutExistingObject->IsA(ExpectedClass))
        {
            OutFailureReason = FString::Printf(
                TEXT("Destination object exists but is %s, not %s"),
                OutExistingObject->GetClass() ? *OutExistingObject->GetClass()->GetName() : TEXT("unknown"),
                ExpectedClass ? *ExpectedClass->GetName() : TEXT("expected class")
            );
            return false;
        }
    }

    return true;
}

bool MoveExistingObjectAsideForReplacement(UObject* ExistingObject, const FString& AssetName, FString& OutFailureReason)
{
    if (!IsValid(ExistingObject))
    {
        return true;
    }

    ExistingObject->ClearFlags(RF_Public | RF_Standalone);
    const FName ReplacementName = MakeUniqueObjectName(
        GetTransientPackage(),
        ExistingObject->GetClass(),
        FName(*(AssetName + TEXT("_Replaced")))
    );
    if (!ExistingObject->Rename(*ReplacementName.ToString(), GetTransientPackage(), REN_DontCreateRedirectors | REN_ForceNoResetLoaders | REN_NonTransactional))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to move existing object aside before replacement: %s"), *ExistingObject->GetPathName());
        return false;
    }
    return true;
}

bool TryReadLinearColorArray(const TArray<TSharedPtr<FJsonValue>>& Values, FLinearColor& OutColor, FString& OutFailureReason)
{
    if (Values.Num() < 3 || Values.Num() > 4)
    {
        OutFailureReason = TEXT("Expected color array with 3 or 4 numbers");
        return false;
    }

    double Components[4] = {0.0, 0.0, 0.0, 1.0};
    for (int32 Index = 0; Index < Values.Num(); ++Index)
    {
        if (!Values[Index].IsValid() || Values[Index]->Type != EJson::Number)
        {
            OutFailureReason = TEXT("Color array contains a non-numeric value");
            return false;
        }
        Components[Index] = Values[Index]->AsNumber();
    }

    OutColor = FLinearColor(
        static_cast<float>(FMath::Clamp(Components[0], 0.0, 1.0)),
        static_cast<float>(FMath::Clamp(Components[1], 0.0, 1.0)),
        static_cast<float>(FMath::Clamp(Components[2], 0.0, 1.0)),
        static_cast<float>(FMath::Clamp(Components[3], 0.0, 1.0))
    );
    return true;
}

bool TryReadLinearColorValue(const TSharedPtr<FJsonValue>& Value, FLinearColor& OutColor, FString& OutFailureReason)
{
    if (!Value.IsValid() || Value->Type != EJson::Array)
    {
        OutFailureReason = TEXT("Expected color array [r,g,b,a]");
        return false;
    }
    return TryReadLinearColorArray(Value->AsArray(), OutColor, OutFailureReason);
}

bool TryReadLinearColorField(const TSharedPtr<FJsonObject>& Object, const FString& FieldName, FLinearColor& OutColor, FString& OutFailureReason)
{
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    if (!Object.IsValid() || !Object->TryGetArrayField(FieldName, Values) || Values == nullptr)
    {
        OutFailureReason = FString::Printf(TEXT("Missing color field: %s"), *FieldName);
        return false;
    }
    return TryReadLinearColorArray(*Values, OutColor, OutFailureReason);
}

template <typename ExpressionType>
ExpressionType* FindFirstMaterialExpression(UMaterial* Material)
{
    if (!Material)
    {
        return nullptr;
    }

    for (UMaterialExpression* Expression : Material->GetExpressions())
    {
        if (ExpressionType* TypedExpression = Cast<ExpressionType>(Expression))
        {
            return TypedExpression;
        }
    }
    return nullptr;
}

UMaterial* DuplicateBasicShapeMaterialTemplate(UPackage* Package, const FString& AssetName, FString& OutFailureReason)
{
    if (!Package)
    {
        OutFailureReason = TEXT("Cannot duplicate material template without a destination package");
        return nullptr;
    }

    UMaterial* TemplateMaterial = LoadObject<UMaterial>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!IsValid(TemplateMaterial))
    {
        OutFailureReason = TEXT("Failed to load engine material template: /Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
        return nullptr;
    }

    FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools"));
    IAssetTools& AssetTools = AssetToolsModule.Get();
    const FString PackagePath = FPackageName::GetLongPackagePath(Package->GetName());
    UMaterial* Material = Cast<UMaterial>(AssetTools.DuplicateAsset(AssetName, PackagePath, TemplateMaterial));
    if (!IsValid(Material))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to duplicate material template into %s"), *AssetName);
        return nullptr;
    }
    return Material;
}

UMaterialExpressionVectorParameter* AddVectorParameterExpression(UMaterial* Material, const FName ParameterName, const FLinearColor Value, const int32 X, const int32 Y)
{
    UMaterialExpressionVectorParameter* Expression = Cast<UMaterialExpressionVectorParameter>(
        UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), X, Y)
    );
    if (!Expression)
    {
        return nullptr;
    }
    Expression->Material = Material;
    Expression->ParameterName = ParameterName;
    Expression->DefaultValue = Value;
    Expression->Group = TEXT("Codex");
    Expression->UpdateMaterialExpressionGuid(true, true);
    Expression->UpdateParameterGuid(true, true);
    Material->BuildEditorParameterList();
    Expression->MarkPackageDirty();
    return Expression;
}

UMaterialExpressionScalarParameter* AddScalarParameterExpression(UMaterial* Material, const FName ParameterName, const float Value, const int32 X, const int32 Y)
{
    UMaterialExpressionScalarParameter* Expression = Cast<UMaterialExpressionScalarParameter>(
        UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), X, Y)
    );
    if (!Expression)
    {
        return nullptr;
    }
    Expression->Material = Material;
    Expression->ParameterName = ParameterName;
    Expression->DefaultValue = Value;
    Expression->Group = TEXT("Codex");
    Expression->UpdateMaterialExpressionGuid(true, true);
    Expression->UpdateParameterGuid(true, true);
    Material->BuildEditorParameterList();
    Expression->MarkPackageDirty();
    return Expression;
}

void ConnectMaterialProperty(UMaterial* Material, const EMaterialProperty Property, UMaterialExpression* Expression)
{
    UMaterialEditorOnlyData* EditorOnly = Material ? Material->GetEditorOnlyData() : nullptr;
    if (!EditorOnly || !Expression)
    {
        return;
    }

    EditorOnly->Modify();
    switch (Property)
    {
    case MP_BaseColor:
        Expression->ConnectExpression(&EditorOnly->BaseColor, 0);
        break;
    case MP_Roughness:
        Expression->ConnectExpression(&EditorOnly->Roughness, 0);
        break;
    case MP_Metallic:
        Expression->ConnectExpression(&EditorOnly->Metallic, 0);
        break;
    case MP_Specular:
        Expression->ConnectExpression(&EditorOnly->Specular, 0);
        break;
    case MP_EmissiveColor:
        Expression->ConnectExpression(&EditorOnly->EmissiveColor, 0);
        break;
    case MP_Normal:
        Expression->ConnectExpression(&EditorOnly->Normal, 0);
        break;
    case MP_Opacity:
        Expression->ConnectExpression(&EditorOnly->Opacity, 0);
        break;
    case MP_OpacityMask:
        Expression->ConnectExpression(&EditorOnly->OpacityMask, 0);
        break;
    default:
        if (FExpressionInput* Input = Material->GetExpressionInputForProperty(Property))
        {
            Expression->ConnectExpression(Input, 0);
        }
        break;
    }
    EditorOnly->MarkPackageDirty();
}

void ClearExpressionInput(FExpressionInput& Input)
{
    Input.Expression = nullptr;
    Input.OutputIndex = 0;
    Input.InputName = NAME_None;
    Input.Mask = 0;
    Input.MaskR = 0;
    Input.MaskG = 0;
    Input.MaskB = 0;
    Input.MaskA = 0;
}

void ClearMaterialInput(FColorMaterialInput& Input)
{
    ClearExpressionInput(Input);
    Input.UseConstant = 0;
    Input.Constant = FLinearColor::Black;
}

void ClearMaterialInput(FScalarMaterialInput& Input)
{
    ClearExpressionInput(Input);
    Input.UseConstant = 0;
    Input.Constant = 0.0f;
}

void ClearMaterialInput(FVectorMaterialInput& Input)
{
    ClearExpressionInput(Input);
    Input.UseConstant = 0;
    Input.Constant = FVector3f::ZeroVector;
}

void ClearMaterialInput(FVector2MaterialInput& Input)
{
    ClearExpressionInput(Input);
    Input.UseConstant = 0;
    Input.Constant = FVector2f::ZeroVector;
}

void ClearMaterialInput(FShadingModelMaterialInput& Input)
{
    ClearExpressionInput(Input);
}

void ClearMaterialInput(FSubstrateMaterialInput& Input)
{
    ClearExpressionInput(Input);
}

void ClearMaterialInput(FMaterialAttributesInput& Input)
{
    ClearExpressionInput(Input);
    Input.PropertyConnectedMask = 0;
}

void ClearMaterialRootInputs(UMaterialEditorOnlyData* EditorOnly)
{
    if (!EditorOnly)
    {
        return;
    }

    ClearMaterialInput(EditorOnly->BaseColor);
    ClearMaterialInput(EditorOnly->Metallic);
    ClearMaterialInput(EditorOnly->Specular);
    ClearMaterialInput(EditorOnly->Roughness);
    ClearMaterialInput(EditorOnly->Anisotropy);
    ClearMaterialInput(EditorOnly->Normal);
    ClearMaterialInput(EditorOnly->Tangent);
    ClearMaterialInput(EditorOnly->EmissiveColor);
    ClearMaterialInput(EditorOnly->Opacity);
    ClearMaterialInput(EditorOnly->OpacityMask);
    ClearMaterialInput(EditorOnly->WorldPositionOffset);
    ClearMaterialInput(EditorOnly->Displacement);
    ClearMaterialInput(EditorOnly->SubsurfaceColor);
    ClearMaterialInput(EditorOnly->ClearCoat);
    ClearMaterialInput(EditorOnly->ClearCoatRoughness);
    ClearMaterialInput(EditorOnly->AmbientOcclusion);
    ClearMaterialInput(EditorOnly->Refraction);
    ClearMaterialInput(EditorOnly->MaterialAttributes);
    ClearMaterialInput(EditorOnly->PixelDepthOffset);
    ClearMaterialInput(EditorOnly->ShadingModelFromMaterialExpression);
    ClearMaterialInput(EditorOnly->SurfaceThickness);
    ClearMaterialInput(EditorOnly->FrontMaterial);

    for (FVector2MaterialInput& CustomizedUv : EditorOnly->CustomizedUVs)
    {
        ClearMaterialInput(CustomizedUv);
    }
}

void ResetAuthoredMaterialGraph(UMaterial* Material)
{
