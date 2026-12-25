// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TouhouEncounterActor.generated.h"

class UStaticMeshComponent;
class UProceduralMeshComponent;
class UPointLightComponent;
class AMoonTravelCharacter;

/** 东方客串实体类型 */
UENUM(BlueprintType)
enum class ETouhouEncounterKind : uint8
{
	RingoSeiranDangoStall, // 铃瑚 & 清兰的玉兔团子补给站（可打开商店兑换团子/女儿头饰/车内挂件）
	SecretSealingClub      // 虹湾观星崖的秘封俱乐部残影（莲子 & 梅莉：多轮星空对话 + 赠送隐藏磁带）
};

/**
 * 环月路侧可交互东方客串角色实体：
 * 不抢走养女儿的主线情感焦点，在特定路段以温暖驿站与星光残影的形式惊喜登场！
 */
UCLASS()
class TOUHOUMOONTRAVEL_API ATouhouEncounterActor : public AActor
{
	GENERATED_BODY()

public:
	ATouhouEncounterActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter")
	ETouhouEncounterKind EncounterKind = ETouhouEncounterKind::RingoSeiranDangoStall;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Encounter")
	int32 DialogueStep = 0;

	UFUNCTION(BlueprintCallable, Category = "Encounter")
	void SetupEncounter(ETouhouEncounterKind InKind);

	UFUNCTION(BlueprintPure, Category = "Encounter")
	FText GetInteractPrompt() const;

	UFUNCTION(BlueprintCallable, Category = "Encounter")
	void InteractWithEncounter(AMoonTravelCharacter* Player);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> StallBaseMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> StallRoofMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CharAMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CharBMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> EncounterPixelSprite;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> EncounterLight;

	float AnimTime = 0.0f;

	void BuildVisuals();
};
