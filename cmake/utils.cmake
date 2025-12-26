# ==============================================================================
# CMake 辅助工具函数
# ==============================================================================

# 递归搜索指定目录下的所有源文件
# 用法: collect_sources(<output_var> <directory> <extensions...>)
# 示例: collect_sources(APP_SOURCES ${CMAKE_SOURCE_DIR}/src/app "*.c" "*.cpp")
function(collect_sources output_var directory)
    set(extensions ${ARGN})
    set(sources "")
    
    foreach(ext ${extensions})
        file(GLOB_RECURSE found_files "${directory}/${ext}")
        list(APPEND sources ${found_files})
    endforeach()
    
    set(${output_var} ${sources} PARENT_SCOPE)
endfunction()

# 递归搜索指定目录下的所有头文件目录
# 用法: collect_include_dirs(<output_var> <directory>)
function(collect_include_dirs output_var directory)
    set(include_dirs "")
    
    # 添加根目录
    list(APPEND include_dirs ${directory})
    
    # 查找所有包含头文件的子目录
    file(GLOB_RECURSE header_files "${directory}/*.h")
    foreach(header ${header_files})
        get_filename_component(header_dir ${header} DIRECTORY)
        list(APPEND include_dirs ${header_dir})
    endforeach()
    
    # 去重
    list(REMOVE_DUPLICATES include_dirs)
    
    set(${output_var} ${include_dirs} PARENT_SCOPE)
endfunction()

# 打印变量内容（用于调试）
# 用法: print_variable(<variable_name>)
function(print_variable var_name)
    message(STATUS "${var_name} = ${${var_name}}")
endfunction()

# 添加编译定义到目标
# 用法: add_target_definitions(<target> <definitions...>)
function(add_target_definitions target)
    foreach(def ${ARGN})
        target_compile_definitions(${target} PRIVATE ${def})
    endforeach()
endfunction()

# 生成 HEX 和 BIN 文件
# 用法: generate_binary_files(<target>)
function(generate_binary_files target)
    # Get basename (remove .elf extension)
    get_target_property(target_name ${target} OUTPUT_NAME)
    if(NOT target_name)
        set(target_name ${target})
    endif()
    
    # Strip extension if present in the target name string itself (e.g. project.elf)
    string(REGEX REPLACE "\\.[^.]*$" "" clean_name "${target_name}")

    # 生成 .hex 文件
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${target}> ${clean_name}.hex
        COMMENT "Generating HEX file: ${clean_name}.hex"
    )
    
    # 生成 .bin 文件
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${target}> ${clean_name}.bin
        COMMENT "Generating BIN file: ${clean_name}.bin"
    )
    
    # 显示大小信息
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${target}>
        COMMENT "Size information:"
    )
endfunction()
