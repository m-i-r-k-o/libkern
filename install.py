import os
import sys
import subprocess
import platform
import shutil
from pathlib import Path

# --- CONFIGURAZIONE ---
LIB_NAME = "kern"
C_STD = ["-std=c99", "-pedantic"]
OPTIMIZATION = []
WARNINGS = ["-Wall", "-Wextra", "-Werror"]
INCLUDE = ["-Iinclude"]
EXCLUDE = []
LIBS = []
# ----------------------

def get_paths():
    system = platform.system()
    
    env_prefix = os.environ.get("PREFIX")
    if env_prefix:
        prefix = Path(env_prefix)
        return prefix / "include", prefix / "lib", prefix / "bin"

    if system in ("Darwin", "Linux"):
        prefix = Path("/usr/local")
        return prefix / "include", prefix / "lib", prefix / "lib"
    elif system == "Windows":
        program_files = os.environ.get("ProgramFiles", "C:\\Program Files")
        prefix = Path(program_files) / LIB_NAME
        return prefix / "include", prefix / "lib", prefix / "bin"
    else:
        raise OSError(f"Unsupported operating system: {system}")

def run_cmd(cmd):
    print(f"-> Running: {' '.join(cmd)}")
    result = subprocess.run(cmd, check=False)

    if result.returncode != 0:
        print(f"\n[ERROR] Command failed with exit code {result.returncode}", file=sys.stderr)
        sys.exit(result.returncode)

def compile_library():
    system = platform.system()
    src_dir = Path("core")

    env_cc = os.environ.get("CC")
    default_cc = "cl" if system == "Windows" else "cc"
    cc = env_cc if env_cc else default_cc

    if not src_dir.exists():
        print("[ERROR] 'core/' directory not found.", file=sys.stderr)
        sys.exit(1)

    c_files = list(src_dir.glob("*.c"))
    c_files = [f for f in c_files if f.name not in EXCLUDE]

    if not c_files:
        print("[ERROR] No .c files found in core/.", file=sys.stderr)
        sys.exit(1)

    print(f"=== Compiling '{LIB_NAME}' ({system}) ===")

    obj_dest_dir = Path("obj")
    obj_dest_dir.mkdir(parents=True, exist_ok=True)

    obj_files = []
    for c_file in c_files:
        obj_file = obj_dest_dir / c_file.with_suffix(".o" if system != "Windows" else ".obj").name
        obj_files.append(obj_file)

        if system == "Windows":
            cmd = [cc, "/c"] + C_STD + INCLUDE + [str(c_file), f"/Fo{obj_file}"]
        else:
            cmd = [cc] + C_STD + ["-fPIC"] + INCLUDE + WARNINGS + OPTIMIZATION + ["-c", str(c_file), "-o", str(obj_file)]

        run_cmd(cmd)

    lib_dest_dir = Path("lib")
    lib_dest_dir.mkdir(parents=True, exist_ok=True)

    if system == "Darwin":
        static_lib =  f"lib{LIB_NAME}.a"
        shared_lib =  f"lib{LIB_NAME}.dylib"

        run_cmd(["ar", "rcs", f"{lib_dest_dir / static_lib}"] + [str(o) for o in obj_files])

        shared_cmd = [cc, "-dynamiclib", "-current_version", "1.0", "-compatibility_version", "1.0", "-o", f"{lib_dest_dir / shared_lib}"] + [str(o) for o in obj_files] + LIBS

        run_cmd(shared_cmd)

    elif system == "Linux":
        static_lib = f"lib{LIB_NAME}.a"
        shared_lib = f"lib{LIB_NAME}.so"

        run_cmd(["ar", "rcs", f"{lib_dest_dir / static_lib}"] + [str(o) for o in obj_files])

        shared_cmd = [cc, "-shared", "-o", f"{lib_dest_dir / shared_lib}"] + [str(o) for o in obj_files] + LIBS

        run_cmd(shared_cmd)

    elif system == "Windows":
        static_lib = f"{LIB_NAME}.lib"
        shared_lib = f"{LIB_NAME}.dll"

        run_cmd(["lib", f"/OUT:{lib_dest_dir / static_lib}"] + [str(o) for o in obj_files])

        link_cmd = ["link", "/DLL", f"/OUT:{lib_dest_dir / shared_lib}"] + [str(o) for o in obj_files] + LIBS

        run_cmd(link_cmd)

    print("Compilation completed successfully.\n")
    return static_lib, shared_lib

def install(static_lib, shared_lib):
    system = platform.system()
    base_include_dir, lib_dir, bin_dir = get_paths()
    include_dir = base_include_dir / LIB_NAME

    print(f"=== Installing '{LIB_NAME}' ({system}) ===")
    print(f"-> Headers:   {include_dir}")
    print(f"-> Libraries: {lib_dir}")

    try:
        include_dir.mkdir(parents=True, exist_ok=True)
        lib_dir.mkdir(parents=True, exist_ok=True)
        if system == "Windows":
            bin_dir.mkdir(parents=True, exist_ok=True)
    except PermissionError:
        print("\n[ERROR] Permission denied when writing to system directories.", file=sys.stderr)
        print("Fix: Run with elevated privileges or specify a custom PREFIX environment variable.", file=sys.stderr)
        sys.exit(1)

    nested_src = Path("include") / LIB_NAME
    flat_src = Path("include")
    src_include = nested_src if nested_src.exists() else (flat_src if flat_src.exists() else None)

    if src_include:
        for header in src_include.rglob("*.h"):
            rel_path = header.relative_to(src_include)
            dest_path = include_dir / rel_path
            dest_path.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(header, dest_path)
            print(f"Installed header: {LIB_NAME}/{rel_path.as_posix()}")

    src_static = Path("lib") / static_lib
    src_shared = Path("lib") / shared_lib

    if system in ("Darwin", "Linux"):
        if src_static.exists():
            shutil.copy2(src_static, lib_dir / static_lib)
            print(f"Installed static library: {src_static} -> {lib_dir / static_lib}")
        if src_shared.exists():
            shutil.copy2(src_shared, lib_dir / shared_lib)
            print(f"Installed shared library: {src_shared} -> {lib_dir / shared_lib}")
    elif system == "Windows":
        if src_static.exists():
            shutil.copy2(src_static, lib_dir / static_lib)
            print(f"Installed static/import library (.lib): {src_static} -> {lib_dir / static_lib}")
        if src_shared.exists():
            shutil.copy2(src_shared, bin_dir / shared_lib)
            print(f"Installed runtime DLL: {src_shared} -> {bin_dir / shared_lib}")

    print("\nInstallation completed successfully.")

def clean():
    print("Cleaning build artifacts...")
    for folder in ("obj", "lib"):
        p = Path(folder)
        if p.exists():
            shutil.rmtree(p)
            print(f"Removed directory: {p}")

if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "clean":
        clean()
    else:
        s_lib, sh_lib = compile_library()
        install(s_lib, sh_lib)
