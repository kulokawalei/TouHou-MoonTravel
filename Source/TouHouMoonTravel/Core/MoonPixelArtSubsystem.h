// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "MoonPixelArtSubsystem.generated.h"

class UTexture2D;
class UMaterialInterface;
class UProceduralMeshComponent;

/**
 * 统一像素风渲染子系统（Zero-UAsset 运行时高清近邻采样 PNG 像素精灵管线）：
 * - 自动从 Content/PixelArt/*.png 加载 32-bit 透明像素精灵，开启 TF_Nearest 点过滤（拒绝模糊抗锯齿！）
 * - 使用 Paper2D 官方 /Paper2D/MaskedUnlitSpriteMaterial（双面无光照 Alpha Cutoff），彻底保留纯正像素色彩与 1px 暗紫描边！
 * - 基于 UProceduralMeshComponent 精确构建朝向 +Y 正交镜头的 2D 纸片立牌或贴地月面贴片，100% 锁定长宽比与 UV 方向（绝不倒置或拉伸）！
 */
UCLASS()
class TOUHOUMOONTRAVEL_API UMoonPixelArtSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** 加载并缓存 Content/PixelArt/<PngFileName>（自动开启 TF_Nearest 像素清晰过滤） */
	UFUNCTION(BlueprintCallable, Category = "PixelArt")
	UTexture2D* GetPixelTexture(const FString& PngFileName);

	/** 在指定 Actor 上创建并挂载一张像素精灵立牌 / 贴地像素贴片
	 *  - TargetWorldHeight > 0 且 TargetWorldWidth <= 0：按原图宽高比自动算宽度
	 *  - TargetWorldWidth  > 0 且 TargetWorldHeight <= 0：按原图宽高比自动算高度
	 *  - 两者皆 > 0：精确采用指定世界尺寸
	 */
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

	/** 动态切换已有像素精灵组件的贴图与世界尺寸（如小月兔三阶段成长、设施切换类型） */
	bool UpdatePixelSpriteQuad(
		UProceduralMeshComponent* SpriteComp,
		const FString& PngFileName,
		float TargetWorldWidth,
		float TargetWorldHeight,
		bool bBottomCenterPivot = true,
		bool bLayFlatOnGround = false
	);

protected:
	/** GC 安全的像素贴图缓存 */
	UPROPERTY()
	TMap<FString, TObjectPtr<UTexture2D>> TextureCache;

	/** Paper2D 双面无光照 Alpha-Masked 像素精灵基础材质 */
	UPROPERTY()
	TObjectPtr<UMaterialInterface> SpriteBaseMaterial;

	UMaterialInterface* EnsureSpriteBaseMaterial();
	void BuildQuadGeometry(UProceduralMeshComponent* Comp, float WorldWidth, float WorldHeight, bool bBottomCenterPivot, bool bLayFlatOnGround);
};
