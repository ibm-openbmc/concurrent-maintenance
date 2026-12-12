project(
    'concurrent-maintenance',
    'cpp',
    version: '0.1',
    meson_version: '>=1.4.0',
    default_options: ['cpp_std=c++23', 'warning_level=3', 'werror=true'],
)

sdbusplus_dep = dependency('sdbusplus')
phosphor_logging_dep = dependency('phosphor-logging')
phosphor_dbus_interfaces_dep = dependency('phosphor-dbus-interfaces')
systemd_dep = dependency('systemd')
gpiodcxx_dep = dependency('libgpiodcxx', default_options: ['bindings=cxx'])

inc = include_directories('include')

add_project_arguments(
    '-DSIBLING_BMC_RESET_GPIO="' + get_option('sibling-bmc-reset-gpio') + '"',
    language: 'cpp',
)

executable(
    'ibm-concurrent-maintenance',
    [
        'src/main.cpp',
        'src/manager.cpp',
        'src/cm_object.cpp',
        'src/fru_identifier.cpp',
        'src/utils.cpp',
        'src/cm_handlers.cpp',
        'src/gpio_utils.cpp',
    ],
    include_directories: inc,
    dependencies: [
        sdbusplus_dep,
        phosphor_logging_dep,
        phosphor_dbus_interfaces_dep,
        gpiodcxx_dep,
    ],
    install: true,
)

systemd_system_unit_dir = systemd_dep.get_variable(
    pkgconfig: 'systemdsystemunitdir',
)

install_data(
    'service_files/com.ibm.ConcurrentMaintenance.service',
    install_dir: systemd_system_unit_dir,
)

if get_option('tests').enabled()
    subdir('test')
endif
