
#include "pch.h"

#include <algorithm>
#include <string>

#include "API/FUCK_API.h"
#include "RE/A/Actor.h"
#include "RE/F/FormTypes.h"
#include "RE/I/ImageSpaceModifierInstanceForm.h"
#include "RE/N/NiAVObject.h"
#include "RE/P/PlayerCharacter.h"
#include "RE/S/SendHUDMessage.h"
#include "RE/T/TESDataHandler.h"
#include "RE/T/TESGlobal.h"
#include "RE/T/TESImageSpaceModifier.h"
#include "RE/T/TESObjectCELL.h"
#include "REL/Relocation.h"
#include "REX/REX/Singleton.h"
#include "REX/REX/TOML.h"
#include "SKSE/API.h"
#include "SKSE/Interfaces.h"
#include "imgui.h"
#include "st-actor.h"
#include "st-cells.h"
#include "st-fui.h"
#include "st-hooks.h"
#include "st-misc.h"
#include "st-player.h"


namespace STFU
{

namespace CONF
{
inline REX::TOML::F32 stress_increase_amount{T_SEC_SETTINGS, "fStressIncrease", D_INCREASE};
inline REX::TOML::F32 light_level_threshold{T_SEC_SETTINGS, "fLightLevelThreshold", D_LLLIMIT};
inline REX::TOML::F32 stress_increase_seconds{T_SEC_SETTINGS, "fSecondsTillStress", D_SECTOSTR};
inline REX::TOML::I32 npc_hide_threshold{T_SEC_SETTINGS, "iNPCHideThreshold", D_HIDETHRESHOLD};
inline REX::TOML::F32 npc_hide_light_level_threshold{T_SEC_SETTINGS, "fNPCHideLightLevelThreshold", D_NPCHIDELEVEL};
inline REX::TOML::F32 npc_hide_distance_full_fade{T_SEC_SETTINGS, "fNPCHideDistanceFullFade", D_HIDEDISTFULL};
inline REX::TOML::F32 npc_hide_distance_no_fade{T_SEC_SETTINGS, "fNPCHideDistanceNoFade", D_HIDEDISTNOFADE};
inline REX::TOML::Bool allow_darkness_change{T_SEC_TOGGLE, "bAllowDarknessChange", D_ALLOWDARKCHANGE};
inline REX::TOML::Bool affect_supernatural{T_SEC_TOGGLE, "bAffectVampires", D_VAMP};
inline REX::TOML::Bool sneak_level_enable{T_SEC_TOGGLE, "bEnableSneakLevels", D_SNEAKLEVELENABLE};
inline REX::TOML::Bool night_eye_stress_enable{T_SEC_TOGGLE, "bNightEyeStress", D_NIGHTEYE};
inline REX::TOML::Bool hide_npc_in_dark{T_SEC_TOGGLE, "bHideNPCsInDark", D_HIDENPC};
inline REX::TOML::Str stress_message{T_SEC_TEXT, "sStressMessage", D_STRESSMSG};

void Update(const bool a_save = false);
} // namespace CONF

namespace FORMS
{

inline RE::TESGlobal* g_stressGlobal{nullptr};
inline RE::TESGlobal* g_stressEnabledGlobal{nullptr};
inline RE::TESImageSpaceModifier* g_stressImod{nullptr};

bool AllFormsValid();
void LoadForms();

} // namespace FORMS

namespace MENU
{
void RegisterSTFUTool();
struct STFUTool : FUCK::ITool
{
    const char* Name() const override { return "$STDA_MODNAME"_T; }
    const char* PluginName() const override { return PLUGINNAME; }
    const char* Group() const override { return "Gameplay"; }
    void Draw() override;
    void OnOpen() override;
    void OnClose() override;

  private:
    void ResetSettings();
    void LoadSettings();
    void DrawSliders();
    void DrawToggles();
    void DrawSystem();
    void DrawLightLevelInfo();

    float _stressIncreaseAmount{CONF::D_INCREASE};
    float _lighLevelThreshold{CONF::D_LLLIMIT};
    float _stressIncreaseSeconds{CONF::D_SECTOSTR};
    int32_t _npcHideThreshold{CONF::D_HIDETHRESHOLD};
    float _npcHideLightLevelThreshold{CONF::D_NPCHIDELEVEL};
    float _npcHideDistanceFull{CONF::D_HIDEDISTFULL};
    float _npcHideDistanceNo{CONF::D_HIDEDISTNOFADE};
    bool _allowDarknessChange{CONF::D_ALLOWDARKCHANGE};
    bool _affectSupernatural{CONF::D_VAMP};
    bool _sneakLevelEnable{CONF::D_SNEAKLEVELENABLE};
    bool _nightEye{CONF::D_NIGHTEYE};
    bool _hideNPCs{CONF::D_HIDENPC};
    std::string _stressMessage{CONF::D_STRESSMSG};
    char _buffer[256];
    std::pair<RE::TESObjectCELL*, const char*> _cachedCellName{};
};
void STFUTool::Draw()
{
    if (FUCK::CollapsingHeader("$STDA_LIGHTLEVELINFO"_T, ImGuiTreeNodeFlags_DefaultOpen))
    {
        DrawLightLevelInfo();
    }
    if (FUCK::CollapsingHeader("$STDA_SETTINGS"_T, ImGuiTreeNodeFlags_DefaultOpen))
    {
        DrawToggles();
        DrawSliders();
    }
    if (FUCK::CollapsingHeader("$STDA_SYSTEM"_T, ImGuiTreeNodeFlags_DefaultOpen))
    {
        DrawSystem();
    }
}
void STFUTool::OnOpen()
{
    LoadSettings();
}
void STFUTool::OnClose()
{
    CONF::Update(true);
}

void STFUTool::ResetSettings()
{
    _stressIncreaseAmount       = CONF::D_INCREASE;
    _lighLevelThreshold         = CONF::D_LLLIMIT;
    _stressIncreaseSeconds      = CONF::D_SECTOSTR;
    _npcHideThreshold           = CONF::D_HIDETHRESHOLD;
    _npcHideLightLevelThreshold = CONF::D_NPCHIDELEVEL;
    _npcHideDistanceFull        = CONF::D_HIDEDISTFULL;
    _npcHideDistanceNo          = CONF::D_HIDEDISTNOFADE;
    _allowDarknessChange        = CONF::D_ALLOWDARKCHANGE;
    _affectSupernatural         = CONF::D_VAMP;
    _sneakLevelEnable           = CONF::D_SNEAKLEVELENABLE;
    _nightEye                   = CONF::D_NIGHTEYE;
    _hideNPCs                   = CONF::D_HIDENPC;
    _stressMessage              = CONF::D_STRESSMSG;

    CONF::stress_increase_amount.SetValue(_stressIncreaseAmount);
    CONF::light_level_threshold.SetValue(_lighLevelThreshold);
    CONF::stress_increase_seconds.SetValue(_stressIncreaseSeconds);
    CONF::npc_hide_threshold.SetValue(_npcHideThreshold);
    CONF::npc_hide_light_level_threshold.SetValue(_npcHideLightLevelThreshold);
    CONF::npc_hide_distance_full_fade.SetValue(_npcHideDistanceFull);
    CONF::npc_hide_distance_no_fade.SetValue(_npcHideDistanceNo);
    CONF::allow_darkness_change.SetValue(_allowDarknessChange);
    CONF::affect_supernatural.SetValue(_affectSupernatural);
    CONF::sneak_level_enable.SetValue(_sneakLevelEnable);
    CONF::night_eye_stress_enable.SetValue(_nightEye);
    CONF::hide_npc_in_dark.SetValue(_hideNPCs);
    CONF::stress_message.SetValue(_stressMessage);
    CONF::Update(true);
}
void STFUTool::LoadSettings()
{
    _stressIncreaseAmount       = CONF::stress_increase_amount.GetValue();
    _lighLevelThreshold         = CONF::light_level_threshold.GetValue();
    _stressIncreaseSeconds      = CONF::stress_increase_seconds.GetValue();
    _npcHideThreshold           = CONF::npc_hide_threshold.GetValue();
    _npcHideLightLevelThreshold = CONF::npc_hide_light_level_threshold.GetValue();
    _npcHideDistanceFull        = CONF::npc_hide_distance_full_fade.GetValue();
    _npcHideDistanceNo          = CONF::npc_hide_distance_no_fade.GetValue();
    _allowDarknessChange        = CONF::allow_darkness_change.GetValue();
    _affectSupernatural         = CONF::allow_darkness_change.GetValue();
    _sneakLevelEnable           = CONF::sneak_level_enable.GetValue();
    _nightEye                   = CONF::night_eye_stress_enable.GetValue();
    _hideNPCs                   = CONF::hide_npc_in_dark.GetValue();
    _stressMessage              = CONF::stress_message.GetValue();
}
void STFUTool::DrawSliders()
{
    FUCKUtil::SliderFloat("$STDA_STRESSINCAMOUNT"_T, _stressIncreaseAmount, CONF::stress_increase_amount, 0.0f, 100.0f,
                          "$STDA_TOOLSTRESSINCAMOUNT"_T);
    FUCKUtil::SliderFloat("$STDA_LIGHTLEVELTHRESHOLD"_T, _lighLevelThreshold, CONF::light_level_threshold, 10.0f,
                          240.0f, "$STDA_TOOLLIGHTLEVELTHRESHOLD"_T);
    FUCKUtil::SliderFloat("$STDA_STRESSINCREASETIME"_T, _stressIncreaseSeconds, CONF::stress_increase_seconds, 0.01f,
                          240.0f, "$STDA_TOOLSTRESSINCREASETIME"_T, "%.2f sec");
    FUCKUtil::SliderInt<int32_t>("$STDA_STRESSLEVELTOHIDE"_T, _npcHideThreshold, CONF::npc_hide_threshold, int32_t(0),
                                 int32_t(75), "STDA_TOOLSTRESSLEVELTOHIDE"_T);
    FUCKUtil::SliderFloat("$STDA_NPCHIDELIGHTLEVEL"_T, _npcHideLightLevelThreshold,
                          CONF::npc_hide_light_level_threshold, 10.0f, 240.0f, "$STDA_TOOLNPCHIDELIGHTLEVEL"_T);
    FUCKUtil::SliderFloat("$STDA_FULLHIDEDISTANCE"_T, _npcHideDistanceFull, CONF::npc_hide_distance_full_fade,
                          CONF::npc_hide_distance_no_fade.GetValue() + 1.0f, 4800.0f, "$STDA_TOOLFULLHIDEDISTANCE"_T);

    FUCKUtil::SliderFloat("$STDA_NOHIDEDISTANCE"_T, _npcHideDistanceNo, CONF::npc_hide_distance_no_fade, 0.05f,
                          CONF::npc_hide_distance_full_fade.GetValue() - 1.0f, "$STDA_TOOLNOHIDEDISTANCE"_T);
    FUCKUtil::InputText("$STDA_STRESSMESSAGE"_T, _stressMessage, CONF::stress_message, "$STDA_TOOLSTRESSMESSAGE"_T);
}
void STFUTool::DrawToggles()
{
    FUCKUtil::Checkbox("$STDA_ALLOWDARKNESS"_T, _allowDarknessChange, CONF::allow_darkness_change,
                       "$STDA_TOOLALLOWDARKNESS"_T, false);
    FUCK::SameLine();
    FUCKUtil::Checkbox("$STDA_AFFECTSUPERNATURAL"_T, _affectSupernatural, CONF::affect_supernatural,
                       "$STDA_TOOLAFFECTSUPERNATURAL"_T, false);

    FUCKUtil::Checkbox("$STDA_SNEAKLEVELENABLE"_T, _sneakLevelEnable, CONF::sneak_level_enable,
                       "$STDA_TOOLSNEAKLEVELENABLE"_T, false);
    FUCK::SameLine();
    FUCKUtil::Checkbox("$STDA_NIGHTEYESTRESS"_T, _nightEye, CONF::night_eye_stress_enable, "$STDA_TOOLNIGHTEYESTRESS"_T,
                       false);

    FUCKUtil::Checkbox("$STDA_HIDENPCS"_T, _hideNPCs, CONF::hide_npc_in_dark, "$STDA_TOOLHIDENPCS"_T);
}
void STFUTool::DrawSystem()
{
    if (FUCK::Button("$STDA_RESET"_T))
    {
        ResetSettings();
    }
}
void STFUTool::DrawLightLevelInfo()
{

    auto cell = ActorUtil::GetPlayerCell();
    auto ll   = ActorUtil::GetCurrentLightLevelPlayer();

    if (cell && cell != _cachedCellName.first)
    {
        auto name = cell->GetName();
        if (cell->IsExteriorCell())
        {
            auto wrld = ActorUtil::GetPlayerWorld();
            name      = wrld ? wrld->GetName() : "Unnamed";
        }
        _cachedCellName = {cell, name};
    }
    FUCK::Text("Current Cell: %s", _cachedCellName.second);
    FUCK::Text("Current Light Level: %.2f", ll);
}


inline STFUTool g_stfuTool;
} // namespace MENU

struct StressCalc
{
    static float GetStressGain();
    static void AddStress();
    static void ChangeImod();
    static bool IsPlayerInside();
    static bool CanAddStress();
    static float GetCurrentStress();
    static bool ShouldIncreaseStress();
};

struct PlayerUpdate
{
    static void Call(RE::PlayerCharacter* a_player, float a_delta);
    static inline REL::Relocation<decltype(Call)> func;
    static inline float s_frameCount{0.0f};
    static inline TimerUtil s_playerStressTimer;
    static inline constexpr std::uint32_t kImodUpdateFrames = 30;
};
static bool g_cachedImodReset = false;
void PlayerUpdate::Call(RE::PlayerCharacter* a_player, float a_delta)
{

    auto cell      = ActorUtil::GetPlayerCell();
    bool isDungeon = cell && CellUtil::IsDungeon(cell) && cell->IsInteriorCell();

    if (!isDungeon)
    {
        if (!g_cachedImodReset)
        {
            g_cachedImodReset = true;
            RE::ImageSpaceModifierInstanceForm::Stop(FORMS::g_stressImod);
            s_playerStressTimer.Stop();
        }
        return func(a_player, a_delta);
    }
    if (g_cachedImodReset)
    {
        g_cachedImodReset = false;
    }
    if (++s_frameCount > kImodUpdateFrames)
    {
        s_frameCount = 0.0f;
        StressCalc::ChangeImod();
    }
    if (!StressCalc::ShouldIncreaseStress())
    {
        s_playerStressTimer.Stop();
    }
    else
    {
        s_playerStressTimer.Start();
        if (s_playerStressTimer.ElapsedSeconds() > CONF::stress_increase_seconds.GetValue())
        {
            StressCalc::AddStress();
            s_playerStressTimer.Reset();
        }
    }
    func(a_player, a_delta);
}

struct ActorUpdate
{
    static void Call(RE::Actor* a_actor, float a_delta);
    static inline REL::Relocation<decltype(Call)> func;
    static void FadeActor(RE::Actor* a_actor);
    static void ResetAlpha(RE::Actor* a_actor);
};
void ActorUpdate::Call(RE::Actor* a_actor, float a_delta)
{
    if (StressCalc::GetCurrentStress() < CONF::npc_hide_threshold.GetValue())
    {
        ResetAlpha(a_actor);
        func(a_actor, a_delta);
        return;
    }
    FadeActor(a_actor);
    func(a_actor, a_delta);
}
void ActorUpdate::FadeActor(RE::Actor* a_actor)
{
    if (!a_actor)
    {
        return;
    }
    auto player       = RE::PlayerCharacter::GetSingleton();
    float fullDist    = CONF::npc_hide_distance_full_fade.GetValue();
    float noDist      = std::clamp(CONF::npc_hide_distance_no_fade.GetValue(), 1.0f, fullDist - 1.0f);
    float llThreshold = CONF::npc_hide_light_level_threshold.GetValue();

    if (fullDist <= noDist)
    {
        fullDist = noDist + 1.0f;
    }
    float fadeRange                  = fullDist - noDist;
    static constexpr float kMinAlpha = 0.05f;

    auto proc = a_actor->GetHighProcess();

    if (!proc)
    {
        ResetAlpha(a_actor);
        return;
    }
    if (float distance = a_actor->GetDistance(player); distance >= noDist && proc->lightLevel <= llThreshold)
    {
        float fadeVal = std::clamp((distance - noDist) / fadeRange, 0.0f, 1.0f);
        float alpha   = std::lerp(1.0f, kMinAlpha, fadeVal);
        a_actor->SetAlpha(alpha);
    }
    else
    {
        ResetAlpha(a_actor);
    }
}
void ActorUpdate::ResetAlpha(RE::Actor* a_actor)
{
    if (!a_actor)
    {
        return;
    }
    if (a_actor->GetAlpha() < 1.0f)
    {
        a_actor->SetAlpha();
    }
}


void InstallHooks()
{
    HookUtils::WriteVFunc<RE::PlayerCharacter, 0, 0xad, PlayerUpdate>();
    HookUtils::WriteVFunc<RE::Character, 0, 0xad, ActorUpdate>();
}

// implementations

float StressCalc::GetStressGain()
{
    float res = CONF::stress_increase_amount.GetValue();
    if (!CONF::sneak_level_enable.GetValue())
    {
        return res;
    }

    auto player     = RE::PlayerCharacter::GetSingleton();
    auto sneakLevel = player->GetActorValue(RE::ActorValue::kSneak);

    if (sneakLevel >= 30.0f)
    {
        float modi                = 1.0f - sneakLevel / 100.0f;
        static constexpr float mi = 0.3f;
        static constexpr float ma = 0.9f;

        res *= std::clamp(modi, mi, ma);
    }
    return res;
}
void StressCalc::AddStress()
{
    if (!CanAddStress())
    {
        return;
    }
    FORMS::g_stressGlobal->value += GetStressGain();
    SKSE::GetTaskInterface()->AddUITask(
        []() { RE::SendHUDMessage::ShowHUDMessage(CONF::stress_message.GetValue().c_str()); });
    if (GetCurrentStress() > 100.0f)
    {
        FORMS::g_stressGlobal->value = 100.0f;
    }
}
void StressCalc::ChangeImod()
{
    if (!CONF::allow_darkness_change.GetValue())
    {
        return;
    }
    auto player  = RE::PlayerCharacter::GetSingleton();
    float maxr   = 0.98f;
    float minr   = 0.0f;
    float imoStr = std::clamp(FORMS::g_stressGlobal->value / 100, minr, maxr);

    RE::ImageSpaceModifierInstanceForm::Stop(FORMS::g_stressImod);
    RE::ImageSpaceModifierInstanceForm::Trigger(FORMS::g_stressImod, imoStr, player->As<RE::NiAVObject>());
}
bool StressCalc::IsPlayerInside()
{
    auto cell = ActorUtil::GetPlayerCell();
    return cell && cell->IsInteriorCell();
}
bool StressCalc::CanAddStress()
{
    return FORMS::g_stressEnabledGlobal->value != 0.0f;
}
float StressCalc::GetCurrentStress()
{
    return FORMS::g_stressGlobal->value;
}
bool StressCalc::ShouldIncreaseStress()
{

    auto player   = RE::PlayerCharacter::GetSingleton();
    auto ll       = ActorUtil::GetCurrentLightLevelPlayer();
    bool isseDark = ll < CONF::light_level_threshold.GetValue();

    if (!isseDark)
    {
        return false;
    }
    if (!CONF::affect_supernatural.GetValue())
    {
        if (PlayerUtil::PlayerIsSuperNatural())
        {
            return false;
        }
    }
    if (!CONF::night_eye_stress_enable.GetValue())
    {
        if (player->HasEffectWithKeywordActive("MagicNightEye"))
        {
            return false;
        }
    }
    return true;
}


void CONF::Update(const bool a_save)
{
    auto t = REX::Singleton<REX::TOML::SettingStore>::GetSingleton();
    t->Init(TOML_P_D, TOML_P_C);
    if (a_save)
    {
        t->Save();
        return;
    }
    t->Load();

    stress_increase_seconds.SetValue(std::clamp(stress_increase_seconds.GetValue(), 0.01f, 240.0f));
}

bool FORMS::AllFormsValid()
{
    return g_stressGlobal && g_stressEnabledGlobal && g_stressImod;
}
void FORMS::LoadForms()
{
    if (!MiscUtil::IsModLoaded(STRESS_MOD_NAME))
    {
        auto str = std::format("{} is not loaded, make sure it is enabled", STRESS_MOD_NAME);
        YEET(str);
    }
    auto dh               = RE::TESDataHandler::GetSingleton();
    g_stressGlobal        = dh->LookupForm<RE::TESGlobal>(STRESS_GLOBAL_FORM_ID, STRESS_MOD_NAME);
    g_stressEnabledGlobal = dh->LookupForm<RE::TESGlobal>(STRESS_ENABLED_FORM_ID, STRESS_MOD_NAME);
    g_stressImod          = dh->LookupForm<RE::TESImageSpaceModifier>(IMOD_FORM_ID, IMOD_MOD_NAME);

    if (!AllFormsValid())
    {
        YEET("Invalid forms detected, can't load mod");
    }
}

void MENU::RegisterSTFUTool()
{
    if (FUCK::Connect(PLUGINNAME))
    {
        FUCK::RegisterTool(&g_stfuTool);
    }
}

} // namespace STFU

void Lis(SKSE::MessagingInterface::Message* a_msg)
{
    switch (a_msg->type)
    {
        case SKSE::MessagingInterface::kDataLoaded:
            STFU::FORMS::LoadForms();
            STFU::MENU::RegisterSTFUTool();
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* skse)
{
    Init(skse);
    STFU::CONF::Update();
    STFU::InstallHooks();
    SKSE::GetMessagingInterface()->RegisterListener(Lis);
    return true;
}