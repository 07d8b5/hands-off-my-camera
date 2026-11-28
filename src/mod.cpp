#include <array>
#include <string_view>
#include <mods/service.hpp>
#include <mods/svc/hook.hpp>
#include <mods/svc/log.hpp>
#include <mods/svc/config.h>
#include <mods/svc/ui.h>
#include <d/d_camera.h>
#include <d/d_com_inf_game.h>
#include <d/actor/d_a_player.h>
#include <SDL3/SDL_gamepad.h>
#include "dusk/settings.h"
#include "orbit.hpp"
#include "camera_effects.hpp"
#include "area_transition.hpp"

DEFINE_MOD();
IMPORT_SERVICE(LogService, svc_log);
IMPORT_SERVICE(HookService, svc_hook);
IMPORT_SERVICE(ConfigService, svc_config);
IMPORT_SERVICE(UiService, svc_ui);
DEFINE_HOOK_SYMBOL("dCamera_c::Run", bool(dCamera_c*), CameraRun);
DEFINE_HOOK_SYMBOL("dCamera_c::NotRun", bool(dCamera_c*), CameraNotRun);
DEFINE_HOOK_SYMBOL("dCamera_c::freeCamera", bool(dCamera_c*), FreeCamera);

namespace {
ConfigVarHandle deadzone_var{}, speed_var{}, distance_var{}, aim_var{};
ConfigVarHandle snapping_var{};
ConfigVarHandle targeting_var{}, centering_var{}, hawk_var{};
ConfigVarHandle area_reset_var{};
ConfigVarHandle fov_var{};
// Resolve the assigned SDL instance instead of depending on Aurora's private
// GameController layout and its unrelated container/header dependencies.
using GetControllerInstance = Sint32 (*)(uint32_t) noexcept;
GetControllerInstance get_controller_instance = nullptr;
decltype(&SDL_GetGamepadFromID) get_gamepad = nullptr;
decltype(&SDL_GetGamepadAxis) get_axis = nullptr;
decltype(&dusk::getSettings) get_settings = nullptr;
struct State {
    unsnapped::Orbit orbit;
    unsnapped::AreaTransition area;
    bool initialized = false;
} state;

template<class T> bool resolve(T& dest, const char* name) {
    void* addr = nullptr;
    if (svc_hook->resolve(mod_ctx, name, &addr, nullptr) != MOD_OK) addr = nullptr;
    dest = reinterpret_cast<T>(addr);
    if (!dest) mods::log::error("{}", name);
    return dest != nullptr;
}
int64_t config_int(ConfigVarHandle handle, int64_t fallback) {
    int64_t result = fallback;
    if (svc_config->get_int(mod_ctx, handle, &result) != MOD_OK) return fallback;
    return result;
}
bool config_bool(ConfigVarHandle handle, bool fallback) {
    bool result = fallback;
    if (svc_config->get_bool(mod_ctx, handle, &result) != MOD_OK) return fallback;
    return result;
}
bool hawk_aiming(dCamera_c* cam) {
    return cam && cam->mpPlayerActor &&
        static_cast<daPy_py_c*>(cam->mpPlayerActor)->checkHawkWait();
}
bool manages_camera(dCamera_c* cam) {
    if (!cam || !cam->mpPlayerActor || cam->mPadID != 0) return false;
    const auto& game = get_settings().game;
    return game.freeCamera.getValue() && !game.debugFlyCam.getValue();
}
HookAction before_camera(ModContext*, void* args, void*, void*) {
    auto* cam = mods::arg<dCamera_c*>(args, 0);
    if (!manages_camera(cam)) return HOOK_CONTINUE;
    const auto* stage = dComIfGp_getStartStageName();
    if (state.area.observe({stage ? stage : "", dComIfGp_roomControl_getStayNo(),
                           cam, cam->mpPlayerActor, cam->mFrameCounter},
                          config_bool(area_reset_var, true))) {
        state.initialized = false;
    }
    // Clear the old manual orientation before the native camera handles the new room.
    if (state.area.pending()) cam->mCamParam.mManualMode = 0;
    return HOOK_CONTINUE;
}
bool native_centering(dCamera_c* cam) {
    if (!cam || !cam->mpPlayerActor || cam->mPadID != 0) return false;
    const auto& game = get_settings().game;
    if (!game.freeCamera.getValue() || game.debugFlyCam.getValue() ||
        dComIfGp_event_runCheck() || dComIfGp_evmng_cameraPlay() || cam->chkFlag(0x20000000)) return false;
    auto* attention = dComIfGp_getAttention();
    return unsnapped::native_centering(cam->mCurMode, attention && attention->Lockon(),
        attention && attention->LockonTruth(), config_bool(targeting_var, true),
        config_bool(centering_var, true), hawk_aiming(cam), config_bool(hawk_var, true));
}
HookAction before_free_camera(ModContext*, void* args, void* retval, void*) {
    auto* cam = mods::arg<dCamera_c*>(args, 0);
    if (!manages_camera(cam) || (!state.area.pending() && !native_centering(cam))) return HOOK_CONTINUE;
    // Preserve native entry/centering views instead of reapplying a manual angle.
    cam->mCamParam.mManualMode = 0;
    *static_cast<bool*>(retval) = false;
    return HOOK_SKIP_ORIGINAL;
}
float dot(const cXyz& a, const cXyz& b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
float length(const cXyz& a) { return std::sqrt(dot(a,a)); }
cXyz scale(const cXyz& a, double b) { return cXyz(float(a.x*b), float(a.y*b), float(a.z*b)); }
// Keep the pivot and desired angles fixed. Test background geometry along the
// orbit ray and near the camera; only shorten the boom. No vanilla steering.
float collision_distance(dCamera_c* cam, const cXyz& pivot, const cXyz& ray, float desired) {
    constexpr float margin = 12.0f;
    float safe = desired;
    cXyz start = pivot;
    cXyz end = pivot + scale(ray, desired + margin);
    cXyz hit;
    // 7 = ground, wall, roof; 0x8000 = object collision filtering rather than camera-through surfaces.
    if (cam->lineBGCheck(&start, &end, &hit, 0x8007))
        safe = float(unsnapped::collision_radius(safe, dot(hit-pivot, ray), margin));
    // Use the game's camera sphere clearance helper as a secondary test.
    // Never use its lateral correction as the camera position: retreat on our ray instead.
    for (int i=0; i<32 && safe>0.5f; ++i) {
        cXyz eye = pivot + scale(ray, safe);
        cXyz base = pivot;
        cXyz corrected = cam->compWallMargin(&eye, &base, margin);
        float shift = length(corrected-eye);
        if (std::isfinite(shift) && shift < 0.01f) return safe;
        if (!std::isfinite(shift)) return 0.5f;
        safe = std::max(0.5f, safe-std::max(shift, 2.0f));
    }
    // If the margin cannot be satisfied on this ray, collapse the boom instead
    // of pitching or swinging sideways. In a tiny space clipping can still occur.
    return 0.5f;
}

void apply_camera(dCamera_c* cam) {
    if (!cam || !cam->mpPlayerActor || cam->mPadID != 0) return;
    const auto& game = get_settings().game;
    if (!game.freeCamera.getValue() || game.debugFlyCam.getValue()) { state = {}; return; }
    // Scripted scenes retain their native camera. An area reset remains pending
    // until normal gameplay resumes, so an entry cutscene cannot revive the old angle.
    if (dComIfGp_event_runCheck() || dComIfGp_evmng_cameraPlay() || cam->chkFlag(0x20000000)) return;
    // Native item aiming is enabled by default; hawk aiming has its own toggle.
    if (!hawk_aiming(cam) && config_int(aim_var,1) &&
        (cam->mCurMode == 4 || dCamera_c::isAimActive())) return;
    if (state.area.pending()) {
        state.orbit.yaw = cam->mViewCache.mDirection.U().Degree();
        state.orbit.pitch = std::clamp(double(cam->mViewCache.mDirection.V().Degree()), -85.0, 85.0);
        state.initialized = true;
        state.area.adopted();
        // Display the exact native entry view on this frame; manual orbit starts
        // from its orientation on the next gameplay frame.
        return;
    }
    if (native_centering(cam)) {
        // Keep the native view and resume manual orbit from its final orientation on release.
        state.orbit.yaw = cam->mViewCache.mDirection.U().Degree();
        state.orbit.pitch = std::clamp(double(cam->mViewCache.mDirection.V().Degree()), -85.0, 85.0);
        state.initialized = true;
        cam->mCamParam.mManualMode = 0;
        return;
    }
    if (!state.initialized) {
        state.orbit.yaw = cam->mViewCache.mDirection.U().Degree();
        state.orbit.pitch = std::clamp(double(cam->mViewCache.mDirection.V().Degree()), -85.0, 85.0);
        state.initialized = true;
    }
    bool visible = false;
    if (svc_ui->is_any_document_visible(mod_ctx, &visible) == MOD_OK && !visible && !cam->chkFlag(0x800000)) {
        auto* controller = get_gamepad(static_cast<SDL_JoystickID>(get_controller_instance(cam->mPadID)));
        if (controller) {
            auto stick = unsnapped::radial(get_axis(controller, SDL_GAMEPAD_AXIS_RIGHTX),
                get_axis(controller, SDL_GAMEPAD_AXIS_RIGHTY),
                std::clamp(config_int(deadzone_var,5),int64_t{0},int64_t{50})/100.0);
            stick = unsnapped::snap_eight(stick,
                std::clamp(config_int(snapping_var,0),int64_t{0},int64_t{100})/100.0);
            const bool flipX = game.invertCameraXAxis.getValue() != game.enableMirrorMode.getValue();
            // SDL Y is positive down; matches Dusklight's non-inverted pitch direction.
            state.orbit.advance(stick, std::clamp(config_int(speed_var,150),int64_t{15},int64_t{360})/30.0,
                                flipX, game.invertCameraYAxis.getValue());
        }
    }
    // Fixed target radius; the pivot follows Link's attention point.
    const auto r = unsnapped::direction(state.orbit);
    const cXyz ray{float(r.x),float(r.y),float(r.z)};
    const cXyz pivot = cam->attentionPos(cam->mpPlayerActor);
    const float desired = float(std::clamp(config_int(distance_var,350),int64_t{100},int64_t{900}));
    const float safe = collision_distance(cam,pivot,ray,desired);
    const cXyz eye = pivot + scale(ray,safe);
    // This executes after Run's normal mode logic, bumpCheck, shake and event recovery.
    // Keep the output eye in floating point, independent of the game's s16 angle representation.
    cam->mCenter = pivot; cam->mEye = eye;
    cam->mDirection.Val(safe, cSAngle(float(state.orbit.pitch)), cSAngle(float(state.orbit.yaw)));
    cam->mViewCache.mCenter = pivot; cam->mViewCache.mEye = pivot + scale(ray,desired);
    cam->mViewCache.mDirection = cam->mDirection; cam->mViewCache.mDirection.R(desired);
    cam->mBank = cSAngle(0.0f); cam->mViewCache.mBank = cam->mBank;
    cam->mUp.set(0.0f,1.0f,0.0f);
    cam->mForwardTiltOffset = cSAngle(0.0f);
    cam->clrFlag(0x10); // no scripted up-vector steering in gameplay
    cam->mControlledYaw = cam->mDirection.U().Inv();
    cam->mFakeAngleSys.field_0x0 = 0;
    cam->mCamParam.mManualMode = 1;
    cam->mCamParam.freeXAngle = float(state.orbit.yaw);
    cam->mCamParam.freeYAngle = float(state.orbit.pitch);
}
void apply_fov(dCamera_c* cam) {
    if (!cam || !cam->mpPlayerActor || cam->mPadID != 0) return;
    const float fov = float(std::clamp(config_int(fov_var,60), int64_t{30}, int64_t{110}));
    cam->mFovy = fov;
    cam->mViewCache.mFovy = fov;
    cam->mShake.field_0x3c = 0.0f;
}
void after_camera(ModContext*, void* args, void*, void*) {
    auto* cam = mods::arg<dCamera_c*>(args,0);
    apply_camera(cam);
    // Run this after every early return from orbit control, including aiming,
    // centering and scripted frames, to keep a custom FOV constant across modes.
    apply_fov(cam);
}
void after_stopped_camera(ModContext*, void* args, void*, void*) {
    // Cutscenes may use NotRun instead of Run. Preserve their view but override FOV.
    apply_fov(mods::arg<dCamera_c*>(args,0));
}
ModResult register_int(const char* name, int defaultValue, ConfigVarHandle* handle) {
    ConfigVarDesc desc = CONFIG_VAR_DESC_INIT;
    desc.name = name; desc.type = CONFIG_VAR_INT; desc.default_int = defaultValue;
    return svc_config->register_var(mod_ctx,&desc,handle);
}
ModResult register_bool(const char* name, bool defaultValue, ConfigVarHandle* handle) {
    ConfigVarDesc desc = CONFIG_VAR_DESC_INIT;
    desc.name = name; desc.type = CONFIG_VAR_BOOL; desc.default_bool = defaultValue;
    return svc_config->register_var(mod_ctx, &desc, handle);
}
ModResult build_panel(ModContext* ctx, UiElementHandle pane, void*, ModError*) {
    struct Item { const char* label; const char* help; ConfigVarHandle handle; int min,max,step; const char* suffix; };
    const Item items[] = {
        {"Radial deadzone", "One radial threshold; never snaps a direction.", deadzone_var,0,50,1,"%"},
        {"8-direction snapping", "0% = smooth analog direction; 100% = nearest cardinal or diagonal. Preserves stick strength. Applies to independent orbit only.",snapping_var,0,100,1,"%"},
        {"Rotation speed", "Same angular speed on both axes, at full stick deflection.",speed_var,15,360,5," deg/s"},
        {"Orbit distance", "Fixed target distance, reduced only by collision.",distance_var,100,900,10,""},
        {"Vertical FOV", "Custom field of view in degrees. Stays constant during aiming and cutscenes, overriding scripted zoom.",fov_var,30,110,1," deg"},
        {"Allow aiming camera", "0 = always third-person during gameplay; 1 = allow normal aiming and first-person views.",aim_var,0,1,1,""}
    };
    for (const auto& item : items) {
        UiControlDesc row = UI_CONTROL_DESC_INIT;
        row.kind=UI_CONTROL_NUMBER; row.label=item.label; row.help_rml=item.help;
        row.binding=UI_BINDING_CONFIG_VAR; row.config_var=item.handle;
        row.min=item.min; row.max=item.max; row.step=item.step; row.suffix=item.suffix;
        auto result=svc_ui->pane_add_control(ctx,pane,&row,nullptr);
        if (result!=MOD_OK) return result;
    }
    struct Toggle { const char* label; const char* help; ConfigVarHandle handle; };
    const Toggle toggles[] = {
        {"Reset on area change", "Start from the game's camera angle when entering an area. Turn off to preserve the previous orbit angle.", area_reset_var},
        {"Z-targeting camera", "Use the normal game camera while locked onto a target. Resume free orbit from the resulting angle when released.", targeting_var},
        {"L-button centering", "Use normal behind-Link centering while targeting without a target. Uses the game's configured targeting button.", centering_var},
        {"Hawk aiming camera", "Keep the normal camera aligned with hawk aiming. Turn off for independent orbit. Overrides Allow aiming camera for the hawk only.", hawk_var}
    };
    for (const auto& toggle : toggles) {
        UiControlDesc row = UI_CONTROL_DESC_INIT;
        row.kind = UI_CONTROL_TOGGLE; row.label = toggle.label; row.help_rml = toggle.help;
        row.binding = UI_BINDING_CONFIG_VAR; row.config_var = toggle.handle;
        const auto result = svc_ui->pane_add_control(ctx, pane, &row, nullptr);
        if (result != MOD_OK) return result;
    }
    return MOD_OK;
}
}
extern "C" {
MOD_EXPORT ModResult mod_initialize(ModError*) {
    state={};
    if (!resolve(get_controller_instance,"aurora::input::get_instance_for_player") ||
        !resolve(get_gamepad,"SDL_GetGamepadFromID") ||
        !resolve(get_axis,"SDL_GetGamepadAxis") ||
        !resolve(get_settings,"dusk::getSettings")) return MOD_UNAVAILABLE;
    ModResult r;
    if ((r=register_int("radial_deadzone",5,&deadzone_var))!=MOD_OK ||
        (r=register_int("eight_direction_snapping",0,&snapping_var))!=MOD_OK ||
        (r=register_int("rotation_speed",150,&speed_var))!=MOD_OK ||
        (r=register_int("orbit_distance",350,&distance_var))!=MOD_OK ||
        (r=register_int("allow_aiming_camera",1,&aim_var))!=MOD_OK ||
        (r=register_int("vertical_fov",60,&fov_var))!=MOD_OK ||
        (r=register_bool("z_targeting_camera",true,&targeting_var))!=MOD_OK ||
        (r=register_bool("l_button_centering",true,&centering_var))!=MOD_OK ||
        (r=register_bool("hawk_aiming_camera",true,&hawk_var))!=MOD_OK) return r;
    if ((r=register_bool("reset_on_area_change",true,&area_reset_var))!=MOD_OK) return r;
    UiModsPanelDesc panel=UI_MODS_PANEL_DESC_INIT; panel.build=build_panel;
    r=svc_ui->register_mods_panel(mod_ctx,&panel); if (r!=MOD_OK) return r;
    r=mods::hook::add_pre<FreeCamera>(svc_hook,before_free_camera);
    if (r!=MOD_OK) return r;
    r=mods::hook::add_pre<CameraRun>(svc_hook,before_camera);
    if (r!=MOD_OK) return r;
    r=mods::hook::add_post<CameraRun>(svc_hook,after_camera);
    if (r!=MOD_OK) return r;
    r=mods::hook::add_post<CameraNotRun>(svc_hook,after_stopped_camera);
    if (r==MOD_OK) mods::log::info("Hands Off My Camera: independent orbit enabled");
    return r;
}
MOD_EXPORT ModResult mod_update(ModError*) { return MOD_OK; }
MOD_EXPORT ModResult mod_shutdown(ModError*) { state={}; return MOD_OK; }
}
