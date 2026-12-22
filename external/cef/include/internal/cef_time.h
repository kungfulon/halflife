#ifndef CEF_INCLUDE_INTERNAL_CEF_TIME_H
#define CEF_INCLUDE_INTERNAL_CEF_TIME_H

struct _cef_time_t
{
	int year;
	int month;
	int day_of_week;
	int day_of_month;
	int hour;
	int minute;
	int second;
	int millisecond;
};

typedef _cef_time_t cef_time_t;

#endif // CEF_INCLUDE_INTERNAL_CEF_TIME_H
