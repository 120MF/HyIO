include(FindOrFetch)
find_package(PkgConfig REQUIRED)

findorfetch(
        USE_SYSTEM_PACKAGE
        ON
        PACKAGE_NAME
        nlohmann_json
        LIBRARY_NAME
        nlohmann_json
        GIT_REPO
        https://github.com/nlohmann/json
        GIT_TAG
        v3.12.0
        TARGETS
        nlohmann_json
)

findorfetch(
        USE_SYSTEM_PACKAGE
        ON
        PACKAGE_NAME
        spdlog
        LIBRARY_NAME
        spdlog
        GIT_REPO
        https://github.com/gabime/spdlog
        GIT_TAG
        v1.15.3
        TARGETS
        spdlog
)

pkg_check_modules(URING REQUIRED IMPORTED_TARGET liburing)

