#!/bin/sh
# Builds xinput1_3.dll for 32-bit Windows with llvm-mingw in Docker, on Linux, in place of the
# Visual Studio project. Output: src/build/xinput1_3.dll
set -eu
cd "$(dirname "$0")"
image=mstorsjo/llvm-mingw:20261215
sdl=3.4.8
sdl_sha256=e9fff7467fb60f037e6708da18b25560649e4c63edc2a69bb871b960d9cbfbba

mkdir -p build
if [ ! -f build/sdl3/libSDL3.a ]; then
	if [ ! -d "build/SDL3-$sdl" ]; then
		curl -fsSL -o "build/SDL3-$sdl.tar.gz" \
			"https://github.com/libsdl-org/SDL/releases/download/release-$sdl/SDL3-$sdl.tar.gz"
		echo "$sdl_sha256  build/SDL3-$sdl.tar.gz" | sha256sum -c -
		tar -xzf "build/SDL3-$sdl.tar.gz" -C build
	fi
	docker run --rm --init -v "$PWD/build:/work" -w /work "$image" sh -c "
		set -eu
		cmake -S SDL3-$sdl -B sdl3 -G Ninja -DCMAKE_SYSTEM_NAME=Windows \
			-DCMAKE_SYSTEM_PROCESSOR=x86 -DCMAKE_C_COMPILER=i686-w64-mingw32-clang \
			-DCMAKE_CXX_COMPILER=i686-w64-mingw32-clang++ \
			-DCMAKE_RC_COMPILER=i686-w64-mingw32-windres -DCMAKE_BUILD_TYPE=Release \
			-DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST_LIBRARY=OFF -DSDL_EXAMPLES=OFF \
			-DSDL_TESTS=OFF
		cmake --build sdl3
	"
fi

rm -rf build/src build/obj
mkdir -p build/obj
cp -r DeadSpaceFixes build/src
src=build/src

# The sources are written for MSVC on Windows: backslashes in include paths and
# include names whose case differs from the mingw headers and files.
find "$src" -name '*.cpp' -o -name '*.h' -o -name '*.c' | while read -r f; do
	sed -i -e '/#include/s|\\|/|g' -e 's|#include <Windows.h>|#include <windows.h>|' \
		-e 's|#include "utils.h"|#include "Utils.h"|' "$f"
done

# MSVC also converts function pointers to void* and captureless lambdas to stdcall
# function pointers on its own; clang needs it spelled out.
cat >> "$src/include/MinHook/MinHook.h" <<'EOF'

#ifdef __cplusplus
template <typename T, typename D>
inline MH_STATUS MH_CreateHook(T pTarget, D pDetour, LPVOID* ppOriginal) { return MH_CreateHook((LPVOID)pTarget, (LPVOID)pDetour, ppOriginal); }
template <typename T>
inline MH_STATUS MH_EnableHook(T pTarget) { return MH_EnableHook((LPVOID)pTarget); }
template <typename T>
inline MH_STATUS MH_DisableHook(T pTarget) { return MH_DisableHook((LPVOID)pTarget); }
#endif
EOF
sed -i 's|LPVOID \([A-Za-z0-9]*\) = GetProcAddress(|LPVOID \1 = (LPVOID)GetProcAddress(|' \
	"$src/Patches/LegacyDirectInput.cpp" "$src/Patches/LegacyBorderless.cpp" \
	"$src/Patches/WindowHooks.cpp"
sed -i -e 's|HookAt(GetProcAddress(|HookAt((void*)GetProcAddress(|' -e 's|, &hk|, (void*)\&hk|' \
	"$src/Patches/BorderlessWindow.cpp"
sed -i -e 's|RedirectCall(\([A-Za-z]*\), &|RedirectCall(\1, (void*)\&|' "$src/Patches/Supersampling.cpp"
sed -i 's|\[\](LPVOID) -> DWORD {|[](LPVOID) __attribute__((stdcall)) -> DWORD {|' "$src/dllmain.cpp"

docker run --rm --init -v "$PWD/build:/work" -w /work "$image" sh -c '
set -eu
flags="-O2 -DWIN32 -DNDEBUG -DDEADSPACEFIXES_EXPORTS -D_WINDOWS -D_USRDLL -DDIRECTINPUT_VERSION=0x0800 -fms-extensions -fasm-blocks -Wno-unknown-pragmas -Wno-microsoft-cast -Isrc -Isrc/include"
status=0
for f in $(cd src && find . -name "*.c" -o -name "*.cpp"); do
	f="${f#./}"; o="obj/$(echo "$f" | tr / _).o"
	case "$f" in
		*.c) i686-w64-mingw32-clang $flags -c "src/$f" -o "$o" ;;
		*) i686-w64-mingw32-clang++ -std=c++20 -include atomic $flags -c "src/$f" -o "$o" ;;
	esac || { echo "FAILED $f"; status=1; }
done
[ $status -eq 0 ] || exit 1
i686-w64-mingw32-clang++ -shared -static -s -o xinput1_3.dll src/proxy.def obj/*.o sdl3/libSDL3.a \
	-ld3d9 -luser32 -lwinmm -loleaut32 -lgdi32 -lshell32 -lsetupapi -ladvapi32 -lole32 -lversion -limm32 \
	-luuid -lcfgmgr32 -lws2_32 -lnetapi32
'
sha256sum build/xinput1_3.dll
