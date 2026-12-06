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
bool g_tf_patched = false;
jobject g_semibold_tf = nullptr;
int64_t g_last_sweep_ms = 0;
int64_t g_first_hit_ms = 0;

jobject get_app_classloader(JNIEnv *env) {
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
    return (!env->ExceptionCheck()) ? cl : nullptr;
}

jobject build_semibold_typeface(JNIEnv *env, int wght, bool &used_custom_fallback) {
    used_custom_fallback = false;
    if (env->PushLocalFrame(32) < 0) return nullptr;

    jobject result = nullptr;

    // Try API 29+ Typeface.CustomFallbackBuilder with SFProText-VF.ttf + PingFangSC-Semibold.ttf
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
            jstring pf_path = env->NewStringUTF("/product/fonts/PingFangSC-Semibold.ttf");
            jobject sf_file = env->NewObject(file_cls, file_init, sf_path);
            jobject pf_file = env->NewObject(file_cls, file_init, pf_path);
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
                    env->CallObjectMethod(pf_builder, fb_set_wght, 600);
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
    logi("built semibold typeface via %s (req_wght=%d, tf.getWeight=%d)",
         used_custom ? "CustomFallbackBuilder" : "SANS_SERIF", wght, resolved_wght);

    g_semibold_tf = env->NewGlobalRef(semibold_tf);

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
        jmethodID set_acc = env->GetMethodID(fld_cls, "setAccessible", "(Z)V");
        jmethodID fld_set =
            env->GetMethodID(fld_cls, "set", "(Ljava/lang/Object;Ljava/lang/Object;)V");

        const char *kFields[] = {
            "sMiproTypefaceWght460",
            "sMiproTypefaceWght500",
            "sMiproTypefaceWght600",
            "sMiproTypeface",
        };
        int ok_cnt = 0;
        for (const char *fname : kFields) {
            jstring jfn = env->NewStringUTF(fname);
            jobject fld = env->CallObjectMethod(mc_cls, get_field, jfn);
            if (fld && !env->ExceptionCheck()) {
                env->CallVoidMethod(fld, set_acc, JNI_TRUE);
                env->CallVoidMethod(fld, fld_set, nullptr, g_semibold_tf);
                if (env->ExceptionCheck()) {
                    env->ExceptionClear();
                } else {
                    ++ok_cnt;
                }
            } else if (env->ExceptionCheck()) {
                env->ExceptionClear();
            }
            if (fld) env->DeleteLocalRef(fld);
            env->DeleteLocalRef(jfn);
        }
        logi("MiuiConfigs Typeface patched (wght=%d, fields=%d/4)", wght, ok_cnt);
    }

    g_tf_patched = true;
    return cleanup(true);
}

void patch_views(JNIEnv *env, int do_order) {
    if (!g_semibold_tf) return;
    if (env->PushLocalFrame(64) < 0) return;

    auto cleanup = [&]() {
        if (env->ExceptionCheck()) env->ExceptionClear();
        env->PopLocalFrame(nullptr);
    };

    jobject cl = get_app_classloader(env);
    if (!cl) return cleanup();

    jclass cl_cls = env->GetObjectClass(cl);
    jmethodID load_cls =
        env->GetMethodID(cl_cls, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;");
    if (!load_cls || env->ExceptionCheck()) return cleanup();

    auto load = [&](const char *name) -> jclass {
        jstring s = env->NewStringUTF(name);
        auto c = reinterpret_cast<jclass>(env->CallObjectMethod(cl, load_cls, s));
        env->DeleteLocalRef(s);
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
            return nullptr;
        }
        return c;
    };

    jclass dep_cls = load("com.android.systemui.Dependency");
    if (!dep_cls) return cleanup();
    jfieldID sdep_fid =
        env->GetStaticFieldID(dep_cls, "sDependency", "Lcom/android/systemui/Dependency;");
    jmethodID get_dep_mid =
        env->GetMethodID(dep_cls, "getDependencyInner", "(Ljava/lang/Object;)Ljava/lang/Object;");
    if (!sdep_fid || !get_dep_mid || env->ExceptionCheck()) {
        logi("Dependency lookup failed (sdep_fid=%p get_dep_mid=%p)", sdep_fid, get_dep_mid);
        return cleanup();
    }
    jobject sdep = env->GetStaticObjectField(dep_cls, sdep_fid);
    if (!sdep || env->ExceptionCheck()) return cleanup();

    jclass list_cls = env->FindClass("java/util/ArrayList");
    jmethodID list_size = env->GetMethodID(list_cls, "size", "()I");
    jmethodID list_get = env->GetMethodID(list_cls, "get", "(I)Ljava/lang/Object;");

    jclass tv_cls = env->FindClass("android/widget/TextView");
    jmethodID tv_get_tf = env->GetMethodID(tv_cls, "getTypeface", "()Landroid/graphics/Typeface;");
    jmethodID tv_set_tf = env->GetMethodID(tv_cls, "setTypeface", "(Landroid/graphics/Typeface;)V");

    jclass view_cls = env->FindClass("android/view/View");
    jmethodID v_get_ld = env->GetMethodID(view_cls, "getLayoutDirection", "()I");
    jmethodID v_set_ld = env->GetMethodID(view_cls, "setLayoutDirection", "(I)V");
    jmethodID v_req_layout = env->GetMethodID(view_cls, "requestLayout", "()V");
    jmethodID v_set_pad = env->GetMethodID(view_cls, "setPadding", "(IIII)V");
    jmethodID v_get_res = env->GetMethodID(view_cls, "getResources", "()Landroid/content/res/Resources;");
    jclass res_cls = env->FindClass("android/content/res/Resources");
    jmethodID res_dm = env->GetMethodID(res_cls, "getDisplayMetrics", "()Landroid/util/DisplayMetrics;");
    jclass dm_cls = env->FindClass("android/util/DisplayMetrics");
    jfieldID dm_density = env->GetFieldID(dm_cls, "density", "F");

    int bat_cnt = 0, rtl_cnt = 0, tf_bat_cnt = 0, clk_cnt = 0, tf_clk_cnt = 0;

    // 1. Patch MiuiBatteryMeterView instances (order: 100% left of battery via RTL + Semibold 600)
    jclass bat_ctrl_cls = load("com.android.systemui.statusbar.policy.BatteryControllerImpl");
    jclass bat_view_cls = load("com.android.systemui.statusbar.views.MiuiBatteryMeterView");
    if (bat_ctrl_cls && bat_view_cls) {
        jobject bat_ctrl = env->CallObjectMethod(sdep, get_dep_mid, bat_ctrl_cls);
        if ((!bat_ctrl || env->ExceptionCheck())) {
            if (env->ExceptionCheck()) env->ExceptionClear();
            jclass bat_iface = load("com.android.systemui.statusbar.policy.BatteryController");
            if (bat_iface) bat_ctrl = env->CallObjectMethod(sdep, get_dep_mid, bat_iface);
        }
        if (bat_ctrl && !env->ExceptionCheck()) {
            jfieldID cb_fid = env->GetFieldID(bat_ctrl_cls, "mChangeCallbacks", "Ljava/util/ArrayList;");
            jobject cbs = cb_fid ? env->GetObjectField(bat_ctrl, cb_fid) : nullptr;
            if (cbs && !env->ExceptionCheck()) {
                jfieldID style_fid = env->GetFieldID(bat_view_cls, "mBatteryStyle", "I");
                if (env->ExceptionCheck()) {
                    env->ExceptionClear();
                    style_fid = nullptr;
                }
                jfieldID dig_fid = env->GetFieldID(bat_view_cls, "mBatteryDigitalView",
                                                    "Landroid/widget/FrameLayout;");
                jfieldID pct_cont_fid = env->GetFieldID(bat_view_cls, "mBatteryPercentContainer",
                                                        "Landroid/widget/LinearLayout;");
                jfieldID pct_tv_fid =
                    env->GetFieldID(bat_view_cls, "mBatteryPercentView", "Landroid/widget/TextView;");
                jfieldID mark_tv_fid = env->GetFieldID(
                    bat_view_cls, "mBatteryPercentMarkView", "Landroid/widget/TextView;");

                const jint n = env->CallIntMethod(cbs, list_size);
                for (jint i = 0; i < n; ++i) {
                    jobject item = env->CallObjectMethod(cbs, list_get, i);
                    if (!item || !env->IsInstanceOf(item, bat_view_cls)) {
                        if (item) env->DeleteLocalRef(item);
                        continue;
                    }
                    ++bat_cnt;
                    jobject bat_dig = dig_fid ? env->GetObjectField(item, dig_fid) : nullptr;
                    jobject pct_cont = pct_cont_fid ? env->GetObjectField(item, pct_cont_fid) : nullptr;
                    jobject pct_tv = pct_tv_fid ? env->GetObjectField(item, pct_tv_fid) : nullptr;
                    jobject mark_tv = mark_tv_fid ? env->GetObjectField(item, mark_tv_fid) : nullptr;

                    if (do_order && pct_cont) {
                        const jint style = style_fid ? env->GetIntField(item, style_fid) : 1;
                        const jint desired_ld = (style == 3) ? 1 : 0;
                        const jint cur_ld = env->CallIntMethod(item, v_get_ld);
                        if (cur_ld != desired_ld) {
                            env->CallVoidMethod(item, v_set_ld, desired_ld);
                            if (desired_ld == 1) {
                                if (bat_dig) env->CallVoidMethod(bat_dig, v_set_ld, 0);
                                env->CallVoidMethod(pct_cont, v_set_ld, 0);

                                jobject res = env->CallObjectMethod(item, v_get_res);
                                jobject dm = res ? env->CallObjectMethod(res, res_dm) : nullptr;
                                float density = dm ? env->GetFloatField(dm, dm_density) : 2.8125f;
                                int pad_end = static_cast<int>(std::lround(3.5f * density));
                                env->CallVoidMethod(pct_cont, v_set_pad, 0, 0, pad_end, 0);
                                if (dm) env->DeleteLocalRef(dm);
                                if (res) env->DeleteLocalRef(res);
                                ++rtl_cnt;
                            }
                            env->CallVoidMethod(item, v_req_layout);
                        }
                    }

                    if (pct_tv) {
                        jobject cur_tf = env->CallObjectMethod(pct_tv, tv_get_tf);
                        if (!cur_tf || !env->IsSameObject(cur_tf, g_semibold_tf)) {
                            env->CallVoidMethod(pct_tv, tv_set_tf, g_semibold_tf);
                            ++tf_bat_cnt;
                        }
                        if (cur_tf) env->DeleteLocalRef(cur_tf);
                        env->DeleteLocalRef(pct_tv);
                    }
                    if (mark_tv) {
                        jobject cur_tf = env->CallObjectMethod(mark_tv, tv_get_tf);
                        if (!cur_tf || !env->IsSameObject(cur_tf, g_semibold_tf)) {
                            env->CallVoidMethod(mark_tv, tv_set_tf, g_semibold_tf);
                            ++tf_bat_cnt;
                        }
                        if (cur_tf) env->DeleteLocalRef(cur_tf);
                        env->DeleteLocalRef(mark_tv);
                    }
                    if (pct_cont) env->DeleteLocalRef(pct_cont);
                    if (bat_dig) env->DeleteLocalRef(bat_dig);
                    env->DeleteLocalRef(item);
                }
            }
        }
    }

    // 2. Patch MiuiClock instances (Semibold 600), skipping notification/QS header clocks
    jclass clk_ctrl_cls = load("com.android.systemui.statusbar.policy.MiuiStatusBarClockController");
    jclass header_clk_cls = load("com.android.systemui.statusbar.views.MiuiNotificationHeaderClock");
    jmethodID v_get_id = env->GetMethodID(view_cls, "getId", "()I");
    jmethodID res_entry_name =
        env->GetMethodID(res_cls, "getResourceEntryName", "(I)Ljava/lang/String;");
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (clk_ctrl_cls) {
        jobject clk_ctrl = env->CallObjectMethod(sdep, get_dep_mid, clk_ctrl_cls);
        if (clk_ctrl && !env->ExceptionCheck()) {
            jfieldID cl_fid =
                env->GetFieldID(clk_ctrl_cls, "mClockListeners", "Ljava/util/ArrayList;");
            jobject clks = cl_fid ? env->GetObjectField(clk_ctrl, cl_fid) : nullptr;
            if (clks && !env->ExceptionCheck()) {
                const jint n = env->CallIntMethod(clks, list_size);
                for (jint i = 0; i < n; ++i) {
                    jobject clk = env->CallObjectMethod(clks, list_get, i);
                    if (clk && env->IsInstanceOf(clk, tv_cls)) {
                        bool skip = (header_clk_cls && env->IsInstanceOf(clk, header_clk_cls));
                        if (!skip && v_get_id && res_entry_name) {
                            jint vid = env->CallIntMethod(clk, v_get_id);
                            if (!env->ExceptionCheck() && vid != -1) {
                                jobject res = env->CallObjectMethod(clk, v_get_res);
                                if (res && !env->ExceptionCheck()) {
                                    auto jname = reinterpret_cast<jstring>(
                                        env->CallObjectMethod(res, res_entry_name, vid));
                                    if (env->ExceptionCheck()) {
                                        env->ExceptionClear();
                                        jname = nullptr;
                                    }
                                    if (jname) {
                                        const char *ename = env->GetStringUTFChars(jname, nullptr);
                                        if (ename) {
                                            if (strcmp(ename, "big_time") == 0 ||
                                                strcmp(ename, "date_time") == 0) {
                                                skip = true;
                                            }
                                            env->ReleaseStringUTFChars(jname, ename);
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
                        jobject cur_tf = env->CallObjectMethod(clk, tv_get_tf);
                        if (!cur_tf || !env->IsSameObject(cur_tf, g_semibold_tf)) {
                            env->CallVoidMethod(clk, tv_set_tf, g_semibold_tf);
                            ++tf_clk_cnt;
                        }
                        if (cur_tf) env->DeleteLocalRef(cur_tf);
                    }
                    if (clk) env->DeleteLocalRef(clk);
                }
            }
        }
    }

    if (rtl_cnt > 0 || tf_bat_cnt > 0 || tf_clk_cnt > 0) {
        logi("applied rtl=%d/%d tf_bat=%d tf_clk=%d/%d",
             rtl_cnt, bat_cnt, tf_bat_cnt, tf_clk_cnt, clk_cnt);
    }

    cleanup();
}

jint hook_println_native(JNIEnv *env, jclass clazz, jint bufID, jint prio, jstring tag,
                         jstring msg) {
    if (gettid() == getpid() &&
        !g_busy.exchange(true, std::memory_order_acq_rel)) {
        const int en = prop_int("debug.kpad.sb.en", 1);
        if (en != 0) {
            const int wght = std::clamp(prop_int("debug.kpad.sb.wght", 600), 400, 700);
            const int order = prop_int("debug.kpad.sb.order", 1);
            if (!g_tf_patched) {
                patch_typefaces(env, wght);
            }
            if (g_tf_patched) {
                const int64_t now = monotonic_ms();
                if (g_first_hit_ms == 0) g_first_hit_ms = now;
                const int64_t interval_ms = (now - g_first_hit_ms < 5000) ? 500 : 3000;
                if (now - g_last_sweep_ms >= interval_ms) {
                    g_last_sweep_ms = now;
                    patch_views(env, order);
                }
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
        if (proc != "com.android.systemui") {
            api_->setOption(zygisk::DLCLOSE_MODULE_LIBRARY);
            return;
        }
        if (prop_int("debug.kpad.sb.en", 1) == 0) {
            logi("disabled by debug.kpad.sb.en=0");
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
