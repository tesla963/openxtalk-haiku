{
	'variables':
	{
		'output_dir': '../haiku-<(target_arch)-bin',
		'objcopy': '<!(echo objcopy)',
		'objdump': '<!(echo objdump)',
		'strip':   '<!(echo strip)',
		'use_system_libcurl': 1,
		'use_system_libopenssl': 1,
		'use_system_libffi': 1,
		'use_system_libpng': 1,
		'use_system_libjpeg': 1,
		'use_system_libz': 1,
	},
	'target_defaults':
	{
		'variables':
		{
			'silence_warnings': 0,
		},
		'includes':
		[
			'haiku-settings.gypi',
		],
	},
}
