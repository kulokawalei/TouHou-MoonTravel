// Copyright TouHou MoonTravel. All Rights Reserved.

#include "Systems/MoonAudioManager.h"
#include "Sound/SoundWaveProcedural.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

void UMoonAudioSubsystem::Deinitialize()
{
	if (AmbientAudioComp)
	{
		AmbientAudioComp->Stop();
		AmbientAudioComp = nullptr;
	}
	AmbientWave = nullptr;
	ActiveSfx.Empty();
	bInitialized = false;
	Super::Deinitialize();
}

void UMoonAudioSubsystem::StartAmbientMusic()
{
	if (bInitialized || !GetWorld())
	{
		return;
	}

	AmbientWave = NewObject<USoundWaveProcedural>(this);
	if (!AmbientWave)
	{
		return;
	}

	AmbientWave->SetSampleRate(SampleRate);
	AmbientWave->NumChannels = 1;
	AmbientWave->Duration = INDEFINITELY_LOOPING_DURATION;
	AmbientWave->SoundGroup = SOUNDGROUP_Music;
	AmbientWave->bLooping = false;

	// 预填 0.25 秒静音平滑启动
	TArray<int16> Warmup;
	Warmup.SetNumZeroed(SampleRate / 4);
	AmbientWave->QueueAudio(reinterpret_cast<const uint8*>(Warmup.GetData()), Warmup.Num() * sizeof(int16));

	AmbientAudioComp = UGameplayStatics::SpawnSound2D(GetWorld(), AmbientWave, 0.65f, 1.0f, 0.0f, nullptr, false, false);
	if (AmbientAudioComp)
	{
		AmbientAudioComp->bAutoDestroy = false;
		AmbientAudioComp->Play();
	}

	bInitialized = true;
}

bool UMoonAudioSubsystem::ToggleMute()
{
	bMuted = !bMuted;
	if (AmbientAudioComp)
	{
		AmbientAudioComp->SetVolumeMultiplier(bMuted ? 0.0f : 0.65f);
	}
	return bMuted;
}

void UMoonAudioSubsystem::SetTapeMelodyIndex(int32 InIndex)
{
	MelodyIndex = FMath::Max(0, InIndex);
	// 切磁带时给一声轻柔确认音
	QueueTone(659.25, 0.22, 0.0, 0.14f);
	QueueTone(880.00, 0.35, 0.09, 0.14f);
}

void UMoonAudioSubsystem::QueueTone(double FreqHz, double DurationSec, double DelaySec, float Gain, bool bNoise)
{
	if (bMuted) return;
	FSfxVoice V;
	V.FreqHz = FreqHz;
	V.DurationSec = DurationSec;
	V.DelaySec = DelaySec;
	V.Gain = Gain;
	V.bNoiseBurst = bNoise;
	ActiveSfx.Add(V);
}

void UMoonAudioSubsystem::PlayPetChime()
{
	// 温暖柔和的双音铃声（大三度上行）
	QueueTone(587.33, 0.35, 0.00, 0.16f); // D5
	QueueTone(739.99, 0.42, 0.09, 0.16f); // F#5
	QueueTone(880.00, 0.55, 0.18, 0.14f); // A5
}

void UMoonAudioSubsystem::PlayPickupChime()
{
	QueueTone(659.25, 0.22, 0.00, 0.15f); // E5
	QueueTone(987.77, 0.36, 0.07, 0.16f); // B5
}

void UMoonAudioSubsystem::PlayWarmHorn()
{
	// 复古房车温暖双音喇叭（柔和暖音不刺耳）
	QueueTone(329.63, 0.26, 0.00, 0.15f); // E4
	QueueTone(415.30, 0.26, 0.00, 0.12f); // G#4
	QueueTone(329.63, 0.38, 0.34, 0.15f);
	QueueTone(415.30, 0.38, 0.34, 0.12f);
}

void UMoonAudioSubsystem::PlayBuildChord()
{
	QueueTone(523.25, 0.45, 0.00, 0.14f); // C5
	QueueTone(659.25, 0.45, 0.08, 0.14f); // E5
	QueueTone(783.99, 0.60, 0.16, 0.15f); // G5
	QueueTone(1046.50, 0.75, 0.24, 0.12f); // C6
}

void UMoonAudioSubsystem::PlayShutterClick()
{
	// 轻脆机械快门短噪音 + 拍立得吐纸提示音
	QueueTone(0.0, 0.045, 0.0, 0.22f, true);
	QueueTone(1174.66, 0.20, 0.07, 0.10f);
}

void UMoonAudioSubsystem::PlayCycleCompleteFanfare()
{
	// 回家温暖和弦
	QueueTone(440.00, 0.55, 0.00, 0.14f);
	QueueTone(554.37, 0.55, 0.14, 0.14f);
	QueueTone(659.25, 0.65, 0.28, 0.15f);
	QueueTone(880.00, 1.10, 0.42, 0.16f);
}

void UMoonAudioSubsystem::PumpAmbientAudio(float DeltaTime)
{
	if (!bInitialized || !AmbientWave)
	{
		return;
	}

	// 保持音频队列约 0.35 秒缓冲，避免断音也保证瞬时音效低延迟
	const int32 TargetQueuedBytes = (SampleRate / 3) * sizeof(int16);
	if (AmbientWave->GetAvailableAudioByteCount() >= TargetQueuedBytes)
	{
		return;
	}

	// 4 套东方五声/和风八音盒治愈旋律（Hz）
	static const double Melodies[4][16] = {
		// 0: 晨昏线八音盒（温柔东方五声）
		{ 523.25, 587.33, 659.25, 783.99, 659.25, 587.33, 523.25, 440.00,
		  523.25, 659.25, 783.99, 880.00, 783.99, 659.25, 587.33, 523.25 },
		// 1: 永夜爵士风（略带空灵小调）
		{ 440.00, 523.25, 587.33, 659.25, 783.99, 659.25, 523.25, 493.88,
		  440.00, 523.25, 659.25, 880.00, 783.99, 659.25, 587.33, 440.00 },
		// 2: 故乡之海（悠长舒缓）
		{ 392.00, 440.00, 523.25, 659.25, 587.33, 523.25, 440.00, 392.00,
		  523.25, 587.33, 659.25, 783.99, 880.00, 783.99, 659.25, 587.33 },
		// 3: 秘封观测站星空（清澈高音区）
		{ 659.25, 783.99, 880.00, 1046.50, 880.00, 783.99, 659.25, 587.33,
		  659.25, 880.00, 987.77, 1046.50, 880.00, 783.99, 659.25, 523.25 }
	};

	const int32 NumSamples = SampleRate / 12; // 每次生成约 83ms 音频帧
	TArray<int16> PcmBuffer;
	PcmBuffer.SetNumUninitialized(NumSamples);

	const double Dt = 1.0 / static_cast<double>(SampleRate);
	const double NoteIntervalSec = 1.05; // 舒缓温柔的八音盒节拍
	const int32 CurMelodyRow = MelodyIndex % 4;

	for (int32 i = 0; i < NumSamples; ++i)
	{
		MusicTimeSec += Dt;
		ActiveNoteAge += Dt;
		SubNoteAge += Dt;

		if (MusicTimeSec - LastNoteTimeSec >= NoteIntervalSec)
		{
			LastNoteTimeSec = MusicTimeSec;
			ActiveNoteFreq = Melodies[CurMelodyRow][StepCounter % 16];
			ActiveNoteAge = 0.0;

			if (StepCounter % 4 == 0)
			{
				SubNoteFreq = ActiveNoteFreq * 0.5; // 低八度温柔根音垫底
				SubNoteAge = 0.0;
			}
			StepCounter++;
		}

		double Sample = 0.0;

		if (!bMuted)
		{
			// 八音盒主音（基频 + 轻泛音 + 指数自然衰减）
			const double EnvMain = FMath::Exp(-ActiveNoteAge * 2.6) * FMath::Min(1.0, ActiveNoteAge / 0.015);
			const double ToneMain = FMath::Sin(2.0 * PI * ActiveNoteFreq * ActiveNoteAge)
				+ 0.22 * FMath::Sin(2.0 * PI * ActiveNoteFreq * 2.0 * ActiveNoteAge);
			Sample += ToneMain * EnvMain * 0.075;

			// 温暖低音垫音
			const double EnvSub = FMath::Exp(-SubNoteAge * 1.1) * FMath::Min(1.0, SubNoteAge / 0.05);
			Sample += FMath::Sin(2.0 * PI * SubNoteFreq * SubNoteAge) * EnvSub * 0.055;

			// 叠加瞬时交互音效
			for (int32 s = ActiveSfx.Num() - 1; s >= 0; --s)
			{
				FSfxVoice& V = ActiveSfx[s];
				if (V.DelaySec > 0.0)
				{
					V.DelaySec -= Dt;
					continue;
				}
				V.AgeSec += Dt;
				if (V.AgeSec >= V.DurationSec)
				{
					ActiveSfx.RemoveAtSwap(s);
					continue;
				}

				const double Progress = V.AgeSec / V.DurationSec;
				const double Env = FMath::Exp(-Progress * 4.2) * FMath::Min(1.0, V.AgeSec / 0.008);
				if (V.bNoiseBurst)
				{
					const double Noise = FMath::FRandRange(-1.0f, 1.0f);
					Sample += Noise * Env * V.Gain;
				}
				else
				{
					Sample += FMath::Sin(2.0 * PI * V.FreqHz * V.AgeSec) * Env * V.Gain;
				}
			}
		}

		const double Clamped = FMath::Clamp(Sample, -0.95, 0.95);
		PcmBuffer[i] = static_cast<int16>(Clamped * 32767.0);
	}

	AmbientWave->QueueAudio(reinterpret_cast<const uint8*>(PcmBuffer.GetData()), PcmBuffer.Num() * sizeof(int16));
}
