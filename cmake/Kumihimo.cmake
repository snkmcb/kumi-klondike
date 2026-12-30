include(FetchContent)
set(KUMIHIMO_BUILD_VULKAN ON)
set(KUMIHIMO_BUILD_AGENT_RPC OFF)
set(KUMIHIMO_BUILD_DEFAULT_FONTS OFF)
set(KUMIHIMO_BUILD_FONTS_BUILTIN OFF)
FetchContent_Declare(kumihimo
  GIT_REPOSITORY https://github.com/animu-sphere/kumihimo.git
  GIT_TAG 2a354a5d019c81770132a2d6f0960b43a7f0bbd4 # v0.12.3
)
FetchContent_MakeAvailable(kumihimo)
find_package(Vulkan 1.3 REQUIRED)
