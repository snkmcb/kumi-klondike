include(FetchContent)
set(KUMIHIMO_BUILD_VULKAN ON)
set(KUMIHIMO_BUILD_AGENT_RPC OFF)
set(KUMIHIMO_BUILD_DEFAULT_FONTS OFF)
set(KUMIHIMO_BUILD_FONTS_BUILTIN OFF)
FetchContent_Declare(kumihimo
  GIT_REPOSITORY https://github.com/animu-sphere/kumihimo.git
  GIT_TAG c1327263ed5a143db5814992a8b9f98af2536539 # v0.12.1
)
FetchContent_MakeAvailable(kumihimo)
find_package(Vulkan 1.3 REQUIRED)
