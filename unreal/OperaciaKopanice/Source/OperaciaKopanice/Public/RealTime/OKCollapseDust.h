#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OKCollapseDust.generated.h"

UCLASS()
class AOKCollapseDust : public AActor
{
    GENERATED_BODY()
public:
    AOKCollapseDust();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Card;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Dust;
    float Age=0;
};
