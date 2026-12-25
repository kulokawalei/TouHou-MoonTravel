// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CampTentActor.generated.h"

class UStaticMeshComponent;
class UProceduralMeshComponent;
class UPointLightComponent;

/**
 * 驻车露营实体恒温小帐篷 + 烤团子小炉：
 * 玩家按 [V] 随时在路边支起，温暖的炉火照亮周围，作为“篝火夜话与情绪树洞”的实体舞台。
 */
UCLASS()
class TOUHOUMOONTRAVEL_API ACampTentActor : public AActor
{
	GENERATED_BODY()

public:
	ACampTentActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> TentCanopyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> StoveMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> CampPixelSprite;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> CampfireLight;

	float FlickerTime = 0.0f;
};
