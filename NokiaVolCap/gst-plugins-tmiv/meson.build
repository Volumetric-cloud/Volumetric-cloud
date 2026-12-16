project('gst-plugins-tmiv', 'cpp', version : '1.0.0', license : 'LGPL', default_options : ['cpp_std=c++17'])
plugins_install_dir = join_paths(get_option('libdir'), 'gstreamer-1.0')
cc = meson.get_compiler('cpp')
api_version = '1.0'
gst_dep = dependency('gstreamer-1.0', fallback : ['gstreamer', 'gst_dep'])

subdir('gst-plugin')
