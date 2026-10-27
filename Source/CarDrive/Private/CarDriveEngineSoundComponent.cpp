#include "CarDriveEngineSoundComponent.h"
#include "CarDriveEngineSampleBank.h"

#include "Async/Async.h"
#include "Misc/FileHelper.h"
#include "Misc/ScopeLock.h"

namespace CarDriveEngineSound
{
	constexpr int32 NumHarmonics = 6;

	/** Silindir başına sabit vuruş farkı (-1..1); her motor kendi "imzasını" taşır. */
	float CylinderAccent(int32 Index)
	{
		const uint32 Hash = (static_cast<uint32>(Index) + 1u) * 2654435761u;
		return static_cast<float>((Hash >> 8) & 0xFFFF) / 32767.5f - 1.f;
	}

	float Smoothing(float TimeConstantSeconds, float SampleRate)
	{
		return 1.f - FMath::Exp(-1.f / (TimeConstantSeconds * SampleRate));
	}
}

UCarDriveEngineSoundComponent::UCarDriveEngineSoundComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Oyuncunun kendi aracı: 2B ses
	bAllowSpatialization = false;
	bAutoActivate = true;
	PreferredBufferLength = 512;
}

void UCarDriveEngineSoundComponent::SetEngineState(float InRPM, float InRPMNormalized, float InThrottle, float MaxRPM)
{
	TargetRPM.store(FMath::Max(0.f, InRPM), std::memory_order_relaxed);
	TargetRPMNormalized.store(FMath::Clamp(InRPMNormalized, 0.f, 1.f), std::memory_order_relaxed);
	TargetThrottle.store(FMath::Clamp(InThrottle, 0.f, 1.f), std::memory_order_relaxed);
	TargetRPMRatio.store(FMath::Clamp(InRPM / FMath::Max(1.f, MaxRPM), 0.05f, 1.1f), std::memory_order_relaxed);
}

void UCarDriveEngineSoundComponent::BeginPlay()
{
	Super::BeginPlay();

	if (SampleBank.IsNone())
	{
		return;
	}

	// Analiz (FFT) birkaç yüz ms sürer: arka planda yükle, hazır olana kadar sentez çalar
	TWeakObjectPtr<UCarDriveEngineSoundComponent> WeakThis(this);
	const FName BankName = SampleBank;
	Async(EAsyncExecution::ThreadPool, [WeakThis, BankName]()
	{
		FCarDriveEngineSampleBank::FPtr Bank = FCarDriveEngineSampleBank::LoadBank(BankName);
		AsyncTask(ENamedThreads::GameThread, [WeakThis, Bank]()
		{
			if (UCarDriveEngineSoundComponent* Component = WeakThis.Get())
			{
				Component->SetSampleBank(Bank);
			}
		});
	});
}

void UCarDriveEngineSoundComponent::SetSampleBank(FCarDriveEngineSampleBank::FPtr Bank)
{
	FScopeLock Lock(&BankLock);
	PendingBank = MoveTemp(Bank);
}

bool UCarDriveEngineSoundComponent::IsUsingSamples() const
{
	FScopeLock Lock(&BankLock);
	return PendingBank.IsValid();
}

bool UCarDriveEngineSoundComponent::Init(int32& SampleRate)
{
	NumChannels = 1;
	SampleRateHz = static_cast<float>(SampleRate);
	AudioProfile = Profile;

	// Tane: ~43 ms Hann, %50 örtüşme (toplam genlik sabit)
	const int32 GrainLength = FMath::RoundUpToPowerOfTwo(FMath::Max(256, SampleRate / 24));
	GrainWindow.SetNumUninitialized(GrainLength);
	for (int32 i = 0; i < GrainLength; ++i)
	{
		GrainWindow[i] = 0.5f - 0.5f * FMath::Cos(UE_TWO_PI * i / GrainLength);
	}
	return true;
}

float UCarDriveEngineSoundComponent::RenderSynthSample(const FCarDriveEngineSoundProfile& P, float CylinderCount)
{
	using namespace CarDriveEngineSound;

	const float FiringHz = FMath::Max(1.f, RPM / 60.f * CylinderCount * 0.5f);
	FiringPhase += FiringHz / SampleRateHz;
	if (FiringPhase >= 1.f)
	{
		FiringPhase -= 1.f;
		Cylinder = (Cylinder + 1) % FMath::Max(1, P.Cylinders);
		const float Jitter = Random.FRandRange(-0.15f, 0.15f);
		PulseGain = FMath::Max(0.2f, 1.f + P.Lumpiness * (CylinderAccent(Cylinder) * 0.6f + Jitter));
	}
	HalfOrderPhase += FiringHz * 0.5f / SampleRateHz;
	HalfOrderPhase -= FMath::FloorToFloat(HalfOrderPhase);

	// Harmonikler: gaz açıldıkça üst harmonikler güçlenir
	const float Decay = P.HarmonicDecay * (0.6f + 0.4f * Throttle);
	float Tone = 0.f;
	float Weight = 1.f;
	for (int32 k = 1; k <= NumHarmonics; ++k)
	{
		Tone += Weight * FMath::Sin(UE_TWO_PI * k * FiringPhase);
		Weight *= Decay;
	}
	// Yarım mertebe: düzensiz motorlarda (V8) "gurlama"
	Tone += P.Lumpiness * 0.7f * FMath::Sin(UE_TWO_PI * HalfOrderPhase);

	// Her ateşlemede sönümlenen yanma gürültüsü
	const float Burst = FMath::Exp(-FiringPhase * 7.f);
	const float Noise = Random.FRandRange(-1.f, 1.f) * P.CombustionNoise * Burst * (0.5f + Throttle);

	float Sample = (Tone * 0.45f + Noise) * PulseGain;
	Sample = FMath::Tanh(Sample * P.Drive * (0.6f + 0.7f * Throttle));

	// Devir/gaz ile açılan alçak geçiren filtre (tek kutup)
	const float Cutoff = FMath::Lerp(P.CutoffIdle, P.CutoffFull, FMath::Clamp(Throttle * 0.7f + RPMNormalized * 0.3f, 0.f, 1.f));
	Lowpass += (Sample - Lowpass) * (1.f - FMath::Exp(-UE_TWO_PI * Cutoff / SampleRateHz));

	// DC engelleme (soft-clip asimetrisi)
	const float Filtered = Lowpass - DcBlockIn + 0.995f * DcBlockOut;
	DcBlockIn = Lowpass;
	DcBlockOut = Filtered;

	// Turbo ıslığı: devir ve gazla yükselir
	TurboPhase += (1800.f + RPMNormalized * 6500.f) / SampleRateHz;
	TurboPhase -= FMath::FloorToFloat(TurboPhase);
	const float Whistle = FMath::Sin(UE_TWO_PI * TurboPhase) * P.Turbo * Throttle * RPMNormalized * 0.12f;

	const float Gain = P.Volume * (0.35f + 0.65f * Throttle) * (0.65f + 0.35f * RPMNormalized);
	return (Filtered + Whistle) * Gain * 0.5f;
}

void UCarDriveEngineSoundComponent::SpawnGrain(const FCarDriveEngineSampleBank& Bank, FGrainStream& Stream, bool bOnLoad, float TargetNorm, float Gain, float& OutRawRate)
{
	const int32 GrainLength = GrainWindow.Num();
	const int32 Hop = GrainLength / 2;

	// Önce kayıtta doğal sırayla devam etmeyi dene (en gerçekçi); devir uymuyorsa en yakın kareye atla
	int32 Frame = INDEX_NONE;
	if (Stream.Frame != INDEX_NONE)
	{
		const float SourceAdvance = Hop * Stream.LastRate * Bank.SampleRate / SampleRateHz;
		const int32 Candidate = Bank.AdvanceFrame(Stream.Frame, FMath::Max(1, FMath::RoundToInt(SourceAdvance / Bank.FrameHop)));
		if (Candidate != INDEX_NONE && Bank.Frames[Candidate].bOnLoad == bOnLoad
			&& FMath::Abs(Bank.Frames[Candidate].NormPitch - TargetNorm) < TargetNorm * 0.05f)
		{
			Frame = Candidate;
		}
	}
	if (Frame == INDEX_NONE)
	{
		Frame = Bank.FindNearestFrame(bOnLoad, TargetNorm, Random);
	}
	if (Frame == INDEX_NONE)
	{
		OutRawRate = 1.f;
		return;
	}

	const FCarDriveEngineFrame& Source = Bank.Frames[Frame];
	OutRawRate = TargetNorm / FMath::Max(0.01f, Source.NormPitch);
	const float Rate = FMath::Clamp(OutRawRate, 0.4f, 2.2f) * Bank.SampleRate / SampleRateHz;
	Stream.Frame = Frame;
	Stream.LastRate = Rate;

	// Tanenin kaydın (dosyanın) dışına taşmaması için başlangıcı sınırla
	const FIntPoint Range = Bank.FileRanges[Source.File];
	const double Length = GrainLength * Rate;
	const double Start = FMath::Clamp(Source.Position - Length * 0.5, static_cast<double>(Range.X), Range.Y - Length - 2.0);
	if (Start < Range.X)
	{
		return;
	}

	for (FGrain& Grain : Grains)
	{
		if (!Grain.bActive)
		{
			Grain.bActive = true;
			Grain.SourcePosition = Start;
			Grain.Rate = Rate;
			Grain.Gain = Gain;
			Grain.Age = 0;
			return;
		}
	}
}

int32 UCarDriveEngineSoundComponent::OnGenerateAudio(float* OutAudio, int32 NumSamples)
{
	using namespace CarDriveEngineSound;

	const FCarDriveEngineSoundProfile& P = AudioProfile;
	const float GoalRPM = TargetRPM.load(std::memory_order_relaxed);
	const float GoalRPMNorm = TargetRPMNormalized.load(std::memory_order_relaxed);
	const float GoalThrottle = TargetThrottle.load(std::memory_order_relaxed);
	const float GoalRPMRatio = TargetRPMRatio.load(std::memory_order_relaxed);

	{
		// Yeni banka (araç değişimi / yükleme bitti): buffer başında bir kez al
		FScopeLock Lock(&BankLock);
		AudioBank = PendingBank;
	}
	const FCarDriveEngineSampleBank* Bank = AudioBank.Get();
	const int32 GrainLength = GrainWindow.Num();

	// Oyun thread'i ~60 Hz günceller; örnek başına yumuşatma tıklamayı önler.
	const float RPMSmooth = Smoothing(0.03f, SampleRateHz);
	const float ThrottleSmooth = Smoothing(0.06f, SampleRateHz);
	const float BlendSmooth = Smoothing(0.15f, SampleRateHz);
	const float CylinderCount = static_cast<float>(FMath::Max(1, P.Cylinders));
	float Peak = 0.f;

	for (int32 i = 0; i < NumSamples; ++i)
	{
		RPM += (GoalRPM - RPM) * RPMSmooth;
		RPMNormalized += (GoalRPMNorm - RPMNormalized) * RPMSmooth;
		RPMRatio += (GoalRPMRatio - RPMRatio) * RPMSmooth;
		Throttle += (GoalThrottle - Throttle) * ThrottleSmooth;

		const float SynthSample = RenderSynthSample(P, CylinderCount);
		float Output = SynthSample;

		if (Bank && GrainLength > 0)
		{
			if (--SamplesUntilNextGrain <= 0)
			{
				SamplesUntilNextGrain = GrainLength / 2;
				// Gaz altında / bırakılmış akışlar gaza göre karışır
				const float OnWeight = FMath::SmoothStep(0.1f, 0.6f, Throttle);
				// Bankanın perdesi kaydın zirvesine göre normalize; zirve aracın hangi devrine denk geliyorsa ona ölçekle
				const float TargetNorm = RPMRatio / FMath::Max(0.2f, SampleMaxRPMFraction);
				float OnRate = 1.f, OffRate = 1.f;
				if (OnWeight > 0.01f)
				{
					SpawnGrain(*Bank, OnLoadStream, true, TargetNorm, OnWeight, OnRate);
				}
				if (OnWeight < 0.99f)
				{
					SpawnGrain(*Bank, OffLoadStream, false, TargetNorm, 1.f - OnWeight, OffRate);
				}
				// Kaydın kapsamadığı devirde (perde ×2'den fazla kaydırılıyorsa) sentez devreye girer;
				// dyno kayıtlarında rölanti yok, aşağı perdelenmiş kayıt saf sentezden daha doğal duyuluyor
				const float RawRate = OnWeight >= 0.5f ? OnRate : OffRate;
				const float Mismatch = FMath::Abs(FMath::Loge(FMath::Max(0.01f, RawRate)));
				SynthBlendTarget = FMath::Clamp((Mismatch - 0.69f) / 0.4f, 0.f, 1.f);
			}

			float Granular = 0.f;
			for (FGrain& Grain : Grains)
			{
				if (!Grain.bActive)
				{
					continue;
				}
				const double Position = Grain.SourcePosition + Grain.Age * static_cast<double>(Grain.Rate);
				const int32 Index = static_cast<int32>(Position);
				const float Frac = static_cast<float>(Position - Index);
				const float Value = FMath::Lerp(Bank->Samples[Index], Bank->Samples[Index + 1], Frac);
				Granular += Value * GrainWindow[Grain.Age] * Grain.Gain;
				if (++Grain.Age >= GrainLength)
				{
					Grain.bActive = false;
				}
			}

			SynthBlend += (SynthBlendTarget - SynthBlend) * BlendSmooth;
			const float SampleLevel = SampleGain * P.Volume * (0.55f + 0.45f * Throttle);
			Output = Granular * SampleLevel * (1.f - SynthBlend) + SynthSample * SynthBlend;
		}

		// Yumuşak sınırlayıcı: ~0.5 altında neredeyse doğrusal, tepelerde kırpma yerine yuvarlar
		OutAudio[i] = FMath::Tanh(Output);
		Peak = FMath::Max(Peak, FMath::Abs(OutAudio[i]));
	}

	GeneratedBuffers.fetch_add(1, std::memory_order_relaxed);
	LastPeak.store(Peak, std::memory_order_relaxed);

	if (bCapturing.load(std::memory_order_relaxed))
	{
		FScopeLock Lock(&CaptureLock);
		CapturedSamples.Append(OutAudio, NumSamples);
	}
	return NumSamples;
}

void UCarDriveEngineSoundComponent::StartDebugCapture()
{
	FScopeLock Lock(&CaptureLock);
	CapturedSamples.Reset();
	bCapturing.store(true, std::memory_order_relaxed);
}

bool UCarDriveEngineSoundComponent::StopDebugCaptureToWav(const FString& FilePath)
{
	bCapturing.store(false, std::memory_order_relaxed);

	TArray<int16> Pcm;
	{
		FScopeLock Lock(&CaptureLock);
		Pcm.Reserve(CapturedSamples.Num());
		for (const float Sample : CapturedSamples)
		{
			Pcm.Add(static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 32767.f));
		}
		CapturedSamples.Reset();
	}

	// RIFF/WAVE, PCM 16-bit mono
	const uint32 SampleRate = static_cast<uint32>(SampleRateHz);
	const uint32 DataBytes = static_cast<uint32>(Pcm.Num() * sizeof(int16));
	TArray<uint8> File;
	auto Write32 = [&File](uint32 V) { File.Append(reinterpret_cast<const uint8*>(&V), 4); };
	auto Write16 = [&File](uint16 V) { File.Append(reinterpret_cast<const uint8*>(&V), 2); };
	auto WriteTag = [&File](const char* Tag) { File.Append(reinterpret_cast<const uint8*>(Tag), 4); };

	WriteTag("RIFF"); Write32(36 + DataBytes); WriteTag("WAVE");
	WriteTag("fmt "); Write32(16); Write16(1); Write16(1); Write32(SampleRate); Write32(SampleRate * 2); Write16(2); Write16(16);
	WriteTag("data"); Write32(DataBytes);
	File.Append(reinterpret_cast<const uint8*>(Pcm.GetData()), DataBytes);

	return FFileHelper::SaveArrayToFile(File, *FilePath);
}
