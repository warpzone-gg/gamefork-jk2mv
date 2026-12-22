# Android toolchain paths (sourced by the Android build scripts): JDK 17, the SDK
# (build-tools 34, platform 34) and NDK r27c. A local copy in .toolchain/android
# (git-ignored) wins; otherwise ANDROID_HOME / JAVA_HOME (e.g. on a CI runner).
_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
if [ -d "$_root/.toolchain/android/sdk" ]; then
	export JAVA_HOME="$_root/.toolchain/android/jdk"
	export ANDROID_HOME="$_root/.toolchain/android/sdk"
fi
export NDK="${ANDROID_NDK_DIR:-$ANDROID_HOME/ndk/27.2.12479018}"
export BUILD_TOOLS="$ANDROID_HOME/build-tools/34.0.0"
export ANDROID_JAR="$ANDROID_HOME/platforms/android-34/android.jar"
export ANDROID_MIN_API=24
export PATH="$JAVA_HOME/bin:$PATH"
