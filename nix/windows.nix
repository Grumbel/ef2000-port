# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception

# Cross-compile the recovered game (ef2000-decomp) with SDL3 for Windows. No
# original EF2000 data is redistributed. linuxBuild supplies the table of
# indirect calls that its two-stage link resolved.
# Based on the cross-build layout used by Grumbel/sdl-jstest.
{ pkgs, crossPkgs, target, version, source, linuxBuild }:

let
  lib = pkgs.lib;
  # The recovered floating point is verified with the SSE arithmetic of
  # x86-64; the i686 default of x87 would round differently.
  flags32 = "-msse2 -mfpmath=sse";
  stdenv = crossPkgs.stdenv;

  # nixpkgs' SDL3 derivation pulls in host-specific Unix dependencies when
  # cross-compiled. Build the Windows backend directly from the pinned source.
  sdl3 = stdenv.mkDerivation {
    pname = "ef2000-sdl3-${target}";
    inherit (pkgs.sdl3) src version;
    nativeBuildInputs = [ pkgs.cmake pkgs.ninja ];
    cmakeFlags = [
      "-DCMAKE_BUILD_TYPE=Release"
      "-DSDL_SHARED=ON"
      "-DSDL_STATIC=OFF"
      "-DSDL_TESTS=OFF"
      "-DSDL_TEST_LIBRARY=OFF"
      "-DSDL_EXAMPLES=OFF"
    ];
  };

  build = stdenv.mkDerivation {
    pname = "ef2000-decomp-${target}-build";
    inherit version;
    src = source;
    buildInputs = [ sdl3 ];
    dontConfigure = true;
    # Unused functions refer to DOS services that exist only in the original.
    # --gc-sections drops them, unless unwind tables keep them alive.
    buildPhase = ''
      runHook preBuild
      mkdir objects
      cflags="-std=gnu11 -O2 -DEF_DECOMP_NATIVE=1 -DEF_DECOMP_SDL=1 \
        -D__USE_MINGW_ANSI_STDIO=1 -D__USE_MINGW_SETJMP_NON_SEH=1 \
        -mno-ms-bitfields -fno-strict-aliasing -fwrapv \
        -ffunction-sections -fdata-sections \
        -fno-asynchronous-unwind-tables -fno-unwind-tables \
        -Idecomp/include -Iruntime"
      if [ "${target}" = win32 ]; then
        cflags="$cflags ${flags32}"
      fi
      sed 's/ __attribute__((weak));/;/' \
        ${linuxBuild}/lib/ef2000/decomp_callbacks.c > runtime/decomp_callbacks.c
      warnings="-Wall -Wextra -Werror -Wno-error=int-to-pointer-cast -Wno-error=parentheses"
      export cflags warnings
      # Recovered modules are checked for warnings by the Linux build.
      grep -v '^#' runtime/decomp_host_sources.txt | grep . |
        xargs -P "$NIX_BUILD_CORES" -I{} sh -c \
          '$CC $cflags -w -c {} -o "objects/$(basename {} .c).o"'
      printf '%s\n' decomp/standalone/main.c runtime/windows/posix_windows.c \
        runtime/decomp_{image,files,did,wrappers,boundaries,callbacks,startup,sdl,video_sdl}.c |
        xargs -P "$NIX_BUILD_CORES" -I{} sh -c \
          '$CC $cflags $warnings -c {} -o "objects/$(basename {} .c).o"'
      $WINDRES runtime/windows/ef2000-decomp.rc objects/resources.o
      $CC objects/*.o -static-libgcc -lSDL3 -lbcrypt -lm -Wl,--gc-sections \
        -o ef2000-decomp.exe
      runHook postBuild
    '';
    installPhase = ''
      runHook preInstall
      install -Dm755 ef2000-decomp.exe -t "$out/bin"
      runHook postInstall
    '';
  };

  dirName = "ef2000-decomp-${version}-${target}";
  objdump = "${stdenv.cc.bintools.bintools}/bin/${stdenv.cc.targetPrefix}objdump";

  dist = pkgs.runCommand "ef2000-decomp-${version}-${target}" { } ''
    d="$out/${dirName}"
    mkdir -p "$d"
    cp ${build}/bin/ef2000-decomp.exe "$d/"
    cp ${sdl3}/bin/*.dll "$d/"

    # Bundle MinGW runtime libraries (libgcc, mcfgthread, ...) imported by
    # the executable or SDL3. Windows system
    # DLLs are supplied by the OS and are not redistributed.
    # Re-scan imports after copying libraries: they can themselves
    # depend on another MinGW runtime DLL that the executable doesn't name.
    for pass in 1 2 3 4; do
      for dll in $(${objdump} -p "$d"/*.exe "$d"/*.dll 2>/dev/null \
                   | sed -n 's/^\tDLL Name: //p' | sort -u); do
        if [ -n "$(find "$d" -maxdepth 1 -iname "$dll" -print -quit)" ]; then
          continue
        fi
        f=$(find ${lib.concatStringsSep " " (map toString [
          stdenv.cc.cc stdenv.cc.libc
          crossPkgs.windows.pthreads crossPkgs.windows.mcfgthreads
        ])} -iname "$dll" -print -quit 2>/dev/null || true)
        if [ -n "$f" ]; then cp -L "$f" "$d/"; fi
      done
    done

    cp ${../LICENSES/GPL-3.0-or-later.txt} "$d/LICENSE.txt"
    cp ${../LICENSES/GPL-3.0-linking-exception.txt} "$d/LICENSE-EXCEPTION.txt"
    cp ${../LICENSES/LicenseRef-EF2000-Derived.txt} "$d/LicenseRef-EF2000-Derived.txt"
    cp ${../decomp/LICENSE-NOTE.md} "$d/LICENSE-NOTE.md"
    cp ${pkgs.sdl3.src}/LICENSE.txt "$d/LICENSE-SDL3.txt"
    cp ${../README.md} "$d/README.md"
    cp ${../docs/windows.md} "$d/WINDOWS.md"
  '';

  zip = pkgs.runCommand "ef2000-decomp-${version}-${target}-zip" {
    nativeBuildInputs = [ pkgs.zip ];
  } ''
    mkdir -p "$out"
    cd ${dist}
    zip -r -9 "$out/${dirName}.zip" "${dirName}"
  '';
in {
  inherit sdl3 build dist zip;
}
