#!/bin/sh
# Builds build/ghsclang/clang: the installed clang with the class layout of the original's compiler (see GhsLayout.h
# in the patch). Only the changed files are compiled; the rest comes from the installed LLVM's libraries.
# Needs an LLVM with its static clang libraries, for example Homebrew's; set LLVM to its folder if it is elsewhere.
set -e
here=$(cd "$(dirname "$0")" && pwd)
out=$here/../../build/ghsclang
LLVM=${LLVM:-/home/linuxbrew/.linuxbrew/opt/llvm}
version=$("$LLVM/bin/llvm-config" --version)
mkdir -p "$out"
cd "$out"
if [ ! -d llvm ]; then
    git clone -q --depth 1 --branch "llvmorg-$version" --filter=blob:none --sparse https://github.com/llvm/llvm-project.git llvm
    git -C llvm sparse-checkout set clang/lib/AST clang/lib/CodeGen clang/lib/Sema clang/tools/driver
fi
git -C llvm checkout -q .
rm -f llvm/clang/lib/CodeGen/GhsLayout.h llvm/clang/lib/CodeGen/GhsOrder.h
git -C llvm apply "$here/ghs-layout.patch"
cat > main.cpp <<'X'
#include "llvm/Support/InitLLVM.h"
#include "llvm/Support/LLVMDriver.h"
int clang_main(int, char **, const llvm::ToolContext &);
int main(int argc, char **argv) {
  llvm::InitLLVM X(argc, argv);
  return clang_main(argc, argv, {argv[0], nullptr, false});
}
X
flags="-O2 -DNDEBUG -fno-exceptions -w $("$LLVM/bin/llvm-config" --cppflags) -std=c++17 -Illvm/clang/lib/CodeGen -Illvm/clang/lib/AST"
src="main.cpp $(ls llvm/clang/tools/driver/*.cpp) llvm/clang/lib/AST/RecordLayoutBuilder.cpp llvm/clang/lib/AST/VTableBuilder.cpp llvm/clang/lib/Sema/JumpDiagnostics.cpp"
for f in $(git -C llvm diff --name-only -- clang/lib/CodeGen | sed -n "s,.*/\([A-Za-z]*\)\.cpp,\1,p"); do src="$src llvm/clang/lib/CodeGen/$f.cpp"; done
echo "$src" | tr ' ' '\n' | xargs -P 6 -I{} sh -c 'c++ '"$flags"' -c {} -o $(basename {} .cpp).o'
libs=$(ls "$LLVM"/lib/libclang[A-Z]*.a)
c++ ./*.o -Wl,--start-group $libs -Wl,--end-group -L"$LLVM/lib" -lLLVM -Wl,-rpath,"$LLVM/lib" -o clang
ln -sfn "$("$LLVM/bin/clang" -print-resource-dir)" resource
./clang --version | head -1
