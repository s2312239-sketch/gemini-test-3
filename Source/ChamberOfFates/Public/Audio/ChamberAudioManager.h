#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "ChamberAudioManager.generated.h"

UENUM()
enum class EChamberSFX : uint8
{
	Gunshot,
	DryFire,
	CylinderSpin,
	ShellEject,
	ItemUse,
	Hurt,
	Victory
};

struct FChamberWavData
{
	TArray<uint8> PcmBytes;
	int32 SampleRate = 44100;
	int32 NumChannels = 1;
	float DurationSeconds = 0.0f;
	bool bValid = false;
};

/**
 * Loads raw 16-bit PCM WAV files from Content/RawAssets/Audio at runtime
 * and plays them via USoundWaveProcedural without requiring baked .uasset audio.
 */
UCLASS()
class CHAMBEROFFATES_API UChamberAudioManager : public UObject
{
	GENERATED_BODY()

public:
	void InitializeAudioAssets();
	void PlaySFX(UObject* WorldContextObject, EChamberSFX SoundId, float Volume = 0.85f, float Pitch = 1.0f);

private:
	bool LoadWavFile(const FString& FullPath, FChamberWavData& OutData) const;

	TMap<EChamberSFX, FChamberWavData> CachedSounds;
};
