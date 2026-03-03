import os
import sys
from SCons.Script import Variables, BoolVariable, SConscript, Glob, Default

env = SConscript("lib/godot-cpp/SConstruct")

if env["platform"] == "windows":
    env["CXX"] = "clang++"
    env["CC"] = "clang"
    env.Append(CCFLAGS=["-fcolor-diagnostics"])
    env.Append(CXXFLAGS=["-fexceptions"])

env.Append(CPPPATH=[
    "src/",
    "lib/libtorch/include",
    "lib/libtorch/include/torch/csrc/api/include"
])

if env["platform"] == "windows":
    env.Append(LIBPATH=["lib/libtorch/lib"])
    env.Append(LIBS=[
        "torch", 
        "torch_cpu", 
        "c10"
    ])

if env["platform"] == "windows":
    env.Append(CPPDEFINES=["NOMINMAX"])
    
    if "clang" in env["CXX"]:
        env.Append(CXXFLAGS=["-std=c++17"])
    else:
        env.Append(CXXFLAGS=["/Zc:__cplusplus", "/std:c++17"])

sources = Glob("src/*.cpp") + Glob("src/*/*.cpp") + Glob("src/*/*/*.cpp") + Glob("src/*/*/*/*.cpp")

library = env.SharedLibrary(
    "bin/libgodot_ai_agents{}{}".format(env["suffix"], env["SHLIBSUFFIX"]),
    source=sources,
)

Default(library)