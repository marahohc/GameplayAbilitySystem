// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/ModMagCalc/MMC_MaxHealth.h"
#include "AbilitySystem/AuraAttributeSet.h"
#include "Interaction/CombatInterface.h"

UMMC_MaxHealth::UMMC_MaxHealth()
{
	VigorDef.AttributeToCapture = UAuraAttributeSet::GetVigorAttribute();
	VigorDef.AttributeSource = EGameplayEffectAttributeCaptureSource::Target;
	VigorDef.bSnapshot = false;
	
	RelevantAttributesToCapture.Add(VigorDef);
}

float UMMC_MaxHealth::CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const
{
	// 이펙트를 건 쪽(Source)과 받는 쪽(Target)이 가진 게임플레이 태그를 Spec에서 꺼낸다
	const FGameplayTagContainer* SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	const FGameplayTagContainer* TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

	// 어트리뷰트 값을 평가할 때 쓸 파라미터 묶음. 태그를 넣어주면
	// "특정 태그가 있을 때만 적용되는 모디파이어" 같은 조건이 올바르게 반영된 값을 받는다
	FAggregatorEvaluateParameters EvaluateParameters;
	EvaluateParameters.SourceTags = SourceTags;
	EvaluateParameters.TargetTags = TargetTags;

	// 생성자에서 등록해 둔 VigorDef로 캡처된 Vigor의 현재 값을 꺼내 Vigor 변수에 담는다 (out 파라미터)
	float Vigor = 0.f;
	GetCapturedAttributeMagnitude(VigorDef, Spec, EvaluateParameters, Vigor);

	// 음수가 되지 않도록 0 밑으로 내려가면 0으로 고정
	Vigor = FMath::Max<float>(Vigor, 0.f);

	// GE를 적용할 때 SetSourceObject로 넣어둔 아바타(캐릭터)를 CombatInterface로 캐스팅해서 레벨을 얻는다
	ICombatInterface* CombatInterface =  Cast<ICombatInterface>(Spec.GetContext().GetSourceObject());
	const int32 PlayerLevel = CombatInterface->GetPlayerLevel();

	// 최종 MaxHealth = 기본 80 + Vigor당 2.5 + 레벨당 10. 이 리턴값이 모디파이어의 Magnitude가 된다
	return 80.f + 2.5f * Vigor + 10.f * PlayerLevel;
}
