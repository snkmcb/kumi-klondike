include(FetchContent)
set(KUMIHIMO_BUILD_VULKAN ON)
set(KUMIHIMO_BUILD_AGENT_RPC OFF)
set(KUMIHIMO_BUILD_DEFAULT_FONTS OFF)
set(KUMIHIMO_BUILD_FONTS_BUILTIN OFF)
FetchContent_Declare(kumihimo
  GIT_REPOSITORY https://github.com/animu-sphere/kumihimo.git
  GIT_TAG 6f669b62075a5f1cedb7a8cf5e8092e2ec247846 # v0.12.0
)
FetchContent_MakeAvailable(kumihimo)
find_package(Vulkan 1.3 REQUIRED)
