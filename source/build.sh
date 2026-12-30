set -e
cd "$(dirname "$0")"
for f in buffer hook trampoline hde/hde64;do x86_64-w64-mingw32-gcc -O2 -c minhook/src/$f.c -o $(basename $f).o;done
[ logo.o -nt logo.png ]||x86_64-w64-mingw32-ld -r -b binary -o logo.o logo.png
for f in tapis.jpg fibres.png sons.bin;do [ ${f%.*}.o -nt $f ]||x86_64-w64-mingw32-ld -r -b binary -o ${f%.*}.o $f;done
for f in bc ka pm;do [ f_$f.o -nt f_$f.ttf ]||x86_64-w64-mingw32-ld -r -b binary -o f_$f.o f_$f.ttf;done
[ moteur.o -nt moteur.bin ]||x86_64-w64-mingw32-ld -r -b binary -o moteur.o moteur.bin moteur.jpg
[ porte.o -nt porte.bin ]||x86_64-w64-mingw32-ld -r -b binary -o porte.o porte.bin porte.jpg
x86_64-w64-mingw32-g++-posix -std=c++17 -Wno-misleading-indentation -Wno-sign-compare -Wno-unknown-pragmas -O2 -Wall -shared -static -s $DEFS -o ${OUT:-MXRP_Garage.dlo} Garage.cpp buffer.o hook.o trampoline.o hde64.o logo.o tapis.o fibres.o sons.o moteur.o porte.o f_bc.o f_ka.o f_pm.o -lwinmm -lopengl32 -lgdi32 -lshell32 -lole32 -lz -lwindowscodecs -luuid
