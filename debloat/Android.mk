LOCAL_PATH := $(call my-dir)

# Dot-free module name is required because build/core/definitions.mk:_get-package-overrides
# discards any module name containing a dot before checking PACKAGES.<name>.OVERRIDES.
# LOCAL_MODULE_CLASS := APPS is required because build/core/prebuilt_internal.mk:250 guards
# LOCAL_OVERRIDES_PACKAGES behind ifeq ($(LOCAL_MODULE_CLASS),APPS).
# LOCAL_PREBUILT_MODULE_FILE := /dev/null avoids prepending $(LOCAL_PATH)/ and
# LOCAL_REPLACE_PREBUILT_APK_INSTALLED := /dev/null bypasses uncompress-shared-libs/zipalign/signapk
# on /dev/null (which would otherwise fail zipinfo). LOCAL_UNINSTALLABLE_MODULE := true prevents
# installing any dummy APK to /system/app/.
include $(CLEAR_VARS)
LOCAL_MODULE := RemoveAustinBloat
LOCAL_MODULE_TAGS := optional
LOCAL_MODULE_CLASS := APPS
LOCAL_MODULE_SUFFIX := $(COMMON_ANDROID_PACKAGE_SUFFIX)
LOCAL_PREBUILT_MODULE_FILE := /dev/null
LOCAL_REPLACE_PREBUILT_APK_INSTALLED := /dev/null
LOCAL_CERTIFICATE := PRESIGNED
LOCAL_DEX_PREOPT := false
LOCAL_UNINSTALLABLE_MODULE := true
LOCAL_OVERRIDES_PACKAGES := \
    BasicDreams \
    BlockedNumberProvider \
    BuiltInPrintService \
    EasterEgg \
    Email \
    Exchange2 \
    LiveWallpapersPicker \
    LockClock \
    MmsService \
    PhotoTable \
    PicoTts \
    PrintRecommendationService \
    PrintSpooler \
    WAPPushManager \
    WeatherProvider
include $(BUILD_PREBUILT)
