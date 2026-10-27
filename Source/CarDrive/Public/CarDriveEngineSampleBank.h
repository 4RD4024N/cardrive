#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"

/** Kaydın 10 ms'lik bir analiz karesi. */
struct FCarDriveEngineFrame
{
	/** Pencere merkezi (Samples içinde). */
	int32 Position = 0;
	/** Temel frekans (Hz) — yalnız oran olarak kullanılır. */
	float Pitch = 0.f;
	/** Pitch / bankanın en yüksek perdesi: ≈ devir / maksimum devir. */
	float NormPitch = 0.f;
	float LevelDb = -120.f;
	int32 File = 0;
	bool bVoiced = false;
	bool bOnLoad = false;
};

/**
 * Bir aracın motor kayıtları + devir/yük haritası. Klasördeki mono WAV'lar yüklenir, her 10 ms için
 * harmonik toplamıyla temel frekans bulunur, kareler gaz altında / gaz bırakılmış diye ayrılır.
 * Oluşturulduktan sonra değişmez (ses thread'i kilitsiz okur).
 */
class CARDRIVE_API FCarDriveEngineSampleBank
{
public:
	using FPtr = TSharedPtr<const FCarDriveEngineSampleBank, ESPMode::ThreadSafe>;

	/** EngineAudio_Local/<Bank>, yoksa EngineAudio/<Bank> (proje kökü). Kayıt yoksa nullptr. Yavaş: arka planda çağır. */
	static FPtr LoadBank(FName BankName);

	/** İstenen yük tipinde NormPitch'e en yakın karelerden rastgele birinin indeksi. */
	int32 FindNearestFrame(bool bOnLoad, float NormPitch, FRandomStream& Random) const;

	/** Aynı dosyada, Offset kare sonraki seslendirilmiş kare (yoksa INDEX_NONE). */
	int32 AdvanceFrame(int32 FrameIndex, int32 Offset) const;

	FString Describe() const;

	FString SourceDirectory;
	int32 SampleRate = 48000;
	int32 FrameHop = 480;
	TArray<float> Samples;
	TArray<FCarDriveEngineFrame> Frames;
	TArray<FIntPoint> FileRanges;
	TArray<int32> OnLoadFrames;   // NormPitch'e göre sıralı
	TArray<int32> OffLoadFrames;  // NormPitch'e göre sıralı
	float MinNormPitch = 1.f;

private:
	bool AddFile(const FString& Path);
	void AnalyzeFile(int32 FileIndex);
	void Finalize();

	/** Analiz önbelleği (Saved/EngineAudioCache): WAV boyutu + değişme zamanı aynıysa FFT analizi atlanır. */
	bool LoadAnalysisCache(const FString& WavPath, int32 FileIndex);
	void SaveAnalysisCache(const FString& WavPath, int32 FileIndex) const;
};
