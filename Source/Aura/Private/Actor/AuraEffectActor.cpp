// Fill out your copyright notice in the Description page of Project Settings.


#include "Actor/AuraEffectActor.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystem/AuraAttributeSet.h"
#include "Chaos/PBDSuspensionConstraintData.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"

AAuraEffectActor::AAuraEffectActor()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(FName("SceneRoot")));
}

void AAuraEffectActor::BeginPlay()
{
	Super::BeginPlay();
}

void AAuraEffectActor::ApplyEffectToTarget(AActor* TargetActor, TSubclassOf<UGameplayEffect> GameplayEffectClass)
{
	UAbilitySystemComponent* TargetASC =  UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);
	
	FGameplayEffectContextHandle EffectContextHandle =  TargetASC->MakeEffectContext();
	EffectContextHandle.AddSourceObject(this);
	FGameplayEffectSpecHandle EffectSpecHandle =  TargetASC->MakeOutgoingSpec(GameplayEffectClass, ActorLevel, EffectContextHandle);
	const FActiveGameplayEffectHandle ActiveEffectHandle =  TargetASC->ApplyGameplayEffectSpecToSelf(*EffectSpecHandle.Data.Get());
	
	const bool bIsInfinite =  EffectSpecHandle.Data.Get()->Def.Get()->DurationPolicy == EGameplayEffectDurationType::Infinite;
	if (bIsInfinite && InfiniteEffectRemovalPolicy == EEffectRemovalPolicy::RemoveOnEndOverlap)
	{
		ActiveEffectHandles.Add(ActiveEffectHandle, TargetASC);
		
	}
}

void AAuraEffectActor::OnOverlap(AActor* TargetActor)
{
	if (InstantEffectApplicationPolicy == EEffectApplicationPolicy::ApplyOnOverlap)
	{
		 for (auto gameeffect : InstantGameplayEffectClass)
		 {
		 	ApplyEffectToTarget(TargetActor, gameeffect);	 
		 }
	}
	if (DurationEffectApplicationPolicy == EEffectApplicationPolicy::ApplyOnOverlap)
	{
		for (auto gameeffect : DurationGameplayEffectClass)
		{
			ApplyEffectToTarget(TargetActor, gameeffect);	 
		}
	}
	if (InfiniteEffectApplicationPolicy == EEffectApplicationPolicy::ApplyOnOverlap)
	{
		for (auto gameeffect : InfiniteGameplayEffectClass)
		{
			ApplyEffectToTarget(TargetActor, gameeffect);	 
		}
	}
}

void AAuraEffectActor::OnEndOverlap(AActor* TargetActor)
{
	if (InstantEffectApplicationPolicy == EEffectApplicationPolicy::ApplyOnEndOverlap)
	{
		for (auto gameeffect : InstantGameplayEffectClass)
		{
			ApplyEffectToTarget(TargetActor, gameeffect);	 
		}
	}
	if (DurationEffectApplicationPolicy == EEffectApplicationPolicy::ApplyOnEndOverlap)
	{
		for (auto gameeffect : DurationGameplayEffectClass)
		{
			ApplyEffectToTarget(TargetActor, gameeffect);	 
		}
	}
	if (InfiniteEffectApplicationPolicy == EEffectApplicationPolicy::ApplyOnEndOverlap)
	{
		for (auto gameeffect : InfiniteGameplayEffectClass)
		{
			ApplyEffectToTarget(TargetActor, gameeffect);	 
		}
	}
	// Infinite 이펙트의 제거 정책이 "EndOverlap 시 제거"로 설정된 경우에만 제거 로직 실행
	if (InfiniteEffectRemovalPolicy == EEffectRemovalPolicy::RemoveOnEndOverlap)
	{
		// 방금 콜리전에서 나간 액터(TargetActor)의 ASC를 가져옴
		UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);
		// ASC가 없는 액터(예: 단순 오브젝트)라면 제거할 이펙트도 없으므로 종료
		if (!IsValid(TargetASC)) return;

		// 맵을 순회하는 도중에 맵에서 항목을 삭제하면 안 되므로,
		// "삭제할 핸들"을 일단 여기에 모아뒀다가 순회가 끝난 뒤에 지운다
		TArray<FActiveGameplayEffectHandle> HandlesToRemove;

		// 보관 중인 (활성 이펙트 핸들 → 적용된 ASC) 쌍을 하나씩 확인
		for (TTuple<FActiveGameplayEffectHandle, UAbilitySystemComponent*> HandlePair : ActiveEffectHandles)
		{
			// 이 항목의 ASC(Value)가 나간 액터의 ASC와 같다면 = 나간 액터에게 걸어둔 이펙트라면
			if (TargetASC == HandlePair.Value)
			{
				// 핸들(Key)로 해당 ASC에서 활성 이펙트를 실제로 제거 (도트 데미지 중단)
				TargetASC->RemoveActiveGameplayEffect(HandlePair.Key,1);
				// 이 핸들은 이제 쓸모없으니 나중에 맵에서 지우기 위해 목록에 추가
				HandlesToRemove.Add(HandlePair.Key);
			}
		}
		// 순회가 끝난 후, 제거한 이펙트들의 핸들을 맵에서도 삭제
		for (auto& Handle : HandlesToRemove)
		{
			// FindAndRemoveChecked: 키를 찾아 삭제하고, 키가 없으면 크래시(반드시 있어야 정상이므로)
			ActiveEffectHandles.FindAndRemoveChecked(Handle);
		}
	}
}
