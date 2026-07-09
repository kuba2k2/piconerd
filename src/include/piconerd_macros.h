// Copyright (c) Kuba Szczodrzyński 2026-7-9.

#pragma once

#define pn_min(a, b)            \
	({                          \
		__typeof__(a) _a = (a); \
		__typeof__(b) _b = (b); \
		_a < _b ? _a : _b;      \
	})
#define pn_max(a, b)            \
	({                          \
		__typeof__(a) _a = (a); \
		__typeof__(b) _b = (b); \
		_a > _b ? _a : _b;      \
	})

#define STRINGIFY(x)			   #x
#define STRINGIFY_MACRO(x)		   STRINGIFY(x)
#define CONCAT_(prefix, suffix)	   prefix##suffix
#define CONCAT(prefix, suffix)	   CONCAT_(prefix, suffix)
#define UNIQ(name)				   CONCAT(name, __LINE__)
#define STRUCT_PADDING(field, len) char _padding_##field[4 - (len) % 4]
#define BUILD_BUG_ON(condition)	   ((void)sizeof(char[1 - 2 * !!(condition)]))

#define FOR_TIMEOUT(ms)                                     \
	for (absolute_time_t UNIQ(start) = get_absolute_time(); \
		 absolute_time_diff_us(UNIQ(start), get_absolute_time()) < (ms) * 1000;)
