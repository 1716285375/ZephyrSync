# zephyr_configure_target(target)
#
# Applies ZephyrSync-standard compiler settings to a target:
#  - C++20 standard
#  - Compiler warnings (-Wall -Wextra -Wpedantic -Wconversion -Wshadow)
#  - Sanitizers when enabled via ZEPHYR_ENABLE_ASAN / ZEPHYR_ENABLE_UBSAN
#
# Call this once per ZephyrSync library or executable target, immediately
# after add_library() or add_executable().
function(zephyr_configure_target target)
    # --- C++ standard ---
    target_compile_features(${target} PUBLIC cxx_std_20)

    # --- Compiler warnings (GCC / Clang) ---
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wconversion
            -Wshadow
        )
    endif()

    # --- AddressSanitizer ---
    if(ZEPHYR_ENABLE_ASAN)
        if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(${target} PUBLIC
                -fsanitize=address
                -fno-omit-frame-pointer
            )
            target_link_options(${target} PUBLIC
                -fsanitize=address
            )
        else()
            message(WARNING "ZEPHYR_ENABLE_ASAN is ON but compiler ${CMAKE_CXX_COMPILER_ID} may not support -fsanitize=address")
        endif()
    endif()

    # --- UndefinedBehaviorSanitizer ---
    if(ZEPHYR_ENABLE_UBSAN)
        if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(${target} PUBLIC
                -fsanitize=undefined
                -fno-omit-frame-pointer
            )
            target_link_options(${target} PUBLIC
                -fsanitize=undefined
            )
        else()
            message(WARNING "ZEPHYR_ENABLE_UBSAN is ON but compiler ${CMAKE_CXX_COMPILER_ID} may not support -fsanitize=undefined")
        endif()
    endif()
endfunction()
