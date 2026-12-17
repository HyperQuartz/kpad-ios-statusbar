#include <android/log.h>
#include <fcntl.h>
#include <jni.h>
#include <sys/system_properties.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "ls_date_filter_dex.h"
#include "zygisk.hpp"

#define LOG_TAG "KPAD_SB"

namespace {

void logi(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void logi(const char *fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    __android_log_write(ANDROID_LOG_INFO, LOG_TAG, buf);
}

std::string read_cmdline() {
    char buf[256] = {};
    int fd = open("/proc/self/cmdline", O_RDONLY | O_CLOEXEC);
    if (fd < 0) return {};
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n <= 0) return {};
    return std::string(buf);
}

int prop_int(const char *name, int def) {
    char buf[PROP_VALUE_MAX] = {};
    if (__system_property_get(name, buf) <= 0) return def;
    char *end = nullptr;
    long v = strtol(buf, &end, 10);
    return (end != buf) ? static_cast<int>(v) : def;
}

int64_t monotonic_ms() {
    struct timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<int64_t>(ts.tv_sec) * 1000LL + ts.tv_nsec / 1000000LL;
}

using PFN_println_native = jint (*)(JNIEnv *, jclass, jint, jint, jstring, jstring);
PFN_println_native orig_println_native = nullptr;

std::atomic<bool> g_busy{false};
bool g_is_systemui = false;
bool g_is_aod = false;
bool g_tf_patched = false;
jobject g_semibold_tf = nullptr;
jobject g_medium_tf = nullptr;
jobject g_ls_date_tf = nullptr;
int g_ls_date_wght = -1;
int64_t g_last_sweep_ms = 0;
int64_t g_last_cc_walk_ms = 0;
int64_t g_pending_sb_pad_ms = 0;
jclass g_ls_filter_cls = nullptr;
jmethodID g_ls_filter_ctor = nullptr;
jmethodID g_ls_filter_upd = nullptr;
bool g_ls_filter_init_tried = false;
int64_t g_first_hit_ms = 0;

jobject g_app_cl = nullptr;
jmethodID g_cl_load_cls = nullptr;

struct SbJniCache {
    bool core_init = false;
    bool sysui_init = false;
    bool wmg_init = false;
    bool ls_init = false;

    jstring tnum_str = nullptr;
    jstring jfmt_gz = nullptr;
    jstring jfmt_ln = nullptr;

    jclass list_cls = nullptr;
    jmethodID list_size = nullptr;
    jmethodID list_get = nullptr;

    jclass tv_cls = nullptr;
    jmethodID tv_get_tf = nullptr;
    jmethodID tv_set_tf = nullptr;
    jmethodID tv_get_ff = nullptr;
    jmethodID tv_set_ff = nullptr;
    jmethodID tv_get_text = nullptr;
    jmethodID tv_set_text = nullptr;
    jmethodID tv_get_sz = nullptr;
    jmethodID tv_set_sz = nullptr;
    jmethodID tv_get_filters = nullptr;
    jmethodID tv_set_filters = nullptr;

    jclass view_cls = nullptr;
    jmethodID v_get_ld = nullptr;
    jmethodID v_set_ld = nullptr;
    jmethodID v_req_layout = nullptr;
    jmethodID v_set_pad = nullptr;
    jmethodID v_get_res = nullptr;
    jmethodID v_get_ctx = nullptr;
    jmethodID v_get_id = nullptr;
    jmethodID v_get_vis = nullptr;
    jmethodID v_inv = nullptr;
    jmethodID v_get_parent = nullptr;
    jmethodID v_get_pad_l = nullptr;
    jmethodID v_get_pad_t = nullptr;
    jmethodID v_get_pad_r = nullptr;
    jmethodID v_get_pad_b = nullptr;

    jclass vg_cls = nullptr;
    jmethodID vg_count = nullptr;
    jmethodID vg_child = nullptr;

    jclass res_cls = nullptr;
    jmethodID res_dm = nullptr;
    jmethodID res_entry_name = nullptr;

    jclass dm_cls = nullptr;
    jfieldID dm_density = nullptr;

    jclass cs_cls = nullptr;
    jmethodID cs_tostr = nullptr;

    jclass csl_cls = nullptr;
    jmethodID csl_val = nullptr;

    jclass dr_cls = nullptr;
    jmethodID dr_tint = nullptr;

    jclass iv_cls = nullptr;
    jmethodID iv_tint = nullptr;

    jclass paint_cls = nullptr;
    jmethodID p_get_tf = nullptr;
    jmethodID p_set_tf = nullptr;
    jmethodID p_set_ff = nullptr;
    jmethodID p_get_col = nullptr;

    jclass if_cls = nullptr;
    jclass sys_cls = nullptr;
    jmethodID sys_idhash = nullptr;

    // SystemUI controllers & views
    jclass dep_cls = nullptr;
    jfieldID sdep_fid = nullptr;
    jmethodID get_dep_mid = nullptr;
    jobject sdep = nullptr;

    jclass bat_ctrl_cls = nullptr;
    jclass bat_iface = nullptr;
    jobject bat_ctrl = nullptr;
    jfieldID cb_fid = nullptr;

    jclass bat_view_cls = nullptr;
    jfieldID style_fid = nullptr;
    jfieldID dig_fid = nullptr;
    jfieldID pct_cont_fid = nullptr;
    jfieldID pct_tv_fid = nullptr;
    jfieldID mark_tv_fid = nullptr;
    jfieldID hollow_fid = nullptr;

    bool hollow_init = false;
    jclass hollow_cls = nullptr;
    jfieldID f_lvl = nullptr;
    jfieldID f_chg = nullptr;
    jfieldID f_qchg = nullptr;
    jfieldID f_ps = nullptr;
    jfieldID f_low = nullptr;
    jfieldID f_ut = nullptr;
    jfieldID f_lcol = nullptr;
    jfieldID f_lwhite = nullptr;
    jfieldID f_tp = nullptr;
    jfieldID f_sbg = nullptr;
    jmethodID m_upd = nullptr;
    jmethodID m_upd2 = nullptr;

    jclass clk_ctrl_cls = nullptr;
    jobject clk_ctrl = nullptr;
    jfieldID cl_fid = nullptr;
    jclass miui_clk_cls = nullptr;
    jfieldID clk_mode_fid = nullptr;
    jmethodID clk_set_mode_mid = nullptr;
    jclass header_clk_cls = nullptr;

    jclass priv_iface = nullptr;
    jclass priv_impl_cls = nullptr;
    jobject priv_ctrl = nullptr;
    jfieldID pi_fid = nullptr;
    jclass pi_cls = nullptr;
    jfieldID types_fid = nullptr;
    jfieldID dot_col_fid = nullptr;
    jfieldID cc_col_fid = nullptr;
    jfieldID flares_fid = nullptr;
    jclass fl_cls = nullptr;
    jfieldID dot_iv_fid = nullptr;
    jmethodID upd_mid = nullptr;

    // Lockscreen / AOD
    jclass cta_cls = nullptr;
    jclass wmg_cls = nullptr;
    jmethodID wmg_get = nullptr;
    jfieldID wmg_views_fid = nullptr;
    jobject wmg = nullptr;
    jfieldID line_type_fid = nullptr;
    jfieldID cal_fid = nullptr;
    jclass cal_cls = nullptr;
    jmethodID cal_fmt = nullptr;
};

SbJniCache g_jc{};
int g_last_mviews_count = -1;
jint g_last_mviews_hash = 0;
int64_t g_last_ls_walk_ms = 0;

jclass global_find_cls(JNIEnv *env, const char *name) {
    jclass local = env->FindClass(name);
    if (!local || env->ExceptionCheck()) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        return nullptr;
    }
    auto g = reinterpret_cast<jclass>(env->NewGlobalRef(local));
    env->DeleteLocalRef(local);
    return g;
}

jobject get_app_classloader(JNIEnv *env) {
    if (g_app_cl && g_cl_load_cls) return g_app_cl;
    jclass at_cls = env->FindClass("android/app/ActivityThread");
    if (!at_cls || env->ExceptionCheck()) return nullptr;
    jmethodID cur_app_mid =
        env->GetStaticMethodID(at_cls, "currentApplication", "()Landroid/app/Application;");
    if (!cur_app_mid || env->ExceptionCheck()) return nullptr;
    jobject app = env->CallStaticObjectMethod(at_cls, cur_app_mid);
    if (!app || env->ExceptionCheck()) return nullptr;
    jclass app_cls = env->GetObjectClass(app);
    jmethodID get_cl_mid =
        env->GetMethodID(app_cls, "getClassLoader", "()Ljava/lang/ClassLoader;");
    if (!get_cl_mid || env->ExceptionCheck()) return nullptr;
    jobject cl = env->CallObjectMethod(app, get_cl_mid);
    if (!cl || env->ExceptionCheck()) return nullptr;
    jclass cl_cls = env->GetObjectClass(cl);
    jmethodID load_mid = env->GetMethodID(cl_cls, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;");
    if (!load_mid || env->ExceptionCheck()) return nullptr;
    g_app_cl = env->NewGlobalRef(cl);
    g_cl_load_cls = load_mid;
    return g_app_cl;
}

jclass global_load_cls(JNIEnv *env, const char *name) {
    jobject cl = get_app_classloader(env);
    if (!cl || !g_cl_load_cls) return nullptr;
    jstring s = env->NewStringUTF(name);
    auto local = reinterpret_cast<jclass>(env->CallObjectMethod(cl, g_cl_load_cls, s));
    env->DeleteLocalRef(s);
    if (!local || env->ExceptionCheck()) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        return nullptr;
    }
    auto g = reinterpret_cast<jclass>(env->NewGlobalRef(local));
    env->DeleteLocalRef(local);
    return g;
}

bool ensure_core_jni(JNIEnv *env) {
    if (g_jc.core_init) return true;
    if (!get_app_classloader(env)) return false;

    jstring tnum_l = env->NewStringUTF("tnum");
    if (tnum_l && !env->ExceptionCheck()) {
        g_jc.tnum_str = reinterpret_cast<jstring>(env->NewGlobalRef(tnum_l));
        env->DeleteLocalRef(tnum_l);
    }

    g_jc.list_cls = global_find_cls(env, "java/util/List");
    if (g_jc.list_cls) {
        g_jc.list_size = env->GetMethodID(g_jc.list_cls, "size", "()I");
        g_jc.list_get = env->GetMethodID(g_jc.list_cls, "get", "(I)Ljava/lang/Object;");
    }

    g_jc.tv_cls = global_find_cls(env, "android/widget/TextView");
    if (g_jc.tv_cls) {
        g_jc.tv_get_tf = env->GetMethodID(g_jc.tv_cls, "getTypeface", "()Landroid/graphics/Typeface;");
        g_jc.tv_set_tf = env->GetMethodID(g_jc.tv_cls, "setTypeface", "(Landroid/graphics/Typeface;)V");
        g_jc.tv_get_ff = env->GetMethodID(g_jc.tv_cls, "getFontFeatureSettings", "()Ljava/lang/String;");
        g_jc.tv_set_ff = env->GetMethodID(g_jc.tv_cls, "setFontFeatureSettings", "(Ljava/lang/String;)V");
        g_jc.tv_get_text = env->GetMethodID(g_jc.tv_cls, "getText", "()Ljava/lang/CharSequence;");
        g_jc.tv_set_text = env->GetMethodID(g_jc.tv_cls, "setText", "(Ljava/lang/CharSequence;)V");
        g_jc.tv_get_sz = env->GetMethodID(g_jc.tv_cls, "getTextSize", "()F");
        g_jc.tv_set_sz = env->GetMethodID(g_jc.tv_cls, "setTextSize", "(IF)V");
        g_jc.tv_get_filters = env->GetMethodID(g_jc.tv_cls, "getFilters", "()[Landroid/text/InputFilter;");
        g_jc.tv_set_filters = env->GetMethodID(g_jc.tv_cls, "setFilters", "([Landroid/text/InputFilter;)V");
    }

    g_jc.view_cls = global_find_cls(env, "android/view/View");
    if (g_jc.view_cls) {
        g_jc.v_get_ld = env->GetMethodID(g_jc.view_cls, "getLayoutDirection", "()I");
        g_jc.v_set_ld = env->GetMethodID(g_jc.view_cls, "setLayoutDirection", "(I)V");
        g_jc.v_req_layout = env->GetMethodID(g_jc.view_cls, "requestLayout", "()V");
        g_jc.v_set_pad = env->GetMethodID(g_jc.view_cls, "setPadding", "(IIII)V");
        g_jc.v_get_res = env->GetMethodID(g_jc.view_cls, "getResources", "()Landroid/content/res/Resources;");
        g_jc.v_get_ctx = env->GetMethodID(g_jc.view_cls, "getContext", "()Landroid/content/Context;");
        g_jc.v_get_id = env->GetMethodID(g_jc.view_cls, "getId", "()I");
        g_jc.v_get_vis = env->GetMethodID(g_jc.view_cls, "getVisibility", "()I");
        g_jc.v_inv = env->GetMethodID(g_jc.view_cls, "invalidate", "()V");
        g_jc.v_get_parent = env->GetMethodID(g_jc.view_cls, "getParent", "()Landroid/view/ViewParent;");
        g_jc.v_get_pad_l = env->GetMethodID(g_jc.view_cls, "getPaddingLeft", "()I");
        g_jc.v_get_pad_t = env->GetMethodID(g_jc.view_cls, "getPaddingTop", "()I");
        g_jc.v_get_pad_r = env->GetMethodID(g_jc.view_cls, "getPaddingRight", "()I");
        g_jc.v_get_pad_b = env->GetMethodID(g_jc.view_cls, "getPaddingBottom", "()I");
    }

    g_jc.vg_cls = global_find_cls(env, "android/view/ViewGroup");
    if (g_jc.vg_cls) {
        g_jc.vg_count = env->GetMethodID(g_jc.vg_cls, "getChildCount", "()I");
        g_jc.vg_child = env->GetMethodID(g_jc.vg_cls, "getChildAt", "(I)Landroid/view/View;");
    }

    g_jc.res_cls = global_find_cls(env, "android/content/res/Resources");
    if (g_jc.res_cls) {
        g_jc.res_dm = env->GetMethodID(g_jc.res_cls, "getDisplayMetrics", "()Landroid/util/DisplayMetrics;");
        g_jc.res_entry_name = env->GetMethodID(g_jc.res_cls, "getResourceEntryName", "(I)Ljava/lang/String;");
    }

    g_jc.dm_cls = global_find_cls(env, "android/util/DisplayMetrics");
    if (g_jc.dm_cls) g_jc.dm_density = env->GetFieldID(g_jc.dm_cls, "density", "F");

    g_jc.cs_cls = global_find_cls(env, "java/lang/CharSequence");
    if (g_jc.cs_cls) g_jc.cs_tostr = env->GetMethodID(g_jc.cs_cls, "toString", "()Ljava/lang/String;");

    g_jc.csl_cls = global_find_cls(env, "android/content/res/ColorStateList");
    if (g_jc.csl_cls) g_jc.csl_val = env->GetStaticMethodID(g_jc.csl_cls, "valueOf", "(I)Landroid/content/res/ColorStateList;");

    g_jc.dr_cls = global_find_cls(env, "android/graphics/drawable/Drawable");
    if (g_jc.dr_cls) g_jc.dr_tint = env->GetMethodID(g_jc.dr_cls, "setTintList", "(Landroid/content/res/ColorStateList;)V");

    g_jc.iv_cls = global_find_cls(env, "android/widget/ImageView");
    if (g_jc.iv_cls) g_jc.iv_tint = env->GetMethodID(g_jc.iv_cls, "setImageTintList", "(Landroid/content/res/ColorStateList;)V");

    g_jc.paint_cls = global_find_cls(env, "android/graphics/Paint");
    if (g_jc.paint_cls) {
        g_jc.p_get_tf = env->GetMethodID(g_jc.paint_cls, "getTypeface", "()Landroid/graphics/Typeface;");
        g_jc.p_set_tf = env->GetMethodID(g_jc.paint_cls, "setTypeface", "(Landroid/graphics/Typeface;)Landroid/graphics/Typeface;");
        g_jc.p_set_ff = env->GetMethodID(g_jc.paint_cls, "setFontFeatureSettings", "(Ljava/lang/String;)V");
        g_jc.p_get_col = env->GetMethodID(g_jc.paint_cls, "getColor", "()I");
    }

    g_jc.if_cls = global_find_cls(env, "android/text/InputFilter");
    g_jc.sys_cls = global_find_cls(env, "java/lang/System");
    if (g_jc.sys_cls) g_jc.sys_idhash = env->GetStaticMethodID(g_jc.sys_cls, "identityHashCode", "(Ljava/lang/Object;)I");

    if (env->ExceptionCheck()) env->ExceptionClear();
    g_jc.core_init = (g_jc.list_cls && g_jc.tv_cls && g_jc.view_cls && g_jc.vg_cls && g_jc.res_cls);
    return g_jc.core_init;
}

bool ensure_sysui_jni(JNIEnv *env) {
    if (!ensure_core_jni(env)) return false;
    if (!g_jc.sysui_init) {
        g_jc.dep_cls = global_load_cls(env, "com.android.systemui.Dependency");
        if (g_jc.dep_cls) {
            g_jc.sdep_fid = env->GetStaticFieldID(g_jc.dep_cls, "sDependency", "Lcom/android/systemui/Dependency;");
            g_jc.get_dep_mid = env->GetMethodID(g_jc.dep_cls, "getDependencyInner", "(Ljava/lang/Object;)Ljava/lang/Object;");
        }
        g_jc.bat_ctrl_cls = global_load_cls(env, "com.android.systemui.statusbar.policy.BatteryControllerImpl");
        g_jc.bat_iface = global_load_cls(env, "com.android.systemui.statusbar.policy.BatteryController");
        if (g_jc.bat_ctrl_cls) {
            g_jc.cb_fid = env->GetFieldID(g_jc.bat_ctrl_cls, "mChangeCallbacks", "Ljava/util/ArrayList;");
        }
        g_jc.bat_view_cls = global_load_cls(env, "com.android.systemui.statusbar.views.MiuiBatteryMeterView");
        if (g_jc.bat_view_cls) {
            g_jc.style_fid = env->GetFieldID(g_jc.bat_view_cls, "mBatteryStyle", "I");
            if (env->ExceptionCheck()) { env->ExceptionClear(); g_jc.style_fid = nullptr; }
            g_jc.dig_fid = env->GetFieldID(g_jc.bat_view_cls, "mBatteryDigitalView", "Landroid/widget/FrameLayout;");
            g_jc.pct_cont_fid = env->GetFieldID(g_jc.bat_view_cls, "mBatteryPercentContainer", "Landroid/widget/LinearLayout;");
            g_jc.pct_tv_fid = env->GetFieldID(g_jc.bat_view_cls, "mBatteryPercentView", "Landroid/widget/TextView;");
            g_jc.mark_tv_fid = env->GetFieldID(g_jc.bat_view_cls, "mBatteryPercentMarkView", "Landroid/widget/TextView;");
            g_jc.hollow_fid = env->GetFieldID(
                g_jc.bat_view_cls, "mHollowBatteryIconView",
                "Lcom/android/systemui/statusbar/views/MiuiHollowBatteryMeterIconView;");
            if (env->ExceptionCheck()) { env->ExceptionClear(); g_jc.hollow_fid = nullptr; }
        }
        g_jc.clk_ctrl_cls = global_load_cls(env, "com.android.systemui.statusbar.policy.MiuiStatusBarClockController");
        if (g_jc.clk_ctrl_cls) {
            g_jc.cl_fid = env->GetFieldID(g_jc.clk_ctrl_cls, "mClockListeners", "Ljava/util/ArrayList;");
        }
        g_jc.miui_clk_cls = global_load_cls(env, "com.android.systemui.statusbar.views.MiuiClock");
        if (g_jc.miui_clk_cls) {
            g_jc.clk_mode_fid = env->GetFieldID(g_jc.miui_clk_cls, "mClockMode", "I");
            g_jc.clk_set_mode_mid = env->GetMethodID(g_jc.miui_clk_cls, "setClockMode", "(I)V");
            if (env->ExceptionCheck()) {
                env->ExceptionClear();
                g_jc.clk_mode_fid = nullptr;
                g_jc.clk_set_mode_mid = nullptr;
            }
        }
        g_jc.header_clk_cls = global_load_cls(env, "com.android.systemui.statusbar.views.MiuiNotificationHeaderClock");

        g_jc.priv_iface = global_load_cls(env, "com.android.systemui.plugins.miui.statusbar.MiuiPrivacyController");
        g_jc.priv_impl_cls = global_load_cls(env, "com.android.systemui.statusbar.privacy.MiuiPrivacyControllerImpl");
        if (g_jc.priv_impl_cls) {
            g_jc.pi_fid = env->GetFieldID(
                g_jc.priv_impl_cls, "mPromptInfo",
                "Lcom/android/systemui/statusbar/privacy/MiuiPrivacyControllerImpl$MiuiPromptInfoImpl;");
            g_jc.flares_fid = env->GetFieldID(
                g_jc.priv_impl_cls, "mPrivacyFlaresDotController",
                "Lcom/android/systemui/statusbar/privacy/MiuiPrivacyFlaresDotController;");
            g_jc.upd_mid = env->GetMethodID(g_jc.priv_impl_cls, "updatePrompt", "()V");
        }
        if (env->ExceptionCheck()) env->ExceptionClear();
        g_jc.sysui_init = (g_jc.dep_cls && g_jc.sdep_fid && g_jc.get_dep_mid);
    }
    if (!g_jc.sysui_init) return false;

    if (!g_jc.sdep) {
        jobject sdep_l = env->GetStaticObjectField(g_jc.dep_cls, g_jc.sdep_fid);
        if (sdep_l && !env->ExceptionCheck()) {
            g_jc.sdep = env->NewGlobalRef(sdep_l);
            env->DeleteLocalRef(sdep_l);
        } else if (env->ExceptionCheck()) {
            env->ExceptionClear();
        }
    }
    if (!g_jc.sdep) return false;

    if (!g_jc.bat_ctrl && g_jc.bat_ctrl_cls) {
        jobject bc = env->CallObjectMethod(g_jc.sdep, g_jc.get_dep_mid, g_jc.bat_ctrl_cls);
        if ((!bc || env->ExceptionCheck()) && g_jc.bat_iface) {
            if (env->ExceptionCheck()) env->ExceptionClear();
            bc = env->CallObjectMethod(g_jc.sdep, g_jc.get_dep_mid, g_jc.bat_iface);
        }
        if (bc && !env->ExceptionCheck()) {
            g_jc.bat_ctrl = env->NewGlobalRef(bc);
            env->DeleteLocalRef(bc);
        } else if (env->ExceptionCheck()) {
            env->ExceptionClear();
        }
    }
    if (!g_jc.clk_ctrl && g_jc.clk_ctrl_cls) {
        jobject cc = env->CallObjectMethod(g_jc.sdep, g_jc.get_dep_mid, g_jc.clk_ctrl_cls);
        if (cc && !env->ExceptionCheck()) {
            g_jc.clk_ctrl = env->NewGlobalRef(cc);
            env->DeleteLocalRef(cc);
        } else if (env->ExceptionCheck()) {
            env->ExceptionClear();
        }
    }
    if (!g_jc.priv_ctrl && g_jc.priv_impl_cls) {
        jobject pc = g_jc.priv_iface ? env->CallObjectMethod(g_jc.sdep, g_jc.get_dep_mid, g_jc.priv_iface) : nullptr;
        if (env->ExceptionCheck()) { env->ExceptionClear(); pc = nullptr; }
        if (!pc) {
            pc = env->CallObjectMethod(g_jc.sdep, g_jc.get_dep_mid, g_jc.priv_impl_cls);
            if (env->ExceptionCheck()) { env->ExceptionClear(); pc = nullptr; }
        }
        if (pc && env->IsInstanceOf(pc, g_jc.priv_impl_cls)) {
            g_jc.priv_ctrl = env->NewGlobalRef(pc);
        }
        if (pc) env->DeleteLocalRef(pc);
    }
    return true;
}

bool ensure_hollow_jni(JNIEnv *env, jobject hview) {
    if (g_jc.hollow_init) return g_jc.hollow_cls != nullptr;
    g_jc.hollow_init = true;
    jclass h_cls = env->GetObjectClass(hview);
    if (!h_cls || env->ExceptionCheck()) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        return false;
    }
    g_jc.hollow_cls = reinterpret_cast<jclass>(env->NewGlobalRef(h_cls));
    g_jc.f_lvl = env->GetFieldID(h_cls, "level", "I");
    g_jc.f_chg = env->GetFieldID(h_cls, "charging", "Z");
    g_jc.f_qchg = env->GetFieldID(h_cls, "quickCharging", "Z");
    g_jc.f_ps = env->GetFieldID(h_cls, "powerSave", "Z");
    g_jc.f_low = env->GetFieldID(h_cls, "low", "Z");
    g_jc.f_ut = env->GetFieldID(h_cls, "useTint", "Z");
    g_jc.f_lcol = env->GetFieldID(h_cls, "batteryLowColor", "I");
    g_jc.f_lwhite = env->GetFieldID(h_cls, "batteryLevelWhite", "I");
    g_jc.f_tp = env->GetFieldID(h_cls, "textPaint", "Landroid/graphics/Paint;");
    g_jc.f_sbg = env->GetFieldID(h_cls, "secondBackground", "Landroid/graphics/drawable/Drawable;");
    g_jc.m_upd = env->GetMethodID(h_cls, "updateBatteryDrawable", "()V");
    g_jc.m_upd2 = env->GetMethodID(h_cls, "updateSecondBitmap", "()V");
    env->DeleteLocalRef(h_cls);
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        g_jc.hollow_cls = nullptr;
        return false;
    }
    return (g_jc.f_lvl && g_jc.f_chg && g_jc.f_qchg && g_jc.f_ps && g_jc.f_low && g_jc.f_ut &&
            g_jc.f_lcol && g_jc.f_lwhite && g_jc.f_tp && g_jc.m_upd);
}

bool ensure_wmg_jni(JNIEnv *env) {
    if (!ensure_core_jni(env)) return false;
    if (g_jc.wmg_init) return (g_jc.wmg && g_jc.wmg_views_fid);
    g_jc.wmg_init = true;

    g_jc.wmg_cls = global_find_cls(env, "android/view/WindowManagerGlobal");
    if (g_jc.wmg_cls) {
        g_jc.wmg_get = env->GetStaticMethodID(g_jc.wmg_cls, "getInstance", "()Landroid/view/WindowManagerGlobal;");
        g_jc.wmg_views_fid = env->GetFieldID(g_jc.wmg_cls, "mViews", "Ljava/util/ArrayList;");
        if (g_jc.wmg_get && !env->ExceptionCheck()) {
            jobject wmg_l = env->CallStaticObjectMethod(g_jc.wmg_cls, g_jc.wmg_get);
            if (wmg_l && !env->ExceptionCheck()) {
                g_jc.wmg = env->NewGlobalRef(wmg_l);
                env->DeleteLocalRef(wmg_l);
            }
        }
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    return (g_jc.wmg && g_jc.wmg_views_fid);
}

bool ensure_ls_jni(JNIEnv *env) {
    if (!ensure_wmg_jni(env)) return false;
    if (g_jc.ls_init) return (g_jc.cta_cls && g_jc.wmg);
    g_jc.ls_init = true;

    g_jc.cta_cls = global_load_cls(env, "com.miui.clock.classic.ClassicTextAreaView");
    if (g_jc.cta_cls) {
        g_jc.line_type_fid = env->GetFieldID(g_jc.cta_cls, "mCurrentLineType", "I");
        g_jc.cal_fid = env->GetFieldID(g_jc.cta_cls, "mCalendar", "Lmiuix/pickerwidget/date/Calendar;");
    }
    g_jc.cal_cls = global_load_cls(env, "miuix.pickerwidget.date.Calendar");
    if (g_jc.cal_cls) {
        g_jc.cal_fmt = env->GetMethodID(
            g_jc.cal_cls, "format", "(Landroid/content/Context;Ljava/lang/CharSequence;)Ljava/lang/String;");
    }
    jstring gz_l = env->NewStringUTF("YY\xE5\xB9\xB4");
    jstring ln_l = env->NewStringUTF("N\xE6\x9C\x88" "e");
    if (gz_l && !env->ExceptionCheck()) {
        g_jc.jfmt_gz = reinterpret_cast<jstring>(env->NewGlobalRef(gz_l));
        env->DeleteLocalRef(gz_l);
    }
    if (ln_l && !env->ExceptionCheck()) {
        g_jc.jfmt_ln = reinterpret_cast<jstring>(env->NewGlobalRef(ln_l));
        env->DeleteLocalRef(ln_l);
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    return (g_jc.cta_cls && g_jc.wmg && g_jc.wmg_views_fid);
}

jobject build_ios_typeface(JNIEnv *env, int wght, const char *pf_path, int pf_wght,
                           bool &used_custom_fallback) {
    used_custom_fallback = false;
    if (env->PushLocalFrame(32) < 0) return nullptr;

    jobject result = nullptr;

    // Try API 29+ Typeface.CustomFallbackBuilder with SFProText-VF.ttf + PingFangSC
    jclass file_cls = env->FindClass("java/io/File");
    jclass fb_cls = env->FindClass("android/graphics/fonts/Font$Builder");
    jclass ffb_cls = env->FindClass("android/graphics/fonts/FontFamily$Builder");
    jclass cfb_cls = env->FindClass("android/graphics/Typeface$CustomFallbackBuilder");
    if (file_cls && fb_cls && ffb_cls && cfb_cls && !env->ExceptionCheck()) {
        jmethodID file_init = env->GetMethodID(file_cls, "<init>", "(Ljava/lang/String;)V");
        jmethodID file_exists = env->GetMethodID(file_cls, "exists", "()Z");
        jmethodID fb_init = env->GetMethodID(fb_cls, "<init>", "(Ljava/io/File;)V");
        jmethodID fb_set_wght =
            env->GetMethodID(fb_cls, "setWeight", "(I)Landroid/graphics/fonts/Font$Builder;");
        jmethodID fb_set_var = env->GetMethodID(
            fb_cls, "setFontVariationSettings",
            "(Ljava/lang/String;)Landroid/graphics/fonts/Font$Builder;");
        jmethodID fb_build = env->GetMethodID(fb_cls, "build", "()Landroid/graphics/fonts/Font;");
        jmethodID ffb_init =
            env->GetMethodID(ffb_cls, "<init>", "(Landroid/graphics/fonts/Font;)V");
        jmethodID ffb_build =
            env->GetMethodID(ffb_cls, "build", "()Landroid/graphics/fonts/FontFamily;");
        jmethodID cfb_init =
            env->GetMethodID(cfb_cls, "<init>", "(Landroid/graphics/fonts/FontFamily;)V");
        jmethodID cfb_add = env->GetMethodID(
            cfb_cls, "addCustomFallback",
            "(Landroid/graphics/fonts/FontFamily;)Landroid/graphics/Typeface$CustomFallbackBuilder;");
        jmethodID cfb_sys = env->GetMethodID(
            cfb_cls, "setSystemFallback",
            "(Ljava/lang/String;)Landroid/graphics/Typeface$CustomFallbackBuilder;");
        jmethodID cfb_build = env->GetMethodID(cfb_cls, "build", "()Landroid/graphics/Typeface;");

        if (file_init && file_exists && fb_init && fb_set_wght && fb_set_var && fb_build &&
            ffb_init && ffb_build && cfb_init && cfb_add && cfb_sys && cfb_build &&
            !env->ExceptionCheck()) {
            jstring sf_path = env->NewStringUTF("/product/fonts/SFProText-VF.ttf");
            jstring pf_jpath = env->NewStringUTF(pf_path);
            jobject sf_file = env->NewObject(file_cls, file_init, sf_path);
            jobject pf_file = env->NewObject(file_cls, file_init, pf_jpath);
            bool sf_ok = sf_file && !env->ExceptionCheck() &&
                         env->CallBooleanMethod(sf_file, file_exists);
            bool pf_ok = pf_file && !env->ExceptionCheck() &&
                         env->CallBooleanMethod(pf_file, file_exists);

            if (sf_ok && pf_ok && !env->ExceptionCheck()) {
                char var_buf[32];
                snprintf(var_buf, sizeof(var_buf), "'wght' %d", wght);
                jstring jvar = env->NewStringUTF(var_buf);

                jobject sf_builder = env->NewObject(fb_cls, fb_init, sf_file);
                if (sf_builder && !env->ExceptionCheck()) {
                    env->CallObjectMethod(sf_builder, fb_set_wght, wght);
                    env->CallObjectMethod(sf_builder, fb_set_var, jvar);
                }
                jobject sf_font =
                    (sf_builder && !env->ExceptionCheck())
                        ? env->CallObjectMethod(sf_builder, fb_build)
                        : nullptr;
                jobject sf_fam_b =
                    (sf_font && !env->ExceptionCheck())
                        ? env->NewObject(ffb_cls, ffb_init, sf_font)
                        : nullptr;
                jobject sf_fam =
                    (sf_fam_b && !env->ExceptionCheck())
                        ? env->CallObjectMethod(sf_fam_b, ffb_build)
                        : nullptr;

                jobject pf_builder =
                    (sf_fam && !env->ExceptionCheck())
                        ? env->NewObject(fb_cls, fb_init, pf_file)
                        : nullptr;
                if (pf_builder && !env->ExceptionCheck()) {
                    env->CallObjectMethod(pf_builder, fb_set_wght, pf_wght);
                }
                jobject pf_font =
                    (pf_builder && !env->ExceptionCheck())
                        ? env->CallObjectMethod(pf_builder, fb_build)
                        : nullptr;
                jobject pf_fam_b =
                    (pf_font && !env->ExceptionCheck())
                        ? env->NewObject(ffb_cls, ffb_init, pf_font)
                        : nullptr;
                jobject pf_fam =
                    (pf_fam_b && !env->ExceptionCheck())
                        ? env->CallObjectMethod(pf_fam_b, ffb_build)
                        : nullptr;

                if (sf_fam && pf_fam && !env->ExceptionCheck()) {
                    jobject cfb = env->NewObject(cfb_cls, cfb_init, sf_fam);
                    if (cfb && !env->ExceptionCheck()) {
                        env->CallObjectMethod(cfb, cfb_add, pf_fam);
                        jstring j_sans = env->NewStringUTF("sans-serif");
                        env->CallObjectMethod(cfb, cfb_sys, j_sans);
                        jobject tf = env->CallObjectMethod(cfb, cfb_build);
                        if (tf && !env->ExceptionCheck()) {
                            result = tf;
                            used_custom_fallback = true;
                        }
                    }
                }
            }
        }
    }
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        result = nullptr;
        used_custom_fallback = false;
    }

    if (!result) {
        jclass tf_cls = env->FindClass("android/graphics/Typeface");
        if (tf_cls && !env->ExceptionCheck()) {
            jfieldID sans_fid =
                env->GetStaticFieldID(tf_cls, "SANS_SERIF", "Landroid/graphics/Typeface;");
            jmethodID create_mid = env->GetStaticMethodID(
                tf_cls, "create", "(Landroid/graphics/Typeface;IZ)Landroid/graphics/Typeface;");
            if (sans_fid && create_mid && !env->ExceptionCheck()) {
                jobject sans_tf = env->GetStaticObjectField(tf_cls, sans_fid);
                result = env->CallStaticObjectMethod(tf_cls, create_mid, sans_tf, wght, JNI_FALSE);
                if (env->ExceptionCheck()) {
                    env->ExceptionClear();
                    result = nullptr;
                }
            }
        }
    }

    if (result) {
        return env->PopLocalFrame(result);
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->PopLocalFrame(nullptr);
    return nullptr;
}

jobject build_semibold_typeface(JNIEnv *env, int wght, bool &used_custom_fallback) {
    return build_ios_typeface(env, wght, "/product/fonts/PingFangSC-Semibold.ttf", 600,
                              used_custom_fallback);
}

bool patch_typefaces(JNIEnv *env, int wght) {
    if (g_tf_patched) return true;
    if (env->PushLocalFrame(32) < 0) return false;

    auto cleanup = [&](bool ok) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        env->PopLocalFrame(nullptr);
        return ok;
    };

    jobject cl = get_app_classloader(env);
    if (!cl) return cleanup(false);

    bool used_custom = false;
    jobject semibold_tf = build_semibold_typeface(env, wght, used_custom);
    if (!semibold_tf || env->ExceptionCheck()) return cleanup(false);

    jint resolved_wght = -1;
    jclass tf_cls = env->FindClass("android/graphics/Typeface");
    if (tf_cls && !env->ExceptionCheck()) {
        jmethodID get_wght_mid = env->GetMethodID(tf_cls, "getWeight", "()I");
        if (get_wght_mid && !env->ExceptionCheck()) {
            resolved_wght = env->CallIntMethod(semibold_tf, get_wght_mid);
            if (env->ExceptionCheck()) {
                env->ExceptionClear();
                resolved_wght = -1;
            }
        }
    }
    logi("built semibold typeface via %s (req_wght=%d, tf.getWeight=%d, fonts_link=%d)",
         used_custom ? "CustomFallbackBuilder" : "SANS_SERIF", wght, resolved_wght,
         prop_int("debug.kpad.fonts.ready", -1));

    g_semibold_tf = env->NewGlobalRef(semibold_tf);

    bool used_med_custom = false;
    jobject med_tf = build_ios_typeface(env, 500, "/product/fonts/PingFangSC-Medium.ttf", 500,
                                        used_med_custom);
    if (med_tf && !env->ExceptionCheck()) {
        g_medium_tf = env->NewGlobalRef(med_tf);
        env->DeleteLocalRef(med_tf);
        logi("built medium typeface via %s (req_wght=500)",
             used_med_custom ? "CustomFallbackBuilder" : "SANS_SERIF");
    } else if (env->ExceptionCheck()) {
        env->ExceptionClear();
    }

    jclass cl_cls = env->GetObjectClass(cl);
    jmethodID load_cls =
        env->GetMethodID(cl_cls, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;");
    if (!load_cls || env->ExceptionCheck()) return cleanup(false);

    jstring mc_name = env->NewStringUTF("com.miui.utils.configs.MiuiConfigs");
    auto mc_cls = reinterpret_cast<jclass>(env->CallObjectMethod(cl, load_cls, mc_name));
    if (mc_cls && !env->ExceptionCheck()) {
        jclass cls_cls = env->FindClass("java/lang/Class");
        jmethodID get_field =
            env->GetMethodID(cls_cls, "getDeclaredField", "(Ljava/lang/String;)Ljava/lang/reflect/Field;");
        jclass fld_cls = env->FindClass("java/lang/reflect/Field");
        jmethodID get_mods = env->GetMethodID(fld_cls, "getModifiers", "()I");
        jclass mod_cls = env->FindClass("java/lang/reflect/Modifier");
        jmethodID is_final_mid = env->GetStaticMethodID(mod_cls, "isFinal", "(I)Z");

        const char *kFields[] = {
            "sMiproTypefaceWght460",
            "sFontWght660",
            "sMiproTypefaceWght500",
            "sMiproTypefaceWght600",
            "sMiproTypeface",
        };
        int ok_cnt = 0;
        for (const char *fname : kFields) {
            bool is_final = false;
            if (get_field && get_mods && is_final_mid) {
                jstring jfn = env->NewStringUTF(fname);
                jobject fld = env->CallObjectMethod(mc_cls, get_field, jfn);
                if (fld && !env->ExceptionCheck()) {
                    jint mods = env->CallIntMethod(fld, get_mods);
                    is_final = (env->CallStaticBooleanMethod(mod_cls, is_final_mid, mods) == JNI_TRUE);
                }
                if (env->ExceptionCheck()) env->ExceptionClear();
                if (fld) env->DeleteLocalRef(fld);
                env->DeleteLocalRef(jfn);
            }
            if (is_final) continue;

            jfieldID fid = env->GetStaticFieldID(mc_cls, fname, "Landroid/graphics/Typeface;");
            if (fid && !env->ExceptionCheck()) {
                env->SetStaticObjectField(mc_cls, fid, g_semibold_tf);
                if (env->ExceptionCheck()) {
                    env->ExceptionClear();
                } else {
                    ++ok_cnt;
                }
            } else if (env->ExceptionCheck()) {
                env->ExceptionClear();
            }
        }
        logi("MiuiConfigs Typeface patched (wght=%d, non-final fields=%d)", wght, ok_cnt);
    }

    g_tf_patched = true;
    return cleanup(true);
}

void apply_tnum_tv(JNIEnv *env, jobject tv) {
    if (!tv || !g_jc.tv_get_ff || !g_jc.tv_set_ff || !g_jc.tnum_str) return;
    auto cur = reinterpret_cast<jstring>(env->CallObjectMethod(tv, g_jc.tv_get_ff));
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return;
    }
    bool need = true;
    if (cur) {
        if (env->GetStringLength(cur) == 4) {
            const char *cs = env->GetStringUTFChars(cur, nullptr);
            if (cs) {
                need = (strcmp(cs, "tnum") != 0);
                env->ReleaseStringUTFChars(cur, cs);
            }
        }
        env->DeleteLocalRef(cur);
    }
    if (need) {
        env->CallVoidMethod(tv, g_jc.tv_set_ff, g_jc.tnum_str);
        if (env->ExceptionCheck()) env->ExceptionClear();
    }
}

void patch_privacy(JNIEnv *env) {
    if (!ensure_sysui_jni(env) || !g_jc.priv_ctrl || !g_jc.pi_fid) return;
    if (env->PushLocalFrame(24) < 0) return;
    auto cleanup = [&]() {
        if (env->ExceptionCheck()) env->ExceptionClear();
        env->PopLocalFrame(nullptr);
    };

    jobject pinfo = env->GetObjectField(g_jc.priv_ctrl, g_jc.pi_fid);
    if (!pinfo || env->ExceptionCheck()) return cleanup();

    if (!g_jc.pi_cls) {
        jclass lc = env->GetObjectClass(pinfo);
        if (lc && !env->ExceptionCheck()) {
            g_jc.pi_cls = reinterpret_cast<jclass>(env->NewGlobalRef(lc));
            g_jc.types_fid = env->GetFieldID(lc, "mMiuiType", "[I");
            g_jc.dot_col_fid = env->GetFieldID(lc, "mDotColor", "I");
            g_jc.cc_col_fid = env->GetFieldID(lc, "mControlCenterDotColor", "I");
            env->DeleteLocalRef(lc);
        }
    }
    if (!g_jc.types_fid || !g_jc.dot_col_fid || !g_jc.cc_col_fid || env->ExceptionCheck()) {
        return cleanup();
    }

    auto types_arr = reinterpret_cast<jintArray>(env->GetObjectField(pinfo, g_jc.types_fid));
    if (!types_arr || env->ExceptionCheck()) return cleanup();
    jsize len = env->GetArrayLength(types_arr);
    if (len <= 0) return cleanup();
    jint buf[8] = {};
    jsize copy_n = std::min<jsize>(len, 8);
    env->GetIntArrayRegion(types_arr, 0, copy_n, buf);
    if (env->ExceptionCheck()) return cleanup();

    bool cam = (copy_n > 0 && buf[0] == 1);
    bool mic = (copy_n > 1 && buf[1] == 1);
    bool loc = (copy_n > 2 && buf[2] == 1);
    jint target_color = 0;
    if (cam) {
        target_color = static_cast<jint>(0xFF30D158);
    } else if (mic) {
        target_color = static_cast<jint>(0xFFFF9F0A);
    } else if (loc) {
        target_color = static_cast<jint>(0xFF007AFF);
    }
    if (target_color == 0) return cleanup();

    jint cur_dot = env->GetIntField(pinfo, g_jc.dot_col_fid);
    jint cur_cc = env->GetIntField(pinfo, g_jc.cc_col_fid);
    if (cur_dot != target_color || cur_cc != target_color) {
        env->SetIntField(pinfo, g_jc.dot_col_fid, target_color);
        env->SetIntField(pinfo, g_jc.cc_col_fid, target_color);

        if (g_jc.flares_fid) {
            jobject flares = env->GetObjectField(g_jc.priv_ctrl, g_jc.flares_fid);
            if (flares && !env->ExceptionCheck()) {
                if (!g_jc.fl_cls) {
                    jclass fl_l = env->GetObjectClass(flares);
                    if (fl_l && !env->ExceptionCheck()) {
                        g_jc.fl_cls = reinterpret_cast<jclass>(env->NewGlobalRef(fl_l));
                        g_jc.dot_iv_fid = env->GetFieldID(fl_l, "mPrivacyDot", "Landroid/widget/ImageView;");
                        env->DeleteLocalRef(fl_l);
                    }
                }
                jobject dot_iv = (g_jc.dot_iv_fid && !env->ExceptionCheck())
                                     ? env->GetObjectField(flares, g_jc.dot_iv_fid)
                                     : nullptr;
                if (dot_iv && g_jc.csl_val && g_jc.iv_tint && !env->ExceptionCheck()) {
                    jobject csl = env->CallStaticObjectMethod(g_jc.csl_cls, g_jc.csl_val, target_color);
                    if (csl && !env->ExceptionCheck()) {
                        env->CallVoidMethod(dot_iv, g_jc.iv_tint, csl);
                    }
                }
            }
        }
        if (env->ExceptionCheck()) env->ExceptionClear();

        if (g_jc.upd_mid) {
            env->CallVoidMethod(g_jc.priv_ctrl, g_jc.upd_mid);
            if (env->ExceptionCheck()) env->ExceptionClear();
        }
        logi("privacy dot color updated: cam=%d mic=%d loc=%d -> 0x%08x",
             cam ? 1 : 0, mic ? 1 : 0, loc ? 1 : 0, static_cast<unsigned>(target_color));
    }

    cleanup();
}

bool patch_statusbar_container_padding(JNIEnv *env, jobject start_view, int pad_dp) {
    if (pad_dp <= 0 || !start_view) return false;
    if (!g_jc.view_cls || !g_jc.v_get_parent || !g_jc.v_get_pad_l || !g_jc.v_get_pad_t ||
        !g_jc.v_get_pad_r || !g_jc.v_get_pad_b || !g_jc.v_set_pad || !g_jc.v_req_layout ||
        !g_jc.v_get_id || !g_jc.v_get_res || !g_jc.res_dm || !g_jc.res_entry_name ||
        !g_jc.dm_density) {
        return false;
    }

    jobject cur = env->NewLocalRef(start_view);
    if (!cur) return false;
    bool result = false;
    for (int depth = 0; depth < 6 && cur; ++depth) {
        jobject parent = env->CallObjectMethod(cur, g_jc.v_get_parent);
        env->DeleteLocalRef(cur);
        cur = nullptr;
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
            if (parent) env->DeleteLocalRef(parent);
            break;
        }
        if (!parent) break;
        if (!env->IsInstanceOf(parent, g_jc.view_cls)) {
            env->DeleteLocalRef(parent);
            break;
        }

        jint vid = env->CallIntMethod(parent, g_jc.v_get_id);
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
            env->DeleteLocalRef(parent);
            break;
        }

        if (vid == -1) {
            cur = parent;
            continue;
        }

        jobject res = env->CallObjectMethod(parent, g_jc.v_get_res);
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
            res = nullptr;
        }
        jstring jname = nullptr;
        if (res) {
            jname = reinterpret_cast<jstring>(
                env->CallObjectMethod(res, g_jc.res_entry_name, vid));
            if (env->ExceptionCheck()) {
                env->ExceptionClear();
                jname = nullptr;
            }
        }
        const char *ename = jname ? env->GetStringUTFChars(jname, nullptr) : nullptr;
        bool hit_contents = false;
        bool hit_kg_content = false;
        bool matched = false;
        if (ename) {
            hit_contents = (strcmp(ename, "status_bar_contents") == 0);
            hit_kg_content = (strcmp(ename, "keyguard_status_bar_content") == 0);
            matched = hit_contents || hit_kg_content;
        }
        if (matched) {
            jobject dm = env->CallObjectMethod(res, g_jc.res_dm);
            if (env->ExceptionCheck()) {
                env->ExceptionClear();
                dm = nullptr;
            }
            float density = 2.86875f;
            if (dm) {
                jfloat d = env->GetFloatField(dm, g_jc.dm_density);
                if (!env->ExceptionCheck() && d > 0.5f) density = d;
                if (env->ExceptionCheck()) env->ExceptionClear();
            }
            const int target_px =
                static_cast<int>(std::lround(static_cast<float>(pad_dp) * density));

            int anc_l = 0, anc_r = 0;
            const int anc_levels = hit_contents ? 2 : 1;
            {
                jobject anc = env->NewLocalRef(parent);
                for (int lvl = 0; lvl < anc_levels && anc; ++lvl) {
                    jobject up = env->CallObjectMethod(anc, g_jc.v_get_parent);
                    env->DeleteLocalRef(anc);
                    anc = nullptr;
                    if (env->ExceptionCheck()) {
                        env->ExceptionClear();
                        if (up) env->DeleteLocalRef(up);
                        break;
                    }
                    if (!up) break;
                    if (!env->IsInstanceOf(up, g_jc.view_cls)) {
                        env->DeleteLocalRef(up);
                        break;
                    }
                    jint pl = env->CallIntMethod(up, g_jc.v_get_pad_l);
                    jint pr = env->CallIntMethod(up, g_jc.v_get_pad_r);
                    if (env->ExceptionCheck()) {
                        env->ExceptionClear();
                        env->DeleteLocalRef(up);
                        break;
                    }
                    anc_l += static_cast<int>(pl);
                    anc_r += static_cast<int>(pr);
                    anc = up;
                }
                if (anc) env->DeleteLocalRef(anc);
            }

            const int des_l = std::max(0, target_px - anc_l);
            const int des_r = std::max(0, target_px - anc_r);
            const jint cur_l = env->CallIntMethod(parent, g_jc.v_get_pad_l);
            const jint cur_t = env->CallIntMethod(parent, g_jc.v_get_pad_t);
            const jint cur_r = env->CallIntMethod(parent, g_jc.v_get_pad_r);
            const jint cur_b = env->CallIntMethod(parent, g_jc.v_get_pad_b);
            if (env->ExceptionCheck()) {
                env->ExceptionClear();
            } else if (cur_l != des_l || cur_r != des_r) {
                env->CallVoidMethod(parent, g_jc.v_set_pad, des_l, cur_t, des_r, cur_b);
                env->CallVoidMethod(parent, g_jc.v_req_layout);
                if (env->ExceptionCheck()) env->ExceptionClear();
                logi("sb_pad[%s]: target=%d anc=%d/%d pad=%d/%d -> %d/%d",
                     ename, target_px, anc_l, anc_r,
                     static_cast<int>(cur_l), static_cast<int>(cur_r), des_l, des_r);
                result = true;
            }
            if (dm) env->DeleteLocalRef(dm);
        }
        if (ename) env->ReleaseStringUTFChars(jname, ename);
        if (jname) env->DeleteLocalRef(jname);
        if (res) env->DeleteLocalRef(res);
        if (matched) {
            env->DeleteLocalRef(parent);
            break;
        }
        cur = parent;
    }
    if (cur) env->DeleteLocalRef(cur);
    return result;
}

void patch_views(JNIEnv *env, int do_order) {
    if (!g_semibold_tf || !ensure_sysui_jni(env)) return;
    if (env->PushLocalFrame(32) < 0) return;

    auto cleanup = [&]() {
        if (env->ExceptionCheck()) env->ExceptionClear();
        env->PopLocalFrame(nullptr);
    };

    int bat_cnt = 0, rtl_cnt = 0, tf_bat_cnt = 0, clk_cnt = 0, tf_clk_cnt = 0, pad_cnt = 0;
    const int sb_pad = std::clamp(prop_int("debug.kpad.sb.pad", 30), 0, 64);

    // 1. Patch MiuiBatteryMeterView instances (order: 100% left of battery via RTL + Semibold 600)
    if (g_jc.bat_ctrl && g_jc.bat_view_cls && g_jc.cb_fid) {
        jobject cbs = env->GetObjectField(g_jc.bat_ctrl, g_jc.cb_fid);
        if (cbs && !env->ExceptionCheck()) {
            const int bat4 = prop_int("debug.kpad.sb.bat4", 1);
            const jint n = env->CallIntMethod(cbs, g_jc.list_size);
            for (jint i = 0; i < n; ++i) {
                jobject item = env->CallObjectMethod(cbs, g_jc.list_get, i);
                if (!item || !env->IsInstanceOf(item, g_jc.bat_view_cls)) {
                    if (item) env->DeleteLocalRef(item);
                    continue;
                }
                ++bat_cnt;
                if (patch_statusbar_container_padding(env, item, sb_pad)) ++pad_cnt;
                jobject bat_dig = g_jc.dig_fid ? env->GetObjectField(item, g_jc.dig_fid) : nullptr;
                jobject pct_cont = g_jc.pct_cont_fid ? env->GetObjectField(item, g_jc.pct_cont_fid) : nullptr;
                jobject pct_tv = g_jc.pct_tv_fid ? env->GetObjectField(item, g_jc.pct_tv_fid) : nullptr;
                jobject mark_tv = g_jc.mark_tv_fid ? env->GetObjectField(item, g_jc.mark_tv_fid) : nullptr;

                if (do_order && pct_cont) {
                    const jint style = g_jc.style_fid ? env->GetIntField(item, g_jc.style_fid) : 1;
                    const jint desired_ld = (style == 3) ? 1 : 0;
                    const jint cur_ld = env->CallIntMethod(item, g_jc.v_get_ld);
                    if (cur_ld != desired_ld) {
                        env->CallVoidMethod(item, g_jc.v_set_ld, desired_ld);
                        if (desired_ld == 1) {
                            if (bat_dig) env->CallVoidMethod(bat_dig, g_jc.v_set_ld, 0);
                            env->CallVoidMethod(pct_cont, g_jc.v_set_ld, 0);

                            jobject res = env->CallObjectMethod(item, g_jc.v_get_res);
                            jobject dm = res ? env->CallObjectMethod(res, g_jc.res_dm) : nullptr;
                            float density = dm ? env->GetFloatField(dm, g_jc.dm_density) : 2.8125f;
                            int pad_end = static_cast<int>(std::lround(3.5f * density));
                            env->CallVoidMethod(pct_cont, g_jc.v_set_pad, 0, 0, pad_end, 0);
                            if (dm) env->DeleteLocalRef(dm);
                            if (res) env->DeleteLocalRef(res);
                            ++rtl_cnt;
                        }
                        env->CallVoidMethod(item, g_jc.v_req_layout);
                    }
                }

                if (pct_tv) {
                    jobject cur_tf = env->CallObjectMethod(pct_tv, g_jc.tv_get_tf);
                    if (!cur_tf || !env->IsSameObject(cur_tf, g_semibold_tf)) {
                        env->CallVoidMethod(pct_tv, g_jc.tv_set_tf, g_semibold_tf);
                        ++tf_bat_cnt;
                    }
                    if (cur_tf) env->DeleteLocalRef(cur_tf);
                    apply_tnum_tv(env, pct_tv);
                    env->DeleteLocalRef(pct_tv);
                }
                if (mark_tv) {
                    jobject cur_tf = env->CallObjectMethod(mark_tv, g_jc.tv_get_tf);
                    if (!cur_tf || !env->IsSameObject(cur_tf, g_semibold_tf)) {
                        env->CallVoidMethod(mark_tv, g_jc.tv_set_tf, g_semibold_tf);
                        ++tf_bat_cnt;
                    }
                    if (cur_tf) env->DeleteLocalRef(cur_tf);
                    apply_tnum_tv(env, mark_tv);
                    env->DeleteLocalRef(mark_tv);
                }
                if (g_jc.hollow_fid) {
                    jobject hview = env->GetObjectField(item, g_jc.hollow_fid);
                    if (hview && !env->ExceptionCheck()) {
                        if (ensure_hollow_jni(env, hview)) {
                            jint lvl = env->GetIntField(hview, g_jc.f_lvl);
                            jboolean chg = env->GetBooleanField(hview, g_jc.f_chg);
                            jboolean qchg = env->GetBooleanField(hview, g_jc.f_qchg);
                            jboolean ps = env->GetBooleanField(hview, g_jc.f_ps);
                            jboolean low = env->GetBooleanField(hview, g_jc.f_low);
                            jboolean ut = env->GetBooleanField(hview, g_jc.f_ut);
                            jint cur_lcol = env->GetIntField(hview, g_jc.f_lcol);
                            jint cur_lwhite = env->GetIntField(hview, g_jc.f_lwhite);
                            jobject tp = env->GetObjectField(hview, g_jc.f_tp);

                            const bool is_chg = (chg == JNI_TRUE || qchg == JNI_TRUE);
                            const bool is_11_20 = (bat4 != 0 && lvl >= 11 && lvl <= 20);
                            const bool is_yellow = !is_chg && (ps == JNI_TRUE || is_11_20);
                            const jint des_lcol = static_cast<jint>(is_11_20 ? 0xFFFFCC00 : 0xFFFF3B30);
                            const jint des_lwhite = static_cast<jint>(is_yellow ? 0xE6000000 : 0xFFFFFFFF);

                            bool need_upd = (cur_lcol != des_lcol || cur_lwhite != des_lwhite);
                            if (tp && !env->ExceptionCheck()) {
                                if (g_jc.p_get_tf && g_jc.p_set_tf) {
                                    jobject p_tf = env->CallObjectMethod(tp, g_jc.p_get_tf);
                                    if (!p_tf || !env->IsSameObject(p_tf, g_semibold_tf)) {
                                        jobject ret_tf = env->CallObjectMethod(tp, g_jc.p_set_tf, g_semibold_tf);
                                        if (ret_tf) env->DeleteLocalRef(ret_tf);
                                        if (g_jc.p_set_ff && g_jc.tnum_str) {
                                            env->CallVoidMethod(tp, g_jc.p_set_ff, g_jc.tnum_str);
                                        }
                                        need_upd = true;
                                    }
                                    if (p_tf) env->DeleteLocalRef(p_tf);
                                }
                                if (g_jc.p_get_col && !env->ExceptionCheck()) {
                                    jint cur_pcol = env->CallIntMethod(tp, g_jc.p_get_col);
                                    if ((is_chg || ps == JNI_TRUE || low == JNI_TRUE) &&
                                        cur_pcol != des_lwhite) {
                                        need_upd = true;
                                    }
                                }
                                env->DeleteLocalRef(tp);
                            }
                            if (env->ExceptionCheck()) env->ExceptionClear();
                            if (need_upd) {
                                env->SetIntField(hview, g_jc.f_lcol, des_lcol);
                                env->SetIntField(hview, g_jc.f_lwhite, des_lwhite);
                                env->CallVoidMethod(hview, g_jc.m_upd);
                                if (!ut && !is_chg && ps == JNI_FALSE && is_11_20 && g_jc.f_sbg) {
                                    jobject sbg = env->GetObjectField(hview, g_jc.f_sbg);
                                    if (sbg && g_jc.csl_val && g_jc.dr_tint && !env->ExceptionCheck()) {
                                        jobject csl = env->CallStaticObjectMethod(
                                            g_jc.csl_cls, g_jc.csl_val, static_cast<jint>(0xFFFFCC00));
                                        if (csl && !env->ExceptionCheck()) {
                                            env->CallVoidMethod(sbg, g_jc.dr_tint, csl);
                                            if (g_jc.m_upd2) {
                                                env->CallVoidMethod(hview, g_jc.m_upd2);
                                            }
                                            if (g_jc.v_inv && !env->ExceptionCheck()) {
                                                env->CallVoidMethod(hview, g_jc.v_inv);
                                            }
                                        }
                                    }
                                    if (sbg) env->DeleteLocalRef(sbg);
                                }
                                if (env->ExceptionCheck()) env->ExceptionClear();
                            }
                        } else if (env->ExceptionCheck()) {
                            env->ExceptionClear();
                        }
                        env->DeleteLocalRef(hview);
                    } else if (env->ExceptionCheck()) {
                        env->ExceptionClear();
                    }
                }
                if (pct_cont) env->DeleteLocalRef(pct_cont);
                if (bat_dig) env->DeleteLocalRef(bat_dig);
                env->DeleteLocalRef(item);
            }
        }
    }

    // 2. Patch MiuiClock instances (Semibold 600), skipping notification/QS header clocks
    const int sb_date = prop_int("debug.kpad.sb.date", 1);
    if (g_jc.clk_ctrl && g_jc.cl_fid) {
        jobject clks = env->GetObjectField(g_jc.clk_ctrl, g_jc.cl_fid);
        if (clks && !env->ExceptionCheck()) {
            const jint n = env->CallIntMethod(clks, g_jc.list_size);
            bool has_visible_date_clock = false;
            if (g_jc.miui_clk_cls && g_jc.clk_mode_fid && g_jc.v_get_vis) {
                for (jint i = 0; i < n; ++i) {
                    jobject clk = env->CallObjectMethod(clks, g_jc.list_get, i);
                    if (clk && env->IsInstanceOf(clk, g_jc.miui_clk_cls) &&
                        !(g_jc.header_clk_cls && env->IsInstanceOf(clk, g_jc.header_clk_cls))) {
                        jint mode = env->GetIntField(clk, g_jc.clk_mode_fid);
                        jint vis = env->CallIntMethod(clk, g_jc.v_get_vis);
                        if (!env->ExceptionCheck() && (mode == 1 || mode == 3 || mode == 4) && vis == 0) {
                            has_visible_date_clock = true;
                        }
                        if (env->ExceptionCheck()) env->ExceptionClear();
                    }
                    if (clk) env->DeleteLocalRef(clk);
                }
            }
            for (jint i = 0; i < n; ++i) {
                jobject clk = env->CallObjectMethod(clks, g_jc.list_get, i);
                if (clk && env->IsInstanceOf(clk, g_jc.tv_cls)) {
                    bool skip = (g_jc.header_clk_cls && env->IsInstanceOf(clk, g_jc.header_clk_cls));
                    if (!skip && g_jc.v_get_id && g_jc.res_entry_name) {
                        jint vid = env->CallIntMethod(clk, g_jc.v_get_id);
                        if (!env->ExceptionCheck() && vid != -1) {
                            jobject res = env->CallObjectMethod(clk, g_jc.v_get_res);
                            if (res && !env->ExceptionCheck()) {
                                auto jname = reinterpret_cast<jstring>(
                                    env->CallObjectMethod(res, g_jc.res_entry_name, vid));
                                if (env->ExceptionCheck()) {
                                    env->ExceptionClear();
                                    jname = nullptr;
                                }
                                if (jname) {
                                    const jsize elen = env->GetStringLength(jname);
                                    if (elen == 8 || elen == 9) {
                                        const char *ename = env->GetStringUTFChars(jname, nullptr);
                                        if (ename) {
                                            if (strcmp(ename, "big_time") == 0 ||
                                                strcmp(ename, "date_time") == 0) {
                                                skip = true;
                                            }
                                            env->ReleaseStringUTFChars(jname, ename);
                                        }
                                    }
                                    env->DeleteLocalRef(jname);
                                }
                            } else if (env->ExceptionCheck()) {
                                env->ExceptionClear();
                            }
                            if (res) env->DeleteLocalRef(res);
                        } else if (env->ExceptionCheck()) {
                            env->ExceptionClear();
                        }
                    }
                    if (skip) {
                        env->DeleteLocalRef(clk);
                        continue;
                    }
                    ++clk_cnt;
                    if (patch_statusbar_container_padding(env, clk, sb_pad)) ++pad_cnt;
                    jobject cur_tf = env->CallObjectMethod(clk, g_jc.tv_get_tf);
                    if (!cur_tf || !env->IsSameObject(cur_tf, g_semibold_tf)) {
                        env->CallVoidMethod(clk, g_jc.tv_set_tf, g_semibold_tf);
                        ++tf_clk_cnt;
                    }
                    if (cur_tf) env->DeleteLocalRef(cur_tf);
                    apply_tnum_tv(env, clk);

                    if (g_jc.miui_clk_cls && g_jc.clk_mode_fid && g_jc.clk_set_mode_mid &&
                        env->IsInstanceOf(clk, g_jc.miui_clk_cls)) {
                        jint mode = env->GetIntField(clk, g_jc.clk_mode_fid);
                        if (!env->ExceptionCheck()) {
                            if (!has_visible_date_clock && sb_date == 1 && mode == 0) {
                                env->CallVoidMethod(clk, g_jc.clk_set_mode_mid, 2);
                            } else if ((has_visible_date_clock || sb_date == 0) && mode == 2) {
                                env->CallVoidMethod(clk, g_jc.clk_set_mode_mid, 0);
                            }
                        }
                        if (env->ExceptionCheck()) env->ExceptionClear();
                    }
                }
                if (clk) env->DeleteLocalRef(clk);
            }
        }
    }

    if (rtl_cnt > 0 || tf_bat_cnt > 0 || tf_clk_cnt > 0 || pad_cnt > 0) {
        logi("applied rtl=%d/%d tf_bat=%d tf_clk=%d/%d pad=%d",
             rtl_cnt, bat_cnt, tf_bat_cnt, tf_clk_cnt, clk_cnt, pad_cnt);
    }

    cleanup();
}

bool ensure_ls_filter_class(JNIEnv *env, jobject parent_cl) {
    if (g_ls_filter_cls) return true;
    if (g_ls_filter_init_tried) return false;
    g_ls_filter_init_tried = true;

    const jsize dex_len = static_cast<jsize>(sizeof(kLsDateFilterDex));
    jbyteArray jdex = env->NewByteArray(dex_len);
    if (!jdex || env->ExceptionCheck()) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        return false;
    }
    env->SetByteArrayRegion(jdex, 0, dex_len,
                            reinterpret_cast<const jbyte *>(kLsDateFilterDex));

    jclass bb_cls = env->FindClass("java/nio/ByteBuffer");
    jmethodID bb_wrap = bb_cls
                            ? env->GetStaticMethodID(bb_cls, "wrap", "([B)Ljava/nio/ByteBuffer;")
                            : nullptr;
    jobject bb = (bb_wrap && !env->ExceptionCheck())
                     ? env->CallStaticObjectMethod(bb_cls, bb_wrap, jdex)
                     : nullptr;

    jclass imd_cls = (!env->ExceptionCheck() && bb)
                         ? env->FindClass("dalvik/system/InMemoryDexClassLoader")
                         : nullptr;
    jmethodID imd_ctor =
        (imd_cls && !env->ExceptionCheck())
            ? env->GetMethodID(imd_cls, "<init>", "(Ljava/nio/ByteBuffer;Ljava/lang/ClassLoader;)V")
            : nullptr;
    jobject loader = (imd_ctor && !env->ExceptionCheck())
                         ? env->NewObject(imd_cls, imd_ctor, bb, parent_cl)
                         : nullptr;

    jclass cl_cls = (!env->ExceptionCheck() && loader) ? env->FindClass("java/lang/ClassLoader")
                                                       : nullptr;
    jmethodID load_cls =
        (cl_cls && !env->ExceptionCheck())
            ? env->GetMethodID(cl_cls, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;")
            : nullptr;
    jstring jname = load_cls ? env->NewStringUTF("KpadLsDateFilter") : nullptr;
    jclass fcls = (jname && !env->ExceptionCheck())
                      ? reinterpret_cast<jclass>(env->CallObjectMethod(loader, load_cls, jname))
                      : nullptr;

    if (fcls && !env->ExceptionCheck()) {
        jmethodID ctor = env->GetMethodID(
            fcls, "<init>", "(Landroid/widget/TextView;Landroid/graphics/Typeface;Z)V");
        jmethodID upd =
            env->GetMethodID(fcls, "updateConfig", "(Landroid/graphics/Typeface;Z)V");
        if (ctor && upd && !env->ExceptionCheck()) {
            g_ls_filter_cls = reinterpret_cast<jclass>(env->NewGlobalRef(fcls));
            g_ls_filter_ctor = ctor;
            g_ls_filter_upd = upd;
            logi("ls_filter class loaded (%zu bytes)", sizeof(kLsDateFilterDex));
        } else {
            if (env->ExceptionCheck()) env->ExceptionClear();
            logi("ls_filter method lookup failed");
        }
    } else {
        if (env->ExceptionCheck()) env->ExceptionClear();
        logi("ls_filter class load failed");
    }

    if (jname) env->DeleteLocalRef(jname);
    if (fcls) env->DeleteLocalRef(fcls);
    if (cl_cls) env->DeleteLocalRef(cl_cls);
    if (loader) env->DeleteLocalRef(loader);
    if (imd_cls) env->DeleteLocalRef(imd_cls);
    if (bb) env->DeleteLocalRef(bb);
    if (bb_cls) env->DeleteLocalRef(bb_cls);
    env->DeleteLocalRef(jdex);
    return g_ls_filter_cls != nullptr;
}

void patch_lockscreen_date_views(JNIEnv *env, int ls_wght, int ganzhi, int64_t now_ms) {
    if (env->PushLocalFrame(48) < 0) return;

    auto cleanup = [&]() {
        if (env->ExceptionCheck()) env->ExceptionClear();
        env->PopLocalFrame(nullptr);
    };

    if (!g_ls_date_tf || g_ls_date_wght != ls_wght) {
        if (g_semibold_tf && ls_wght == prop_int("debug.kpad.sb.wght", 600)) {
            if (g_ls_date_tf) env->DeleteGlobalRef(g_ls_date_tf);
            g_ls_date_tf = env->NewGlobalRef(g_semibold_tf);
            g_ls_date_wght = ls_wght;
        } else {
            bool used_custom = false;
            jobject tf = build_semibold_typeface(env, ls_wght, used_custom);
            if (tf && !env->ExceptionCheck()) {
                if (g_ls_date_tf) env->DeleteGlobalRef(g_ls_date_tf);
                g_ls_date_tf = env->NewGlobalRef(tf);
                g_ls_date_wght = ls_wght;
            }
        }
    }
    if (!g_ls_date_tf) return cleanup();
    if (!ensure_ls_jni(env)) return cleanup();

    jobject views_list = env->GetObjectField(g_jc.wmg, g_jc.wmg_views_fid);
    if (!views_list || env->ExceptionCheck()) return cleanup();

    const jint root_n = env->CallIntMethod(views_list, g_jc.list_size);
    if (env->ExceptionCheck()) return cleanup();

    std::vector<jobject> stack;
    stack.reserve(64);
    jint root_hash = 0;
    for (jint i = 0; i < root_n; ++i) {
        jobject rv = env->CallObjectMethod(views_list, g_jc.list_get, i);
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
            break;
        }
        if (rv) {
            if (g_jc.sys_cls && g_jc.sys_idhash) {
                root_hash ^= env->CallStaticIntMethod(g_jc.sys_cls, g_jc.sys_idhash, rv);
            }
            stack.push_back(rv);
        }
    }

    // KpadLsDateFilter handles synchronous setText() interception at 0ms.
    // After 15s warmup, skip full 2048-node View tree walks for 15s when root window set is unchanged.
    if (g_first_hit_ms != 0 && (now_ms - g_first_hit_ms >= 15000) &&
        root_n == g_last_mviews_count && root_hash == g_last_mviews_hash &&
        (now_ms - g_last_ls_walk_ms < 15000)) {
        for (jobject rem : stack) env->DeleteLocalRef(rem);
        return cleanup();
    }
    g_last_mviews_count = root_n;
    g_last_mviews_hash = root_hash;
    g_last_ls_walk_ms = now_ms;

    const bool has_filter_cls = ensure_ls_filter_class(env, g_app_cl);

    int visited = 0;
    while (!stack.empty() && visited < 2048) {
        jobject cur = stack.back();
        stack.pop_back();
        ++visited;

        if (env->IsInstanceOf(cur, g_jc.cta_cls)) {
            bool changed = false;
            if (has_filter_cls && g_jc.if_cls && g_jc.tv_get_filters && g_jc.tv_set_filters) {
                auto filters = reinterpret_cast<jobjectArray>(
                    env->CallObjectMethod(cur, g_jc.tv_get_filters));
                if (!env->ExceptionCheck()) {
                    const jsize old_len = filters ? env->GetArrayLength(filters) : 0;
                    bool found_f = false;
                    for (jsize fi = 0; fi < old_len; ++fi) {
                        jobject el = env->GetObjectArrayElement(filters, fi);
                        if (el && env->IsInstanceOf(el, g_ls_filter_cls)) {
                            env->CallVoidMethod(el, g_ls_filter_upd, g_ls_date_tf,
                                                ganzhi != 0 ? JNI_TRUE : JNI_FALSE);
                            found_f = true;
                        }
                        if (el) env->DeleteLocalRef(el);
                        if (found_f) break;
                    }
                    if (!found_f) {
                        jobject nf = env->NewObject(
                            g_ls_filter_cls, g_ls_filter_ctor, cur, g_ls_date_tf,
                            ganzhi != 0 ? JNI_TRUE : JNI_FALSE);
                        if (nf && !env->ExceptionCheck()) {
                            jobjectArray merged = env->NewObjectArray(old_len + 1, g_jc.if_cls, nullptr);
                            if (merged && !env->ExceptionCheck()) {
                                for (jsize fi = 0; fi < old_len; ++fi) {
                                    jobject el = env->GetObjectArrayElement(filters, fi);
                                    env->SetObjectArrayElement(merged, fi, el);
                                    if (el) env->DeleteLocalRef(el);
                                }
                                env->SetObjectArrayElement(merged, old_len, nf);
                                env->CallVoidMethod(cur, g_jc.tv_set_filters, merged);
                                if (!env->ExceptionCheck()) {
                                    logi("ls_filter attached (%s)", g_is_aod ? "aod" : "sysui");
                                }
                                env->DeleteLocalRef(merged);
                            }
                            env->DeleteLocalRef(nf);
                        }
                    }
                }
                if (env->ExceptionCheck()) env->ExceptionClear();
                if (filters) env->DeleteLocalRef(filters);
            }
            jobject cur_tf = env->CallObjectMethod(cur, g_jc.tv_get_tf);
            if (!env->ExceptionCheck() && (!cur_tf || !env->IsSameObject(cur_tf, g_ls_date_tf))) {
                env->CallVoidMethod(cur, g_jc.tv_set_tf, g_ls_date_tf);
                changed = true;
            }
            if (env->ExceptionCheck()) env->ExceptionClear();
            if (cur_tf) env->DeleteLocalRef(cur_tf);

            if (g_is_aod && g_jc.tv_get_sz && g_jc.tv_set_sz && g_jc.v_get_res &&
                g_jc.res_dm && g_jc.dm_density) {
                jobject res = env->CallObjectMethod(cur, g_jc.v_get_res);
                jobject dm = (res && !env->ExceptionCheck()) ? env->CallObjectMethod(res, g_jc.res_dm) : nullptr;
                if (dm && !env->ExceptionCheck()) {
                    jfloat density = env->GetFloatField(dm, g_jc.dm_density);
                    jfloat cur_sz = env->CallFloatMethod(cur, g_jc.tv_get_sz);
                    jfloat target_sz = 21.5f * density;
                    if (!env->ExceptionCheck() && density > 0.5f && std::fabs(cur_sz - target_sz) > 0.5f) {
                        env->CallVoidMethod(cur, g_jc.tv_set_sz, 0 /* COMPLEX_UNIT_PX */, target_sz);
                        changed = true;
                    }
                }
                if (env->ExceptionCheck()) env->ExceptionClear();
                if (dm) env->DeleteLocalRef(dm);
                if (res) env->DeleteLocalRef(res);
            }

            if (ganzhi != 0 && g_jc.line_type_fid && g_jc.cal_fid && g_jc.cal_fmt &&
                g_jc.v_get_ctx && g_jc.jfmt_gz && g_jc.jfmt_ln) {
                jint line_type = env->GetIntField(cur, g_jc.line_type_fid);
                if (!env->ExceptionCheck() && line_type == 103) {
                    jobject cal = env->GetObjectField(cur, g_jc.cal_fid);
                    jobject ctx = env->CallObjectMethod(cur, g_jc.v_get_ctx);
                    if (cal && ctx && !env->ExceptionCheck()) {
                        auto jgz = reinterpret_cast<jstring>(
                            env->CallObjectMethod(cal, g_jc.cal_fmt, ctx, g_jc.jfmt_gz));
                        auto jln = (!env->ExceptionCheck())
                                       ? reinterpret_cast<jstring>(
                                             env->CallObjectMethod(cal, g_jc.cal_fmt, ctx, g_jc.jfmt_ln))
                                       : nullptr;
                        jobject jcs = (!env->ExceptionCheck())
                                          ? env->CallObjectMethod(cur, g_jc.tv_get_text)
                                          : nullptr;
                        auto jcur_str = (jcs && !env->ExceptionCheck())
                                            ? reinterpret_cast<jstring>(
                                                  env->CallObjectMethod(jcs, g_jc.cs_tostr))
                                            : nullptr;

                        if (jgz && jln && jcur_str && !env->ExceptionCheck()) {
                            const char *gz_c = env->GetStringUTFChars(jgz, nullptr);
                            const char *ln_c = env->GetStringUTFChars(jln, nullptr);
                            const char *cur_c = env->GetStringUTFChars(jcur_str, nullptr);
                            if (gz_c && ln_c && cur_c) {
                                std::string cur_s(cur_c);
                                size_t sp = cur_s.find(' ');
                                if (sp != std::string::npos && sp > 0 && gz_c[0] != '\0') {
                                    std::string tail = cur_s.substr(sp + 1);
                                    if (!tail.empty() && tail.rfind(gz_c, 0) != 0) {
                                        std::string desired = cur_s.substr(0, sp + 1) + gz_c + tail;
                                        jstring jdesired = env->NewStringUTF(desired.c_str());
                                        env->CallVoidMethod(cur, g_jc.tv_set_text, jdesired);
                                        env->DeleteLocalRef(jdesired);
                                        changed = true;
                                        logi("ls_date updated (%s): %s -> %s",
                                             g_is_aod ? "aod" : "sysui", cur_s.c_str(), desired.c_str());
                                    }
                                }
                            }
                            if (gz_c) env->ReleaseStringUTFChars(jgz, gz_c);
                            if (ln_c) env->ReleaseStringUTFChars(jln, ln_c);
                            if (cur_c) env->ReleaseStringUTFChars(jcur_str, cur_c);
                        }
                        if (jcur_str) env->DeleteLocalRef(jcur_str);
                        if (jcs) env->DeleteLocalRef(jcs);
                        if (jln) env->DeleteLocalRef(jln);
                        if (jgz) env->DeleteLocalRef(jgz);
                    }
                    if (env->ExceptionCheck()) env->ExceptionClear();
                    if (ctx) env->DeleteLocalRef(ctx);
                    if (cal) env->DeleteLocalRef(cal);
                }
            }

            if (changed && g_jc.v_req_layout) {
                env->CallVoidMethod(cur, g_jc.v_req_layout);
                if (env->ExceptionCheck()) env->ExceptionClear();
            }
        } else if (env->IsInstanceOf(cur, g_jc.vg_cls)) {
            jint cnt = env->CallIntMethod(cur, g_jc.vg_count);
            if (!env->ExceptionCheck() && cnt > 0) {
                for (jint c = 0; c < cnt; ++c) {
                    jobject ch = env->CallObjectMethod(cur, g_jc.vg_child, c);
                    if (env->ExceptionCheck()) {
                        env->ExceptionClear();
                        break;
                    }
                    if (ch) stack.push_back(ch);
                }
            } else if (env->ExceptionCheck()) {
                env->ExceptionClear();
            }
        }
        env->DeleteLocalRef(cur);
    }
    for (jobject rem : stack) {
        env->DeleteLocalRef(rem);
    }

    cleanup();
}

void patch_cc_fonts(JNIEnv *env, int64_t now_ms) {
    if (prop_int("debug.kpad.cc.font", 1) == 0) return;
    if (!g_semibold_tf || !g_medium_tf) return;
    if (now_ms - g_last_cc_walk_ms < 1000) return;
    g_last_cc_walk_ms = now_ms;

    if (!ensure_wmg_jni(env)) return;
    if (env->PushLocalFrame(64) < 0) return;
    auto cleanup = [&]() {
        if (env->ExceptionCheck()) env->ExceptionClear();
        env->PopLocalFrame(nullptr);
    };

    jobject views_list = env->GetObjectField(g_jc.wmg, g_jc.wmg_views_fid);
    if (!views_list || env->ExceptionCheck()) return cleanup();

    const jint root_n = env->CallIntMethod(views_list, g_jc.list_size);
    if (env->ExceptionCheck()) return cleanup();

    enum CcCtx : uint8_t {
        CC_NONE = 0,
        CC_BIG_TILE = 1,
        CC_MEDIA = 2,
        CC_QS_TILE = 3,
        CC_DEVICE_CENTER = 4,
        CC_CUSTOMIZE_BTN = 5,
    };
    struct WalkItem {
        jobject view;
        bool in_cc;
        uint8_t ctx;
    };
    std::vector<WalkItem> stack;
    stack.reserve(128);

    for (jint i = 0; i < root_n; ++i) {
        jobject rv = env->CallObjectMethod(views_list, g_jc.list_get, i);
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
            break;
        }
        if (!rv) continue;
        jint vis = g_jc.v_get_vis ? env->CallIntMethod(rv, g_jc.v_get_vis) : 0;
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
            vis = 0;
        }
        if (vis == 0) {
            stack.push_back({rv, false, CC_NONE});
        } else {
            env->DeleteLocalRef(rv);
        }
    }

    int semi_cnt = 0;
    int med_cnt = 0;
    int visited = 0;

    while (!stack.empty() && visited < 2400) {
        WalkItem item = stack.back();
        stack.pop_back();
        ++visited;

        jobject cur = item.view;
        bool in_cc = item.in_cc;
        uint8_t ctx = item.ctx;

        std::string ename;
        if (g_jc.v_get_id && g_jc.v_get_res && g_jc.res_entry_name) {
            jint vid = env->CallIntMethod(cur, g_jc.v_get_id);
            if (!env->ExceptionCheck() && vid != -1) {
                jobject res = env->CallObjectMethod(cur, g_jc.v_get_res);
                if (res && !env->ExceptionCheck()) {
                    auto jname = reinterpret_cast<jstring>(
                        env->CallObjectMethod(res, g_jc.res_entry_name, vid));
                    if (env->ExceptionCheck()) {
                        env->ExceptionClear();
                        jname = nullptr;
                    }
                    if (jname) {
                        const char *cs = env->GetStringUTFChars(jname, nullptr);
                        if (cs) {
                            ename.assign(cs);
                            env->ReleaseStringUTFChars(jname, cs);
                        }
                        env->DeleteLocalRef(jname);
                    }
                } else if (env->ExceptionCheck()) {
                    env->ExceptionClear();
                }
                if (res) env->DeleteLocalRef(res);
            } else if (env->ExceptionCheck()) {
                env->ExceptionClear();
            }
        }

        if (!in_cc && (ename == "main_panel_container" || ename == "control_center_secondary")) {
            in_cc = true;
        }
        if (in_cc) {
            if (ename == "big_tile") {
                ctx = CC_BIG_TILE;
            } else if (ename == "media_player" || ename == "miplay_view") {
                ctx = CC_MEDIA;
            } else if (ename == "qs_tile") {
                ctx = CC_QS_TILE;
            } else if (ename == "smart_home_panel" || ename == "device_center") {
                ctx = CC_DEVICE_CENTER;
            } else if (ename == "qs_customize_button") {
                ctx = CC_CUSTOMIZE_BTN;
            }
        }

        if (in_cc && env->IsInstanceOf(cur, g_jc.tv_cls)) {
            const bool is_clk =
                (g_jc.miui_clk_cls && env->IsInstanceOf(cur, g_jc.miui_clk_cls)) ||
                (g_jc.header_clk_cls && env->IsInstanceOf(cur, g_jc.header_clk_cls)) ||
                ename == "big_time" || ename == "date_time" || ename == "clock";
            if (!is_clk && !ename.empty()) {
                jobject target_tf = nullptr;
                bool is_semi = false;
                if (ename == "title" || ename == "empty_state" || ename == "audio_title" ||
                    ename == "entry_title" || ename == "top_text" ||
                    (ctx == CC_CUSTOMIZE_BTN && ename == "text")) {
                    target_tf = g_semibold_tf;
                    is_semi = true;
                } else if (ename == "status" || ename == "artist" || ename == "audio_artist" ||
                           ename == "tile_label" || ename == "subtitle") {
                    target_tf = g_medium_tf;
                }
                if (target_tf) {
                    jobject cur_tf = env->CallObjectMethod(cur, g_jc.tv_get_tf);
                    if (!env->ExceptionCheck() &&
                        (!cur_tf || !env->IsSameObject(cur_tf, target_tf))) {
                        env->CallVoidMethod(cur, g_jc.tv_set_tf, target_tf);
                        if (!env->ExceptionCheck()) {
                            if (is_semi) ++semi_cnt;
                            else ++med_cnt;
                        }
                    }
                    if (env->ExceptionCheck()) env->ExceptionClear();
                    if (cur_tf) env->DeleteLocalRef(cur_tf);
                    apply_tnum_tv(env, cur);
                }
            }
        } else if (env->IsInstanceOf(cur, g_jc.vg_cls)) {
            // Skip known non-control-center subtrees when not yet inside CC
            const bool skip_branch =
                (!in_cc && (ename == "notification_panel" || ename == "keyguard_clock_container"));
            if (!skip_branch) {
                jint cnt = env->CallIntMethod(cur, g_jc.vg_count);
                if (!env->ExceptionCheck() && cnt > 0) {
                    for (jint c = 0; c < cnt; ++c) {
                        jobject ch = env->CallObjectMethod(cur, g_jc.vg_child, c);
                        if (env->ExceptionCheck()) {
                            env->ExceptionClear();
                            break;
                        }
                        if (!ch) continue;
                        jint cvis = g_jc.v_get_vis ? env->CallIntMethod(ch, g_jc.v_get_vis) : 0;
                        if (env->ExceptionCheck()) {
                            env->ExceptionClear();
                            cvis = 0;
                        }
                        if (cvis == 0) {
                            stack.push_back({ch, in_cc, ctx});
                        } else {
                            env->DeleteLocalRef(ch);
                        }
                    }
                } else if (env->ExceptionCheck()) {
                    env->ExceptionClear();
                }
            }
        }
        env->DeleteLocalRef(cur);
    }

    for (const WalkItem &rem : stack) {
        env->DeleteLocalRef(rem.view);
    }
    if (semi_cnt > 0 || med_cnt > 0) {
        logi("cc_font applied semibold=%d medium=%d", semi_cnt, med_cnt);
    }
    cleanup();
}

jint hook_println_native(JNIEnv *env, jclass clazz, jint bufID, jint prio, jstring tag,
                         jstring msg) {
    if (gettid() == getpid() &&
        !g_busy.exchange(true, std::memory_order_acq_rel)) {
        if (prop_int("debug.kpad.suite.en", 1) == 0) {
            g_busy.store(false, std::memory_order_release);
            return orig_println_native(env, clazz, bufID, prio, tag, msg);
        }
        const int sb_en = prop_int("debug.kpad.sb.en", 1);
        const int ls_en = prop_int("debug.kpad.ls.en", 1);
        const int64_t now = monotonic_ms();
        if (g_first_hit_ms == 0) g_first_hit_ms = now;
        const int64_t interval_ms = (now - g_first_hit_ms < 5000) ? 500 : 2000;

        if (g_is_systemui && sb_en != 0) {
            const int wght = std::clamp(prop_int("debug.kpad.sb.wght", 600), 400, 700);
            const int order = prop_int("debug.kpad.sb.order", 1);
            if (!g_tf_patched) {
                patch_typefaces(env, wght);
            }
            bool is_privacy_log = false;
            if (g_tf_patched && tag) {
                const jsize tlen = env->GetStringLength(tag);
                if (tlen == 20 || tlen == 22 || tlen == 25) {
                    const char *tc = env->GetStringUTFChars(tag, nullptr);
                    if (tc) {
                        if (tlen == 20 && strcmp(tc, "PrivacyNewController") == 0) {
                            is_privacy_log = true;
                        } else if (tlen == 22 && strcmp(tc, "MiuiPhoneStatusBarView") == 0) {
                            if (g_pending_sb_pad_ms == 0) g_pending_sb_pad_ms = now + 50;
                        } else if (tlen == 25 && strcmp(tc, "MiuiKeyguardStatusBarView") == 0) {
                            if (g_pending_sb_pad_ms == 0) g_pending_sb_pad_ms = now + 20;
                        }
                        env->ReleaseStringUTFChars(tag, tc);
                    }
                }
            }
            if (g_tf_patched && is_privacy_log) {
                patch_privacy(env);
            }
            if (g_tf_patched && g_pending_sb_pad_ms != 0 && now >= g_pending_sb_pad_ms) {
                g_pending_sb_pad_ms = 0;
                patch_views(env, order);
            }
            if (g_tf_patched && now - g_last_sweep_ms >= interval_ms) {
                g_last_sweep_ms = now;
                patch_views(env, order);
                patch_privacy(env);
                patch_cc_fonts(env, now);
                if (ls_en != 0) {
                    const int ls_wght = std::clamp(prop_int("debug.kpad.ls.wght", 600), 400, 700);
                    const int ganzhi = prop_int("debug.kpad.ls.ganzhi", 1);
                    patch_lockscreen_date_views(env, ls_wght, ganzhi, now);
                }
            }
        } else if ((g_is_systemui || g_is_aod) && ls_en != 0) {
            if (now - g_last_sweep_ms >= interval_ms) {
                g_last_sweep_ms = now;
                const int ls_wght = std::clamp(prop_int("debug.kpad.ls.wght", 600), 400, 700);
                const int ganzhi = prop_int("debug.kpad.ls.ganzhi", 1);
                patch_lockscreen_date_views(env, ls_wght, ganzhi, now);
            }
        }
        g_busy.store(false, std::memory_order_release);
    }
    return orig_println_native(env, clazz, bufID, prio, tag, msg);
}

class StatusBarIosModule : public zygisk::ModuleBase {
public:
    void onLoad(zygisk::Api *api, JNIEnv *env) override {
        api_ = api;
        env_ = env;
    }

    void preAppSpecialize(zygisk::AppSpecializeArgs *args) override {
        if (!env_ || !args || !args->nice_name) return;
        const char *name = env_->GetStringUTFChars(args->nice_name, nullptr);
        if (name) {
            pkg_ = name;
            env_->ReleaseStringUTFChars(args->nice_name, name);
        }
    }

    void postAppSpecialize(const zygisk::AppSpecializeArgs *args) override {
        (void)args;
        std::string proc = pkg_.empty() ? read_cmdline() : pkg_;
        g_is_systemui = (proc == "com.android.systemui");
        g_is_aod = (proc.rfind("com.miui.aod", 0) == 0);
        if (!g_is_systemui && !g_is_aod) {
            api_->setOption(zygisk::DLCLOSE_MODULE_LIBRARY);
            return;
        }
        if (prop_int("debug.kpad.suite.en", 1) == 0) {
            logi("disabled by debug.kpad.suite.en=0 in %s", proc.c_str());
            return;
        }
        const int sb_en = prop_int("debug.kpad.sb.en", 1);
        const int ls_en = prop_int("debug.kpad.ls.en", 1);
        if ((g_is_systemui && sb_en == 0 && ls_en == 0) || (g_is_aod && ls_en == 0)) {
            logi("disabled by debug.kpad.{sb,ls}.en=0 in %s", proc.c_str());
            return;
        }

        JNINativeMethod log_methods[] = {
            {"println_native", "(IILjava/lang/String;Ljava/lang/String;)I",
             reinterpret_cast<void *>(hook_println_native)},
        };
        api_->hookJniNativeMethods(env_, "android/util/Log", log_methods, 1);
        orig_println_native = reinterpret_cast<PFN_println_native>(log_methods[0].fnPtr);
        logi("attached to %s pid=%d println_native=%p", proc.c_str(), getpid(),
             reinterpret_cast<void *>(orig_println_native));
    }

    void postServerSpecialize(const zygisk::ServerSpecializeArgs *args) override {
        (void)args;
        api_->setOption(zygisk::DLCLOSE_MODULE_LIBRARY);
    }

private:
    zygisk::Api *api_ = nullptr;
    JNIEnv *env_ = nullptr;
    std::string pkg_;
};

}  // namespace

REGISTER_ZYGISK_MODULE(StatusBarIosModule)
