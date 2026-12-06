# this script should be better as a .cmd batch but the windows cmdline syntax is horrible, so I use python.
import os
import sys
from pathlib import Path

def main():
    os.chdir(os.path.dirname(sys.argv[0]))

    vpckg_path = os.environ.get("VCPKG_ROOT", False)
    if not vpckg_path:
        raise ValueError('vcpkg is not setup correctly')
    cod = os.system(f"{vpckg_path}/vcpkg.exe install")
    if cod != 0:
        raise ValueError("vcpkg failed to install")
    cod = os.system(f"cmake -B cmake-build-release-visual-studio -S . -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE={vpckg_path}\\scripts\\buildsystems\\vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows")
    if cod != 0:
        raise ValueError("cmake failed to build check the output")
    # for now, we only copy the binary exe+shaders
    # we don't have any to include any extra .dll because winpix is only linked on the debug build
    bin_path = Path('cmake-build-release-visual-studio/bin/Release')
    dest_dir = Path('Game')
    for file in bin_path.glob("*"):
        dest_f = Path(dest_dir).joinpath(file.name)
        if dest_f.exists():
            dest_f.unlink(missing_ok=True)
        file.copy(dest_f)

if __name__ == '__main__':
    main()
