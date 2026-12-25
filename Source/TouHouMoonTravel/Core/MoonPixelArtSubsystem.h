// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Commandlets/Commandlet.h"
#include "MoonPixelArtSubsystem.generated.h"

class UTexture2D;
class UMaterialInterface;
class UProceduralMeshComponent;

/**
 * HD-2D 像素风受光渲染子系统（Albedo + 体积法线贴图 *_n.png + 语义自发光遮罩 *_e.png）：
 * - 自动从 Content/PixelArt/ 加载主图、配套线性法线贴图（SRGB=false, TF_Nearest）与自发光遮罩（TF_Nearest）
 * - 使用专属持久材质 /Game/Materials/M_PixelHD2DSprite（DefaultLit + Masked + TwoSided + 切线空间法线 + HDR 自发光 + 暗部柔光托底）
 * - 让晨昏线移动主光、陆行舰车灯与暖舱、家园穹顶、露营篝火与 11 种路侧设施的真实动态点光源自然包覆每一张像素立牌！
 */
UCLASS()
class TOUHOUMOONTRAVEL_API UMoonPixelArtSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** 加载并缓存 Content/PixelArt/<PngFileName>（自动开启 TF_Nearest 点过滤，bIsLinearData=true 时关闭 sRGB 供法线采样） */
	UFUNCTION(BlueprintCallable, Category = "PixelArt")
	UTexture2D* GetPixelTexture(const FString& PngFileName, bool bIsLinearData = false);

	/** 在指定 Actor 上创建并挂载一张 HD-2D 受光像素精灵立牌 / 贴地像素贴片 */
	UProceduralMeshComponent* CreatePixelSpriteQuad(
		AActor* Owner,
		USceneComponent* Parent,
		const FName& CompName,
		const FString& PngFileName,
		float TargetWorldWidth,
		float TargetWorldHeight,
		bool bBottomCenterPivot = true,
		bool bLayFlatOnGround = false,
		const FVector& RelLocation = FVector::ZeroVector
	);

	/** 动态切换已有像素精灵组件的贴图（自动匹配对应的 *_n.png 法线与 *_e.png 自发光）与世界尺寸 */
	bool UpdatePixelSpriteQuad(
		UProceduralMeshComponent* SpriteComp,
		const FString& PngFileName,
		float TargetWorldWidth,
		float TargetWorldHeight,
		bool bBottomCenterPivot = true,
		bool bLayFlatOnGround = false
	);

	/** 在编辑器下构建并持久化 /Game/Materials/T_PixelFlatNormal 与 /Game/Materials/M_PixelHD2DSprite 资产 */
	static UMaterialInterface* EnsureOrBuildHD2DMaterialAsset();

protected:
	/** GC 安全的像素贴图缓存（含主图 / 法线 / 自发光 / 默认黑与平法线） */
	UPROPERTY()
	TMap<FString, TObjectPtr<UTexture2D>> TextureCache;

	/** HD-2D 像素受光主材质 (/Game/Materials/M_PixelHD2DSprite) */
	UPROPERTY()
	TObjectPtr<UMaterialInterface> SpriteBaseMaterial;

	UPROPERTY()
	TObjectPtr<UTexture2D> DefaultFlatNormalTex;

	UPROPERTY()
	TObjectPtr<UTexture2D> DefaultBlackEmissiveTex;

	bool bUsingCustomHD2DMaterial = false;

	UMaterialInterface* EnsureSpriteBaseMaterial();
	UTexture2D* EnsureDefaultFlatNormal();
	UTexture2D* EnsureDefaultBlackEmissive();
	void BuildQuadGeometry(UProceduralMeshComponent* Comp, float WorldWidth, float WorldHeight, bool bBottomCenterPivot, bool bLayFlatOnGround);
	void ApplyHD2DMaterialParameters(UProceduralMeshComponent* Comp, const FString& PngFileName, UTexture2D* AlbedoTex);
};

/**
 * 命令行辅助工具：无界面生成并保存 /Game/Materials/M_PixelHD2DSprite.uasset 与 T_PixelFlatNormal.uasset
 * 用法：UnrealEditor-Cmd.exe TouHouMoonTravel.uproject -run=BuildHD2DAssets -unattended -nop4
 */
UCLASS()
class TOUHOUMOONTRAVEL_API UBuildHD2DAssetsCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	virtual int32 Main(const FString& Params) override;
};
