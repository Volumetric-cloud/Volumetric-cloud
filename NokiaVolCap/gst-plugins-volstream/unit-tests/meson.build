unit_tests_exe_dir = join_paths(get_option('libdir'), 'unit_tests-1.0')

extra_c_args = ['-DENABLE_LOCALES']

if build_machine.system() == 'darwin'
  message('Mac OS, Not Supported!')
elif build_machine.system() == 'windows'
  check_dep = cc.find_library('gstcheck-1.0', dirs : 'c:/gstreamer/1.0/msvc_x86_64/lib/', required: true)
elif build_machine.system() == 'linux'
  check_dep = cc.find_library('gstcheck-1.0', required: true)
else
  message('OS not tested, better not to use')
endif

unit_tests_sources = [
  'src/main.c',
  'src/common.c',
  'src/ut_depth_process_identity.c',
  'src/ut_depth_process_culling.c',
  'src/ut_depth_process_erosion.c',
  'src/ut_depth_process_dilation_max.c',
  'src/ut_depth_process_dilation_min.c',
  'src/ut_depth_process_dilation_median.c',
  'src/ut_depth_process_temporal.c',
  'src/ut_depth_process_hole_filling.c',
  'src/ut_depth_process_deflate.c',
]

unit_tests = executable('unit-tests',
  [unit_tests_sources],
  c_args: extra_c_args,
  dependencies : [gst_dep, check_dep],
  include_directories : [],
  install : true,
  install_dir : unit_tests_exe_dir
)
