#pragma once

#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "HAL/CriticalSection.h"
#include "Math/RandomStream.h"
#include <atomic>
#include "CarDriveEngineSoundComponent.generated.h"

class FCarDriveEngineSampleBank;

/** Bir motorun ses karakteri. Değerler oyun başında okunur (çalışırken değişiklik uygulanmaz). */
USTRUCT(BlueprintType)
struct FCarDriveEngineSoundProfile
{
	GENERATED_BODY()

	/** 4 zamanlı: ateşleme frekansı = devir/60 × silindir/2. */
	UPROPERTY(EditAnywhere, Category = "Engine Sound", meta = (ClampMin = "1", ClampMax = "16"))
	int32 Cylinders = 8;

	/** Ateşlemeler arası düzensizlik (V8 gurlaması). 0 = pürüzsüz. */
	UPROPERTY(EditAnywhere, Category = "Engine Sound", meta = (ClampMin = "0", ClampMax = "1"))
	float Lumpiness = 0.3f;

	/** Üst harmoniklerin oranı; yüksek = daha parlak/sert. */
	UPROPERTY(EditAnywhere, Category = "Engine Sound", meta = (ClampMin = "0", ClampMax = "0.95"))
	float HarmonicDecay = 0.6f;

	/** Ateşleme anındaki yanma gürültüsü (dizel takırtısı). */
	UPROPERTY(EditAnywhere, Category = "Engine Sound", meta = (ClampMin = "0", ClampMax = "1"))
	float CombustionNoise = 0.15f;

	/** Soft-clip miktarı; yüksek = daha hırıltılı. */
	UPROPERTY(EditAnywhere, Category = "Engine Sound", meta = (ClampMin = "0.5", ClampMax = "5"))
	float Drive = 1.6f;

	/** Rölantide / tam gazda alçak geçiren filtre kesimi (Hz). */
	UPROPERTY(EditAnywhere, Category = "Engine Sound")
	float CutoffIdle = 900.f;

	UPROPERTY(EditAnywhere, Category = "Engine Sound")
	float CutoffFull = 4500.f;

	/** Turbo ıslığı seviyesi (0 = turbo yok). */
	UPROPERTY(EditAnywhere, Category = "Engine Sound", meta = (ClampMin = "0", ClampMax = "1"))
	float Turbo = 0.f;

	UPROPERTY(EditAnywhere, Category = "Engine Sound", meta = (ClampMin = "0", ClampMax = "2"))
	float Volume = 0.8f;
};

/**
 * Asset gerektirmeyen, gerçek zamanlı sentezlenen motor sesi. Oyun thread'i SetEngineState ile devir/gaz
 * verir; ses thread'inde ateşleme darbeleri + harmonikler + yanma gürültüsü + filtre + turbo üretilir.
 */
UCLASS(ClassGroup = (Audio), meta = (BlueprintSpawnableComponent))
class CARDRIVE_API UCarDriveEngineSoundComponent : public USynthComponent
{
	GENERATED_BODY()

public:
	UCarDriveEngineSoundComponent(const FObjectInitializer& ObjectInitializer);

	/** RPMNormalized: rölanti=0, maksimum devir=1. Throttle: 0-1. */
	void SetEngineState(float RPM, float RPMNormalized, float Throttle, float MaxRPM);

	/** Kayıt bankası yüklendi mi (yoksa sentez çalar). */
	bool IsUsingSamples() const;

	/** Teşhis: ses thread'inin ürettiği buffer sayısı ve son buffer'ın tepe genliği. */
	int32 GetGeneratedBufferCount() const { return GeneratedBuffers.load(std::memory_order_relaxed); }
	float GetLastPeak() const { return LastPeak.load(std::memory_order_relaxed); }

	/** Geliştirme: sentezlenen sesi doğrudan biriktirir (miksaj/cihazdan bağımsız) ve 16-bit WAV yazar. */
	void StartDebugCapture();
	bool StopDebugCaptureToWav(const FString& FilePath);

	/** Sentez profili: kayıt bankası yoksa ya da kaydın devir aralığı dışında kullanılır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine Sound")
	FCarDriveEngineSoundProfile Profile;

	/** Kayıt klasörü adı: EngineAudio_Local/<Bank> veya EngineAudio/<Bank> (proje kökü). Boş = sadece sentez. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine Sound")
	FName SampleBank;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine Sound", meta = (ClampMin = "0", ClampMax = "3"))
	float SampleGain = 1.f;

	/** Kaydın en yüksek devri, aracın maksimum devrinin ne kadarı (kesmeye kadar çıkan dyno kaydı = 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine Sound", meta = (ClampMin = "0.2", ClampMax = "1.5"))
	float SampleMaxRPMFraction = 1.f;

protected:
	virtual void BeginPlay() override;
	virtual bool Init(int32& SampleRate) override;
	virtual int32 OnGenerateAudio(float* OutAudio, int32 NumSamples) override;

private:
	struct FGrain
	{
		double SourcePosition = 0.0;
		float Rate = 1.f;
		float Gain = 0.f;
		int32 Age = 0;
		bool bActive = false;
	};

	/** Gaz altında / gaz bırakılmış iki akış; her biri kayıtta mümkünse kesintisiz ilerler. */
	struct FGrainStream
	{
		int32 Frame = INDEX_NONE;
		float LastRate = 1.f;
	};

	void SetSampleBank(TSharedPtr<const class FCarDriveEngineSampleBank, ESPMode::ThreadSafe> Bank);
	float RenderSynthSample(const FCarDriveEngineSoundProfile& P, float CylinderCount);
	void SpawnGrain(const FCarDriveEngineSampleBank& Bank, FGrainStream& Stream, bool bOnLoad, float TargetNorm, float Gain, float& OutRawRate);

	// Oyun thread'i → ses thread'i
	std::atomic<float> TargetRPMRatio{ 0.15f };

	mutable FCriticalSection BankLock;
	TSharedPtr<const FCarDriveEngineSampleBank, ESPMode::ThreadSafe> PendingBank;

	// Ses thread'i: granüler çalma
	TSharedPtr<const FCarDriveEngineSampleBank, ESPMode::ThreadSafe> AudioBank;
	static constexpr int32 MaxGrains = 8;
	FGrain Grains[MaxGrains];
	FGrainStream OnLoadStream;
	FGrainStream OffLoadStream;
	TArray<float> GrainWindow;
	int32 SamplesUntilNextGrain = 0;
	float RPMRatio = 0.15f;
	float SynthBlend = 1.f;
	float SynthBlendTarget = 1.f;
	// Oyun thread'i → ses thread'i
	std::atomic<float> TargetRPM{ 900.f };
	std::atomic<float> TargetRPMNormalized{ 0.f };
	std::atomic<float> TargetThrottle{ 0.f };

	// Ses thread'i → oyun thread'i (teşhis)
	std::atomic<int32> GeneratedBuffers{ 0 };
	std::atomic<float> LastPeak{ 0.f };

	std::atomic<bool> bCapturing{ false };
	FCriticalSection CaptureLock;
	TArray<float> CapturedSamples;

	// Ses thread'i durumu
	FCarDriveEngineSoundProfile AudioProfile;
	FRandomStream Random{ 1337 };
	float SampleRateHz = 48000.f;
	float RPM = 900.f;
	float RPMNormalized = 0.f;
	float Throttle = 0.f;
	float FiringPhase = 0.f;
	float HalfOrderPhase = 0.f;
	float TurboPhase = 0.f;
	float PulseGain = 1.f;
	float Lowpass = 0.f;
	float DcBlockIn = 0.f;
	float DcBlockOut = 0.f;
	int32 Cylinder = 0;
};
