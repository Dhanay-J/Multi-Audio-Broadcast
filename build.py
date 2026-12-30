#!/usr/bin/env python3
"""
build.py - Cross-platform build and installer script for Multi Audio Broadcast.
Usage: python build.py [build|clean|rebuild|run|configure|installer]
"""

import os
import sys
import platform
import subprocess
import shutil
import re
from pathlib import Path

# Try to import PIL for icon conversion
try:
    from PIL import Image
    PIL_AVAILABLE = True
except ImportError:
    PIL_AVAILABLE = False
    print("Warning: PIL/Pillow not available. Icon conversion will be skipped.")

# ---------------- Configuration (edit here) ----------------
BUILD_TYPE = "Release"  # Debug | Release | RelWithDebInfo | MinSizeRel
BUILD_DIR = "build"  # CMake build directory
SOURCE_DIR = "."  # CMake source directory
GENERATOR = ""  # e.g., "Ninja" or "Unix Makefiles"; empty = default
JOBS = ""  # Parallel jobs; empty = auto
CMAKE_EXTRA_FLAGS = []  # Extra flags passed to configure, e.g., ["-DFOO=ON"]
TARGET = "multi_audio_broadcast"  # CMake target name
RUN_ARGS = []  # Arguments passed to the executable on `run`
ICON_FILE = "icon.png"  # Source icon file
APP_VERSION= "0.0.1" # General version string
# -----------------------------------------------------------


def get_exe_name() -> str:
    """Get platform-specific executable name."""
    if platform.system() == "Windows":
        return f"{TARGET}.exe"
    else:
        return TARGET


def get_job_count() -> int:
    """Resolve job count for parallel builds."""
    if JOBS:
        return int(JOBS)
    
    try:
        if platform.system() == "Windows":
            return os.cpu_count() or 2
        else:
            # Linux/macOS
            result = subprocess.run(
                ["nproc"], capture_output=True, text=True, check=False
            )
            if result.returncode == 0:
                return int(result.stdout.strip())
            return os.cpu_count() or 2
    except Exception:
        return 2


def run_command(cmd: list, description: str = "") -> None:
    """Run a shell command with error handling."""
    if description:
        print(f"[build.py] {description}")
    print(f"[build.py] Running: {' '.join(str(c) for c in cmd)}")
    
    try:
        subprocess.run(cmd, check=True)
    except subprocess.CalledProcessError as e:
        print(f"[build.py] Error: Command failed with exit code {e.returncode}")
        sys.exit(e.returncode)
    except FileNotFoundError:
        print(f"[build.py] Error: Command not found: {cmd[0]}")
        sys.exit(1)


def do_configure() -> None:
    """Configure CMake project."""
    print(f"[build.py] Configuring ({BUILD_TYPE}) in {BUILD_DIR}")
    
    configure_cmd = [
        "cmake",
        "-S", SOURCE_DIR,
        "-B", BUILD_DIR,
        f"-DCMAKE_BUILD_TYPE={BUILD_TYPE}"
    ]
    
    if GENERATOR:
        configure_cmd.extend(["-G", GENERATOR])
    
    if CMAKE_EXTRA_FLAGS:
        configure_cmd.extend(CMAKE_EXTRA_FLAGS)
    
    run_command(configure_cmd, "Configuring CMake")


def do_build() -> None:
    """Build the project using CMake."""
    cmake_cache = Path(BUILD_DIR) / "CMakeCache.txt"
    if not cmake_cache.exists():
        do_configure()
    
    jobs = get_job_count()
    print(f"[build.py] Building target '{TARGET}' with {jobs} job(s)")
    
    build_cmd = [
        "cmake",
        "--build", BUILD_DIR,
        "--config", BUILD_TYPE,
        "--target", TARGET,
        "--",
        "-j", str(jobs)
    ]
    
    run_command(build_cmd, "Building project")


def do_clean() -> None:
    """Clean build directory."""
    build_path = Path(BUILD_DIR)
    print(f"[build.py] Removing {BUILD_DIR}")
    if build_path.exists():
        shutil.rmtree(build_path)


def do_run() -> None:
    """Build and run the executable."""
    exe_path = Path(BUILD_DIR) / get_exe_name()
    
    if not exe_path.exists() or not os.access(exe_path, os.X_OK):
        print("[build.py] Executable not found, building first...")
        do_build()
    
    print(f"[build.py] Running {exe_path}")
    run_cmd = [str(exe_path)] + RUN_ARGS
    run_command(run_cmd, "Running executable")


def convert_icon_to_ico(png_path: str, ico_path: str) -> bool:
    """Convert PNG icon to ICO format for Windows."""
    if not PIL_AVAILABLE:
        print("[build.py] Warning: PIL not available, skipping icon conversion")
        return False
    
    png_file = Path(png_path)
    if not png_file.exists():
        print(f"[build.py] Warning: Icon file not found: {png_path}")
        return False
    
    try:
        img = Image.open(png_file)
        
        # ICO supports multiple sizes, create common ones
        sizes = [(16, 16), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)]
        images = []
        
        for size in sizes:
            resized = img.resize(size, Image.Resampling.LANCZOS)
            images.append(resized)
        
        # Save as ICO with multiple sizes
        images[0].save(
            ico_path,
            format='ICO',
            sizes=[img.size for img in images],
            append_images=images[1:]
        )
        
        print(f"[build.py] Created ICO file: {ico_path}")
        return True
        
    except Exception as e:
        print(f"[build.py] Error converting icon: {e}")
        return False


def sanitize_debian_name(name: str) -> str:
    """Convert a string to a valid Debian package name."""
    # Replace invalid characters with hyphens and lowercase
    sanitized = re.sub(r'[^a-z0-9.+]', '-', name.lower())
    # Remove leading/trailing hyphens
    return sanitized.strip('-')

def get_version() -> str:
    sy = platform.system()
    if(sy == 'Linux'):
        pass
    elif(sy == 'Windows'):
        pass
    return APP_VERSION

def create_linux_installer() -> None:
    """Create .deb package for Linux."""
    print("[build.py] Creating Linux installer (.deb)...")
    
    # Ensure we have a built executable
    exe_path = Path(BUILD_DIR) / get_exe_name()
    if not exe_path.exists():
        print("[build.py] Building project first...")
        do_build()
    
    # Package structure for .deb
    # Sanitize target name for Debian compatibility
    pkg_name = sanitize_debian_name(TARGET)
    pkg_version = get_version()
    deb_dir = Path("debian_package")
    
    # Clean previous package directory
    if deb_dir.exists():
        shutil.rmtree(deb_dir)
    
    # Create directory structure
    control_dir = deb_dir / "DEBIAN"
    control_dir.mkdir(parents=True, exist_ok=True)
    
    install_dir = deb_dir / "opt" / pkg_name
    install_dir.mkdir(parents=True, exist_ok=True)
    
    bin_dir = deb_dir / "usr" / "bin"
    bin_dir.mkdir(parents=True, exist_ok=True)
    
    # Copy executable
    shutil.copy2(exe_path, install_dir / get_exe_name())
    
    # Create symlink in /usr/bin
    symlink_path = bin_dir / TARGET
    if symlink_path.exists() or symlink_path.is_symlink():
        symlink_path.unlink()
    symlink_path.symlink_to(f"/opt/{pkg_name}/{get_exe_name()}")
    
    # Copy icon if exists
    icon_src = Path(ICON_FILE)
    if icon_src.exists():
        icons_dir = deb_dir / "usr" / "share" / "icons" / "hicolor" / "256x256" / "apps"
        icons_dir.mkdir(parents=True, exist_ok=True)
        shutil.copy2(icon_src, icons_dir / f"{TARGET}.png")
    

    # Create .desktop entry
    desktop_dir = deb_dir / "usr" / "share" / "applications"
    desktop_dir.mkdir(parents=True, exist_ok=True)
    desktop_file = desktop_dir / f"{TARGET}.desktop"
    desktop_content = f"""[Desktop Entry]
Type=Application
Name=Multi Audio Broadcast
Comment=Cross-platform audio broadcast application
Exec=/opt/{pkg_name}/{get_exe_name()}
Icon={TARGET}
Terminal=false
Categories=Audio;AudioVideo;Utility;
StartupNotify=true
    """
    desktop_file.write_text(desktop_content)
    os.chmod(str(desktop_file), 0o644)
    
    # Create control file
    control_content = f"""Package: {pkg_name}
Version: {pkg_version}
Section: utils
Priority: optional
Architecture: amd64
Description: Multi Audio Broadcast Application. A cross-platform audio broadcast application.

"""
    
    control_file = control_dir / "control"
    control_file.write_text(control_content)
    
    # Set proper permissions
    os.chmod(str(control_file), 0o755)
    
    # Build .deb package
    deb_filename = f"{pkg_name}_{pkg_version}_amd64.deb"
    run_command(
        ["dpkg-deb", "--build", str(deb_dir), deb_filename],
        "Building .deb package"
    )

    # Update desktop database (best-effort)
    subprocess.run(
        ["update-desktop-database", "/usr/share/applications"],
        check=False
    )
    
    print(f"[build.py] Created installer: {deb_filename}")
    
    # Cleanup
    shutil.rmtree(deb_dir)


def create_windows_installer() -> None:
    """Create Windows installer using NSIS."""
    print("[build.py] Creating Windows installer (.exe via NSIS)...")
    
    # Ensure we have a built executable
    exe_path = Path(BUILD_DIR) / get_exe_name()
    if not exe_path.exists():
        print("[build.py] Building project first...")
        do_build()
    
    # Convert icon to ICO if needed
    ico_path = "icon.ico"
    icon_src = Path(ICON_FILE)
    
    if icon_src.exists():
        if not Path(ico_path).exists():
            convert_icon_to_ico(str(icon_src), ico_path)
    else:
        print(f"[build.py] Warning: Icon file not found: {ICON_FILE}")
        ico_path = ""
    
    # Create NSIS script
    nsis_script = "installer.nsi"

    # Pass version to NSIS via defines
    version = get_version()
    
    # Compile NSIS script
    # Note: NSIS must be installed and makensis must be in PATH
    try:
        run_command(
            [
                "makensis",
                f"/DAPP_VERSION={version}",
                f"/DMUI_ICON={ico_path}",
                f"/DMUI_UNICON={ico_path}",
                nsis_script
            ],
            
            "Compiling NSIS installer"
        )
        print(f"[build.py] Created Windows installer: MultiAudioBroadcast_{version}_Installer.exe")
    except Exception as e:
        print(f"[build.py] Error creating Windows installer: {e}")
        print("[build.py] Make sure NSIS is installed and 'makensis' is in your PATH")


def create_installer() -> None:
    """Create installer for the current platform."""
    system = platform.system()
    
    if system == "Linux":
        create_linux_installer()
    elif system == "Windows":
        create_windows_installer()
    else:
        print(f"[build.py] Installer creation not supported for: {system}")
        sys.exit(1)


def main() -> None:
    """Main entry point."""
    if len(sys.argv) < 2:
        cmd = "build"
    else:
        cmd = sys.argv[1].lower()
    
    commands = {
        "build": do_build,
        "configure": do_configure,
        "clean": do_clean,
        "rebuild": lambda: [do_clean(), do_build()],
        "run": lambda: [do_build(), do_run()],
        "installer": create_installer,
    }
    
    if cmd not in commands:
        print(f"Usage: python build.py [build|configure|clean|rebuild|run|installer]")
        sys.exit(1)
    
    # Execute command
    result = commands[cmd]()
    
    # Handle lambda functions that return lists
    if isinstance(result, list):
        pass  # Already executed
    
    print(f"[build.py] Done: {cmd}")


if __name__ == "__main__":
    main()