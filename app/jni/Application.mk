
# Uncomment this if you're using STL in your project
# You can find more information here:
# https://developer.android.com/ndk/guides/cpp-support
# APP_STL := c++_shared

#APP_ABI := armeabi-v7a arm64-v8a x86 x86_64
#APP_ABI := armeabi-v7a
APP_ABI := arm64-v8a

# Min runtime API level
APP_PLATFORM=android-16

# Link with 16 KB ELF alignment (required by Android devices with 16 KB pages, NDK r27+)
APP_SUPPORT_FLEXIBLE_PAGE_SIZES := true
