{
    "targets": [
        {
            "target_name": "displaysleeper",
            "sources": ["displaysleeper.cc"],
            "include_dirs": [
                "<!@(node -p \"require('node-addon-api').include\")"
            ],
            "dependencies": [
                "<!(node -p \"require('node-addon-api').gyp\")"
            ],
            "cflags!": ["-fno-exceptions"],
            "cflags_cc!": ["-fno-exceptions"],
            "defines": ["NAPI_DISABLE_CPP_EXCEPTIONS"],
            "conditions": [
                [
                    "OS=='mac'",
                    {
                        "xcode_settings": {
                            "GCC_ENABLE_CPP_EXCEPTIONS": "YES",
                            "CLANG_CXX_LIBRARY": "libc++",
                            "MACOSX_DEPLOYMENT_TARGET": "10.13",
                            "OTHER_CFLAGS": [
                                "-std=c++17"
                            ]
                        },
                        "link_settings": {
                            "libraries": [
                                "-framework IOKit",
                                "-framework CoreFoundation"
                            ]
                        }
                    }
                ],
                [
                    "OS=='win'",
                    {
                        "msvs_settings": {
                            "VCCLCompilerTool": {
                                "ExceptionHandling": 1,
                                "AdditionalOptions": [
                                    "/std:c++17"
                                ]
                            }
                        },
                        "link_settings": {
                            "libraries": [
                                "-lPowrProf.lib"
                            ]
                        }
                    }
                ]
            ]
        }
    ]
}
