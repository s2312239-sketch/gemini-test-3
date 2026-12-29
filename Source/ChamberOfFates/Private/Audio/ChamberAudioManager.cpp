#include "Audio/ChamberAudioManager.h"
#include "ChamberOfFates.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

void UChamberAudioManager::InitializeAudioAssets()
{
	const FString AudioDir = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("RawAssets"), TEXT("Audio"));

	const TMap<EChamberSFX, FString> FileMap = {
		{ EChamberSFX::Gunshot,      TEXT("sfx_gunshot.wav") },
		{ EChamberSFX::DryFire,      TEXT("sfx_dryfire.wav") },
		{ EChamberSFX::CylinderSpin, TEXT("sfx_spin.wav") },
		{ EChamberSFX::ShellEject,   TEXT("sfx_eject.wav") },
		{ EChamberSFX::ItemUse,      TEXT("sfx_item.wav") },
		{ EChamberSFX::Hurt,         TEXT("sfx_hurt.wav") },
		{ EChamberSFX::Victory,      TEXT("sfx_victory.wav") }
	};

	CachedSounds.Empty();
	for (const TPair<EChamberSFX, FString>& Pair : FileMap)
	{
		FChamberWavData Data;
		const FString FullPath = FPaths::Combine(AudioDir, Pair.Value);
		if (LoadWavFile(FullPath, Data))
		{
			CachedSounds.Add(Pair.Key, MoveTemp(Data));
		}
		else
		{
			UE_LOG(LogChamberOfFates, Warning, TEXT("Could not load WAV asset: %s"), *FullPath);
		}
	}
}

bool UChamberAudioManager::LoadWavFile(const FString& FullPath, FChamberWavData& OutData) const
{
	TArray<uint8> RawBytes;
	if (!FFileHelper::LoadFileToArray(RawBytes, *FullPath))
	{
		return false;
	}
	if (RawBytes.Num() < 44)
	{
		return false;
	}

	auto ReadU16 = [&](int32 Offset) -> uint16
	{
		return static_cast<uint16>(RawBytes[Offset]) |
			(static_cast<uint16>(RawBytes[Offset + 1]) << 8);
	};
	auto ReadU32 = [&](int32 Offset) -> uint32
	{
		return static_cast<uint32>(RawBytes[Offset]) |
			(static_cast<uint32>(RawBytes[Offset + 1]) << 8) |
			(static_cast<uint32>(RawBytes[Offset + 2]) << 16) |
			(static_cast<uint32>(RawBytes[Offset + 3]) << 24);
	};

	if (FMemory::Memcmp(RawBytes.GetData(), "RIFF", 4) != 0 ||
		FMemory::Memcmp(RawBytes.GetData() + 8, "WAVE", 4) != 0)
	{
		return false;
	}

	bool bFoundFmt = false;
	bool bFoundData = false;
	uint16 BitsPerSample = 16;

	int32 Cursor = 12;
	while (Cursor + 8 <= RawBytes.Num())
	{
		const uint8* ChunkId = RawBytes.GetData() + Cursor;
		const uint32 ChunkSize = ReadU32(Cursor + 4);
		const int32 PayloadOffset = Cursor + 8;

		if (PayloadOffset + static_cast<int32>(ChunkSize) > RawBytes.Num())
		{
			break;
		}

		if (FMemory::Memcmp(ChunkId, "fmt ", 4) == 0 && ChunkSize >= 16)
		{
			const uint16 AudioFormat = ReadU16(PayloadOffset);
			if (AudioFormat != 1) // PCM only
			{
				return false;
			}
			OutData.NumChannels = static_cast<int32>(ReadU16(PayloadOffset + 2));
			OutData.SampleRate = static_cast<int32>(ReadU32(PayloadOffset + 4));
			BitsPerSample = ReadU16(PayloadOffset + 14);
			bFoundFmt = (BitsPerSample == 16 && OutData.NumChannels >= 1 && OutData.SampleRate > 0);
		}
		else if (FMemory::Memcmp(ChunkId, "data", 4) == 0 && ChunkSize > 0)
		{
			OutData.PcmBytes.SetNumUninitialized(static_cast<int32>(ChunkSize));
			FMemory::Memcpy(OutData.PcmBytes.GetData(), RawBytes.GetData() + PayloadOffset, ChunkSize);
			bFoundData = true;
		}

		// Chunks are word-aligned (2-byte boundary)
		const int32 PaddedSize = static_cast<int32>(ChunkSize + (ChunkSize & 1u));
		Cursor = PayloadOffset + PaddedSize;
	}

	if (!bFoundFmt || !bFoundData)
	{
		return false;
	}

	const int32 BytesPerSecond = OutData.SampleRate * OutData.NumChannels * 2;
	OutData.DurationSeconds = (BytesPerSecond > 0)
		? (static_cast<float>(OutData.PcmBytes.Num()) / static_cast<float>(BytesPerSecond))
		: 0.0f;
	OutData.bValid = (OutData.DurationSeconds > 0.0f);
	return OutData.bValid;
}

void UChamberAudioManager::PlaySFX(UObject* WorldContextObject, EChamberSFX SoundId, float Volume, float Pitch)
{
	if (!WorldContextObject)
	{
		return;
	}

	const FChamberWavData* Found = CachedSounds.Find(SoundId);
	if (!Found || !Found->bValid || Found->PcmBytes.Num() == 0)
	{
		return;
	}

	USoundWaveProcedural* ProcWave = NewObject<USoundWaveProcedural>(this);
	if (!ProcWave)
	{
		return;
	}

	ProcWave->SetSampleRate(Found->SampleRate);
	ProcWave->NumChannels = Found->NumChannels;
	ProcWave->Duration = Found->DurationSeconds;
	ProcWave->SoundGroup = SOUNDGROUP_Effects;
	ProcWave->bLooping = false;
	ProcWave->QueueAudio(Found->PcmBytes.GetData(), Found->PcmBytes.Num());

	UGameplayStatics::PlaySound2D(WorldContextObject, ProcWave, Volume, Pitch);
}