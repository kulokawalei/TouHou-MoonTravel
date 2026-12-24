// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "MoonAudioManager.generated.h"

class USoundWaveProcedural;
class UAudioComponent;

/**
 * 零外部资产依赖的程序化治愈音效与东方五声八音盒氛围子系统：
 * - 使用 USoundWaveProcedural 实时合成柔和清澈的东方五声音阶八音盒旋律 + 月风轻噪
 * - 提供摸耳朵叮咚音、拾荒晶莹声、月球车温暖双音喇叭、拍立得快门声、建造和弦等听觉陪伴
 * - 支持按 [M] 一键静音/开启
 */
UCLASS()
class TOUHOUMOONTRAVEL_API UMoonAudioSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	/** 初始化并启动柔和八音盒氛围流 */
	UFUNCTION(BlueprintCallable, Category = "Audio")
	void StartAmbientMusic();

	/** 切换静音状态 [M] */
	UFUNCTION(BlueprintCallable, Category = "Audio")
	bool ToggleMute();

	UFUNCTION(BlueprintPure, Category = "Audio")
	bool IsMuted() const { return bMuted; }

	/** 播放不同情感交互的瞬时程序化音效 */
	UFUNCTION(BlueprintCallable, Category = "Audio")
	void PlayPetChime();

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void PlayPickupChime();

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void PlayWarmHorn();

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void PlayBuildChord();

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void PlayShutterClick();

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void PlayCycleCompleteFanfare();

	/** 根据当前车载磁带切换八音盒乐曲变奏 */
	UFUNCTION(BlueprintCallable, Category = "Audio")
	void SetTapeMelodyIndex(int32 InIndex);

	/** 由宿主 Tick 驱动流式填充 PCM 音频缓冲（轻量无卡顿） */
	void PumpAmbientAudio(float DeltaTime);

private:
	UPROPERTY()
	TObjectPtr<USoundWaveProcedural> AmbientWave;

	UPROPERTY()
	TObjectPtr<UAudioComponent> AmbientAudioComp;

	bool bMuted = false;
	bool bInitialized = false;
	int32 SampleRate = 24000;
	int32 MelodyIndex = 0;

	// 背景八音盒合成器状态
	double MusicTimeSec = 0.0;
	double LastNoteTimeSec = -10.0;
	int32 StepCounter = 0;
	double ActiveNoteFreq = 440.0;
	double ActiveNoteAge = 10.0;
	double SubNoteFreq = 220.0;
	double SubNoteAge = 10.0;

	// 瞬时交互提示音队列（与背景混音，零延迟）
	struct FSfxVoice
	{
		double FreqHz = 523.25;
		double AgeSec = 0.0;
		double DurationSec = 0.45;
		double DelaySec = 0.0;
		float Gain = 0.16f;
		bool bNoiseBurst = false;
	};
	TArray<FSfxVoice> ActiveSfx;

	void QueueTone(double FreqHz, double DurationSec, double DelaySec, float Gain, bool bNoise = false);
};
