#ifndef DATE_MATH_H
#define DATE_MATH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
	int year;
	int month; /* 1..12 */
	int day;   /* 1..31 */
} Date;

typedef struct {
	int years;
	int months;
	int weeks;
	int days;
	int64_t total_days;
} DateDiff;

bool date_is_leap(int year);
int date_days_in_month(int year, int month);

/* Proleptic Gregorian calendar conversions (days since 1970-01-01). */
int64_t date_to_days(Date d);
Date date_from_days(int64_t days_since_epoch);

/* Returns 0 = Sunday, 1 = Monday, ..., 6 = Saturday. */
int date_day_of_week(Date d);

/* Returns <0 if a < b, 0 if a == b, >0 if a > b. */
int date_compare(Date a, Date b);

/* Computes calendar difference between two dates (order-independent). */
DateDiff date_diff(Date a, Date b);

/* Adds years, months (with end-of-month clamping), and then days. */
Date date_add(Date d, int years, int months, int days);

/* Russian plural form selector: (1 год, 2 года, 5 лет). */
const char *date_ru_plural(int64_t n, const char *one, const char *few, const char *many);

/* Formats a Date in Russian UTF-8, e.g. "Среда, 9 декабря 2026". */
void date_format_ru(Date d, char *buf, size_t buf_size);

/* Formats a DateDiff in Russian UTF-8. */
void date_diff_format_ru(DateDiff dd, char *buf, size_t buf_size);

#endif /* DATE_MATH_H */
