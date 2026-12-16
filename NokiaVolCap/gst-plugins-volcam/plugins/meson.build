plugin_c_args = ['-DHAVE_CONFIG_H', '-DENABLE_LOCALES']
gst_volcam_version = meson.project_version()
cdata = configuration_data()
cdata.set_quoted('PACKAGE_VERSION', gst_volcam_version)
cdata.set_quoted('PACKAGE', 'gst-plugins-volcam')
cdata.set_quoted('GST_LICENSE', 'BSD-3-Clause-Clear')
cdata.set_quoted('GST_API_VERSION', api_version)
cdata.set_quoted('GST_PACKAGE_NAME', 'GStreamer Volumetric Video Camera Plugins')
cdata.set_quoted('GST_PACKAGE_ORIGIN', 'https://github.com/nokiatech')
configure_file(output : 'config.h', configuration : cdata)

gstbase_dep = dependency('gstreamer-base-1.0')
gstgl_dep = dependency('gstreamer-gl-1.0')

if build_machine.system() == 'linux'
  orbbec_dep = cc.find_library('OrbbecSDK', dirs : '/opt/OrbbecSDK/lib', required: true)
  orbbec_incl = include_directories('/opt/OrbbecSDK/include')
  k4a_dep = cc.find_library('k4a', required: true)
  k4a_bt_dep = cc.find_library('k4abt', required: true)
else
  message('OS not tested, better not to use')
endif

# sources used to compile this plug-in
plugin_sources = [
  'gstvolcamplugin.c',
  'gstorbbecsrc.c',
  'gstorbbecsrc.h',
  'gstorbbecdemux.c',
  'gstorbbecdemux.h',
  'gstk4asrc.c',
  'gstk4asrc.h',
  'gstk4ademux.c',
  'gstk4ademux.h'
]

gstazure = library('gstvolcam',
  [plugin_sources],
  c_args: plugin_c_args,
  dependencies : [gst_dep, gstbase_dep, orbbec_dep, gstgl_dep, k4a_dep, k4a_bt_dep],
  include_directories : [orbbec_incl],
  install : true,
  install_dir : plugins_install_dir,
)
