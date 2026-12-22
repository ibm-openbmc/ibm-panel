compiler = meson.get_compiler('cpp')
if compiler.has_header('CLI/CLI.hpp')
    CLI11_dep = declare_dependency()
else
    CLI11_dep = dependency('CLI11')
endif

panel_tool_dependency_list = [CLI11_dep]

panel_tool_sources = ['src/main.cpp']

panel_tool_exe = executable(
    'panel-tool',
    panel_tool_sources,
    dependencies: panel_tool_dependency_list,
    install: true,
)
