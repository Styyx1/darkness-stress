#pragma once
#include <RE/Skyrim.h>

#include <SKSE/SKSE.h>

#include <REX/REX/TOML.h>
#include <st-fui.h>
#include <st-hooks.h>
#include <styyx-utils.h>

using namespace StyyxUtil;
using namespace std::literals;
namespace logs = SKSE::log;

#if defined(SKYRIM_SUPPORT_AE) || defined(ENABLE_SKYRIM_AE)
#define SKSE_TEMPLATE_SKYRIM_AE 1
#elif defined(SKYRIM_SUPPORT_VR) || defined(ENABLE_SKYRIM_VR)
#define SKSE_TEMPLATE_SKYRIM_VR 1
#else
#define SKSE_TEMPLATE_SKYRIM_SE 1
#endif

#ifdef SKSE_TEMPLATE_SKYRIM_AE
#define REL_ID(se, ae) REL::ID(ae)
#define REL_ID_3(se, ae, vr) REL::ID(ae)
#define OFFSET(se, ae) ae
#define OFFSET_3(se, ae, vr) ae
#elif defined(SKSE_TEMPLATE_SKYRIM_VR)
#define REL_ID(se, ae) REL::ID(se)
#define REL_ID_3(se, ae, vr) REL::ID(vr)
#define OFFSET(se, ae) se
#define OFFSET_3(se, ae, vr) vr
#else
#define REL_ID(se, ae) REL::ID(se)
#define REL_ID_3(se, ae, vr) REL::ID(se)
#define OFFSET(se, ae) se
#define OFFSET_3(se, ae, vr) se
#endif

#define DLLEXPORT __declspec(dllexport)
#define YEET

namespace STFU
{

namespace FORMS
{
inline constexpr auto IMOD_MOD_NAME              = "Dawnguard.esm";
inline constexpr auto STRESS_MOD_NAME            = "Stress and Fear.esp";
inline constexpr uint32_t STRESS_GLOBAL_FORM_ID  = 0x801;
inline constexpr uint32_t STRESS_ENABLED_FORM_ID = 0x8a5;
inline constexpr uint32_t IMOD_FORM_ID           = 0x1AA31;
} // namespace FORMS

namespace CONF
{
// defaults. reused for menu
inline constexpr auto TOML_P_D           = "Data/SKSE/Plugins/stressful-darkness.toml";
inline constexpr auto TOML_P_C           = "Data/SKSE/Plugins/stressful-darkness_custom.toml";
inline constexpr auto T_SEC_SETTINGS     = "Settings";
inline constexpr auto T_SEC_TOGGLE       = "Toggles";
inline constexpr auto T_SEC_TEXT         = "Text";
inline constexpr float D_INCREASE        = 15.0f;
inline constexpr float D_LLLIMIT         = 80.0f;
inline constexpr float D_SECTOSTR        = 30.0f;
inline constexpr float D_NPCHIDELEVEL    = 30.0f;
inline constexpr float D_HIDEDISTFULL    = 2400.0f;
inline constexpr float D_HIDEDISTNOFADE  = 1200.0f;
inline constexpr int32_t D_HIDETHRESHOLD = 50;
inline constexpr bool D_ALLOWDARKCHANGE  = true;
inline constexpr bool D_VAMP             = true;
inline constexpr bool D_SNEAKLEVELENABLE = false;
inline constexpr bool D_NIGHTEYE         = true;
inline constexpr bool D_HIDENPC          = true;
inline constexpr auto D_STRESSMSG        = "The darkness here is overwhelming...";
} // namespace CONF

namespace MENU
{
inline constexpr auto PLUGINNAME = "stressful-darkness";
}


} // namespace STFU