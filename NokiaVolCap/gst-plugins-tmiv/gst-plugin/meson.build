plugin_c_args = ['-DHAVE_CONFIG_H']
gst_tmiv_version = meson.project_version()
cdata = configuration_data()
cdata.set_quoted('PACKAGE_VERSION', gst_tmiv_version)
cdata.set_quoted('PACKAGE', 'gst-tmiv-plugin')
cdata.set_quoted('GST_LICENSE', 'BSD-3-Clause-Clear')
cdata.set_quoted('GST_API_VERSION', api_version)
cdata.set_quoted('GST_PACKAGE_NAME', 'GStreamer MPEG Immersive Video (MIV) reference software plugins')
cdata.set_quoted('GST_PACKAGE_ORIGIN', 'https://github.com/nokiatech')
configure_file(output : 'config.h', configuration : cdata)

gstbase_dep = dependency('gstreamer-base-1.0') 

if build_machine.system() == 'linux'
  gstvideo_dep = cc.find_library('gstvideo-1.0', required: true)
  tmiv_bitstream_dep = cc.find_library('MivBitstreamLib', dirs : '/opt/tmiv/lib/', required: true)
  tmiv_common_dep = cc.find_library('CommonLib', dirs : '/opt/tmiv/lib/', required: true)
  tmiv_fmt_dep = cc.find_library('fmt', dirs : '/opt/tmiv/lib/', required: true)
  tmiv_inc = include_directories('/opt/tmiv/include')
else
  message('OS not tested, better not to use')
endif

plugin_sources = [
  'src/plugin.cpp',
  'src/atlas-encap/atlas-encap.cpp',
  'src/patch-gen/patch-gen.cpp',
  'src/atlas-decoder/atlas-decoder.cpp',
  'src/patch-decoder/patch-decoder.cpp'
  ]

helper_inc = include_directories('src/helper')

gsttmiv = library('gsttmiv',
  [plugin_sources],
  cpp_args: plugin_c_args,
  dependencies : [gst_dep, gstbase_dep, gstvideo_dep, tmiv_bitstream_dep, tmiv_common_dep, tmiv_fmt_dep],
  include_directories : [tmiv_inc, helper_inc],
  install : true,
  install_dir : plugins_install_dir,
)
