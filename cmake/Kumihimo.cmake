include(FetchContent)
set(KUMIHIMO_BUILD_VULKAN ON)
set(KUMIHIMO_BUILD_AGENT_RPC OFF)
set(KUMIHIMO_BUILD_DEFAULT_FONTS OFF)
set(KUMIHIMO_BUILD_FONTS_BUILTIN OFF)
FetchContent_Declare(kumihimo
  GIT_REPOSITORY https://github.com/animu-sphere/kumihimo.git
  GIT_TAG 321a7ccbdab32474dda85518a2336e3383de598b # v0.12.2
)
FetchContent_MakeAvailable(kumihimo)
find_package(Vulkan 1.3 REQUIRED)
