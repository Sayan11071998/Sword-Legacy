#include "GameplayTags/SL_GameplayTags.h"

namespace SL_GameplayTags
{
	/** Input Tags **/
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Move, "InputTag.Move");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Look, "InputTag.Look");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Sprint, "InputTag.Sprint");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Roll, "InputTag.Roll");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Evade, "InputTag.Evade");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_EquipKatana, "InputTag.EquipKatana");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_UnequipKatana, "InputTag.UnequipKatana");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_SwitchTarget, "InputTag.SwitchTarget");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Pickup_Stones, "InputTag.Pickup.Stones");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_SpecialWeaponAbility_Light, "InputTag.SpecialWeaponAbility.Light");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_SpecialWeaponAbility_Heavy, "InputTag.SpecialWeaponAbility.Heavy");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Pause, "InputTag.Pause");
	
	UE_DEFINE_GAMEPLAY_TAG(InputTag_LightAttack_Katana, "InputTag.LightAttack.Katana");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_HeavyAttack_Katana, "InputTag.HeavyAttack.Katana");
	
	UE_DEFINE_GAMEPLAY_TAG(InputTag_MustBeHeld, "InputTag.MustBeHeld");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_MustBeHeld_Block, "InputTag.MustBeHeld.Block");
	
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Toggleable, "InputTag.Toggleable");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Toggleable_TargetLock, "InputTag.Toggleable.TargetLock");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Toggleable_Rage, "InputTag.Toggleable.Rage");
	
	/** Player Tags **/
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Equip_Katana, "Player.Ability.Equip.Katana");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Unequip_Katana, "Player.Ability.Unequip.Katana");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Roll, "Player.Ability.Roll");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Evade, "Player.Ability.Evade");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Block, "Player.Ability.Block");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Parry, "Player.Ability.Parry");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_TargetLock, "Player.Ability.TargetLock");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_HitPause, "Player.Ability.HitPause");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Rage, "Player.Ability.Rage");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Attack_Light_Katana, "Player.Ability.Attack.Light.Katana");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Attack_Heavy_Katana, "Player.Ability.Attack.Heavy.Katana");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_RageHeavyBlink, "Player.Ability.RageHeavyBlink");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_RageHeavenlyStrike, "Player.Ability.RageHeavenlyStrike");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_SpecialWeaponAbility_Light, "Player.Ability.SpecialWeaponAbility.Light");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_SpecialWeaponAbility_Heavy, "Player.Ability.SpecialWeaponAbility.Heavy");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Pickup_Stones, "Player.Ability.Pickup.Stones");
	
	UE_DEFINE_GAMEPLAY_TAG(Player_Cooldown_SpecialWeaponAbility_Light, "Player.Cooldown.SpecialWeaponAbility.Light");
	UE_DEFINE_GAMEPLAY_TAG(Player_Cooldown_SpecialWeaponAbility_Heavy, "Player.Cooldown.SpecialWeaponAbility.Heavy");
	
	UE_DEFINE_GAMEPLAY_TAG(Player_Weapon_Katana, "Player.Weapon.Katana");
	
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_Equip_Katana, "Player.Event.Equip.Katana");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_Unequip_Katana, "Player.Event.Unequip.Katana");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_HitPause, "Player.Event.HitPause");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_SuccessfulBlock, "Player.Event.SuccessfulBlock");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_PerfectEvade, "Player.Event.PerfectEvade");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_Parry, "Player.Event.Parry");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_ActivateRage, "Player.Event.ActivateRage");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_Rage_AttachWeapon, "Player.Event.Rage.AttachWeapon");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_SwitchTarget_Left, "Player.Event.SwitchTarget.Left");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_SwitchTarget_Right, "Player.Event.SwitchTarget.Right");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_AOE, "Player.Event.AOE");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_ConsumeStones, "Player.Event.ConsumeStones");
	
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_JumpToFinisher, "Player.Status.JumpToFinisher");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_Rolling, "Player.Status.Rolling");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_Evading, "Player.Status.Evading");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_PerfectEvading, "Player.Status.PerfectEvading");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_Blocking, "Player.Status.Blocking");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_Parrying, "Player.Status.Parrying");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_TargetLock, "Player.Status.TargetLock");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_Rage_Activating, "Player.Status.Rage.Activating");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_Rage_Active, "Player.Status.Rage.Active");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_Rage_Full, "Player.Status.Rage.Full");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_Rage_None, "Player.Status.Rage.None");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_PresentationLock, "Player.Status.PresentationLock");

	UE_DEFINE_GAMEPLAY_TAG(Player_ActionState_Idle, "Player.ActionState.Idle");
	UE_DEFINE_GAMEPLAY_TAG(Player_ActionState_Moving, "Player.ActionState.Moving");
	UE_DEFINE_GAMEPLAY_TAG(Player_ActionState_Sprinting, "Player.ActionState.Sprinting");
	UE_DEFINE_GAMEPLAY_TAG(Player_ActionState_SpecialDash, "Player.ActionState.SpecialDash");
	UE_DEFINE_GAMEPLAY_TAG(Player_ActionState_SpecialJump, "Player.ActionState.SpecialJump");
	UE_DEFINE_GAMEPLAY_TAG(Player_ActionState_Attacking, "Player.ActionState.Attacking");
	UE_DEFINE_GAMEPLAY_TAG(Player_ActionState_Dodging, "Player.ActionState.Dodging");
	UE_DEFINE_GAMEPLAY_TAG(Player_ActionState_Parrying, "Player.ActionState.Parrying");
	UE_DEFINE_GAMEPLAY_TAG(Player_ActionState_LockOn, "Player.ActionState.LockOn");
	UE_DEFINE_GAMEPLAY_TAG(Player_ActionState_RageHeavyBlink, "Player.ActionState.RageHeavyBlink");
	UE_DEFINE_GAMEPLAY_TAG(Player_ActionState_RageHeavenlyStrike, "Player.ActionState.RageHeavenlyStrike");
	UE_DEFINE_GAMEPLAY_TAG(Player_ActionState_BossPhaseIntro, "Player.ActionState.BossPhaseIntro");
	
	UE_DEFINE_GAMEPLAY_TAG(Player_SetByCaller_AttackType_Light, "Player.SetByCaller.AttackType.Light");
	UE_DEFINE_GAMEPLAY_TAG(Player_SetByCaller_AttackType_Heavy, "Player.SetByCaller.AttackType.Heavy");
	
	/** Enemy Tags **/
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_Melee, "Enemy.Ability.Melee");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_Melee_One, "Enemy.Ability.Melee.One");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_Melee_Two, "Enemy.Ability.Melee.Two");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_HeavyMelee, "Enemy.Ability.HeavyMelee");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_HeavyMelee_One, "Enemy.Ability.HeavyMelee.One");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_HeavyMelee_Two, "Enemy.Ability.HeavyMelee.Two");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_Ranged, "Enemy.Ability.Ranged");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_SummonEnemies, "Enemy.Ability.SummonEnemies");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_SpawnStone, "Enemy.Ability.SpawnStone");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_Block, "Enemy.Ability.Block");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_SideDodge, "Enemy.Ability.SideDodge");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_DashAttack, "Enemy.Ability.DashAttack");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_VanishAttack, "Enemy.Ability.VanishAttack");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_EnterVanish, "Enemy.Ability.EnterVanish");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_Reveal, "Enemy.Ability.Reveal");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_Combo, "Enemy.Ability.Combo");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_Combo_One, "Enemy.Ability.Combo.One");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_Combo_Two, "Enemy.Ability.Combo.Two");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_Heal, "Enemy.Ability.Heal");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_PhaseIntro, "Enemy.Ability.PhaseIntro");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_ParryRebound, "Enemy.Ability.ParryRebound");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_Patrol, "Enemy.Ability.Patrol");
	
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Weapon, "Enemy.Weapon");
	
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Event_SummonEnemies, "Enemy.Event.SummonEnemies");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Event_SuccessfulBlock, "Enemy.Event.SuccessfulBlock");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Event_ParryRebound, "Enemy.Event.ParryRebound");
	
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Status_Strafing, "Enemy.Status.Strafing");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Status_UnderAttack, "Enemy.Status.UnderAttack");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Status_Unblockable, "Enemy.Status.Unblockable");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Status_Attacking, "Enemy.Status.Attacking");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Status_Blocking, "Enemy.Status.Blocking");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Status_Rebounding, "Enemy.Status.Rebounding");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Status_IncomingAttack, "Enemy.Status.IncomingAttack");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Status_Dodging, "Enemy.Status.Dodging");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Status_TookDamage, "Enemy.Status.TookDamage");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Status_Vanished, "Enemy.Status.Vanished");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Status_Patrolling, "Enemy.Status.Patrolling");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Cooldown_Dodge, "Enemy.Cooldown.Dodge");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Cooldown_DashAttack, "Enemy.Cooldown.DashAttack");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Cooldown_VanishAttack, "Enemy.Cooldown.VanishAttack");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Cooldown_VanishHold, "Enemy.Cooldown.VanishHold");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Cooldown_StayVisible, "Enemy.Cooldown.StayVisible");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Cooldown_Combo, "Enemy.Cooldown.Combo");
	
	/** Shared Tags **/
	UE_DEFINE_GAMEPLAY_TAG(Shared_Ability_HitReact, "Shared.Ability.HitReact");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Ability_Death, "Shared.Ability.Death");
	
	UE_DEFINE_GAMEPLAY_TAG(Shared_Event_MeleeHit, "Shared.Event.MeleeHit");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Event_HitReact, "Shared.Event.HitReact");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Event_UnblockableHitReact, "Shared.Event.UnblockableHitReact");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Event_SpawnProjectile, "Shared.Event.SpawnProjectile");
	
	UE_DEFINE_GAMEPLAY_TAG(Shared_SetByCaller_BaseDamage, "Shared.SetByCaller.BaseDamage");
	
	UE_DEFINE_GAMEPLAY_TAG(Shared_Status_HitReact_Front, "Shared.Status.HitReact.Front");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Status_HitReact_Left, "Shared.Status.HitReact.Left");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Status_HitReact_Right, "Shared.Status.HitReact.Right");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Status_HitReact_Back, "Shared.Status.HitReact.Back");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Status_Death, "Shared.Status.Death");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Status_Invincible, "Shared.Status.Invincible");
	
	/** Gameplay Cues **/
	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Sounds_MeleeHit_Katana, "GameplayCue.Sounds.MeleeHit.Katana");
	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Sounds_MeleeHit_EnemyMeleeWeapon, "GameplayCue.Sounds.MeleeHit.EnemyMeleeWeapon");
	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Sounds_MeleeHit_BossEnemy, "GameplayCue.Sounds.MeleeHit.BossEnemy");
	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Sounds_Death_Enemy_Serath, "GameplayCue.Sounds.Death.Enemy.Serath");
	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Sounds_Death_Enemy_Phase, "GameplayCue.Sounds.Death.Enemy.Phase");
	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Sounds_Death_Enemy_FrostGiant, "GameplayCue.Sounds.Death.Enemy.FrostGiant");
	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Sounds_Death_Enemy_Maniac, "GameplayCue.Sounds.Death.Enemy.Maniac");
	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Effects, "GameplayCue.Effects");
	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Effects_UnblockableWarning, "GameplayCue.Effects.UnblockableWarning");
	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Effects_Rage_Activating, "GameplayCue.Effects.Rage.Activating");
	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Effects_Katana, "GameplayCue.Effects.Katana");
	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Effects_Katana_SuccessfulBlock, "GameplayCue.Effects.Katana.SuccessfulBlock");
	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Effects_Katana_PerfectBlock, "GameplayCue.Effects.Katana.PerfectBlock");
	
	/** UI Widget Stack **/
	UE_DEFINE_GAMEPLAY_TAG(UI_WidgetStack_Modal, "UI.WidgetStack.Modal");
	UE_DEFINE_GAMEPLAY_TAG(UI_WidgetStack_GameMenu, "UI.WidgetStack.GameMenu");
	UE_DEFINE_GAMEPLAY_TAG(UI_WidgetStack_GameHUD, "UI.WidgetStack.GameHUD");
	UE_DEFINE_GAMEPLAY_TAG(UI_WidgetStack_Frontend, "UI.WidgetStack.Frontend");
	
	/** UI Widgets **/
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_PressAnyKeyScreen, "UI.Widget.PressAnyKeyScreen");
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_MainMenu, "UI.Widget.MainMenu");
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_ConfirmScreen, "UI.Widget.ConfirmScreen");
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_StoryScreen, "UI.Widget.StoryScreen");
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_OptionsScreen, "UI.Widget.OptionsScreen");
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_KeyRemapScreen, "UI.Widget.KeyRemapScreen");
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_CreditScreen, "UI.Widget.CreditScreen");
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_EndingCreditScreen, "UI.Widget.EndingCreditScreen");
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_EndingPressAnyKeyScreen, "UI.Widget.EndingPressAnyKeyScreen");
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_GameLoseScreen, "UI.Widget.GameLoseScreen");
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_GamePauseScreen, "UI.Widget.GamePauseScreen");
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_GameThankYouScreen, "UI.Widget.GameThankYouScreen");
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_PlayerHUD, "UI.Widget.PlayerHUD");
	
	/** UI Options Image **/
	UE_DEFINE_GAMEPLAY_TAG(UI_Image_TestImage, "UI.Image.TestImage");

	/** Levels **/
	UE_DEFINE_GAMEPLAY_TAG(Game_Level_MainMenu, "Game.Level.MainMenu");
	UE_DEFINE_GAMEPLAY_TAG(Game_Level_NewStory, "Game.Level.NewStory");
	UE_DEFINE_GAMEPLAY_TAG(Game_Level_Courtyard, "Game.Level.Courtyard");
	UE_DEFINE_GAMEPLAY_TAG(Game_Level_Final, "Game.Level.Final");
}