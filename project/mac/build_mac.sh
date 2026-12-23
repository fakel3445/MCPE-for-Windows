#!/bin/sh
# Builds Minecraft.app for Mac OS X 10.4 and later, Intel 32 bit (i386).
# Run on a Mac:   sh project/mac/build_mac.sh
# Needs Xcode: 2.5 on Tiger, or anything up to Xcode 9.4 (newer Xcode cannot make 32 bit programs).
#
# Variables that may be set: CC, CXX, SDK (path of the SDK), MIN (lowest system, default 10.4), JOBS

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
SRC="$ROOT/src"
OUT="$ROOT/project/mac/build"
APP="$OUT/Minecraft.app"
USERMIN=$MIN
MIN=${MIN:-10.4}

# Xcode passes the action of its Build / Clean commands
if [ "$1" = "clean" ]; then rm -rf "$OUT"; exit 0; fi

if [ -z "$SDK" ] && [ -d /Developer/SDKs/MacOSX10.4u.sdk ]; then SDK=/Developer/SDKs/MacOSX10.4u.sdk; fi
if [ -z "$CXX" ]; then
	if [ -x /usr/bin/g++-4.0 ]; then CC=gcc-4.0; CXX=g++-4.0
	elif command -v clang++ > /dev/null 2>&1; then CC=clang; CXX=clang++
	else CC=$(xcrun -find clang); CXX="$CC++"; fi   # Xcode without the command line tools
fi
[ -z "$CC" ] && CC=gcc
# without the command line tools there is no /usr/include: take the SDK from inside Xcode
if [ -z "$SDK" ] && [ ! -f /usr/include/stdio.h ] && command -v xcodebuild > /dev/null 2>&1; then
	SDK=$(xcodebuild -version -sdk macosx Path)
fi

case "$CXX" in *clang*) CXXLIB="-stdlib=libstdc++" ;; *) CXXLIB="" ;; esac
LDSDK=""
[ -n "$SDK" ] && LDSDK="-Wl,-syslibroot,$SDK"

mkdir -p "$OUT/obj" || exit 1

# can this compiler make a 32 bit program at all, and for which lowest system?
# (newer SDKs have no libraries for 10.4 any more, so 10.5 and 10.6 are tried then)
printf '#include <string>\nint main() { std::string s("a"); return (int)s.size() - 1; }\n' > "$OUT/probe.cpp"
TRY="10.4 10.5 10.6"
[ -n "$USERMIN" ] && TRY=$USERMIN
FOUND=""
: > "$OUT/probe.log"
for m in $TRY; do
	ARCHFLAGS="-arch i386 -mmacosx-version-min=$m"
	[ -n "$SDK" ] && ARCHFLAGS="$ARCHFLAGS -isysroot $SDK"
	if $CXX $ARCHFLAGS $CXXLIB $LDSDK "$OUT/probe.cpp" -o "$OUT/probe" >> "$OUT/probe.log" 2>&1; then
		FOUND=$m
		break
	fi
done
if [ -z "$FOUND" ]; then
	cat "$OUT/probe.log"
	echo
	echo "This compiler cannot build 32 bit (i386) programs. Use Xcode 9.4 or older."
	exit 1
fi
MIN=$FOUND
echo "Building for Mac OS X $MIN and later"

if [ ! -f "$ROOT/data/images/terrain.png" ]; then
	echo "Missing $ROOT/data/images/terrain.png (copy it from your own game files)."
	exit 1
fi

COMMON="$ARCHFLAGS -O2 -fno-strict-aliasing -fno-omit-frame-pointer -w -DMCPE_MAC -DNDEBUG"
: > "$OUT/errors.log"
FAILED=0
OBJS=""

compile() { # source, object, compiler, extra flags...
	s=$1; o=$2; c=$3; shift 3
	if ! $c "$@" -I"$SRC" -c "$s" -o "$o" >> "$OUT/errors.log" 2>&1; then
		echo "  FAILED: $s"
		FAILED=1
	fi
}

N=0
TOTAL=$(grep -c . "$ROOT/project/mac/sources.txt")
for f in $(tr -d '\r' < "$ROOT/project/mac/sources.txt"); do
	N=$((N+1))
	n="$(echo "$f" | tr '/' '_').o"   # no spaces, unlike the project path may have
	o="$OUT/obj/$n"
	OBJS="$OBJS $n"
	echo "[$N/$TOTAL] $f"
	case "$f" in
		raknet/*) compile "$SRC/$f" "$o" "$CXX" $COMMON $CXXLIB ;;
		*)        compile "$SRC/$f" "$o" "$CXX" $COMMON $CXXLIB -DWIN32 -DPOSIX ;;
	esac
done

echo "Cocoa window and sound"
compile "$SRC/platform/mac/MacWindow.m" "$OUT/obj/MacWindow.o" "$CC" $ARCHFLAGS -O2
compile "$SRC/platform/mac/MacAudio.c"  "$OUT/obj/MacAudio.o"  "$CC" $ARCHFLAGS -O2
compile "$SRC/platform/mac/MacHttp.m"  "$OUT/obj/MacHttp.o"   "$CC" $ARCHFLAGS -O2
OBJS="$OBJS MacWindow.o MacAudio.o MacHttp.o"

if [ $FAILED -ne 0 ]; then
	echo
	echo "There were compile errors, see project/mac/build/errors.log"
	exit 1
fi

echo "Linking"
if ! (cd "$OUT/obj" && $CXX $ARCHFLAGS $CXXLIB $LDSDK $OBJS -o ../Minecraft \
		-framework Cocoa -framework OpenGL -framework ApplicationServices \
		-framework AudioUnit -framework CoreServices -lz -lpthread) > "$OUT/errors.log" 2>&1; then
	cat "$OUT/errors.log"
	exit 1
fi

echo "Packing Minecraft.app"
rm -rf "$OUT/Minecraft.app"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources" || exit 1
cp "$OUT/Minecraft" "$APP/Contents/MacOS/Minecraft" || exit 1
sed "/LSMinimumSystemVersion/s/10\.4/$MIN/" "$ROOT/project/mac/Info.plist" > "$APP/Contents/Info.plist" || exit 1
cp -R "$ROOT/data" "$APP/Contents/Resources/data" || exit 1

echo
echo "Done: project/mac/build/Minecraft.app"
