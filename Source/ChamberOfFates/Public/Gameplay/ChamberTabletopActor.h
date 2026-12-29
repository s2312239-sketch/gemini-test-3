#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChamberTabletopActor.generated.h"

class UCameraComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class USceneComponent;
class USpotLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

UENUM()
enum class ERevolverAimPose : uint8
{
	Neutral,
	AimAtDealer,
	AimAtPlayer
};

/**
 * Procedural 3D Victorian-noir tabletop, animated 6-chamber revolver,
 * ballistic shell ejection, 3D HP tokens, dynamic tension lighting, and camera.
 */
UCLASS()
class CHAMBEROFFATES_API AChamberTabletopActor : public AActor
{
	GENERATED_BODY()

public:
	AChamberTabletopActor();
	virtual void Tick(float DeltaTime) override;

	void SetAimPose(ERevolverAimPose NewPose);
	void TriggerCylinderSpin(float ExtraDegrees = 720.0f);
	void AdvanceChamberStep();
	void TriggerGunshotRecoil(bool bWasLive);
	void TriggerShellEject(bool bWasLive);
	void UpdateTableState(int32 PlayerHP, int32 PlayerMaxHP, int32 DealerHP, int32 DealerMaxHP,
		float LiveProbability, bool bAnyOvercharge, int32 RemainingShells);

protected:
	virtual void BeginPlay() override;

private:
	UStaticMeshComponent* SpawnPart(const TCHAR* Name, UStaticMesh* Mesh, USceneComponent* Parent,
		const FVector& RelLoc, const FRotator& RelRot, const FVector& RelScale, const FLinearColor& Color,
		UMaterialInstanceDynamic** OutMid = nullptr);

	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;
	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;
	UPROPERTY()
	TObjectPtr<UStaticMesh> SphereMesh;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> BaseColorMaterial;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> RootScene;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> TableCamera;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USpotLightComponent> OverheadSpot;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPointLightComponent> RimLightLeft;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPointLightComponent> RimLightRight;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> RevolverPivot;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> CylinderPivot;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> ChamberShellMeshes;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> PlayerPipMaterials;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> DealerPipMaterials;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> PlayerPipMeshes;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> DealerPipMeshes;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> EjectedShellMesh;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> EjectedShellMid;

	// Animation state
	float CurrentAimYaw = -25.0f;
	float TargetAimYaw = -25.0f;
	float CurrentCylinderRoll = 0.0f;
	float TargetCylinderRoll = 0.0f;
	float RecoilAlpha = 0.0f;
	float CameraShakeAlpha = 0.0f;

	FLinearColor TargetRimColor = FLinearColor(0.95f, 0.65f, 0.25f, 1.0f);
	FLinearColor CurrentRimColor = FLinearColor(0.95f, 0.65f, 0.25f, 1.0f);

	bool bEjectAnimActive = false;
	float EjectAnimTime = 0.0f;
	FVector EjectStartLoc = FVector::ZeroVector;
	FVector EjectVelocity = FVector::ZeroVector;

	FVector BaseCameraLoc = FVector(-175.0f, 0.0f, 138.0f);
	FRotator BaseCameraRot = FRotator(-36.0f, 0.0f, 0.0f);
	FVector BaseRevolverLoc = FVector(0.0f, 0.0f, 18.0f);
};