plugin_c_args = ['-DHAVE_CONFIG_H', '-DENABLE_LOCALES']
gst_volstream_version = meson.project_version()
cdata = configuration_data()
cdata.set_quoted('PACKAGE_VERSION', gst_volstream_version)
cdata.set_quoted('PACKAGE', 'gst-plugins-volstream')
cdata.set_quoted('GST_LICENSE', 'BSD-3-Clause-Clear')
cdata.set_quoted('GST_API_VERSION', api_version)
cdata.set_quoted('GST_PACKAGE_NAME', 'GStreamer plugins for streaming volumetric video content')
cdata.set_quoted('GST_PACKAGE_ORIGIN', 'https://github.com/nokiatech')
configure_file(output : 'config.h', configuration : cdata)

gmodule_dep = dependency('gmodule-2.0', fallback: ['glib', 'libgmodule_dep'])

gl_dep = []
misc_dep = []
misc_inc = []
math_dep = []
x11_dep = []
json_inc = include_directories('subprojects/json')
mixer_inc = include_directories('src/mixer')
depthproc_inc = include_directories('src/depth_process')
common_inc = include_directories('src/common')
renderer_inc = ['src/renderer']

if build_machine.system() == 'linux'
  cglm_dep = cc.find_library('cglm', required: true)
  math_dep = cc.find_library('m', required: true)
  x11_dep = cc.find_library('X11', required: true)
  misc_dep = cc.find_library('gstcontroller-1.0', required: true)
else
  message('OS not tested, better not to use')
endif

plugin_sources = [
  'src/plugin.c',
  'src/mixer/mixer.c',
  'src/mixer/base_mixer.c',
  'src/mixer/view_layout.c',
  'src/renderer/renderer.c',
  'src/depth_process/depth_process.c',
  'src/depth_process/effects/identity.c',
  'src/depth_process/effects/ellipse_culling.c',
  'src/depth_process/effects/erosion.c',
  'src/depth_process/effects/dilation.c',
  'src/depth_process/effects/temporal.c',
  'src/depth_process/effects/common.c',
  'src/depth_process/effects/hole_filling.c',
  'src/depth_process/effects/deflate.c',
  'src/depth_process/effects/inpaint.c',
  'src/depth_process/effects/linear_norm.c',
  ]

gst_ext_sources = [
  'subprojects/gstreamer/subprojects/gst-plugins-base/ext/gl/gstglutils.c',
  'subprojects/gstreamer/subprojects/gst-plugins-base/gst-libs/gst/gl/gstglsl.c',
]

common_sources = [
  'src/common/rendering_info.c',
]

json_sources = [
   'subprojects/json/cJSON.c',
]

gstgl_dep = dependency('gstreamer-gl-1.0')
gstbase_dep = dependency('gstreamer-base-1.0')
gstpbutils_dep = dependency('gstreamer-pbutils-1.0',
    fallback : ['gst-plugins-base', 'pbutils_dep'])

gst_nv_roi_args = ['-DHAVE_CONFIG_H']
extra_c_args = ['-DCOBJMACROS']

extra_c_args = ['-DGST_USE_UNSTABLE_API','-DHAVE_NVCODEC_GST_GL=1']

if gstgl_dep.found()
  extra_c_args += ['-DHAVE_NV_CODEC_GST_GL=1']
endif

gstvolstream = library('gstvolstream',
  [plugin_sources, gst_ext_sources, common_sources, json_sources],
  c_args: plugin_c_args + gst_nv_roi_args + extra_c_args,
  dependencies : [gst_dep, gstbase_dep, gstpbutils_dep, gstpbutils_dep, gstgl_dep,  cglm_dep, gmodule_dep, math_dep, x11_dep, misc_dep],
  include_directories : [misc_inc, json_inc, mixer_inc, depthproc_inc, common_inc, renderer_inc],
  install : true,
  install_dir : plugins_install_dir,
)
