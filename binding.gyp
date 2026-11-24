{
  'targets': [
    {
      'target_name': 'pfnc',
      'sources': [ 'index.cpp', 'lib/error.cpp', 'lib/options.cpp', 'lib/process.cpp', 'lib/scanner.cpp' ],
      'include_dirs': [
        'lib',
        "<!(node -p \"require('node-addon-api').include_dir\")",
      ],
      'defines': [
        'NAPI_VERSION=8',
        'NAPI_DISABLE_CPP_EXCEPTIONS',
      ],
      'cflags_cc': [
        '-std=c++17'
      ],
      'conditions': [
        ['OS=="win"', {
            'sources': ['lib/win32/netstat.cpp', 'lib/win32/syserr.cpp', 'lib/win32/winproc.cpp', 'lib/win32/pfnc.rc'],
            'libraries': [
              'iphlpapi.lib',
            ],
        }],
        ['OS=="linux"', {
            'sources': ['lib/linux/netstat.cpp', 'lib/linux/procfs.cpp', 'lib/linux/syserr.cpp'],
        }],
        ['OS=="mac"', {
            'sources': ['lib/macos/netstat.cpp', 'lib/macos/syserr.cpp', 'lib/macos/sysproc.cpp']
        }],
      ],
    }
  ]
}
