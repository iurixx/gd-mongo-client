#!/usr/bin/env python
import os
import platform
import sys

# Get scons version
from SCons import __version__ as scons_version
print(f"SCons version: {scons_version}")

env = Environment()

# Detect architecture and OS
is_64bit = sys.maxsize > 2**32
arch = "x86_64" if is_64bit else "x86"

# Compiler flags
if platform.system() == "Linux":
    env["CXX"] = "g++"
    env.Append(CCFLAGS=["-fPIC", "-Wall", "-Wextra", "-std=c++20", "-Wno-unused-parameter"])
    env.Append(LINKFLAGS=["-fPIC"])
elif platform.system() == "Darwin":
    env["CXX"] = "clang++"
    env.Append(CCFLAGS=["-fPIC", "-Wall", "-Wextra", "-std=c++20", "-Wno-unused-parameter"])
    env.Append(LINKFLAGS=["-fPIC"])
elif platform.system() == "Windows":
    env.Append(CCFLAGS=["/std:c++20", "/W4", "/wd4100"])

# Include paths
env.Append(CPPPATH=[
    "src/",
    "/usr/include/",
    "/usr/local/include/",
])

# Godot CPP bindings - adjust if needed
godot_cpp_path = os.environ.get("GODOT_CPP_PATH", "./godot-cpp")
if os.path.exists(godot_cpp_path):
    env.Append(CPPPATH=[
        f"{godot_cpp_path}/include",
        f"{godot_cpp_path}/gen/include",
        f"{godot_cpp_path}/gdextension",
    ])
    env.Append(LIBPATH=[f"{godot_cpp_path}/bin"])
    env.Append(LIBS=["godot-cpp.linux.template_release.x86_64"])

# MongoDB C++ Driver
# env.Append(LIBS=[
#     "mongo::mongocxx_shared",
#     "mongo::bsoncxx_shared",
# ])

# env.Append(LIBPATH=[
#     "/usr/lib/",
#     "/usr/local/lib/",
# ])

# Find and use pkg-config for MongoDB
def use_pkg_config(package_name):
    pkg_config_cmd = f"pkg-config --cflags --libs {package_name}"
    import subprocess
    try:
        flags = subprocess.check_output(pkg_config_cmd, shell=True, universal_newlines=True).strip()
        cflags = [flag for flag in flags.split() if flag.startswith("-I")]
        libs = [flag for flag in flags.split() if flag.startswith("-l")]
        libpaths = [flag for flag in flags.split() if flag.startswith("-L")]
        return cflags, libs, libpaths
    except:
        return [], [], []

cflags_mongo, libs_mongo, libpaths_mongo = use_pkg_config("libmongocxx")
cflags_bson, libs_bson, libpaths_bson = use_pkg_config("libbsoncxx")

env.Append(CCFLAGS=cflags_mongo + cflags_bson)
env.Append(LIBS=libs_mongo + libs_bson)
env.Append(LIBPATH=libpaths_mongo + libpaths_bson)

# Source files
sources = [
    "src/mongo_client.cpp",
    "src/register_types.cpp",
]

# Build shared library
library_name = "mongodb_extension"
output_dir = "bin"

shared_lib = env.SharedLibrary(
    target=f"{output_dir}/{library_name}",
    source=sources,
)

# Print summary
print(f"\nBuild Summary:")
print(f"  Architecture: {arch}")
print(f"  OS: {platform.system()}")
print(f"  Compiler: {env.get('CXX', 'default')}")
print(f"  Output: {output_dir}/{library_name}.so")
