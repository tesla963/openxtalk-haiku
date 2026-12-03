{
	'variables':
	{
		'app_bundle_suffix': '',
		'ext_bundle_suffix': '.so',
		'lib_suffix': '.so',
		'ext_suffix': '.so',
		'exe_suffix': '',
		'debug_info_suffix': '.dbg',
		'c++_std': '<!(echo c++11)',
	},
	'defines':
	[
		'HAVE___THREAD',
		'_FILE_OFFSET_BITS=64',
		'TARGET_PLATFORM_POSIX',
		'_HAIKU',
	],
	'target_conditions':
	[
		[
			'server_mode == 1',
			{
				'defines':
				[
					'_SERVER',
					'_HAIKU_SERVER',
				],
			},
		],
	],
	'cflags':
	[
		'-fPIC',
		'-fno-strict-aliasing',
		'-fvisibility=hidden',
	],
	'cflags_c':
	[
		'-std=gnu99',
	],
	'cflags_cc':
	[
		'-std=<(c++_std)',
		'-fno-exceptions',
		'-fno-rtti',
	],
	'configurations':
	{
		'Debug':
		{
			'cflags': [ '-O0', '-g3' ],
			'defines': [ '_DEBUG' ],
		},
		'Release':
		{
			'cflags': [ '-O3', '-g3' ],
			'defines': [ '_RELEASE', 'NDEBUG' ],
		},
	},
}
