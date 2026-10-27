#include "CarDriveEngineSampleBank.h"
#include "CarDrive.h"

#include "Algo/BinarySearch.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace CarDriveEngineBank
{
	constexpr int32 AnalysisRate = 12000;   // analiz için seyreltilmiş örnekleme
	constexpr int32 WindowSize = 2048;      // ~170 ms
	constexpr int32 FftSize = 4096;
	constexpr int32 NumHarmonics = 8;
	constexpr float MinPitchHz = 30.f;
	constexpr float MaxPitchHz = 700.f;
	constexpr float ContinuityPenalty = 2.5f;  // perde sıçramasına ceza (ln oranı başına)
	constexpr float VoicedConfidence = 2.2f;   // harmonik toplam / ortalama spektrum
	constexpr float SilenceDb = -45.f;

	void Fft(TArray<float>& Re, TArray<float>& Im)
	{
		const int32 N = Re.Num();
		for (int32 i = 1, j = 0; i < N; ++i)
		{
			int32 Bit = N >> 1;
			for (; j & Bit; Bit >>= 1)
			{
				j ^= Bit;
			}
			j ^= Bit;
			if (i < j)
			{
				Swap(Re[i], Re[j]);
				Swap(Im[i], Im[j]);
			}
		}
		for (int32 Len = 2; Len <= N; Len <<= 1)
		{
			const double Angle = -2.0 * UE_DOUBLE_PI / Len;
			const float StepRe = static_cast<float>(FMath::Cos(Angle));
			const float StepIm = static_cast<float>(FMath::Sin(Angle));
			for (int32 i = 0; i < N; i += Len)
			{
				float WRe = 1.f, WIm = 0.f;
				for (int32 k = 0; k < Len / 2; ++k)
				{
					const int32 A = i + k, B = i + k + Len / 2;
					const float VRe = Re[B] * WRe - Im[B] * WIm;
					const float VIm = Re[B] * WIm + Im[B] * WRe;
					Re[B] = Re[A] - VRe; Im[B] = Im[A] - VIm;
					Re[A] += VRe; Im[A] += VIm;
					const float NextRe = WRe * StepRe - WIm * StepIm;
					WIm = WRe * StepIm + WIm * StepRe;
					WRe = NextRe;
				}
			}
		}
	}

	bool ParseWav(const TArray<uint8>& Data, TArray<float>& Out, int32& OutRate)
	{
		auto Read16 = [&Data](int32 At) { return static_cast<int32>(Data[At] | (Data[At + 1] << 8)); };
		auto Read32 = [&Data](int32 At) { return static_cast<int32>(Data[At] | (Data[At + 1] << 8) | (Data[At + 2] << 16) | (Data[At + 3] << 24)); };

		if (Data.Num() < 44 || FMemory::Memcmp(Data.GetData(), "RIFF", 4) != 0 || FMemory::Memcmp(Data.GetData() + 8, "WAVE", 4) != 0)
		{
			return false;
		}

		int32 Channels = 0, Bits = 0, Format = 0;
		for (int32 At = 12; At + 8 <= Data.Num();)
		{
			const int32 Size = Read32(At + 4);
			const uint8* Id = Data.GetData() + At;
			if (FMemory::Memcmp(Id, "fmt ", 4) == 0)
			{
				Format = Read16(At + 8);
				Channels = Read16(At + 10);
				OutRate = Read32(At + 12);
				Bits = Read16(At + 22);
			}
			else if (FMemory::Memcmp(Id, "data", 4) == 0)
			{
				if (Format != 1 || Bits != 16 || Channels <= 0)
				{
					return false;
				}
				const int32 Frames = FMath::Min(Size, Data.Num() - At - 8) / (2 * Channels);
				Out.SetNumUninitialized(Frames);
				const int16* Pcm = reinterpret_cast<const int16*>(Data.GetData() + At + 8);
				for (int32 i = 0; i < Frames; ++i)
				{
					int32 Sum = 0;
					for (int32 c = 0; c < Channels; ++c)
					{
						Sum += Pcm[i * Channels + c];
					}
					Out[i] = static_cast<float>(Sum) / (32768.f * Channels);
				}
				return true;
			}
			At += 8 + Size + (Size & 1);
		}
		return false;
	}

	float Median(TArray<float> Values)
	{
		if (Values.Num() == 0)
		{
			return 0.f;
		}
		Values.Sort();
		return Values[Values.Num() / 2];
	}

	// Güçlü referans: araç değişince (eski bileşen yok edilir) yeniden analiz edilmesin. Banka başına ~10-15 MB.
	FCriticalSection CacheLock;
	TMap<FName, FCarDriveEngineSampleBank::FPtr> Cache;
}

FCarDriveEngineSampleBank::FPtr FCarDriveEngineSampleBank::LoadBank(FName BankName)
{
	using namespace CarDriveEngineBank;

	// Yüklemeler sıralı: önceden yükleme ile bileşenin isteği aynı bankayı iki kez analiz etmesin
	static FCriticalSection LoadLock;
	FScopeLock LoadScope(&LoadLock);

	{
		FScopeLock Lock(&CacheLock);
		if (const FPtr* Cached = Cache.Find(BankName))
		{
			return *Cached;
		}
	}

	for (const TCHAR* Root : { TEXT("EngineAudio_Local"), TEXT("EngineAudio") })
	{
		const FString Directory = FPaths::ProjectDir() / Root / BankName.ToString();
		TArray<FString> Files;
		IFileManager::Get().FindFiles(Files, *(Directory / TEXT("*.wav")), true, false);
		if (Files.Num() == 0)
		{
			continue;
		}
		Files.Sort();

		TSharedPtr<FCarDriveEngineSampleBank, ESPMode::ThreadSafe> Bank = MakeShared<FCarDriveEngineSampleBank, ESPMode::ThreadSafe>();
		Bank->SourceDirectory = Directory;
		for (const FString& File : Files)
		{
			if (!Bank->AddFile(Directory / File))
			{
				UE_LOG(LogCarDrive, Warning, TEXT("Motor sesi okunamadı (mono/stereo 16-bit PCM WAV olmalı): %s"), *(Directory / File));
			}
		}
		Bank->Finalize();
		if (Bank->OnLoadFrames.Num() + Bank->OffLoadFrames.Num() == 0)
		{
			UE_LOG(LogCarDrive, Warning, TEXT("Motor sesi bankasında kullanılabilir kare yok: %s"), *Directory);
			continue;
		}

		UE_LOG(LogCarDrive, Log, TEXT("Motor sesi bankası '%s': %s"), *BankName.ToString(), *Bank->Describe());
		FScopeLock Lock(&CacheLock);
		Cache.Add(BankName, Bank);
		return Bank;
	}
	return nullptr;
}

bool FCarDriveEngineSampleBank::AddFile(const FString& Path)
{
	TArray<uint8> Bytes;
	TArray<float> Mono;
	int32 Rate = 0;
	if (!FFileHelper::LoadFileToArray(Bytes, *Path) || !CarDriveEngineBank::ParseWav(Bytes, Mono, Rate))
	{
		return false;
	}
	if (FileRanges.Num() == 0)
	{
		SampleRate = Rate;
		FrameHop = Rate / 100;
	}
	else if (Rate != SampleRate)
	{
		UE_LOG(LogCarDrive, Warning, TEXT("%s: örnekleme hızı %d, bankadaki %d ile aynı olmalı"), *Path, Rate, SampleRate);
		return false;
	}

	const int32 Start = Samples.Num();
	Samples.Append(Mono);
	FileRanges.Add(FIntPoint(Start, Samples.Num()));
	if (!LoadAnalysisCache(Path, FileRanges.Num() - 1))
	{
		AnalyzeFile(FileRanges.Num() - 1);
		SaveAnalysisCache(Path, FileRanges.Num() - 1);
	}
	return true;
}

namespace CarDriveEngineBank
{
	constexpr uint32 CacheMagic = 0x43444541;  // "CDEA"
	constexpr uint32 CacheVersion = 1;          // analiz parametreleri değişince artır

	FString CachePath(const FString& WavPath)
	{
		const FString Absolute = FPaths::ConvertRelativePathToFull(WavPath);
		return FPaths::ProjectSavedDir() / TEXT("EngineAudioCache") / FString::Printf(TEXT("%08x_%s.bin"), GetTypeHash(Absolute), *FPaths::GetBaseFilename(WavPath));
	}

	/** Dosya kimliği: boyut + değişme zamanı (dosya değişirse önbellek geçersiz). */
	void FileStamp(const FString& WavPath, int64& OutSize, int64& OutTicks)
	{
		OutSize = IFileManager::Get().FileSize(*WavPath);
		OutTicks = IFileManager::Get().GetTimeStamp(*WavPath).GetTicks();
	}
}

bool FCarDriveEngineSampleBank::LoadAnalysisCache(const FString& WavPath, int32 FileIndex)
{
	using namespace CarDriveEngineBank;

	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *CachePath(WavPath), FILEREAD_Silent))
	{
		return false;
	}

	FMemoryReader Reader(Bytes);
	uint32 Magic = 0, Version = 0;
	int64 Size = 0, Ticks = 0, ExpectedSize = 0, ExpectedTicks = 0;
	int32 Count = 0;
	Reader << Magic << Version << Size << Ticks << Count;
	FileStamp(WavPath, ExpectedSize, ExpectedTicks);
	if (Magic != CacheMagic || Version != CacheVersion || Size != ExpectedSize || Ticks != ExpectedTicks || Count < 0)
	{
		return false;
	}

	const int32 Offset = FileRanges[FileIndex].X;
	for (int32 i = 0; i < Count && !Reader.IsError(); ++i)
	{
		FCarDriveEngineFrame Frame;
		int32 RelativePosition = 0;
		uint8 Flags = 0;
		Reader << RelativePosition << Frame.Pitch << Frame.LevelDb << Flags;
		Frame.Position = Offset + RelativePosition;
		Frame.File = FileIndex;
		Frame.bVoiced = (Flags & 1) != 0;
		Frame.bOnLoad = (Flags & 2) != 0;
		Frames.Add(Frame);
	}
	return !Reader.IsError();
}

void FCarDriveEngineSampleBank::SaveAnalysisCache(const FString& WavPath, int32 FileIndex) const
{
	using namespace CarDriveEngineBank;

	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	uint32 Magic = CacheMagic, Version = CacheVersion;
	int64 Size = 0, Ticks = 0;
	FileStamp(WavPath, Size, Ticks);

	TArray<const FCarDriveEngineFrame*> FileFrames;
	for (const FCarDriveEngineFrame& Frame : Frames)
	{
		if (Frame.File == FileIndex)
		{
			FileFrames.Add(&Frame);
		}
	}
	int32 Count = FileFrames.Num();
	Writer << Magic << Version << Size << Ticks << Count;

	const int32 Offset = FileRanges[FileIndex].X;
	for (const FCarDriveEngineFrame* Frame : FileFrames)
	{
		int32 RelativePosition = Frame->Position - Offset;
		float Pitch = Frame->Pitch, LevelDb = Frame->LevelDb;
		uint8 Flags = (Frame->bVoiced ? 1 : 0) | (Frame->bOnLoad ? 2 : 0);
		Writer << RelativePosition << Pitch << LevelDb << Flags;
	}
	FFileHelper::SaveArrayToFile(Bytes, *CachePath(WavPath));
}

void FCarDriveEngineSampleBank::AnalyzeFile(int32 FileIndex)
{
	using namespace CarDriveEngineBank;

	const FIntPoint Range = FileRanges[FileIndex];
	const int32 Decimation = FMath::Max(1, SampleRate / AnalysisRate);
	const float DecimatedRate = static_cast<float>(SampleRate) / Decimation;

	// Kutu filtreyle seyrelt (motor temel frekansları < 1 kHz)
	TArray<float> Low;
	Low.SetNumUninitialized((Range.Y - Range.X) / Decimation);
	for (int32 i = 0; i < Low.Num(); ++i)
	{
		float Sum = 0.f;
		for (int32 d = 0; d < Decimation; ++d)
		{
			Sum += Samples[Range.X + i * Decimation + d];
		}
		Low[i] = Sum / Decimation;
	}

	TArray<float> Window;
	Window.SetNumUninitialized(WindowSize);
	for (int32 i = 0; i < WindowSize; ++i)
	{
		Window[i] = 0.5f - 0.5f * FMath::Cos(UE_TWO_PI * i / (WindowSize - 1));
	}

	const float BinHz = DecimatedRate / FftSize;
	const int32 NumCandidates = FMath::FloorToInt(MaxPitchHz - MinPitchHz) + 1;
	TArray<float> Re, Im, Magnitude, Scores;
	Re.SetNumUninitialized(FftSize);
	Im.SetNumUninitialized(FftSize);
	Magnitude.SetNumUninitialized(FftSize / 2);
	Scores.SetNumUninitialized(NumCandidates);

	const int32 Hop = FMath::Max(1, FrameHop / Decimation);
	const int32 FirstFrame = Frames.Num();
	float PreviousPitch = 0.f;

	for (int32 Center = WindowSize / 2; Center + WindowSize / 2 < Low.Num(); Center += Hop)
	{
		FCarDriveEngineFrame Frame;
		Frame.File = FileIndex;
		Frame.Position = Range.X + Center * Decimation;

		// Seviye: orijinal örneklerden, kare uzunluğunda
		double Energy = 0.0;
		const int32 LevelStart = FMath::Max(Range.X, Frame.Position - FrameHop);
		const int32 LevelEnd = FMath::Min(Range.Y, Frame.Position + FrameHop);
		for (int32 i = LevelStart; i < LevelEnd; ++i)
		{
			Energy += Samples[i] * Samples[i];
		}
		Frame.LevelDb = 10.f * FMath::LogX(10.f, static_cast<float>(Energy / FMath::Max(1, LevelEnd - LevelStart)) + 1e-12f);

		for (int32 i = 0; i < FftSize; ++i)
		{
			Re[i] = i < WindowSize ? Low[Center - WindowSize / 2 + i] * Window[i] : 0.f;
			Im[i] = 0.f;
		}
		Fft(Re, Im);
		double MeanMagnitude = 0.0;
		for (int32 k = 0; k < FftSize / 2; ++k)
		{
			Magnitude[k] = FMath::Sqrt(Re[k] * Re[k] + Im[k] * Im[k]);
			MeanMagnitude += Magnitude[k];
		}
		MeanMagnitude /= FftSize * 0.5;

		auto MagnitudeAt = [&](float Hz)
		{
			const float Bin = Hz / BinHz;
			const int32 B = FMath::FloorToInt(Bin);
			if (B + 1 >= FftSize / 2)
			{
				return 0.f;
			}
			return FMath::Lerp(Magnitude[B], Magnitude[B + 1], Bin - B);
		};

		float BestScore = 0.f, BestRaw = 0.f, BestPitch = 0.f;
		for (int32 c = 0; c < NumCandidates; ++c)
		{
			const float Hz = MinPitchHz + c;
			float Score = 0.f;
			float WeightSum = 0.f;
			for (int32 h = 1; h <= NumHarmonics; ++h)
			{
				const float Weight = 1.f / FMath::Sqrt(static_cast<float>(h));
				Score += MagnitudeAt(Hz * h) * Weight;
				WeightSum += Weight;
			}
			Score /= WeightSum;
			Scores[c] = Score;

			// Süreklilik: önceki perdeden uzaklaştıkça ceza (oktav atlamalarını engeller)
			const float Penalized = PreviousPitch > 0.f ? Score * FMath::Exp(-ContinuityPenalty * FMath::Abs(FMath::Loge(Hz / PreviousPitch))) : Score;
			if (Penalized > BestScore)
			{
				BestScore = Penalized;
				BestRaw = Score;
				BestPitch = Hz;
			}
		}

		const float Confidence = MeanMagnitude > 0.0 ? BestRaw / static_cast<float>(MeanMagnitude) : 0.f;
		Frame.bVoiced = Confidence >= VoicedConfidence && Frame.LevelDb > SilenceDb;
		Frame.Pitch = BestPitch;
		PreviousPitch = Frame.bVoiced ? BestPitch : PreviousPitch;
		Frames.Add(Frame);
	}

	// Medyan (5 kare) ile yumuşat, sonra eğim + seviyeden yük tipini çıkar
	const int32 Count = Frames.Num() - FirstFrame;
	TArray<float> Smoothed;
	Smoothed.SetNumZeroed(Count);
	for (int32 i = 0; i < Count; ++i)
	{
		TArray<float> Neighborhood;
		for (int32 j = FMath::Max(0, i - 2); j <= FMath::Min(Count - 1, i + 2); ++j)
		{
			if (Frames[FirstFrame + j].bVoiced)
			{
				Neighborhood.Add(Frames[FirstFrame + j].Pitch);
			}
		}
		Smoothed[i] = Median(Neighborhood);
	}

	TArray<float> VoicedLevels;
	for (int32 i = 0; i < Count; ++i)
	{
		FCarDriveEngineFrame& Frame = Frames[FirstFrame + i];
		if (Frame.bVoiced && Smoothed[i] > 0.f)
		{
			Frame.Pitch = Smoothed[i];
			VoicedLevels.Add(Frame.LevelDb);
		}
		else
		{
			Frame.bVoiced = false;
		}
	}
	const float MedianLevel = Median(VoicedLevels);

	constexpr int32 SlopeSpan = 5;  // ±50 ms
	for (int32 i = 0; i < Count; ++i)
	{
		FCarDriveEngineFrame& Frame = Frames[FirstFrame + i];
		if (!Frame.bVoiced)
		{
			continue;
		}
		const int32 A = FMath::Max(0, i - SlopeSpan), B = FMath::Min(Count - 1, i + SlopeSpan);
		const float PitchA = Frames[FirstFrame + A].bVoiced ? Frames[FirstFrame + A].Pitch : Frame.Pitch;
		const float PitchB = Frames[FirstFrame + B].bVoiced ? Frames[FirstFrame + B].Pitch : Frame.Pitch;
		const float SlopePerSecond = FMath::Loge(PitchB / PitchA) / ((B - A) * 0.01f + 1e-3f);

		// Yükselen devir veya yüksek seviye = gaz altında; düşen devir veya düşük seviye = gaz bırakılmış
		Frame.bOnLoad = (SlopePerSecond > 0.02f && Frame.LevelDb > MedianLevel - 6.f) || Frame.LevelDb > MedianLevel + 2.f;
		if (SlopePerSecond < -0.08f)
		{
			Frame.bOnLoad = false;
		}
	}
}

void FCarDriveEngineSampleBank::Finalize()
{
	using namespace CarDriveEngineBank;

	// Dosya başına: en yüksek perde (%98'lik dilim, sıçramalara karşı) = maksimum devir, seviye ≈ -14 dBFS RMS.
	// Bir bankada farklı kayıt koşullarındaki dosyalar (ör. Aventador + SVJ) böylece aynı ölçeğe gelir.
	TArray<float> MaxPitchPerFile;
	MaxPitchPerFile.Init(0.f, FileRanges.Num());
	for (int32 File = 0; File < FileRanges.Num(); ++File)
	{
		TArray<float> VoicedPitches;
		double VoicedEnergy = 0.0;
		for (const FCarDriveEngineFrame& Frame : Frames)
		{
			if (Frame.File == File && Frame.bVoiced)
			{
				VoicedPitches.Add(Frame.Pitch);
				VoicedEnergy += FMath::Pow(10.f, Frame.LevelDb / 10.f);
			}
		}
		if (VoicedPitches.Num() == 0)
		{
			continue;
		}
		VoicedPitches.Sort();
		MaxPitchPerFile[File] = VoicedPitches[FMath::Min(VoicedPitches.Num() - 1, VoicedPitches.Num() * 98 / 100)];

		const float VoicedRms = FMath::Sqrt(static_cast<float>(VoicedEnergy / VoicedPitches.Num()));
		const float Gain = VoicedRms > 1e-5f ? 0.2f / VoicedRms : 1.f;
		for (int32 i = FileRanges[File].X; i < FileRanges[File].Y; ++i)
		{
			Samples[i] *= Gain;
		}
		const float GainDb = 20.f * FMath::LogX(10.f, Gain);
		for (FCarDriveEngineFrame& Frame : Frames)
		{
			if (Frame.File == File)
			{
				Frame.LevelDb += GainDb;
			}
		}
	}

	for (int32 i = 0; i < Frames.Num(); ++i)
	{
		FCarDriveEngineFrame& Frame = Frames[i];
		if (!Frame.bVoiced || MaxPitchPerFile[Frame.File] <= 0.f)
		{
			continue;
		}
		Frame.NormPitch = FMath::Min(Frame.Pitch / MaxPitchPerFile[Frame.File], 1.25f);
		MinNormPitch = FMath::Min(MinNormPitch, Frame.NormPitch);
		(Frame.bOnLoad ? OnLoadFrames : OffLoadFrames).Add(i);
	}

	auto ByPitch = [this](int32 A, int32 B) { return Frames[A].NormPitch < Frames[B].NormPitch; };
	OnLoadFrames.Sort(ByPitch);
	OffLoadFrames.Sort(ByPitch);
}

int32 FCarDriveEngineSampleBank::FindNearestFrame(bool bOnLoad, float NormPitch, FRandomStream& Random) const
{
	// Tekrarı önlemek için en yakın birkaç kareden rastgele
	auto Nearest = [this, NormPitch, &Random](const TArray<int32>& List) -> int32
	{
		if (List.Num() == 0)
		{
			return INDEX_NONE;
		}
		const int32 Insert = Algo::LowerBound(List, NormPitch, [this](int32 Index, float Value) { return Frames[Index].NormPitch < Value; });
		constexpr int32 Spread = 4;
		const int32 Lo = FMath::Clamp(Insert - Spread, 0, List.Num() - 1);
		const int32 Hi = FMath::Clamp(Insert + Spread, 0, List.Num() - 1);
		return List[Random.RandRange(Lo, Hi)];
	};
	auto Mismatch = [this, NormPitch](int32 Frame)
	{
		return Frame == INDEX_NONE ? MAX_flt : FMath::Abs(FMath::Loge(NormPitch / FMath::Max(0.01f, Frames[Frame].NormPitch)));
	};

	const int32 Preferred = Nearest(bOnLoad ? OnLoadFrames : OffLoadFrames);
	// İstenen yük tipinde bu devre yakın kare yoksa (ör. dyno kaydında düşük devirli gaz altı yok) diğer tipe bak:
	// doğru devirde yanlış yük tipi, çok farklı devirde doğru tipten ya da sentezden daha inandırıcı
	if (Mismatch(Preferred) > 0.4f)
	{
		const int32 Other = Nearest(bOnLoad ? OffLoadFrames : OnLoadFrames);
		if (Mismatch(Other) < Mismatch(Preferred))
		{
			return Other;
		}
	}
	return Preferred;
}

int32 FCarDriveEngineSampleBank::AdvanceFrame(int32 FrameIndex, int32 Offset) const
{
	const int32 Next = FrameIndex + Offset;
	if (!Frames.IsValidIndex(FrameIndex) || !Frames.IsValidIndex(Next) || Frames[Next].File != Frames[FrameIndex].File || !Frames[Next].bVoiced)
	{
		return INDEX_NONE;
	}
	return Next;
}

FString FCarDriveEngineSampleBank::Describe() const
{
	return FString::Printf(TEXT("%s | %d dosya, %.1f sn, %d kare (gaz altında %d, bırakılmış %d), perde aralığı %.2f-1.00"),
		*SourceDirectory, FileRanges.Num(), Samples.Num() / static_cast<float>(SampleRate), Frames.Num(),
		OnLoadFrames.Num(), OffLoadFrames.Num(), MinNormPitch);
}
