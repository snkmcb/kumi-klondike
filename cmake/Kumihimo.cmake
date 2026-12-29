include(FetchContent)
set(KUMIHIMO_BUILD_VULKAN ON)
set(KUMIHIMO_BUILD_AGENT_RPC OFF)
set(KUMIHIMO_BUILD_DEFAULT_FONTS OFF)
set(KUMIHIMO_BUILD_FONTS_BUILTIN OFF)
FetchContent_Declare(kumihimo
  GIT_REPOSITORY https://github.com/animu-sphere/kumihimo.git
  GIT_TAG 92d21c03b1abe41dca1fae2703c65d1da068ffef
)
FetchContent_MakeAvailable(kumihimo)
find_package(Vulkan 1.3 REQUIRED)
