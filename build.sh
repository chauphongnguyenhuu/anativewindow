#!/bin/bash
set -e

# Define your local SDK and NDK paths
export SDK_ROOT="$HOME/android"
export NDK_ROOT="$SDK_ROOT/ndk/26.1.10909125" # Update to your NDK version
export BUILD_TOOLS="$SDK_ROOT/build-tools/34.0.0"

# 1. Compile C++ binaries using CMake for a specific architecture (e.g., arm64-v8a)
cmake -H. -Bbuild_arm64 \
    -DCMAKE_TOOLCHAIN_FILE=$NDK_ROOT/build/cmake/android.toolchain.cmake \
    -DANDROID_ABI=arm64-v8a \
    -DANDROID_PLATFORM=android-27 \
    -DANDROID_NDK=$NDK_ROOT

cmake --build build_arm64

# 2. Prepare directories for packaging
mkdir -p apk_root/lib/arm64-v8a
cp build_arm64/libnative_app.so apk_root/lib/arm64-v8a/

# 3. Compile assets and link them into an unsigned base APK
# $BUILD_TOOLS/aapt2 compile --dir res -o compiled_res.flat
# $BUILD_TOOLS/aapt2 link --manifest AndroidManifest.xml \
#     -I $SDK_ROOT/platforms/android-34/android.jar \
#     -o unsigned.apk compiled_res.flat
$BUILD_TOOLS/aapt2 link --manifest AndroidManifest.xml \
    -I $SDK_ROOT/platforms/android-34/android.jar \
    -o unsigned.apk

# 4. Add your native libraries into the APK archive
cd apk_root
zip -ur ../unsigned.apk lib/
cd ..

# 5. Optimize the alignment of the zip package
$BUILD_TOOLS/zipalign -f -v 4 unsigned.apk aligned.apk

# 6. Generate a debug key (if you don't have one) and sign the package
if [ ! -f debug.keystore ]; then
    keytool -genkey -v -keystore debug.keystore -storepass android -alias androiddebugkey -keypass android -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Android Debug,O=Android,C=US"
fi

# $BUILD_TOOLS/apksigner sign --keystore debug.keystore --storepass android aligned.apk
$BUILD_TOOLS/apksigner sign --ks debug.keystore --ks-pass pass:android aligned.apk

echo "Success! Output binary generated: aligned.apk"

